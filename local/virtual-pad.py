import sys,os,time,ctypes
from pathlib import Path
sys.path.insert(0,os.environ["TEMP"]+"/rrxx-tu2-dev/vgamepad-0.1.0")
sys.path.insert(1,os.environ["TEMP"]+"/rrxx-f4-dev/vgamepad-0.1.0")
import vgamepad as vg
ctypes.windll.user32.GetForegroundWindow.restype=ctypes.c_void_p
p=vg.VX360Gamepad()
buttons=dict(UP="DPAD_UP",DOWN="DPAD_DOWN",RIGHT="DPAD_RIGHT",LEFT="DPAD_LEFT",LS="LEFT_THUMB",RS="RIGHT_THUMB",LB="LEFT_SHOULDER",RB="RIGHT_SHOULDER")
last=''
print('ready',flush=True)
while True:
 time.sleep(.025)
 try: line=Path('pad.txt').read_text().strip()
 except OSError: continue
 if not line or line==last:continue
 last=line
 if 'quit' in line:break
 for key in line.split()[1:]:
  if key.startswith('+'):time.sleep(float(key[1:]));continue
  if ctypes.windll.user32.GetForegroundWindow()!=int(Path('window').read_text().strip()):
   print('lost focus',flush=True);break
  name,_,dur=key.partition(':')
  for k in name.split(','):
   if k.startswith('LX'):p.left_joystick(int(k[2:]),0)
   elif k.startswith('LY'):p.left_joystick(0,int(k[2:]))
   elif k.startswith('RX'):p.right_joystick(int(k[2:]),0)
   elif k.startswith('RY'):p.right_joystick(0,int(k[2:]))
   elif k=='RT':p.right_trigger(245)
   elif k=='LT':p.left_trigger(245)
   else:p.press_button(getattr(vg.XUSB_BUTTON,'XUSB_GAMEPAD_'+buttons.get(k,k)))
  p.update()
  end=time.monotonic()+float(dur or .14)
  while time.monotonic()<end and ctypes.windll.user32.GetForegroundWindow()==int(Path('window').read_text().strip()):
   time.sleep(.015)
  p.reset();p.update();time.sleep(.25)
 print('done '+line,flush=True)
