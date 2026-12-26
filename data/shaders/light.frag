in vec2 uv; layout(location=0) out vec4 o;
layout(binding=0) uniform sampler2D uDepth; layout(binding=1) uniform sampler2D g0; layout(binding=2) uniform sampler2D g1; layout(binding=3) uniform sampler2D g2; layout(binding=4) uniform sampler2D uFog; layout(binding=5) uniform samplerCube uEnv; layout(binding=6) uniform sampler2D uHist;
struct Lt{vec4 p;vec4 c;}; // pos,radius / rgb, spotcos ; 
layout(std140,binding=1) uniform Lights{Lt L[48];};
uniform int uSSR;
vec3 wpos(vec2 u,float z){vec4 h=invVP*vec4(u*2.-1.,z,1.);return h.xyz/h.w;}
vec3 fogUp(float z){ // depth aware upsample
 vec2 ts=vec2(textureSize(uFog,0));return vec3(0);}
void main(){
 float z=texelFetch(uDepth,ivec2(gl_FragCoord.xy),0).r; vec4 fog=texture(uFog,uv); vec3 c;
 vec3 P=wpos(uv,max(z,1e-7)); vec3 V=normalize(P-cam.xyz);
 if(z<=0.){ c=cam.y<misc.y?mix(skyUnder(V,cam.xyz),skyTop(V),max(smoothstep(misc.y-60.,misc.y,cam.y),DAWN*.92)):skyTop(V); if(V.y<0.&&cam.y<misc.y)c=fogc.rgb; o=vec4(c*fog.a+fog.rgb,1);return;}
 vec4 a=texelFetch(g0,ivec2(gl_FragCoord.xy),0),n=texelFetch(g1,ivec2(gl_FragCoord.xy),0);vec3 em=texelFetch(g2,ivec2(gl_FragCoord.xy),0).rgb;
 vec3 N=normalize(n.xyz*2.-1.);float pk=floor(a.a*255.+.5);float ro=floor(pk/16.)/15.,me=mod(pk,16.)/15.;vec3 alb=a.rgb;float dist=length(P-cam.xyz);bool dyn=n.a>.1;
 // water / puddle ripples
 if(N.y>.9&&ro<.4&&!dyn){float w=P.y<.3?1.:0.;vec2 g=vec2(0);if(dist<240.){for(int i=0;i<2;i++){float s=i==0?1.1:.6;vec2 q=P.xz*s+float(i)*7.3;vec2 id=floor(q),f=fract(q)-.5;float t=fract(TIME*1.3+h21(id+float(i)*31.));vec2 ofs=(vec2(h21(id+1.),h21(id+2.))-.5)*.5;float d=length(f-ofs);float r=sin((d-t*.5)*38.)*smoothstep(.12,.0,abs(d-t*.5))*(1.-t);g+=normalize(f-ofs+1e-4)*r*RAIN;}g*=smoothstep(240.,40.,dist)*.16;}
   if(w>.5){g+=(vec2(n2(P.xz*.22+TIME*.5),n2(P.xz*.22-TIME*.43+9.))-.5)*.05+(vec2(n2(P.xz*.05+TIME*.2),n2(P.xz*.05+40.))-.5)*.03;ro=.03;alb=vec3(.006,.012,.014);}N=normalize(N+vec3(g.x,0,g.y));}
 vec3 F0=mix(vec3(.045),alb,me);if(me>.2&&me<.6)F0=max(F0,vec3(.16));
 vec3 E=(volL(P+N*16.)*.62+volL(P+N*40.)*.4)*.105;E*=.55+.75*n2(P.xz*.06+P.y*.045);float up=N.y*.5+.5;E+=mix(vec3(.010,.012,.016),vec3(.028,.044,.055),up)*1.2;
 if(cam.y>misc.y-200.){float k=smoothstep(misc.y-40.,misc.y+60.,P.y)*(1.-DAWN);E+=k*vec3(.30,.40,.62)*max(dot(N,MOON),0.)*1.3+k*vec3(.03,.045,.08);}
 if(DAWN>0.){E*=mix(1.,.25,DAWN);E+=DAWN*(vec3(2.6,1.25,.6)*max(dot(N,SUN),0.)*smoothstep(-20.,160.,P.y+40.)+vec3(.16,.20,.30)*(.4+.6*up));}
 E+=FLASH*vec3(.6,.75,1.)*(.25+.75*max(dot(N,normalize(vec3(.3,.8,.2))),0.))*1.2;
 vec3 diff=alb*(1.-me)*E*1.6;
 vec3 R=reflect(V,N);float fr=pow(1.-max(dot(-V,N),0.),5.);vec3 F=F0+(max(vec3(1.-ro),F0)-F0)*fr;
 vec3 refl=textureLod(uEnv,R,ro*6.).rgb;
 if(cam.y>misc.y-60.)refl=mix(refl,skyTop(R)*.8+vec3(.02),.8*smoothstep(misc.y-60.,misc.y+30.,cam.y)*smoothstep(-.3,.1,R.y));
 if(DAWN>0.)refl=mix(refl,refl*.4+skyTop(normalize(vec3(R.x,abs(R.y)*.8+.03,R.z)))*.55,DAWN*.8);
 if(uSSR==1&&ro<.32&&!dyn&&dist<1500.){ // screen space reflection against the previous frame
   float jit=fract(ign(gl_FragCoord.xy)+env.w*.61803399);float t=.6+dist*.01,st=(1.2+dist*.022);vec3 h=vec3(0);float hit=0.;float lt=0.;
   for(int i=0;i<22;i++){float tt=t+st*jit;vec3 q=P+R*tt;vec4 pp=VP*vec4(q,1);if(pp.w<=0.)break;vec3 s=pp.xyz/pp.w;vec2 su=s.xy*.5+.5;if(any(lessThan(su,vec2(0)))||any(greaterThan(su,vec2(1))))break;float dz=textureLod(uDepth,su,0.).r;
     float qz=.5/max(s.z,1e-7),sz=.5/max(dz,1e-7);if(dz>0.&&sz<qz&&qz-sz<st*2.+2.){ for(int k=0;k<4;k++){float m=(lt+tt)*.5;vec3 q2=P+R*m;vec4 p2=VP*vec4(q2,1);vec3 s2=p2.xyz/p2.w;float d2=textureLod(uDepth,s2.xy*.5+.5,0.).r;if(d2>s2.z)tt=m;else lt=m;}
        vec4 pv=prevVP*vec4(P+R*tt,1);vec2 pu=pv.xy/pv.w*.5+.5;if(all(greaterThan(pu,vec2(0)))&&all(lessThan(pu,vec2(1)))){h=min(textureLod(uHist,pu,0.).rgb,vec3(12));vec2 e=smoothstep(vec2(0),vec2(.12),pu)*smoothstep(vec2(1),vec2(.88),pu);hit=e.x*e.y;}break;}
     lt=t;t+=st;st*=1.27;}
   refl=mix(refl,h,hit*(1.-ro*1.6));}
 vec3 spec=refl*F*(P.y<.3?1.3:1.);
 int nl=int(misc.x);for(int i=0;i<nl;i++){vec3 d=L[i].p.xyz-P;float r=L[i].p.w;float dd=dot(d,d);if(dd>r*r)continue;float at=1.-dd/(r*r);at*=at;at/=(1.+dd*.012);if(n.a>.9)at*=.16;vec3 l=normalize(d);
   if(L[i].c.w>0.){vec3 sd=normalize(carF.xyz);float s=smoothstep(.90,.985,dot(-l,sd));at*=s;}
   vec3 hv=normalize(l-V);float a2=max(ro*ro,.004);float nh=max(dot(N,hv),0.);float D=a2/(3.14*pow(nh*nh*(a2-1.)+1.,2.));diff+=alb*(1.-me)*L[i].c.rgb*at*max(dot(N,l),0.);spec+=L[i].c.rgb*at*min(D,30.)*F*.12*max(dot(N,l),0.);}
 if(DAWN>0.){vec3 hv=normalize(SUN-V);spec+=DAWN*vec3(3.,1.5,.8)*pow(max(dot(N,hv),0.),mix(400.,20.,ro))*F*3.;}
 c=diff+spec+em;
 o=vec4(c*fog.a+fog.rgb,1);
}
