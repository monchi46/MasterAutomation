import React from 'react';

interface OledScreenProps {
  label: string;
  activeIndex: number;
  totalCount: number;
  icon: React.ReactNode;
  onPrev: () => void;
  onNext: () => void;
}

export const OledScreen: React.FC<OledScreenProps> = ({
  label,
  activeIndex,
  totalCount,
  icon,
  onPrev,
  onNext,
}) => {
  return (
    <div className="oled-screen">
      <div className="oled-row">
        <button className="oled-arrow" onClick={onPrev} title="Previous mode" type="button">
          ‹
        </button>
        <div className="oled-icon-wrap">{icon}</div>
        <button className="oled-arrow" onClick={onNext} title="Next mode" type="button">
          ›
        </button>
      </div>

      <div className="oled-label">{label}</div>

      <div className="oled-dots">
        {Array.from({ length: totalCount }).map((_, idx) => (
          <span key={idx} className={`oled-dot ${idx === activeIndex ? 'active' : ''}`} />
        ))}
      </div>
    </div>
  );
};
