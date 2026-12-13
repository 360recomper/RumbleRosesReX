import hashlib
import json
import tempfile
import unittest
from pathlib import Path
from acceptance import assess, qualify, FP16, DLSS


class Acceptance(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.path = Path(tmp.name)
        self.meta = dict(cold='first', build='test', pid=123, device=0x2684, mode='fp16',
                         model=FP16, provider='DLSS', size=[2560,1440,2560,1440],
                         clean=True, control='s1', hashes={})
        self.write('review.json', json.dumps(dict(motion=True, cuts=True, hud=True, faces=True)))
        self.write('game.log', 'renderer on (plume D3D12) device 0x2684\n'
                   'present: bilinear 2560x1440 -> 2560x1440\nTitle terminated;')
        self.write('status.json', json.dumps(dict(state='DLSS5', pid=123, device=0x2684, width=2560,
                   height=1440, sha256=FP16, delivered=4000, requestedNr=1, timeouts=0)))
        self.write('ReShade.log','RRXX native D3D12 frame eligible')
        self.write('dlss5-feed-host.log','PCI 10DE:2684\nfeature ready: 2560x1440 DLAA\nframe 1 evaluated')
        self.host = DLSS + '\nwarning: fallback available\nDLSS v310.9.16 loaded.\n\\sessions\\123-234\\nr\\host64\n' + FP16 + \
            '\nNR compatibility: CreateFeature(18) result=0x00000001\n'
        self.host += ''.join(f'[00:00:{t:02d}.000] DLSS-NR GPU window: 256 samples, model mean 2.1\n'
                             for t in range(5,60,10))
        self.write('OptiScaler.log',self.host)
        self.frames()

    def write(self, name, value):
        path = self.path/name
        path.write_text(value)
        self.meta['hashes'][name] = hashlib.sha256(path.read_bytes()).hexdigest()

    def frames(self, n=3600, slow=0, count=1, error=''):
        rows = ['frame,timestamp,ms,match,output']
        t = 0
        for i in range(n):
            ms = slow if slow and i<count else 1000/60
            if i!=20 or error!='duplicate':
                t += ms
            if i!=20 or error!='gap':
                rows.append(f'{i+1},{t},{ms},{int(i!=20 or error!="split")},'
                            f'{0 if i==20 and error=="miss" else 2}')
        self.write('intervals.csv','\n'.join(rows))

    def result(self, **changes):
        (self.path/'run.json').write_text(json.dumps(self.meta | dict(start=0) | changes))
        return assess(self.path)

    def test_pacing(self):
        self.assertTrue(self.result()['pass'])
        for args in [(3540,), (3600,1000/55.92,3600),(3600,18.1,185),(3600,50.1),
                     (3600,506.9),(0,)]+[(3600,0,1,k) for k in ('gap','duplicate','split','miss')]:
            self.frames(*args)
            self.assertFalse(self.result()['pass'],args)

    def test_evidence(self):
        for changes in [dict(device=1),dict(size=[800,450]*2),dict(size=[1280,720,2560,1440]),
                        dict(model="incorrect"),dict(clean=False),dict(provider='XeSS')]:
            self.assertFalse(self.result(**changes)['pass'])
        (self.path/'game.log').write_text('swapped')
        self.assertFalse(self.result()['pass'])

    def test_load_only(self):
        self.write('OptiScaler.log',self.host.split('[00:00:15')[0])
        self.assertFalse(self.result()['pass'])
        self.write('OptiScaler.log',self.host.replace('123-','456-'))
        self.assertFalse(self.result()['pass'])
        self.write('OptiScaler.log',DLSS+FP16)
        self.assertFalse(self.result()['pass'])

    def test_review(self):
        (self.path/'review.json').unlink()
        self.assertFalse(self.result()['pass'])

    def test_controls(self):
        nr = self.result()
        second = self.result(cold='second',control='s2')
        for name in ('OptiScaler.log','status.json','dlss5-feed-host.log','ReShade.log'):
            (self.path/name).unlink()
            del self.meta['hashes'][name]
        self.write('intervals.csv',(self.path/'intervals.csv').read_text().replace(',1,2',',1,0'))
        stock = self.result(mode='stock',model='',provider='stock',cold='s1')
        self.assertTrue(stock['pass'])
        self.assertFalse(qualify([stock,stock])['pass'])
        self.assertFalse(qualify([nr,second,stock])['pass'])
        self.assertFalse(qualify([nr,second,stock,dict(stock,cold='s2')])['pass'])
        self.assertTrue(qualify([nr,dict(second,trace='second'),stock,dict(stock,cold='s2',trace='second')])['pass'])

    def test_signatures_and_fallback(self):
        status = json.loads((self.path/'status.json').read_text())
        for changes in [dict(timeouts=1),dict(delivered=1),dict(pid=33),dict(state='DLAA'),dict(delivered=0),dict(sha256='bad'),
                        dict(device=1),dict(width=800),dict(requestedNr=0)]:
            self.write('status.json',json.dumps(status | changes))
            self.assertFalse(self.result()['pass'])

    def test_raw_record(self):
        import struct
        from record import record
        from unittest.mock import patch
        self.write('pid.txt','123')
        self.write('build.txt','test')
        self.write('exit.ok','')
        self.write('game.log','renderer on (plume D3D12) adapter: RTX (vendor 0x10DE, device 0x2684)\n'
                   '[2026-12-13 00:00:00.000] present: bilinear 2560x1440 -> 2560x1440\nTitle terminated;')
        self.write('qpc.txt','2\n3602')
        frames = b''.join(struct.pack('<qq',i,2) for i in range(1,3604))
        (self.path/'timing.bin').write_bytes(struct.pack('<qqq',3603,60,123)+frames)
        with patch('builtins.print'):
            record(self.path,'fp16','s1')
        self.assertTrue(assess(self.path)['pass'])
        self.write('pid.txt','666')
        with self.assertRaises(ValueError):
            record(self.path,'fp16','s1')
