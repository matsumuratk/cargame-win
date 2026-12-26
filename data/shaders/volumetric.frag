in vec2 uv; out vec4 o; layout(binding=0) uniform sampler2D uDepth;
float dens(vec3 p){float h=max(p.y,0.);float d=exp(-h/210.)*.85+.32;d+=1.5*exp(-h/26.);float n=cloudN(vec3(p.x*.0016+TIME*.006,p.y*.003-TIME*.01,p.z*.0016));d*=.35+1.3*n;d+=3.*smoothstep(misc.y-190.,misc.y,p.y);return d*(1.-DAWN*.72);}
float cdens(vec3 p,bool fine){float hh=(p.y-misc.y)/(misc.z-misc.y);vec3 q=vec3(p.x,p.y*1.6,p.z)*.00042+vec3(TIME*.0016,0,TIME*.0008);float n=cloudN(q)*.62+cloudN(q*3.7+.3)*.28;if(fine)n+=cloudN(q*13.)*.13;else n+=.06;
 float prof=smoothstep(0.,.12,hh)*(1.-smoothstep(.30,1.,hh+(.52-n)*1.7));return clamp((n-.40)*4.2,0.,1.)*prof*(1.-DAWN*.88);}
void main(){
 float z=texture(uDepth,uv).r; vec4 h=invVP*vec4(uv*2.-1.,max(z,1e-7),1.); vec3 P=h.xyz/h.w; vec3 ro=cam.xyz; vec3 rd=P-ro; float L=length(rd); rd/=L; if(z<=0.)L=9000.;
 float jit=fract(ign(gl_FragCoord.xy)+env.w*.61803399);
 vec3 S=vec3(0);float T=1.;
 bool above=ro.y>misc.y-60.;
 // --- cloud slab
 if(above||(DAWN>.5&&false)){
  float t0=(misc.y-ro.y)/rd.y,t1=(misc.z-ro.y)/rd.y;if(abs(rd.y)<1e-4){t0=0.;t1=9000.;}if(t0>t1){float x=t0;t0=t1;t1=x;}bool in_=ro.y>misc.y&&ro.y<misc.z;if(in_){t0=0.;t1=max(t1,0.);}
  t0=max(t0,0.);t1=min(min(t1,L),t0+(in_?1400.:2600.));
  if(t1>t0){const int N=30;float dt=(t1-t0)/float(N);vec3 LD=normalize(mix(MOON,SUN,step(.5,DAWN)));vec3 LC=mix(vec3(.36,.48,.76)*.62,vec3(1.9,.95,.5),DAWN);
   for(int i=0;i<N&&T>.02;i++){float t=t0+(float(i)+jit)*dt;vec3 p=ro+rd*t;float d=cdens(p,t<900.);if(d>.002){float s=cdens(p+LD*34.,false)*.9+cdens(p+LD*90.,false)*1.3;float li=exp(-s*3.0);float ph=.55+1.1*pow(max(dot(rd,LD),0.),6.);
     float hh=(p.y-misc.y)/(misc.z-misc.y);vec3 under=volL(vec3(p.x,620.,p.z))*2.+volL(vec3(p.x,200.,p.z))*.55;float patchy=smoothstep(.45,.75,cloudN(vec3(p.xz*.0005,.7)));vec3 c=LC*li*ph+vec3(.016,.026,.05)*(.3+hh)+under*patchy*pow(1.-hh,2.)*1.6*(1.-DAWN);c+=FLASH*vec3(.7,.85,1.)*(1.-hh)*2.;
     float a=1.-exp(-d*dt*.10);vec3 fog=skyTop(normalize(vec3(rd.x,.02,rd.z)));c=mix(c,fog,1.-exp(-t*.00026));S+=T*a*c;T*=1.-a;}}}
 }
 // --- city haze
 float tA=0.,tB=min(L,3200.);float top=misc.y;if(ro.y>top){if(rd.y>=0.)tB=0.;else tA=(top-ro.y)/rd.y;}else if(rd.y>0.)tB=min(tB,(top-ro.y)/rd.y);
 if(tB>tA&&T>.02){const int N=22;float prev=tA;vec3 hl=normalize(carF.xyz);
  for(int i=0;i<N;i++){float a=(float(i)+jit)/float(N);float t=tA+(tB-tA)*a*a*(1.2-.2*a);float dt=max(t-prev,0.);prev=t;vec3 p=ro+rd*t;float d=dens(p)*fogc.w;
   vec3 li=volL(p)*.034+fogc.rgb*(1.+.7*exp(-p.y/90.));li+=FLASH*vec3(.25,.33,.45)*.5;
   vec3 q=p-car.xyz;float al=dot(q,hl);if(al>0.&&al<160.&&car.w>0.){float r=length(q-hl*al);float cone=smoothstep(al*.22+1.2,al*.03,r);li+=vec3(.75,.88,1.)*cone*car.w*exp(-al*.028)*.55;}
   if(DAWN>0.)li=mix(li,vec3(1.,.52,.27)*(.22+.75*pow(max(dot(rd,SUN),0.),4.)),DAWN);
   float k=exp(-d*dt);S+=T*(1.-k)*li;T*=k;}}
 o=vec4(S,T);
}
