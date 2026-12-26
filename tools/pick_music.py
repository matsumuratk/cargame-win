"""Analyse the two takes of each ACE-Step track, pick the healthier one, trim, make a seamless loop, level it and write data/music/*.ogg"""
import sys,os,subprocess,numpy as np
from concurrent.futures import ThreadPoolExecutor
R=os.path.abspath(os.path.join(os.path.dirname(__file__),'..'));FF=os.path.join(R,'.toolchain','ff','ffmpeg.exe');SR=48000
BPM=dict(cruise1=104,cruise2=130,chase=174,race=148,boss=150,clouds=72,title=70,ending=92,trailer=140,cruise1b=112,titleb=80)
def load(p):return np.frombuffer(subprocess.run([FF,'-v','error','-i',p,'-f','f32le','-ac','2','-ar',str(SR),'-'],capture_output=True,check=True).stdout,np.float32).reshape(-1,2).copy()
def info(x):
    m=x.mean(1);n=len(m)//SR;s=m[:n*SR].reshape(n,SR);r=np.sqrt((s**2).mean(1)+1e-12);db=20*np.log10(r);F=np.abs(np.fft.rfft(m[:SR*60]))**2;f=np.fft.rfftfreq(min(len(m),SR*60),1/SR)
    b=[10*np.log10(F[(f>=a)&(f<c)].sum()/F.sum()+1e-9) for a,c in((20,120),(120,500),(500,2000),(2000,6000),(6000,16000))]
    # onset periodicity at the requested tempo
    h=480;e=np.sqrt((m[:len(m)//h*h].reshape(-1,h)**2).mean(1));d=np.maximum(np.diff(np.log(e+1e-4)),0);d-=d.mean();ac=np.fft.irfft(np.abs(np.fft.rfft(d,2*len(d)))**2)[:400];ac/=ac[0]+1e-9
    return dict(sec=len(m)/SR,db=np.median(db),quiet=int((db<np.median(db)-14).sum()),clip=float((np.abs(x)>.995).mean()*100),bands=[round(float(v),1) for v in b],beat=float(ac[20:].max()),width=float(np.std(x[:,0]-x[:,1])/(np.std(m)+1e-9)),prof=db)
def one(n):
    c=[]
    for i in(0,1):
        p=os.path.join(R,'art','music',f'{n}_{i}.flac')
        if os.path.exists(p):x=load(p);c.append((x,info(x)))
    if not c:return n+': missing'
    sc=[a['beat']*2-a['quiet']*.12-a['clip']*3-abs(a['bands'][0]+5)*.05-max(0,-14-a['bands'][3])*.1+min(a['width'],.6) for _,a in c];k=dict(trailer=1).get(n,int(np.argmax(sc)));x,a=c[k]
    out=os.path.join(R,'data','music');os.makedirs(out,exist_ok=True)
    e=np.sqrt((x[:len(x)//480*480].reshape(-1,960)**2).mean(1));nz=np.where(e>.01)[0];x=x[nz[0]*480:(nz[-1]+1)*480]
    if n not in('ending','trailer'):
        # loop on a whole number of bars; the tail is faded into the head
        bar=int(SR*240/BPM[n]);r=np.sqrt((x[:len(x)//SR*SR].reshape(-1,SR*2)**2).mean(1));ref=np.median(r);end=len(r)
        while end>30 and r[end-1]<ref*.6:end-=1
        cf=bar if n not in('title','titleb','clouds') else bar*2;L=(min(end*SR,len(x))-cf)//bar*bar;t=np.linspace(0,1,cf)[:,None];y=x[:L].copy();y[:cf]=x[:cf]*np.sqrt(t)+x[L:L+cf]*np.sqrt(1-t);x=y
    g=10**((-15-20*np.log10(np.sqrt((x**2).mean())))/20);x=np.tanh(x*g*1.0)*.98
    q=subprocess.run([FF,'-v','error','-y','-f','f32le','-ar',str(SR),'-ac','2','-i','-','-c:a','libvorbis','-q:a','5',os.path.join(out,n+'.ogg')],input=x.astype(np.float32).tobytes(),capture_output=True)
    s=f"{n}: take {k} of {len(c)} -> {len(x)/SR:.1f}s {q.stderr.decode()[:200]}\n"
    for i,(_,b) in enumerate(c):s+=f"   {i} {b['sec']:.0f}s med {b['db']:.1f}dB quiet {b['quiet']} clip {b['clip']:.3f}% bands {b['bands']} beat {b['beat']:.2f} width {b['width']:.2f}\n      "+' '.join(f'{int(v)}' for v in b['prof'][::4])+'\n'
    return s
with ThreadPoolExecutor(3) as e:
    for r in e.map(one,sys.argv[1:] or BPM):print(r)
