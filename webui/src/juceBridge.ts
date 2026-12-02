import { useEffect, useState, useCallback } from 'react';
import type { MeterData } from './types/params';

// Minimal JUCE 8 WebView2 bridge with standalone browser fallback
declare global {
  interface Window {
    __JUCE__?: {
      backend?: {
        addEventListener: (event: string, cb: (data: unknown) => void) => void;
        removeEventListener: (event: string, cb: (data: unknown) => void) => void;
        emitEvent: (event: string, data: unknown) => void;
      };
      initialisationData?: {
        __juce__platform?: string[];
      };
    };
  }
}

const isJuceEnv = () => typeof window !== 'undefined' && Boolean(window.__JUCE__?.backend);

// Local state store for standalone browser preview
const localStore = new Map<string, number | boolean>();
const localListeners = new Map<string, Set<() => void>>();

function notifyLocal(id: string) {
  localListeners.get(id)?.forEach((cb) => cb());
}

export function useJuceSlider(
  paramId: string,
  defaultVal: number,
  min: number,
  max: number,
  skew = 1.0
) {
  const toNorm = useCallback(
    (v: number) => {
      const clamped = Math.min(max, Math.max(min, v));
      const t = (clamped - min) / (max - min);
      return skew === 1 ? t : Math.pow(t, skew);
    },
    [min, max, skew]
  );

  const fromNorm = useCallback(
    (n: number) => {
      const clamped = Math.min(1, Math.max(0, n));
      const t = skew === 1 ? clamped : Math.pow(clamped, 1 / skew);
      return min + t * (max - min);
    },
    [min, max, skew]
  );

  const [value, setValueState] = useState<number>(() => {
    const existing = localStore.get(paramId);
    return typeof existing === 'number' ? existing : defaultVal;
  });

  useEffect(() => {
    if (!localStore.has(paramId)) {
      localStore.set(paramId, defaultVal);
    }

    const syncLocal = () => {
      const v = localStore.get(paramId);
      if (typeof v === 'number') setValueState(v);
    };

    if (!localListeners.has(paramId)) localListeners.set(paramId, new Set());
    localListeners.get(paramId)!.add(syncLocal);

    if (isJuceEnv()) {
      const backend = window.__JUCE__!.backend!;
      const handler = (data: unknown) => {
        const payload = data as { identifier?: string; value?: number };
        if (payload?.identifier === paramId && typeof payload.value === 'number') {
          const scaled = fromNorm(payload.value);
          localStore.set(paramId, scaled);
          setValueState(scaled);
        }
      };
      backend.addEventListener('sliderValueChanged', handler);
      return () => {
        backend.removeEventListener('sliderValueChanged', handler);
        localListeners.get(paramId)?.delete(syncLocal);
      };
    }

    return () => {
      localListeners.get(paramId)?.delete(syncLocal);
    };
  }, [paramId, defaultVal, fromNorm]);

  const setValue = useCallback(
    (newVal: number) => {
      const clamped = Math.min(max, Math.max(min, newVal));
      localStore.set(paramId, clamped);
      setValueState(clamped);
      notifyLocal(paramId);
      if (isJuceEnv()) {
        window.__JUCE__!.backend!.emitEvent('sliderValueChanged', {
          identifier: paramId,
          value: toNorm(clamped),
        });
      }
    },
    [paramId, min, max, toNorm]
  );

  const dragStart = useCallback(() => {
    if (isJuceEnv()) {
      window.__JUCE__!.backend!.emitEvent('sliderDragStarted', { identifier: paramId });
    }
  }, [paramId]);

  const dragEnd = useCallback(() => {
    if (isJuceEnv()) {
      window.__JUCE__!.backend!.emitEvent('sliderDragEnded', { identifier: paramId });
    }
  }, [paramId]);

  return {
    value,
    norm: toNorm(value),
    setValue,
    setNorm: (n: number) => setValue(fromNorm(n)),
    reset: () => setValue(defaultVal),
    dragStart,
    dragEnd,
  };
}

export function useJuceToggle(paramId: string, defaultVal: boolean) {
  const [checked, setCheckedState] = useState<boolean>(() => {
    const existing = localStore.get(paramId);
    return typeof existing === 'boolean' ? existing : defaultVal;
  });

  useEffect(() => {
    if (!localStore.has(paramId)) localStore.set(paramId, defaultVal);

    const syncLocal = () => {
      const v = localStore.get(paramId);
      if (typeof v === 'boolean') setCheckedState(v);
    };

    if (!localListeners.has(paramId)) localListeners.set(paramId, new Set());
    localListeners.get(paramId)!.add(syncLocal);

    if (isJuceEnv()) {
      const backend = window.__JUCE__!.backend!;
      const handler = (data: unknown) => {
        const payload = data as { identifier?: string; value?: boolean };
        if (payload?.identifier === paramId && typeof payload.value === 'boolean') {
          localStore.set(paramId, payload.value);
          setCheckedState(payload.value);
        }
      };
      backend.addEventListener('toggleStateChanged', handler);
      return () => {
        backend.removeEventListener('toggleStateChanged', handler);
        localListeners.get(paramId)?.delete(syncLocal);
      };
    }

    return () => {
      localListeners.get(paramId)?.delete(syncLocal);
    };
  }, [paramId, defaultVal]);

  const setChecked = useCallback(
    (next: boolean) => {
      localStore.set(paramId, next);
      setCheckedState(next);
      notifyLocal(paramId);
      if (isJuceEnv()) {
        window.__JUCE__!.backend!.emitEvent('toggleStateChanged', {
          identifier: paramId,
          value: next,
        });
      }
    },
    [paramId]
  );

  return { checked, setChecked, toggle: () => setChecked(!checked), reset: () => setChecked(defaultVal) };
}

export function useJuceChoice(paramId: string, defaultIdx: number, count: number) {
  const [index, setIndexState] = useState<number>(() => {
    const existing = localStore.get(paramId);
    return typeof existing === 'number' ? existing : defaultIdx;
  });

  useEffect(() => {
    if (!localStore.has(paramId)) localStore.set(paramId, defaultIdx);

    const syncLocal = () => {
      const v = localStore.get(paramId);
      if (typeof v === 'number') setIndexState(v);
    };

    if (!localListeners.has(paramId)) localListeners.set(paramId, new Set());
    localListeners.get(paramId)!.add(syncLocal);

    if (isJuceEnv()) {
      const backend = window.__JUCE__!.backend!;
      const handler = (data: unknown) => {
        const payload = data as { identifier?: string; value?: number };
        if (payload?.identifier === paramId && typeof payload.value === 'number') {
          const idx = Math.round(payload.value * Math.max(1, count - 1));
          localStore.set(paramId, idx);
          setIndexState(idx);
        }
      };
      backend.addEventListener('comboBoxValueChanged', handler);
      return () => {
        backend.removeEventListener('comboBoxValueChanged', handler);
        localListeners.get(paramId)?.delete(syncLocal);
      };
    }

    return () => {
      localListeners.get(paramId)?.delete(syncLocal);
    };
  }, [paramId, defaultIdx, count]);

  const setIndex = useCallback(
    (nextIdx: number) => {
      const wrapped = ((nextIdx % count) + count) % count;
      localStore.set(paramId, wrapped);
      setIndexState(wrapped);
      notifyLocal(paramId);
      if (isJuceEnv()) {
        window.__JUCE__!.backend!.emitEvent('comboBoxValueChanged', {
          identifier: paramId,
          value: count > 1 ? wrapped / (count - 1) : 0,
        });
      }
    },
    [paramId, count]
  );

  return {
    index,
    setIndex,
    prev: () => setIndex(index - 1),
    next: () => setIndex(index + 1),
    reset: () => setIndex(defaultIdx),
  };
}

export function subscribeMeterData(cb: (data: MeterData) => void): () => void {
  if (isJuceEnv()) {
    const backend = window.__JUCE__!.backend!;
    const handler = (raw: unknown) => {
      const d = raw as Partial<MeterData>;
      cb({
        inL: d.inL ?? 0,
        inR: d.inR ?? 0,
        outL: d.outL ?? 0,
        outR: d.outR ?? 0,
        bpm: d.bpm ?? 120,
      });
    };
    backend.addEventListener('meterData', handler);
    return () => backend.removeEventListener('meterData', handler);
  }

  // Standalone browser preview: gentle animated demo signal
  let raf = 0;
  let t = 0;
  const loop = () => {
    t += 0.05;
    const base = 0.35 + 0.22 * Math.sin(t * 1.7) + 0.1 * Math.sin(t * 4.3);
    cb({
      inL: Math.max(0, Math.min(1, base)),
      inR: Math.max(0, Math.min(1, base * 0.94 + 0.04 * Math.cos(t * 2.1))),
      outL: Math.max(0, Math.min(1, base * 0.88)),
      outR: Math.max(0, Math.min(1, base * 0.85)),
      bpm: 140,
    });
    raf = requestAnimationFrame(loop);
  };
  raf = requestAnimationFrame(loop);
  return () => cancelAnimationFrame(raf);
}
