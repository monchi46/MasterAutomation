export const PARAM_IDS = {
  globalBypass: 'global_bypass',
  masterVolume: 'master_volume',
  inGain: 'in_gain',
  outGain: 'out_gain',

  m1Bypass: 'm1_bypass',
  eqPreset: 'eq_preset',
  eqCutoff: 'eq_cutoff',
  eqRes: 'eq_res',
  eqSlope: 'eq_slope',
  uwMix: 'uw_mix',
  uwRate: 'uw_rate',
  uwRateHz: 'uw_rate_hz',
  uwDepth: 'uw_depth',
  uwCutoff: 'uw_cutoff',
  uwRes: 'uw_res',

  m2Bypass: 'm2_bypass',
  htMode: 'ht_mode',
  htMix: 'ht_mix',
  htSmooth: 'ht_smooth',
  htBandSplit: 'ht_band_split',

  m3Bypass: 'm3_bypass',
  rvType: 'rv_type',
  rvMix: 'rv_mix',
  rvDecay: 'rv_decay',
  rvPredelay: 'rv_predelay',
  rvDamping: 'rv_damping',
  rvLowcut: 'rv_lowcut',

  m4Bypass: 'm4_bypass',
  vnMode: 'vn_mode',
  vnTrigger: 'vn_trigger',
  vnCurve: 'vn_curve',
  vnSyncUp: 'vn_sync_up',
} as const;

export const EQ_PRESETS = ['808 CUT', 'HIGH-PASS', 'LOW-PASS', 'RADIO', 'CUSTOM'] as const;
export const EQ_SLOPES = ['12 dB/oct', '24 dB/oct'] as const;
export const UW_RATES = ['1/4', '1/2', '1 BAR', '2 BARS', '4 BARS', 'FREE'] as const;
export const HT_MODES = ['1/4 BAR', '1/2 BAR', '1 BAR', '2 BARS'] as const;
export const RV_TYPES = ['ROOM', 'HALL', 'PLATE', 'DARK AMBIENT'] as const;
export const VN_MODES = ['1/4 BAR', '1/2 BAR', '1 BAR', '2 BARS'] as const;
export const VN_CURVES = ['LINEAR', 'EXP', 'LOG'] as const;

export interface MeterData {
  inL: number;
  inR: number;
  outL: number;
  outR: number;
  bpm: number;
}
