"""Convert one hard-exited RRXX_TIMING=1 test game. File must be absent at launch."""
import csv
import hashlib
import json
from pathlib import Path
import re
import struct
import sys
from acceptance import assess, seconds


def record(root: Path, mode: str, control=''):
    raw = (root/'timing.bin').read_bytes()
    count, hz, pid = struct.unpack_from('<qqq', raw)
    if pid != int((root/'pid.txt').read_text()) or not 2 <= count < 16384 or hz <= 0:
        raise ValueError('wrong PID or incomplete capture')
    start, end = map(int, (root/'qpc.txt').read_text().split())
    frames = list(struct.iter_unpack('<qq', raw[24:]))[:count]
    if not frames[0][0] < start < end < frames[-1][0]:
        raise ValueError('boundaries outside recorded frames')
    with (root/'intervals.csv').open('w',newline='') as f:
        w = csv.writer(f)
        w.writerow(['frame','timestamp','ms','match','output'])
        for i, ((prev,_),(tick,actual)) in enumerate(zip(frames,frames[1:]),2):
            w.writerow([i,1000*tick/hz,1000*(tick-prev)/hz,int(start<=prev and tick<=end),actual])
    log = (root/'game.log').read_text(errors='replace')
    device = int(re.search(r'adapter: .*vendor 0x10DE, device (0x\w+)',log).group(1),16)
    size = list(map(int,re.search(r'present: bilinear (\d+)x(\d+) -> (\d+)x(\d+)',log).groups()))
    status = json.loads((root/'status.json').read_text()) if (root/'status.json').exists() else {}
    first = re.search(r'\[\d+-\d+-\d+ (\d+):(\d+):([\d.]+)\].*present: bilinear',log)
    origin = seconds(*first.groups()) if first else None
    if origin is None:
        raise ValueError('missing present timestamp')
    names = ['game.log','timing.bin','intervals.csv','status.json','status-start.json','OptiScaler.log',
             'dlss5-feed-host.log','ReShade.log','review.json']
    meta = dict(build=(root/'build.txt').read_text().strip(), cold=f'{pid}-{frames[0][0]}',
                mode=mode, control=control, size=size, device=device, pid=pid,
                start=(origin+(start-frames[0][0])/hz)%86400,
                model=status.get('sha256',''), provider='stock' if mode=='stock' else 'DLSS',
                clean='Title terminated;' in log and (root/'exit.ok').exists(),
                hashes={n:hashlib.sha256((root/n).read_bytes()).hexdigest() for n in names if (root/n).is_file()})
    (root/'run.json').write_text(json.dumps(meta,indent=2))
    print(assess(root))


if __name__ == '__main__':
    record(Path(sys.argv[1]),*sys.argv[2:])
