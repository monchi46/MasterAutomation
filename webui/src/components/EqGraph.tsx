import React, { useEffect, useRef, useState } from 'react';

interface EqGraphProps {
  preset: number; // 0:808 Cut, 1:HP, 2:LP, 3:Radio, 4:Custom
  cutoff: number; // 20..20000
  res: number;    // 0.5..10
  slope: number;  // 0:12dB, 1:24dB
  onChangeCutoff: (hz: number) => void;
  onChangeRes: (q: number) => void;
}

export const EqGraph: React.FC<EqGraphProps> = ({
  preset,
  cutoff,
  res,
  slope,
  onChangeCutoff,
  onChangeRes,
}) => {
  const canvasRef = useRef<HTMLCanvasElement | null>(null);
  const [dragging, setDragging] = useState(false);

  const minF = 20;
  const maxF = 20000;
  const freqToX = (f: number, w: number) =>
    (Math.log10(Math.max(minF, Math.min(maxF, f)) / minF) / Math.log10(maxF / minF)) * w;
  const xToFreq = (x: number, w: number) =>
    minF * Math.pow(maxF / minF, Math.max(0, Math.min(1, x / w)));

  useEffect(() => {
    const canvas = canvasRef.current;
    if (!canvas) return;
    const ctx = canvas.getContext('2d');
    if (!ctx) return;

    const w = canvas.width;
    const h = canvas.height;
    ctx.clearRect(0, 0, w, h);

    // Subtle grid
    ctx.strokeStyle = 'rgba(255,255,255,0.05)';
    ctx.lineWidth = 1;
    [50, 100, 300, 1000, 5000, 10000].forEach((f) => {
      const x = Math.round(freqToX(f, w)) + 0.5;
      ctx.beginPath();
      ctx.moveTo(x, 0);
      ctx.lineTo(x, h);
      ctx.stroke();
    });
    const midY = Math.round(h * 0.42) + 0.5;
    ctx.beginPath();
    ctx.moveTo(0, midY);
    ctx.lineTo(w, midY);
    ctx.stroke();

    // Compute magnitude curve
    const order = slope === 1 ? 4 : 2;
    const qPeakDb = Math.max(0, 20 * Math.log10(res));

    ctx.beginPath();
    for (let px = 0; px <= w; px += 2) {
      const f = xToFreq(px, w);
      const ratio = f / Math.max(20, cutoff);
      let magDb = 0;

      if (preset === 0 || preset === 1 || preset === 4) {
        // High-pass
        const atten = -10 * order * Math.log10(1 + Math.pow(1 / Math.max(0.01, ratio), 2));
        const bump = qPeakDb * Math.exp(-Math.pow(Math.log2(ratio) * 2.4, 2));
        magDb = atten + bump;
      } else if (preset === 2) {
        // Low-pass
        const atten = -10 * order * Math.log10(1 + Math.pow(ratio, 2));
        const bump = qPeakDb * Math.exp(-Math.pow(Math.log2(ratio) * 2.4, 2));
        magDb = atten + bump;
      } else {
        // Radio (Band-pass)
        const atten = -12 * Math.log10(1 + Math.pow((ratio - 1 / ratio) * 1.4, 2));
        magDb = atten + qPeakDb * 0.6;
      }

      const y = midY - (magDb / 24) * (h * 0.55);
      const cy = Math.max(3, Math.min(h - 3, y));
      if (px === 0) ctx.moveTo(px, cy);
      else ctx.lineTo(px, cy);
    }

    ctx.strokeStyle = '#38BDF8';
    ctx.lineWidth = 1.6;
    ctx.stroke();

    // Fill under curve
    ctx.lineTo(w, h);
    ctx.lineTo(0, h);
    ctx.closePath();
    const grad = ctx.createLinearGradient(0, 0, 0, h);
    grad.addColorStop(0, 'rgba(56, 189, 248, 0.22)');
    grad.addColorStop(1, 'rgba(56, 189, 248, 0.0)');
    ctx.fillStyle = grad;
    ctx.fill();

    // Cutoff handle
    const nx = freqToX(cutoff, w);
    const ny = Math.max(6, Math.min(h - 6, midY - (qPeakDb / 24) * (h * 0.55)));
    ctx.beginPath();
    ctx.arc(nx, ny, 4, 0, Math.PI * 2);
    ctx.fillStyle = '#FFFFFF';
    ctx.fill();
    ctx.strokeStyle = '#38BDF8';
    ctx.lineWidth = 1.5;
    ctx.stroke();
  }, [preset, cutoff, res, slope]);

  const updateFromPointer = (e: React.PointerEvent<HTMLCanvasElement>) => {
    const rect = e.currentTarget.getBoundingClientRect();
    const x = e.clientX - rect.left;
    const y = e.clientY - rect.top;
    const nextFreq = xToFreq(x, rect.width);
    const clampedFreq = preset === 0 ? Math.min(300, Math.max(20, nextFreq)) : nextFreq;
    onChangeCutoff(clampedFreq);

    const normY = 1 - Math.max(0, Math.min(1, y / rect.height));
    const nextQ = 0.5 + normY * 6.5;
    onChangeRes(Number(nextQ.toFixed(2)));
  };

  return (
    <div
      style={{
        width: '100%',
        height: 66,
        borderRadius: 7,
        background: '#0e1014',
        border: '1px solid #060709',
        boxShadow: 'inset 1px 2px 5px rgba(0,0,0,0.85), 0 1px 0 rgba(255,255,255,0.04)',
        overflow: 'hidden',
      }}
    >
      <canvas
        ref={canvasRef}
        width={168}
        height={66}
        style={{ width: '100%', height: '100%', cursor: 'crosshair', display: 'block' }}
        onPointerDown={(e) => {
          e.currentTarget.setPointerCapture(e.pointerId);
          setDragging(true);
          updateFromPointer(e);
        }}
        onPointerMove={(e) => {
          if (dragging) updateFromPointer(e);
        }}
        onPointerUp={(e) => {
          if (dragging) {
            e.currentTarget.releasePointerCapture(e.pointerId);
            setDragging(false);
          }
        }}
      />
    </div>
  );
};
