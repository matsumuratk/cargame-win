"""Drives the real game loop through window messages. usage: keytest.py <exe> <outdir>"""
import ctypes as C,subprocess,sys,time,os
from ctypes import wintypes as W
u=C.windll.user32;u.FindWindowW.restype=W.HWND;u.PostMessageW.argtypes=[W.HWND,C.c_uint,W.WPARAM,W.LPARAM]
p=subprocess.Popen([sys.argv[1],'--shots',sys.argv[2]]);h=None;t0=time.time()
while not h and time.time()-t0<20:h=u.FindWindowW(None,'雨天決行 RAINRUNNER');time.sleep(.2)
print('window',h,round(time.time()-t0,1),'s');time.sleep(5)
VK=dict(ENTER=(13,0x1c,0),ESC=(27,1,0),SPACE=(32,0x39,0),UP=(38,0x48,1),DOWN=(40,0x50,1),LEFT=(37,0x4b,1),RIGHT=(39,0x4d,1),W=(87,0x11,0),A=(65,0x1e,0),D=(68,0x20,0),M=(77,0x32,0),F=(70,0x21,0),TAB=(9,0x0f,0),SHIFT=(16,0x2a,0),F11=(122,0x57,0))
def dn(k):v,s,e=VK[k];u.PostMessageW(h,0x100,v,1|s<<16|e<<24)
def up(k):v,s,e=VK[k];u.PostMessageW(h,0x101,v,1|s<<16|e<<24|3<<30)
def tap(k,w=.6):dn(k);time.sleep(.45);up(k);time.sleep(w)
def log(m):print(round(time.time()-t0,1),m,flush=True)
for a in sys.argv[3].split():
    if a[0]=='+':dn(a[1:])
    elif a[0]=='-':up(a[1:])
    elif a[0]=='.':time.sleep(float(a[1:]))
    else:log(a);tap(a)
log('end alive=%s'%(p.poll() is None))
if p.poll() is None:
    u.PostMessageW(h,0x10,0,0)
    try:print('exit',p.wait(8))
    except Exception:p.kill();print('killed')
