"""Fail closed on incomplete equal-size native gameplay evidence."""
import csv
import hashlib
import json
import math
import re
from pathlib import Path
import sys

FP16 = 'CDFA6C1EC784867182164C7836F324F087B5C9F374D0C9FE46F54999FEABF3ED'
DLSS = 'DLSSFeatureDx12::InitDLSS _CreateFeature result: NVSDK_NGX_Result_Success'


def seconds(h,m,s):
    return 3600*int(h)+60*int(m)+float(s)


def sustained(log, start, duration):
    times = [(seconds(*stamp)-start)%86400 for stamp in re.findall(
        r'\[(\d+):(\d+):([\d.]+)\].*DLSS-NR GPU window: 256 samples.*model mean [\d.]+',log)]
    active = [0]+[t for t in times if 0<t<duration]+[duration]
    return all(0 < b-a <= 15 for a,b in zip(active,active[1:]))


def assess(run: Path) -> dict:
    errors = []
    result = dict(path=str(run),reasons=errors)

    def check(ok, why):
        if not ok and why not in errors:
            errors.append(why)

    def evidence(name):
        raw = (run/name).read_bytes()
        check(hashlib.sha256(raw).hexdigest()==m['hashes'][name], 'hash mismatch '+name)
        return raw.decode(errors='replace')

    try:
        m = json.loads((run/'run.json').read_text())
        mode = m['mode']
        output = {'stock':0,'dlaa':1,'fp16':2,'signed':2}[mode]
        for key in ('cold','build','device','model','provider','control','mode'):
            result[key] = m[key]
        check(m['cold'] and m['build'] and m['clean'] is True,'identity or exit')
        check(m['provider']==('DLSS' if output else 'stock'),'provider')
        game = evidence('game.log')
        check('renderer on (plume D3D12)' in game and 'Title terminated;' in game and
              f"device 0x{m['device']:04x}" in game.lower(),'game or device')
        check(m['size']==[2560,1440]*2 and 'present: bilinear 2560x1440 -> 2560x1440' in game,'size')
        if 'timing.bin' in m['hashes']:
            evidence('timing.bin')
        intervals = []
        last = None
        ended = False
        for row in csv.DictReader(evidence('intervals.csv').splitlines()):
            n,t,ms = int(row['frame']),float(row['timestamp']),float(row['ms'])
            check(math.isfinite(ms) and ms>0 and math.isfinite(t) and
                  (last is None or (last[0]+1==n and abs(t-last[1]-ms)<0.001)),'gap or bad timestamp')
            last = n,t
            if row['match']=='1':
                check(not ended,'stitched windows')
                check(int(row['output'])==output,'missed output or fallback')
                intervals.append(ms)
            else:
                check(row['match']=='0','match flag')
                ended |= bool(intervals)
        duration = math.fsum(intervals)
        result['trace'] = m['hashes']['intervals.csv']
        if not duration or not math.isfinite(duration):
            raise ValueError('empty timing')
        fps = 1000*len(intervals)/duration
        p95 = sorted(intervals)[math.ceil(len(intervals)*.95)-1]
        peak = max(intervals)
        result.update(seconds=duration/1000,fps=fps,p95=p95,maximum=peak)
        check(duration>=60000,'short match')
        check(fps>=59.5,'fps')
        check(p95<=18,'p95')
        check(peak<=50,'stall')
        if output:
            status = json.loads(evidence('status.json'))
            prior = json.loads(evidence('status-start.json')) if 'status-start.json' in m['hashes'] else {}
            check(prior.get('pid',m['pid'])==m['pid'] and
                  status['timeouts']==prior.get('timeouts',0),'timeouts')
            log = evidence('OptiScaler.log')
            check(status['state']==('DLAA' if output==1 else 'DLSS5') and status['pid']==m['pid']
                  and status['device']==m['device'] and status['width']==2560 and status['height']==1440
                  and status['delivered']>=len(intervals) and status['requestedNr']==output-1,'session mismatch')
            host = evidence('dlss5-feed-host.log')
            check('RRXX native D3D12 frame eligible' in evidence('ReShade.log'),'client')
            check(f"PCI 10DE:{m['device']:04X}" in host and 'feature ready: 2560x1440 DLAA' in host
                  and 'frame 1 evaluated' in host,'host')
            check(DLSS in log and 'DLSS v310.9.16 loaded.' in log and
                  f"\\sessions\\{m['pid']}-" in log,'DLSS unverified')
            if output==2:
                check(status['sha256']==m['model'] and sustained(log,m['start'],duration/1000),'model timings')
                if mode=='fp16':
                    check(m['device']==0x2684 and m['model']==FP16 and FP16 in log and
                          'NR compatibility: CreateFeature(18) result=0x00000001' in log,'FP16')
                else:
                    check(m['device']==0x2b85 and len(m['model'])==64 and m['model']!=FP16 and m['model'] in log
                          and 'NR compatibility:' not in log and
                          'NR diagnostic CreateFeature(18): result=0x00000001' in log,'signed NR')
        review = json.loads(evidence('review.json'))
        check(all(review[k] is True for k in ('motion','cuts','hud','faces')),'visual review')
    except (OSError, KeyError, TypeError, ValueError, csv.Error, OverflowError) as e:
        errors.append(str(e))
    result['pass'] = not errors
    return result


def qualify(runs: list[dict]) -> dict:
    seen, groups = set(), {}
    ok = bool(runs)
    for r in runs:
        if not r['pass'] or r['cold'] in seen:
            ok = False
            continue
        seen.add(r['cold'])
        key = (r['build'],r['device'],r['mode'],r['model'],r['provider'])
        groups.setdefault(key,[]).append(r)
    for key, group in groups.items():
        ok &= len(group)>=2 and len({r['trace'] for r in group})==len(group)
        if key[2]!='stock':
            controls = {r['cold'] for r in groups.get((*key[:2],'stock','','stock'),[])}
            ids = {r['control'] for r in group}
            ok &= len(ids)==len(group) and ids<=controls
    return dict(runs=runs, **{'pass':ok})


if __name__=='__main__':
    result = qualify([assess(p) for p in sorted(Path(sys.argv[1]).iterdir()) if p.is_dir()])
    print(json.dumps(result,indent=2))
    sys.exit(int(not result['pass']))
