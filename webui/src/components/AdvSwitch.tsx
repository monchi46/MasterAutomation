import React from 'react';

interface AdvSwitchProps {
  enabled: boolean;
  onToggle: () => void;
}

export const AdvSwitch: React.FC<AdvSwitchProps> = ({ enabled, onToggle }) => {
  return (
    <div className="adv-row">
      <span className="adv-label">ADV</span>
      <button
        type="button"
        className={`adv-switch ${enabled ? 'on' : ''}`}
        onClick={onToggle}
        aria-pressed={enabled}
      >
        <span className="adv-thumb" />
      </button>
    </div>
  );
};
