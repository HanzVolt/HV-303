import json, sys
import numpy as np
o = json.load(open('/workspace/hv303-v22-work/agc/meas_fm1.json'))
def T(c, r, d, rr=None): return -14.14 + 3 * c / 127
print('drive sweep: after LUFS minus (drive 25 after) per cell; max rise above drive-25 level and hold%')
for key in ('40 100', '64 40', '127 0', '0 127', '96 63', '32 20', '127 20', '64 0'):
    a25 = o['drive'][f'{key} 25']['after']['l303']
    row = []; hold = []
    for dv in (25, 32, 40, 48, 56, 64, 72, 80, 88, 96, 104, 112, 120, 127):
        r = o['drive'][f'{key} {dv}']['after']; row.append(r['l303'] - a25); hold.append(r['hold'])
    print(' %-7s'%key, ' '.join('%+5.1f' % x for x in row), '| hold max %.1f' % max(hold))
print('RESO0 vs RESO20 at the same cutoff (after), dB; hold% R0 after / before')
for df in (0, 1):
    for c in range(0, 128, 16):
        k0 = o['reso0'][f'{df} 0 {c}']; k20 = o['reso0'][f'{df} 20 {c}']
        print(' df%d C%-3d R0-R20 after %+5.1f  before %+5.1f  hold %.1f / %.1f' % (df, c, k0['after']['l303'] - k20['after']['l303'], k0['before']['l303'] - k20['before']['l303'], k0['after']['hold'], k0['before']['hold']))
