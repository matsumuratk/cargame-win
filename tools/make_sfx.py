"""Procedural sound effects (numpy/scipy). Writes 44.1k 16bit mono wavs to data/audio."""
import numpy as np, os, sys
from scipy.signal import butter, sosfilt, fftconvolve
from scipy.io import wavfile
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','data','audio'); os.makedirs(R,exist_ok=True)
SR=44100; rng=np.random.default_rng(5)
def T(d): return np.arange(int(SR*d))/SR
def noise(d): return rng.standard_normal(int(SR*d))
def filt(x,lo=None,hi=None,o=2):
    if lo: x=sosfilt(butter(o,lo,'hp',fs=SR,output='sos'),x)
    if hi: x=sosfilt(butter(o,min(hi,20000),'lp',fs=SR,output='sos'),x)
    return x
def sweep(d,f0,f1,k=1.0,wave='sin'):
    t=T(d); f=f0*(f1/f0)**((t/d)**k); ph=2*np.pi*np.cumsum(f)/SR
    return np.sin(ph) if wave=='sin' else (2*((ph/(2*np.pi))%1)-1 if wave=='saw' else np.sign(np.sin(ph)))
def env(d,a=.003,k=6,h=0): t=T(d); return np.minimum(1,t/a)*np.exp(-np.maximum(0,t-h)*k)
def sweepfilt(x,f0,f1,q=.7,n=40,kind='lp'):
    out=np.zeros_like(x); N=len(x); hop=max(256,N//n); w=np.hanning(hop*2)
    for i in range(0,N,hop):
        f=f0*(f1/f0)**(i/N); s=max(0,i-hop); seg=x[s:min(N,i+hop)]; pre=max(0,s-800)
        y=sosfilt(butter(2,min(f,19000),kind,fs=SR,output='sos'),x[pre:min(N,i+hop)])[s-pre:]
        ww=w[(s-(i-hop)):(s-(i-hop))+len(y)]; out[s:s+len(y)]+=y*ww
    return out
def rev(x,d=1.2,wet=.3,lo=250,hi=6000,pre=.01):
    n=int(SR*d); ir=rng.standard_normal(n)*np.exp(-np.arange(n)/SR*(5.5/d)); ir=filt(ir,lo,hi); ir/=np.sqrt((ir**2).sum())
    y=fftconvolve(np.concatenate([x,np.zeros(n)]),ir)[:len(x)+n]; p=int(pre*SR); o=np.concatenate([x,np.zeros(n)]); o[p:]+=wet*y[:len(o)-p]; return o
def sat(x,g=2): return np.tanh(x*g)
def mix(*a):
    n=max(len(x) for x in a); o=np.zeros(n)
    for x in a: o[:len(x)]+=x
    return o
def at(x,d): return np.concatenate([np.zeros(int(SR*d)),x])
def bell(f,d,k=5,inh=(1,2.0,2.76,4.07,5.4)): t=T(d); return sum(np.sin(2*np.pi*f*r*t)*np.exp(-t*k*(1+.6*i))/(1+i*1.1) for i,r in enumerate(inh))
def save(n,x,g=.9):
    x=np.asarray(x,float); x=x-np.mean(x); x/=max(1e-9,np.abs(x).max()); f=min(400,len(x)//4); x[-f:]*=np.linspace(1,0,f); wavfile.write(os.path.join(R,n+'.wav'),SR,(x*g*32000).astype(np.int16))
save('shot',sat(mix(sweep(.16,1900,170,.45)*env(.16,k=26),filt(noise(.10),900,9000)*env(.10,k=60)*.55,sweep(.12,420,70)*env(.12,k=22)*.9),2.2))
save('eshot',rev(sat(mix(sweep(.22,900,130,.5,'saw')*env(.22,k=17)*.6,filt(noise(.12),300,4000)*env(.12,k=38)*.5),1.8),.5,.18))
save('hit',mix(bell(520,.3,20)*.5,filt(noise(.12),500,6000)*env(.12,k=45),sweep(.16,300,70)*env(.16,k=24)))
def expl(d,base,big): 
    n=noise(d); body=sweepfilt(n,3800 if big else 5200,110); crack=filt(noise(.25),1200)*env(.25,k=26); sub=sweep(d,base,24,.35)*env(d,k=2.6 if big else 4.6); rum=filt(noise(d),None,120)*env(d,.02,1.5 if big else 3)*5
    return rev(sat(mix(body*env(d,k=2.4 if big else 5)*1.0,crack*.8,sub*1.7,rum*.5),1.7),2.4 if big else 1.2,.35,120,3500)
save('expl',expl(1.1,120,False)); save('expl_big',expl(2.6,95,True))
save('missile',mix(sweepfilt(noise(1.1),700,5200)*env(1.1,.05,3),sweep(.8,120,520,.6,'saw')*env(.8,.02,4.5)*.35))
save('lock',np.sign(np.sin(2*np.pi*1760*T(.05)))*env(.05,.001,18)*.4+np.sin(2*np.pi*3520*T(.05))*env(.05,.001,30))
save('locked',mix(bell(1760,.25,14),at(bell(2350,.3,12),.07)))
w=np.concatenate([sweep(.13,980,760,1,'sqr')*env(.13,.004,5),np.zeros(int(.05*SR))]*3); save('warn',rev(filt(w,300,5200),.6,.2))
def whoosh(d,f0,f1,pk): 
    t=T(d); e=np.exp(-((t-pk)/(d*.17))**2); x=noise(d); a=sweepfilt(x,f0,f1); return filt(a,140)*e
save('near',mix(whoosh(.55,5200,500,.16),sweep(.55,430,170)*np.exp(-((T(.55)-.17)/.09)**2)*.22))
save('near2',mix(whoosh(.75,8200,360,.18)*1.2,sweep(.75,620,120)*np.exp(-((T(.75)-.18)/.1)**2)*.45,at(bell(1244,.4,9)*.13,.16)))
b=mix(sweepfilt(noise(1.5),260,4200)*env(1.5,.05,2.4),sweep(1.5,48,130,.4,'saw')*env(1.5,.03,2.6)*.55,sweep(.5,60,28)*env(.5,.002,7)*1.8,filt(noise(.12),1200)*env(.12,k=30)*.6); save('boost',rev(sat(b,1.6),.8,.15))
save('driftgo',rev(sat(mix(sweep(.55,170,980,.6,'saw')*env(.55,.01,5)*.5,sweepfilt(noise(.8),6500,500)*env(.8,.004,5),sweep(.4,110,36)*env(.4,k=8)*1.4),1.8),.7,.2))
m=sum(np.sin(2*np.pi*f*T(.8))*np.exp(-T(.8)*k)*a for f,k,a in[(183,9,1),(411,13,.8),(733,17,.6),(1291,21,.5),(2210,28,.35)])
save('crash',rev(sat(mix(m,filt(noise(.5),250,7000)*env(.5,k=13)*1.3,sweep(.4,140,32)*env(.4,k=9)*1.6,at(filt(noise(.5),2500,11000)*env(.5,k=9)*.35,.05)),2.4),.9,.2))
save('scrape',filt(noise(.24)*(.6+.4*np.sign(np.sin(2*np.pi*83*T(.24)))),900,6500)*env(.24,.01,13)+bell(870,.24,16)*.18)
def arp(fs,step,d,k=7,inh=(1,2,3,4.02)): return mix(*[at(bell(f,d,k,inh)*(1+.1*i),i*step) for i,f in enumerate(fs)])
save('flowup',rev(arp([784,1175,1568],.035,.35,10),.7,.25)); save('flowbreak',rev(filt(sweep(.6,420,82,.6,'saw')*env(.6,.004,5),None,1800),.6,.2))
save('cash',rev(arp([1568,2093,2637],.045,.3,13),.5,.2)); save('pick',rev(mix(arp([523,784,1047],.06,.5,6),sweepfilt(noise(.5),400,6000)*env(.5,.1,6)*.25),1,.3))
save('deliver',rev(mix(arp([523,659,784,1047,1319],.07,.9,4),sweep(.5,65,130)*env(.5,.01,5)*.8),1.6,.35))
save('gate',rev(mix(arp([988,1480],.04,.4,8),whoosh(.4,6000,900,.08)*.4),.8,.3))
save('count3',np.sin(2*np.pi*660*T(.22))*env(.22,.002,13)+.3*np.sin(2*np.pi*1320*T(.22))*env(.22,.002,18)); save('go',rev(np.sin(2*np.pi*1320*T(.7))*env(.7,.002,5)+.5*np.sin(2*np.pi*1980*T(.7))*env(.7,.002,6),.8,.2))
save('ui',bell(1318,.09,34,(1,2))); save('uiok',rev(arp([880,1318],.045,.2,16,(1,2)),.4,.18)); save('uibad',filt(sweep(.2,190,140,1,'sqr'),None,1600)*env(.2,.003,11))
save('radio',mix(filt(noise(.16),1200,4200)*env(.16,.002,11)*.7,at(np.sin(2*np.pi*1450*T(.05))*.6*env(.05,.002,20),.09)))
save('blip',np.sign(np.sin(2*np.pi*430*T(.032)))*env(.032,.002,45)*.6+np.sin(2*np.pi*860*T(.032))*env(.032,.002,50))
def thunder(d,c): 
    e=np.zeros(int(SR*d)); t=T(d)
    for p in rng.uniform(0,.55*d,9): e+=np.where(t>p,np.exp(-(t-p)*rng.uniform(1.6,4)),0)*rng.uniform(.3,1)
    return rev(sat(mix(filt(noise(d),24,240,2)*e*4,filt(noise(d),200,2400)*np.exp(-t*c)*.7),1.4),3,.4,40,1400)
save('thunder',thunder(3.6,4)); save('thunder2',thunder(4.6,1.6))
save('od',rev(sat(mix(sweep(1.3,60,480,1.5,'saw')*env(1.3,.2,1.0)*.5,sweepfilt(noise(1.3),300,9000)*env(1.3,.3,1.4)*.6,at(sweep(1.3,130,26,.4)*env(1.3,.002,2.8)*2.2,.42),at(arp([392,523,784,1047],.03,1,3)*.3,.42)),1.6),2,.35))
save('odend',rev(sweepfilt(noise(.9),7000,200)*env(.9,.01,4)+sweep(.9,520,48,.7)*env(.9,.004,4)*.8,1,.25))
save('shard',rev(arp([1047,1319,1568,2093,2637,3136],.05,1.1,3.5,(1,2.01,3.03)),2,.45)); save('fail',rev(mix(*[at(filt(sweep(1.1,f,f*.94,1,'saw'),None,1300)*env(1.1,.01,2.6),i*.17) for i,f in enumerate([311,233,155])]),1.4,.3))
save('win',rev(mix(*[at(bell(f,1.6,2.6,(1,2,3,4))+.35*filt(sweep(1.6,f/2,f/2,1,'saw'),None,2400)*env(1.6,.02,2.2),d) for f,d in[(523,0),(659,.09),(784,.18),(1047,.30),(1319,.42),(1568,.42)]]),2.2,.4))
save('shield',rev(mix(bell(640,.4,9,(1,1.51,2.3)),filt(noise(.3),2500,9000)*env(.3,k=16)*.6),.6,.25)); save('upgrade',rev(mix(arp([440,554,659,880],.06,.9,4),sweepfilt(noise(.8),300,8000)*env(.8,.3,4)*.3),1.4,.3))
hh=filt(np.sign(np.sin(2*np.pi*392*T(.6)))+np.sign(np.sin(2*np.pi*494*T(.6))),250,2600)*np.minimum(1,T(.6)/.02)*np.minimum(1,(.6-T(.6))/.08); save('horn',rev(hh,1.2,.35))
save('splash',sweepfilt(noise(.8),7000,700)*env(.8,.02,5)); save('cloud',rev(mix(sweepfilt(noise(3),300,5000)*env(3,.8,1.2)*.5,*[at(bell(f,2.6,1.2,(1,2,3)),i*.12)*.35 for i,f in enumerate([294,440,587,740,880])]),3,.5))
# loops: crossfade the ends so they wrap without a click
def loop(n,x,xf=.5,g=.9):
    k=int(SR*xf); a=x[:k]; b=x[-k:]; w=np.linspace(0,1,k); y=x[:-k].copy(); y[:k]=a*np.sqrt(w)+b*np.sqrt(1-w); y/=np.abs(y).max(); wavfile.write(os.path.join(R,n+'.wav'),SR,(y*g*32000).astype(np.int16))
d=6.5; r=filt(noise(d),500,9000)*.35+filt(noise(d),120,600)*.35; dr=np.zeros(int(SR*d))
for p in rng.integers(0,len(dr)-900,2600): l=rng.integers(60,420); dr[p:p+l]+=np.sin(2*np.pi*rng.uniform(900,4200)*np.arange(l)/SR)*np.exp(-np.arange(l)/l*5)*rng.uniform(.05,.5)
loop('loop_rain',r+dr*.8)
t=T(4.5); f=np.round(np.array([55,55.5,110,164.9,220.4,82.5])*4)/4; e=sum(np.sin(2*np.pi*ff*t+rng.uniform(0,6))*a for ff,a in zip(f,[1,.8,.7,.35,.25,.5])); e=sat(e*(1+.25*np.sin(2*np.pi*22*t)),.9)+filt(noise(4.5),60,900)*.30; loop('loop_engine',e)
tu=sum(np.sin(2*np.pi*ff*t+rng.uniform(0,6))/(i+1.5) for i,ff in enumerate([440,884,1322,1768])) ; loop('loop_turbine',tu*.5+filt(noise(4.5),1500,7000)*.35)
loop('loop_boost',sat(filt(noise(4.5),40,700)*2.2+filt(noise(4.5),900,5200)*.45,1.2)); loop('loop_wind',filt(noise(6),180,1500,1)*(1+.3*np.sin(2*np.pi*.5*T(6))))
loop('loop_drift',filt(noise(3),1400,6000)*(.7+.3*np.sin(2*np.pi*37*T(3)))+.25*np.sin(2*np.pi*(1180+40*np.sin(2*np.pi*9*T(3)))*T(3)))
ts=T(4.0); fs=700+330*np.sin(2*np.pi*.75*ts-1.57); s=np.sin(2*np.pi*np.cumsum(fs)/SR); s=filt(sat(s,2.4),400,3200); s=rev(s,1,.3)[:len(ts)]; loop('loop_siren',s,.02)
