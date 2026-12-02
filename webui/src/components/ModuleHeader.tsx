import React from 'react';

interface ModuleHeaderProps {
  bypassed: boolean;
  onToggleBypass: () => void;
  onReset: () => void;
}

export const ModuleHeader: React.FC<ModuleHeaderProps> = ({
  bypassed,
  onToggleBypass,
  onReset,
}) => {
  return (
    <div className="module-header">
      <button
        type="button"
        className={`icon-btn ${!bypassed ? 'active' : ''}`}
        onClick={onToggleBypass}
        title={bypassed ? 'Enable Module' : 'Bypass Module'}
      >
        <svg width="11" height="11" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2.3" strokeLinecap="round">
          <path d="M12 2v8" />
          <path d="M18.36 6.64a9 9 0 1 1-12.73 0" />
        </svg>
      </button>

      <button
        type="button"
        className="icon-btn"
        onClick={onReset}
        title="Reset Module"
      >
        <svg width="11" height="11" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2.2" strokeLinecap="round" strokeLinejoin="round">
          <path d="M3 12a9 9 0 1 0 3-6.7L3 8" />
          <path d="M3 3v5h5" />
        </svg>
      </button>
    </div>
  );
};
