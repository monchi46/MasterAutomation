import React, { useRef, useState } from 'react';

interface RotaryKnobProps {
  label: string;
  norm: number; // 0..1
  displayValue: string;
  size?: number;
  accent?: boolean;
  onChangeNorm: (norm: number) => void;
  onReset: () => void;
  onDragStart?: () => void;
  onDragEnd?: () => void;
}

export const RotaryKnob: React.FC<RotaryKnobProps> = ({
  label,
  norm,
  displayValue,
  size = 54,
  accent = false,
  onChangeNorm,
  onReset,
  onDragStart,
  onDragEnd,
}) => {
  const [dragging, setDragging] = useState(false);
  const [hovered, setHovered] = useState(false);
  const startY = useRef(0);
  const startNorm = useRef(norm);

  const cx = size / 2;
  const cy = size / 2;
  const ringR = size * 0.43;
  const capR = size * 0.34;

  // 270 deg sweep: -135deg to +135deg (0deg = top)
  const startAngle = -135;
  const sweep = 270;
  const currentAngle = startAngle + norm * sweep;

  const polarToXY = (r: number, deg: number) => {
    const rad = ((deg - 90) * Math.PI) / 180;
    return { x: cx + r * Math.cos(rad), y: cy + r * Math.sin(rad) };
  };

  const describeArc = (r: number, a0: number, a1: number) => {
    const p0 = polarToXY(r, a0);
    const p1 = polarToXY(r, a1);
    const largeArc = Math.abs(a1 - a0) > 180 ? 1 : 0;
    return `M ${p0.x.toFixed(2)} ${p0.y.toFixed(2)} A ${r} ${r} 0 ${largeArc} 1 ${p1.x.toFixed(2)} ${p1.y.toFixed(2)}`;
  };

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
    const sensitivity = e.shiftKey ? 0.0012 : 0.0055;
    const delta = (startY.current - e.clientY) * sensitivity;
    const next = Math.min(1, Math.max(0, startNorm.current + delta));
    onChangeNorm(next);
  };

  const handlePointerUp = (e: React.PointerEvent<HTMLDivElement>) => {
    if (!dragging) return;
    e.currentTarget.releasePointerCapture(e.pointerId);
    setDragging(false);
    onDragEnd?.();
  };

  const indOuter = polarToXY(capR * 0.78, currentAngle);
  const indInner = polarToXY(capR * 0.3, currentAngle);

  return (
    <div
      style={{
        position: 'relative',
        display: 'flex',
        flexDirection: 'column',
        alignItems: 'center',
        gap: 3,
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
            padding: '2px 6px',
            fontSize: 9.5,
            fontVariantNumeric: 'tabular-nums',
            whiteSpace: 'nowrap',
            pointerEvents: 'none',
            zIndex: 20,
            boxShadow: '0 4px 10px rgba(0,0,0,0.6)',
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
          width: size,
          height: size,
          cursor: 'ns-resize',
          touchAction: 'none',
        }}
      >
        <svg width={size} height={size} viewBox={`0 0 ${size} ${size}`}>
          <defs>
            <linearGradient id={`cap-${size}`} x1="0" y1="0" x2="1" y2="1">
              <stop offset="0%" stopColor="#353942" />
              <stop offset="100%" stopColor="#1d1f24" />
            </linearGradient>
            <filter id={`drop-${size}`} x="-30%" y="-30%" width="160%" height="160%">
              <feDropShadow dx="2" dy="4" stdDeviation="3" floodColor="#000000" floodOpacity="0.65" />
            </filter>
          </defs>

          {/* Track arc */}
          <path
            d={describeArc(ringR, startAngle, startAngle + sweep)}
            fill="none"
            stroke="#131519"
            strokeWidth={size > 70 ? 3.5 : 2.5}
            strokeLinecap="round"
          />

          {/* Active progress arc */}
          {norm > 0.005 && (
            <path
              d={describeArc(ringR, startAngle, currentAngle)}
              fill="none"
              stroke={accent ? '#38BDF8' : '#E5E7EB'}
              strokeWidth={size > 70 ? 3.5 : 2.5}
              strokeLinecap="round"
            />
          )}

          {/* Extruded Knob Cap */}
          <circle
            cx={cx}
            cy={cy}
            r={capR}
            fill={`url(#cap-${size})`}
            stroke="#3a3e48"
            strokeWidth={0.8}
            filter={`url(#drop-${size})`}
          />

          {/* Indicator line */}
          <line
            x1={indInner.x}
            y1={indInner.y}
            x2={indOuter.x}
            y2={indOuter.y}
            stroke={accent ? '#38BDF8' : '#FFFFFF'}
            strokeWidth={size > 70 ? 2.4 : 1.8}
            strokeLinecap="round"
          />
        </svg>
      </div>

      <span
        style={{
          fontSize: 8,
          fontWeight: 700,
          letterSpacing: '0.1em',
          color: '#8f96a3',
          textTransform: 'uppercase',
          lineHeight: 1,
        }}
      >
        {label}
      </span>
    </div>
  );
};
