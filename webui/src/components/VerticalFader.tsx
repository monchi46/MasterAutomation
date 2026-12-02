import React, { useEffect, useRef, useState } from 'react';

interface VerticalFaderProps {
  label: string;
  norm: number; // 0..1
  displayValue: string;
  meterL: number; // 0..1 linear peak
  meterR: number; // 0..1 linear peak
  height?: number;
  onChangeNorm: (norm: number) => void;
  onReset: () => void;
  onDragStart?: () => void;
  onDragEnd?: () => void;
}

export const VerticalFader: React.FC<VerticalFaderProps> = ({
  label,
  norm,
  displayValue,
  meterL,
  meterR,
  height = 178,
  onChangeNorm,
  onReset,
  onDragStart,
  onDragEnd,
}) => {
  const [dragging, setDragging] = useState(false);
  const [hovered, setHovered] = useState(false);
  const canvasRef = useRef<HTMLCanvasElement | null>(null);
  const startY = useRef(0);
  const startNorm = useRef(norm);

  useEffect(() => {
    const canvas = canvasRef.current;
    if (!canvas) return;
    const ctx = canvas.getContext('2d');
    if (!ctx) return;

    const w = canvas.width;
    const h = canvas.height;
    ctx.clearRect(0, 0, w, h);

    // Draw L and R recessed meter bars
    const toBar = (lin: number) => {
      if (lin <= 0.0001) return 0;
      const db = 20 * Math.log10(lin);
      return Math.max(0, Math.min(1, (db + 54) / 60));
    };

    const lvlL = toBar(meterL);
    const lvlR = toBar(meterR);

    const drawBar = (x: number, barW: number, lvl: number) => {
      const fillH = lvl * h;
      const grad = ctx.createLinearGradient(0, h, 0, 0);
      grad.addColorStop(0, '#1e3a4c');
      grad.addColorStop(0.65, '#38bdf8');
      grad.addColorStop(0.92, '#f0f2f5');
      grad.addColorStop(1, '#ef4444');
      ctx.fillStyle = grad;
      ctx.fillRect(x, h - fillH, barW, fillH);
    };

    drawBar(1, 3, lvlL);
    drawBar(w - 4, 3, lvlR);
  }, [meterL, meterR]);

  const handlePointerDown = (e: React.PointerEvent<HTMLDivElement>) => {
    e.preventDefault();
    e.currentTarget.setPointerCapture(e.pointerId);
    startY.current = e.clientY;
    startNorm.current = norm;
    setDragging(true);
    onDragStart?.();
  };

  const handlePointerMove = (e: React.PointerEvent<HTMLDivElement>) => {
    if (!dragging) return;
    const sens = e.shiftKey ? 0.0012 : 1 / height;
    const delta = (startY.current - e.clientY) * sens;
    onChangeNorm(Math.min(1, Math.max(0, startNorm.current + delta)));
  };

  const handlePointerUp = (e: React.PointerEvent<HTMLDivElement>) => {
    if (!dragging) return;
    e.currentTarget.releasePointerCapture(e.pointerId);
    setDragging(false);
    onDragEnd?.();
  };

  const thumbBottom = norm * (height - 20);

  return (
    <div
      style={{
        position: 'relative',
        display: 'flex',
        flexDirection: 'column',
        alignItems: 'center',
        gap: 6,
      }}
    >
      {(dragging || hovered) && (
        <div
          style={{
            position: 'absolute',
            top: -22,
            left: '50%',
            transform: 'translate3d(-50%, 0, 0)',
            background: '#090a0c',
            color: '#f0f2f5',
            border: '1px solid #2e3138',
            borderRadius: 5,
            padding: '2px 5px',
            fontSize: 9,
            fontVariantNumeric: 'tabular-nums',
            whiteSpace: 'nowrap',
            pointerEvents: 'none',
            zIndex: 20,
          }}
        >
          {displayValue}
        </div>
      )}

      <div
        onPointerDown={handlePointerDown}
        onPointerMove={handlePointerMove}
        onPointerUp={handlePointerUp}
        onDoubleClick={onReset}
        onMouseEnter={() => setHovered(true)}
        onMouseLeave={() => setHovered(false)}
        style={{
          position: 'relative',
          width: 24,
          height,
          borderRadius: 6,
          background: '#0c0d10',
          boxShadow: 'inset 1px 2px 5px rgba(0,0,0,0.85), 0 1px 0 rgba(255,255,255,0.05)',
          display: 'flex',
          alignItems: 'center',
          justifyContent: 'center',
          cursor: 'ns-resize',
          touchAction: 'none',
        }}
      >
        <canvas
          ref={canvasRef}
          width={10}
          height={height - 10}
          style={{ borderRadius: 2, opacity: 0.9 }}
        />

        {/* Extruded Fader Thumb */}
        <div
          style={{
            position: 'absolute',
            bottom: thumbBottom,
            left: 1,
            right: 1,
            height: 20,
            borderRadius: 4,
            background: 'linear-gradient(180deg, #3a3e48 0%, #24272d 100%)',
            borderTop: '1px solid rgba(255,255,255,0.18)',
            boxShadow: '0 3px 6px rgba(0,0,0,0.75)',
            display: 'flex',
            alignItems: 'center',
            justifyContent: 'center',
            pointerEvents: 'none',
          }}
        >
          <div style={{ width: '70%', height: 1.5, background: '#f0f2f5', borderRadius: 1 }} />
        </div>
      </div>

      <span
        style={{
          fontSize: 8,
          fontWeight: 700,
          letterSpacing: '0.12em',
          color: '#8f96a3',
          textTransform: 'uppercase',
        }}
      >
        {label}
      </span>
    </div>
  );
};
