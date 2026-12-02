import React, { useEffect, useState } from 'react';
import {
  PARAM_IDS,
  EQ_PRESETS,
  EQ_SLOPES,
  UW_RATES,
  HT_MODES,
  RV_TYPES,
  VN_MODES,
  VN_CURVES,
  type MeterData,
} from './types/params';
import {
  useJuceSlider,
  useJuceToggle,
  useJuceChoice,
  subscribeMeterData,
} from './juceBridge';
import { ModuleHeader } from './components/ModuleHeader';
import { OledScreen } from './components/OledScreen';
import { RotaryKnob } from './components/RotaryKnob';
import { VerticalFader } from './components/VerticalFader';
import { EqGraph } from './components/EqGraph';
import { AdvSwitch } from './components/AdvSwitch';

const fmtHz = (hz: number) =>
  hz >= 1000 ? `${(hz / 1000).toFixed(2)} kHz` : `${Math.round(hz)} Hz`;

const fmtDb = (db: number) =>
  db <= -59.9 ? '-∞ dB' : `${db > 0 ? '+' : ''}${db.toFixed(1)} dB`;

const fmtMasterDb = (norm: number) => {
  if (norm <= 0.001) return '-∞ dB';
  const gain = Math.pow(norm, 2.5);
  const db = 20 * Math.log10(gain);
  return `${db.toFixed(1)} dB`;
};

export const App: React.FC = () => {
  const [scale, setScale] = useState(1);
  const [meters, setMeters] = useState<MeterData>({
    inL: 0,
    inR: 0,
    outL: 0,
    outR: 0,
    bpm: 120,
  });

  // Local UI ADV switches
  const [adv1, setAdv1] = useState(false);
  const [adv2, setAdv2] = useState(false);
  const [adv3, setAdv3] = useState(false);
  const [adv4, setAdv4] = useState(false);

  // Master
  const globalBypass = useJuceToggle(PARAM_IDS.globalBypass, false);
  const masterVol = useJuceSlider(PARAM_IDS.masterVolume, 1.0, 0, 1, 1);
  const inGain = useJuceSlider(PARAM_IDS.inGain, 0.0, -60, 6, 1);
  const outGain = useJuceSlider(PARAM_IDS.outGain, 0.0, -60, 6, 1);

  // Module 1: EQ & Underwater
  const m1Bypass = useJuceToggle(PARAM_IDS.m1Bypass, false);
  const eqPreset = useJuceChoice(PARAM_IDS.eqPreset, 0, EQ_PRESETS.length);
  const eqCutoff = useJuceSlider(PARAM_IDS.eqCutoff, 120, 20, 20000, 0.25);
  const eqRes = useJuceSlider(PARAM_IDS.eqRes, 0.707, 0.5, 10, 0.5);
  const eqSlope = useJuceChoice(PARAM_IDS.eqSlope, 0, EQ_SLOPES.length);
  const uwMix = useJuceSlider(PARAM_IDS.uwMix, 0, 0, 100, 1);
  const uwRate = useJuceChoice(PARAM_IDS.uwRate, 2, UW_RATES.length);
  const uwRateHz = useJuceSlider(PARAM_IDS.uwRateHz, 1.0, 0.05, 10, 0.5);
  const uwDepth = useJuceSlider(PARAM_IDS.uwDepth, 65, 0, 100, 1);
  const uwCutoff = useJuceSlider(PARAM_IDS.uwCutoff, 450, 80, 8000, 0.3);
  const uwRes = useJuceSlider(PARAM_IDS.uwRes, 2.2, 0.5, 10, 0.5);

  // Module 2: Halftime
  const m2Bypass = useJuceToggle(PARAM_IDS.m2Bypass, false);
  const htMode = useJuceChoice(PARAM_IDS.htMode, 2, HT_MODES.length);
  const htMix = useJuceSlider(PARAM_IDS.htMix, 0, 0, 100, 1);
  const htSmooth = useJuceSlider(PARAM_IDS.htSmooth, 15, 1, 100, 1);
  const htBandSplit = useJuceSlider(PARAM_IDS.htBandSplit, 120, 20, 500, 0.5);

  // Module 3: Reverb
  const m3Bypass = useJuceToggle(PARAM_IDS.m3Bypass, false);
  const rvType = useJuceChoice(PARAM_IDS.rvType, 3, RV_TYPES.length);
  const rvMix = useJuceSlider(PARAM_IDS.rvMix, 0, 0, 100, 1);
  const rvDecay = useJuceSlider(PARAM_IDS.rvDecay, 0.65, 0.1, 1.0, 1);
  const rvPredelay = useJuceSlider(PARAM_IDS.rvPredelay, 20, 0, 150, 1);
  const rvDamping = useJuceSlider(PARAM_IDS.rvDamping, 0.45, 0, 1.0, 1);
  const rvLowcut = useJuceSlider(PARAM_IDS.rvLowcut, 140, 20, 600, 0.5);

  // Module 4: Vinyl Spin
  const m4Bypass = useJuceToggle(PARAM_IDS.m4Bypass, false);
  const vnMode = useJuceChoice(PARAM_IDS.vnMode, 2, VN_MODES.length);
  const vnTrigger = useJuceToggle(PARAM_IDS.vnTrigger, false);
  const vnCurve = useJuceChoice(PARAM_IDS.vnCurve, 1, VN_CURVES.length);
  const vnSyncUp = useJuceToggle(PARAM_IDS.vnSyncUp, true);

  useEffect(() => {
    const updateScale = () => {
      const sx = window.innerWidth / 1020;
      const sy = window.innerHeight / 580;
      setScale(Math.min(sx, sy, 1.5));
    };
    updateScale();
    window.addEventListener('resize', updateScale);
    return () => window.removeEventListener('resize', updateScale);
  }, []);

  useEffect(() => {
    return subscribeMeterData(setMeters);
  }, []);

  const resetMod1 = () => {
    eqPreset.reset();
    eqCutoff.reset();
    eqRes.reset();
    eqSlope.reset();
    uwMix.reset();
    uwRate.reset();
    uwRateHz.reset();
    uwDepth.reset();
    uwCutoff.reset();
    uwRes.reset();
  };

  const resetMod2 = () => {
    htMode.reset();
    htMix.reset();
    htSmooth.reset();
    htBandSplit.reset();
  };

  const resetMod3 = () => {
    rvType.reset();
    rvMix.reset();
    rvDecay.reset();
    rvPredelay.reset();
    rvDamping.reset();
    rvLowcut.reset();
  };

  const resetMod4 = () => {
    vnMode.reset();
    vnTrigger.reset();
    vnCurve.reset();
    vnSyncUp.reset();
  };

  return (
    <div className="plugin-viewport">
      <div
        className="chassis"
        style={{
          transform: `scale(${scale})`,
          opacity: globalBypass.checked ? 0.72 : 1,
        }}
      >
        {/* MODULE 1: EQ & UNDERWATER */}
        <section className={`module-card ${m1Bypass.checked ? 'bypassed' : ''}`}>
          <ModuleHeader
            bypassed={m1Bypass.checked}
            onToggleBypass={m1Bypass.toggle}
            onReset={resetMod1}
          />
          <OledScreen
            label={EQ_PRESETS[eqPreset.index]}
            activeIndex={eqPreset.index}
            totalCount={EQ_PRESETS.length}
            onPrev={eqPreset.prev}
            onNext={eqPreset.next}
            icon={
              <svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="1.4" strokeLinecap="round">
                <circle cx="7" cy="9" r="2" />
                <circle cx="14" cy="14" r="2" />
                <circle cx="18" cy="7" r="2" />
                <path d="M3 16c4 0 4-7 8-7s4 5 10-2" />
              </svg>
            }
          />
          <div className="module-body">
            <EqGraph
              preset={eqPreset.index}
              cutoff={eqCutoff.value}
              res={eqRes.value}
              slope={eqSlope.index}
              onChangeCutoff={eqCutoff.setValue}
              onChangeRes={eqRes.setValue}
            />

            <RotaryKnob
              label="UNDERWATER"
              size={52}
              accent
              norm={uwMix.norm}
              displayValue={`${Math.round(uwMix.value)}%`}
              onChangeNorm={uwMix.setNorm}
              onReset={uwMix.reset}
              onDragStart={uwMix.dragStart}
              onDragEnd={uwMix.dragEnd}
            />

            <div className={`knobs-grid-2 ${!adv1 ? 'adv-locked' : ''}`}>
              <RotaryKnob
                label={uwRate.index === 5 ? 'RATE HZ' : `RATE ${UW_RATES[uwRate.index]}`}
                size={38}
                norm={uwRate.index === 5 ? uwRateHz.norm : uwRate.index / 5}
                displayValue={
                  uwRate.index === 5
                    ? `${uwRateHz.value.toFixed(2)} Hz`
                    : UW_RATES[uwRate.index]
                }
                onChangeNorm={(n) => {
                  if (uwRate.index === 5 && n < 0.88) {
                    uwRateHz.setNorm(n / 0.88);
                  } else {
                    const idx = Math.min(5, Math.floor(n * 5.99));
                    uwRate.setIndex(idx);
                  }
                }}
                onReset={() => {
                  uwRate.reset();
                  uwRateHz.reset();
                }}
              />
              <RotaryKnob
                label="DEPTH"
                size={38}
                norm={uwDepth.norm}
                displayValue={`${Math.round(uwDepth.value)}%`}
                onChangeNorm={uwDepth.setNorm}
                onReset={uwDepth.reset}
                onDragStart={uwDepth.dragStart}
                onDragEnd={uwDepth.dragEnd}
              />
              <RotaryKnob
                label="CUTOFF"
                size={38}
                norm={uwCutoff.norm}
                displayValue={fmtHz(uwCutoff.value)}
                onChangeNorm={uwCutoff.setNorm}
                onReset={uwCutoff.reset}
                onDragStart={uwCutoff.dragStart}
                onDragEnd={uwCutoff.dragEnd}
              />
              <RotaryKnob
                label="RES"
                size={38}
                norm={uwRes.norm}
                displayValue={`Q ${uwRes.value.toFixed(1)}`}
                onChangeNorm={uwRes.setNorm}
                onReset={uwRes.reset}
                onDragStart={uwRes.dragStart}
                onDragEnd={uwRes.dragEnd}
              />
            </div>

            {adv1 && (
              <div className="pill-group">
                {EQ_SLOPES.map((s, idx) => (
                  <button
                    key={s}
                    type="button"
                    className={`pill-btn ${eqSlope.index === idx ? 'active' : ''}`}
                    onClick={() => eqSlope.setIndex(idx)}
                  >
                    {s}
                  </button>
                ))}
              </div>
            )}
          </div>
          <AdvSwitch enabled={adv1} onToggle={() => setAdv1(!adv1)} />
        </section>

        {/* MODULE 2: HALFTIME */}
        <section className={`module-card ${m2Bypass.checked ? 'bypassed' : ''}`}>
          <ModuleHeader
            bypassed={m2Bypass.checked}
            onToggleBypass={m2Bypass.toggle}
            onReset={resetMod2}
          />
          <OledScreen
            label={HT_MODES[htMode.index]}
            activeIndex={htMode.index}
            totalCount={HT_MODES.length}
            onPrev={htMode.prev}
            onNext={htMode.next}
            icon={
              <svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="1.4" strokeLinecap="round" strokeLinejoin="round">
                <circle cx="12" cy="12" r="8" />
                <path d="M12 8v4l3 2" />
              </svg>
            }
          />
          <div className="module-body">
            <span className="module-title">HALFTIME</span>

            <RotaryKnob
              label="MIX"
              size={66}
              accent
              norm={htMix.norm}
              displayValue={`${Math.round(htMix.value)}%`}
              onChangeNorm={htMix.setNorm}
              onReset={htMix.reset}
              onDragStart={htMix.dragStart}
              onDragEnd={htMix.dragEnd}
            />

            <div className={`knobs-grid-2 ${!adv2 ? 'adv-locked' : ''}`}>
              <RotaryKnob
                label="SMOOTH"
                size={44}
                norm={htSmooth.norm}
                displayValue={`${htSmooth.value.toFixed(1)} ms`}
                onChangeNorm={htSmooth.setNorm}
                onReset={htSmooth.reset}
                onDragStart={htSmooth.dragStart}
                onDragEnd={htSmooth.dragEnd}
              />
              <RotaryKnob
                label="BAND SPLIT"
                size={44}
                norm={htBandSplit.norm}
                displayValue={fmtHz(htBandSplit.value)}
                onChangeNorm={htBandSplit.setNorm}
                onReset={htBandSplit.reset}
                onDragStart={htBandSplit.dragStart}
                onDragEnd={htBandSplit.dragEnd}
              />
            </div>

            <div style={{ fontSize: 8.5, color: '#5a606d', fontVariantNumeric: 'tabular-nums' }}>
              SYNC {Math.round(meters.bpm)} BPM
            </div>
          </div>
          <AdvSwitch enabled={adv2} onToggle={() => setAdv2(!adv2)} />
        </section>

        {/* CENTER: MASTER SECTION */}
        <section className="master-well">
          <button
            type="button"
            className={`master-power-btn ${!globalBypass.checked ? 'active' : ''}`}
            onClick={globalBypass.toggle}
            title={globalBypass.checked ? 'Activate Plugin' : 'Global Bypass'}
          >
            <svg width="15" height="15" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2.2" strokeLinecap="round">
              <path d="M12 2v8" />
              <path d="M18.36 6.64a9 9 0 1 1-12.73 0" />
            </svg>
          </button>

          <RotaryKnob
            label="MASTER"
            size={104}
            accent
            norm={masterVol.norm}
            displayValue={fmtMasterDb(masterVol.norm)}
            onChangeNorm={masterVol.setNorm}
            onReset={masterVol.reset}
            onDragStart={masterVol.dragStart}
            onDragEnd={masterVol.dragEnd}
          />

          <div
            style={{
              width: '100%',
              display: 'flex',
              justifyContent: 'space-evenly',
              alignItems: 'flex-end',
              paddingBottom: 2,
            }}
          >
            <VerticalFader
              label="IN"
              norm={inGain.norm}
              displayValue={fmtDb(inGain.value)}
              meterL={meters.inL}
              meterR={meters.inR}
              height={176}
              onChangeNorm={inGain.setNorm}
              onReset={inGain.reset}
              onDragStart={inGain.dragStart}
              onDragEnd={inGain.dragEnd}
            />
            <VerticalFader
              label="OUT"
              norm={outGain.norm}
              displayValue={fmtDb(outGain.value)}
              meterL={meters.outL}
              meterR={meters.outR}
              height={176}
              onChangeNorm={outGain.setNorm}
              onReset={outGain.reset}
              onDragStart={outGain.dragStart}
              onDragEnd={outGain.dragEnd}
            />
          </div>
        </section>

        {/* MODULE 3: REVERB */}
        <section className={`module-card ${m3Bypass.checked ? 'bypassed' : ''}`}>
          <ModuleHeader
            bypassed={m3Bypass.checked}
            onToggleBypass={m3Bypass.toggle}
            onReset={resetMod3}
          />
          <OledScreen
            label={RV_TYPES[rvType.index]}
            activeIndex={rvType.index}
            totalCount={RV_TYPES.length}
            onPrev={rvType.prev}
            onNext={rvType.next}
            icon={
              <svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="1.4" strokeLinejoin="round">
                <path d="M12 3l8 4.5v9L12 21l-8-4.5v-9L12 3z" />
                <path d="M12 12l8-4.5M12 12v9M12 12L4 7.5" />
              </svg>
            }
          />
          <div className="module-body">
            <span className="module-title">REVERB</span>

            <RotaryKnob
              label="MIX"
              size={64}
              accent
              norm={rvMix.norm}
              displayValue={`${Math.round(rvMix.value)}%`}
              onChangeNorm={rvMix.setNorm}
              onReset={rvMix.reset}
              onDragStart={rvMix.dragStart}
              onDragEnd={rvMix.dragEnd}
            />

            <div className={`knobs-grid-2 ${!adv3 ? 'adv-locked' : ''}`}>
              <RotaryKnob
                label="DECAY"
                size={40}
                norm={rvDecay.norm}
                displayValue={`${Math.round(rvDecay.value * 100)}%`}
                onChangeNorm={rvDecay.setNorm}
                onReset={rvDecay.reset}
                onDragStart={rvDecay.dragStart}
                onDragEnd={rvDecay.dragEnd}
              />
              <RotaryKnob
                label="PRE-DELAY"
                size={40}
                norm={rvPredelay.norm}
                displayValue={`${Math.round(rvPredelay.value)} ms`}
                onChangeNorm={rvPredelay.setNorm}
                onReset={rvPredelay.reset}
                onDragStart={rvPredelay.dragStart}
                onDragEnd={rvPredelay.dragEnd}
              />
              <RotaryKnob
                label="DAMPING"
                size={40}
                norm={rvDamping.norm}
                displayValue={`${Math.round(rvDamping.value * 100)}%`}
                onChangeNorm={rvDamping.setNorm}
                onReset={rvDamping.reset}
                onDragStart={rvDamping.dragStart}
                onDragEnd={rvDamping.dragEnd}
              />
              <RotaryKnob
                label="LOW-CUT"
                size={40}
                norm={rvLowcut.norm}
                displayValue={fmtHz(rvLowcut.value)}
                onChangeNorm={rvLowcut.setNorm}
                onReset={rvLowcut.reset}
                onDragStart={rvLowcut.dragStart}
                onDragEnd={rvLowcut.dragEnd}
              />
            </div>
          </div>
          <AdvSwitch enabled={adv3} onToggle={() => setAdv3(!adv3)} />
        </section>

        {/* MODULE 4: VINYL SPIN */}
        <section className={`module-card ${m4Bypass.checked ? 'bypassed' : ''}`}>
          <ModuleHeader
            bypassed={m4Bypass.checked}
            onToggleBypass={m4Bypass.toggle}
            onReset={resetMod4}
          />
          <OledScreen
            label={`${VN_MODES[vnMode.index]} SPIN`}
            activeIndex={vnMode.index}
            totalCount={VN_MODES.length}
            onPrev={vnMode.prev}
            onNext={vnMode.next}
            icon={
              <svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="1.4" strokeLinecap="round">
                <circle cx="12" cy="12" r="8.5" />
                <circle cx="12" cy="12" r="2.2" />
                <path d="M18 5l-3 5" />
              </svg>
            }
          />
          <div className="module-body">
            <span className="module-title">VINYL STOP</span>

            <button
              type="button"
              className={`vinyl-trigger-btn ${vnTrigger.checked ? 'active' : ''}`}
              onClick={vnTrigger.toggle}
            >
              <span className="vinyl-led" />
              <span className="vinyl-btn-text">
                {vnTrigger.checked ? 'SPIN-DOWN' : 'SPIN-UP'}
              </span>
            </button>

            <div
              className={!adv4 ? 'adv-locked' : ''}
              style={{
                display: 'flex',
                flexDirection: 'column',
                alignItems: 'center',
                gap: 10,
                width: '100%',
              }}
            >
              <div style={{ display: 'flex', flexDirection: 'column', alignItems: 'center', gap: 4 }}>
                <span style={{ fontSize: 8, fontWeight: 700, letterSpacing: '0.1em', color: '#8f96a3' }}>
                  CURVE
                </span>
                <div className="pill-group">
                  {VN_CURVES.map((c, idx) => (
                    <button
                      key={c}
                      type="button"
                      className={`pill-btn ${vnCurve.index === idx ? 'active' : ''}`}
                      onClick={() => vnCurve.setIndex(idx)}
                    >
                      {c}
                    </button>
                  ))}
                </div>
              </div>

              <div style={{ display: 'flex', alignItems: 'center', gap: 8 }}>
                <span style={{ fontSize: 8, fontWeight: 700, letterSpacing: '0.1em', color: '#8f96a3' }}>
                  SYNC SPIN-UP
                </span>
                <button
                  type="button"
                  className={`adv-switch ${vnSyncUp.checked ? 'on' : ''}`}
                  onClick={vnSyncUp.toggle}
                >
                  <span className="adv-thumb" />
                </button>
              </div>
            </div>
          </div>
          <AdvSwitch enabled={adv4} onToggle={() => setAdv4(!adv4)} />
        </section>
      </div>
    </div>
  );
};

export default App;
