in vec3 vL; in vec3 vW; flat in vec3 vH; flat in uvec4 vS; in vec3 vN; flat in float vYaw; in vec2 vC;
#ifdef ENV
layout(location=0) out vec4 oC;
uniform vec3 uEnvPos;
#else
layout(location=0) out vec4 o0; layout(location=1) out vec4 o1; layout(location=2) out vec3 o2;
#endif
layout(binding=0) uniform sampler2D uAds; layout(binding=1) uniform sampler2D uSigns; layout(binding=2) uniform sampler2D uFac;
vec3 unp(uint c){return vec3(c&255u,(c>>8)&255u,(c>>16)&255u)/255.;}
float lvl(vec2 cell,float seed,float prob,out float hue){ // brightness of one window (cluster)
 float r=h21(cell+seed);hue=h21(cell*1.7+seed+3.1);float fl=h21(vec2(cell.y*.37+1.,seed));float zone=n2(cell*vec2(.09,.05)+seed);
 float p=prob*(fl>.94?2.6:1.)*smoothstep(.30,.82,zone)*1.9;float b=h21(cell+seed*2.+9.);return step(r,p)*(.10+.9*b*b*b);}
vec3 winCol(float hue,float style){vec3 w=mix(vec3(1.,.56,.22),vec3(1.,.76,.46),fract(hue*7.));if(hue>.86)w=vec3(.45,.8,1.);if(hue>.965)w=vec3(1.,.25,.6);if(style==3.&&hue<.18)w=vec3(.4,1.,.55);if(style==1.)w=mix(w,vec3(.75,.88,1.),step(.45,hue));return w;}
void main(){
 uint st=vS.x; vec3 col=unp(vS.y); float seed=float(vS.z%4093u)*.37; vec3 N=normalize(vN); vec3 V=normalize(vW-cam.xyz); float dist=length(vW-cam.xyz);
 vec3 alb=col,em=vec3(0); float ro=.6,me=0.;
 bool side=abs(N.y)<.5; vec2 uv; vec3 an=abs(N);
 float cy=cos(vYaw),sy=sin(vYaw); vec3 ln=vec3(N.x*cy-N.z*sy,N.y,N.x*sy+N.z*cy); vec3 aln=abs(ln);
 if(vS.w==1u)uv=side?vec2(vC.x,vL.y+vH.y):vL.xz; else uv=aln.y>.5?vL.xz:(aln.x>aln.z?vec2(vL.z,vL.y+vH.y):vec2(vL.x,vL.y+vH.y));
 vec3 fac=texture(uFac,uv/(st==2u?17.:13.)+seed).rgb;
 float hz=vW.y;
 if(st<=3u){
  alb=col*(.2+1.1*fac)*(.5+.5*h11(seed+8.)); ro=.55; me=.1;
  if(side){
   vec2 sz=st==1u?vec2(3.0+floor(h11(seed)*3.),4.2):st==3u?vec2(1.7,2.8):st==2u?vec2(6.,7.2):vec2(1.5+floor(h11(seed)*2.5)*.6,3.3);
   float prob=st==1u?.30:st==3u?.42:st==2u?.07:.33; if(st==1u)prob*=.6+.8*h11(seed+5.);
   vec2 q=uv/sz; vec2 fw=fwidth(q); float lod=max(0.,log2(max(max(fw.x,fw.y),1e-4)*2.2)); float L=floor(lod),F=lod-L;
   vec3 e0=vec3(0),e1=vec3(0); float wfill=st==1u?.82:.46;
   vec2 lo=st==1u?vec2(.05,.10):vec2(.17,.26),hi=st==1u?vec2(.95,.94):vec2(.83,.80);
   float md=h11(seed*1.3+2.);if(st==0u){if(md>.72){lo.x=.03;hi.x=.97;lo.y=.36;}else if(md>.5){lo.y=.10;hi.y=.92;lo.x=.28;hi.x=.72;}}
   vec2 cell=floor(q),f=fract(q); vec2 aa=clamp(fw,1e-3,.5); vec2 m2=smoothstep(lo-aa,lo+aa,f)*(1.-smoothstep(hi-aa,hi+aa,f)); float mask=m2.x*m2.y; if(st!=1u){mask*=step(.16,h21(vec2(floor(cell.x/2.),seed)))*step(.07,h21(vec2(cell.y,seed+4.)));}
   if(L<1.){float hue;float b=lvl(cell,seed,prob,hue); vec3 wc=winCol(hue,float(st)); float inter=1.;
     if(b>0.&&dist<170.){ // interior mapping
       vec3 T=aln.x>aln.z?vec3(0,0,1):vec3(1,0,0); vec3 lv=vec3(V.x*cy-V.z*sy,V.y,V.x*sy+V.z*cy); vec3 d=vec3(dot(lv,T),lv.y,-dot(lv,ln)); vec2 p=f*sz; float dep=4.5+3.*h21(cell+seed);
       vec3 t=vec3(((d.x>0.?sz.x:0.)-p.x)/(d.x+1e-5),((d.y>0.?sz.y:0.)-p.y)/(d.y+1e-5),dep/max(d.z,1e-3)); float tm=min(t.x,min(t.y,t.z)); vec3 hp=vec3(p,0)+d*tm; 
       float sh=t.y==tm?(d.y>0.?1.5+2.5*smoothstep(.9,.4,abs(hp.x/sz.x-.5)*3.):.28):(t.z==tm?.75:.5); sh*=mix(1.1,.45,hp.z/dep); if(t.z==tm){vec2 bq=hp.xy/sz;float fur=step(bq.y,.25+.35*h21(vec2(floor(bq.x*4.),cell.x+cell.y*7.+seed)));sh*=mix(1.,.3,fur);}
       float cur=step(h21(cell+seed+17.),.35);sh=mix(sh,.55+.25*sin(f.x*70.)*.4,cur); inter=mix(sh,.8,smoothstep(90.,170.,dist)); }
     e0=wc*b*mask*inter*1.55; vec3 dark=st==1u?vec3(.018,.024,.032):vec3(.02); alb=mix(alb,dark,mask); ro=mix(ro,.07,mask); me=mix(me,st==1u?.35:.12,mask);}
   else{float s=exp2(L);vec2 c=floor(q/s);float hue;float b=lvl(c,seed+L,prob*1.25,hue);e0=winCol(hue,float(st))*b*wfill*.62;ro=mix(ro,.12,wfill);alb=mix(alb,vec3(.02),wfill);me=st==1u?.3:.1;}
   if(F>0.&&lod>.001){float s=exp2(L+1.);vec2 c=floor(q/s);float hue;float b=lvl(c,seed+L+1.,prob*1.25,hue);e1=winCol(hue,float(st))*b*wfill*.62;e0=mix(e0,e1,F);}
   em=e0*(1.-DAWN*.85);
   // floor bands
   float fb=smoothstep(.08,.0,abs(f.y-.02))*(1.-smoothstep(.3,1.,fw.y)); alb=mix(alb,col*.9,fb*.6);
   float grime=.55+.45*n2(vec2(uv.x*.6,uv.y*.03)+seed); alb*=grime; ro=mix(ro,ro*.7,RAIN*(1.-mask)*n2(vec2(uv.x*2.,uv.y*.08-TIME*.5)));
  } else {alb*=.6;ro=.35;}
 } else if(st==4u||st==2u){alb=col*(.45+1.1*fac);ro=.5;me=.45;}
 else if(st==5u){float fl=1.;float r=h11(seed);if(r>.965)fl=step(.35,h11(floor(TIME*11.)+seed));alb=vec3(.02);em=col*3.4*fl;if(vS.w==2u)em*=.35+1.3*pow(.5+.5*sin(TIME*2.4-float(vS.z)*.26),3.);
}
 else if(st==6u){vec2 a;vec2 h2=aln.x>aln.z?vec2(vH.z,vH.y):vec2(vH.x,vH.y);vec2 q=vec2(uv.x/h2.x,(uv.y-vH.y)/h2.y)*.5+.5;float sgn=aln.x>aln.z?-ln.x:ln.z;if(sgn<0.)q.x=1.-q.x;
   if(max(aln.x,aln.z)>.5&&max(vH.x,vH.z)>2.*min(vH.x,vH.z)&&max(h2.x,0.)>1.5){float cyc=floor(TIME/(7.+3.*h11(seed))+seed);float tr=fract(TIME/(7.+3.*h11(seed))+seed);int c=int(h11(cyc+seed)*32.);vec2 cl=vec2(c%8,c/8);vec2 qq=q;float gl=step(.93,h11(floor(TIME*9.)+seed));if(tr<.05||gl>.5&&h11(floor(q.y*24.)+floor(TIME*9.))>.8)qq.x=fract(qq.x+.1*(h11(floor(q.y*18.)+cyc)-.5));
     vec2 gx=dFdx(q)/vec2(8,4),gy=dFdy(q)/vec2(8,4);vec3 t=textureGrad(uAds,(cl+vec2(clamp(qq.x,.01,.99),1.-clamp(qq.y,.01,.99)))/vec2(8,4),gx,gy).rgb;t*=t;float px=smoothstep(.45,.1,fwidth(q.x)*h2.x*5.);vec2 g=fract(uv*5.);t*=mix(1.,1.7*smoothstep(.5,.15,length(g-.5)),px*.6);em=t*2.3*(tr<.03?.3:1.);}
   alb=vec3(.02);ro=.25;}
 else if(st==7u){vec2 h2=aln.x>aln.z?vec2(vH.z,vH.y):vec2(vH.x,vH.y);alb=vec3(.015);ro=.3;if(side&&h2.x>1.&&h2.x>.5){vec2 q=vec2(uv.x/h2.x,(uv.y-vH.y)/h2.y)*.5+.5;float sgn=aln.x>aln.z?-ln.x:ln.z;if(sgn<0.)q.x=1.-q.x;int c=int(vS.z%32u);vec2 cl=vec2(c%16,c/16);vec2 k=vec2(16,2);
     float a=textureGrad(uSigns,(cl+vec2(q.x,1.-q.y))/k,dFdx(q)/k,dFdy(q)/k).r;float fl=1.;float r=h11(seed+2.);if(r>.9)fl=.25+.75*step(.3,h11(floor(TIME*13.)+seed));em=(col*3.6*a+vec3(1.4)*smoothstep(.75,1.,a)*(.3+col*.7)+col*.035)*fl;}}
 else if(st==8u){alb=vec3(.035)*(.6+.8*fac);ro=.3;if(N.y>.5){float s=vL.x;float w=fwidth(s)+.02;float ln2=smoothstep(.12+w,.12,abs(abs(s)-.25))+smoothstep(.12+w,.12,abs(abs(s)-6.5))*step(.5,fract(vL.z/9.))+smoothstep(.12+w,.12,abs(abs(s)-12.));alb+=ln2*.35;}}
 else if(st==9u){float b=pow(.5+.5*sin(TIME*2.6+seed),6.);em=col*(.3+14.*b);alb=vec3(0);}
 else if(st==10u){alb=vec3(.05)*(.5+fac);ro=.25;if(side)alb*=1.4;}
 else if(st==11u){em=col*5.;alb=vec3(0);}
 // wetness on up-facing surfaces
 if(N.y>.5&&st!=5u){float pd=smoothstep(.35,.6,n2(vW.xz*.12)*.7+n2(vW.xz*.5)*.3);ro=mix(ro,mix(.35,.05,pd),RAIN*.9+.1);alb*=mix(1.,.55,RAIN);}
#ifdef ENV
 vec3 E=volL(vW+N*12.)*.5+vec3(.01,.02,.025);vec3 c=alb*E*.5+em;float d=length(vW-uEnvPos);float T=exp(-d*fogc.w*1.1);c=c*T+(1.-T)*(fogc.rgb+volL(vW)*.03);oC=vec4(c,1);
#else
 o0=vec4(alb,(floor(clamp(ro,0.,1.)*15.+.5)*16.+floor(clamp(me,0.,1.)*15.+.5))/255.); o1=vec4(N*.5+.5,0); o2=em;
#endif
}
