in vec3 vW; in vec3 vN; in vec3 vL; flat in int vM; flat in vec4 vC; flat in vec4 vP;
layout(location=0) out vec4 o0; layout(location=1) out vec4 o1; layout(location=2) out vec3 o2;
// params: x=thrust y=brake z=hitflash w=flag(1=player)
void main(){vec3 N=normalize(vN);vec3 alb=vC.rgb,em=vec3(0);float ro=.28,me=.75;float dist=length(vW-cam.xyz);
 if(vM==0){vec3 g=abs(fract(vL*vec3(.9,1.6,.62)+.5)-.5);float w=max(fwidth(vL.x),max(fwidth(vL.z),fwidth(vL.y)));if(w<.05){float ln=min(g.x/.9,g.z/.62);alb*=mix(.25,1.,smoothstep(.006,.012+w,ln));}
   if(vP.w>.5&&RAIN>.2){vec2 q=(abs(N.y)>.5?vL.xz:(abs(N.x)>.5?vL.zy:vL.xy))*13.;vec2 i=floor(q),f=fract(q)-.5;vec2 o=(vec2(h21(i),h21(i+5.))-.5)*.6;float r=.08+.22*h21(i+9.);float d=length(f-o);if(h21(i+floor(TIME*.7+h21(i)*9.))>.45&&d<r&&w<.03){N=normalize(N+vec3((f-o).x,0,(f-o).y)/r*.8);ro=.03;}}}
 else if(vM==1){alb=vec3(.035,.038,.045);ro=.42;me=.6;}
 else if(vM==2){alb=vec3(.008,.012,.018);ro=.04;me=.55;}
 else if(vM==3){alb=vec3(.1,0,0);em=vec3(1.,.035,.045)*(1.6+vP.y*5.);}
 else if(vM==4){alb=vec3(0);em=vec3(.06,.85,1.)*(1.4+vP.x*7.)+vec3(.5)*vP.x*2.;if(carF.w>.01&&vP.w>.5)em=mix(em,vec3(1.,.45,.08)*8.,carF.w);}
 else if(vM==5){alb=vec3(.2);em=vec3(.85,.94,1.)*6.;}
 else if(vM==6){alb=vP.w>.5?vec3(1.,.33,.03):vC.rgb*.5;ro=.35;me=.2;if(vP.w>.5)em=vec3(1.,.30,.03)*.06;}
 else if(vM==7){float b=step(.5,fract(TIME*2.2+vP.x));em=b>.5?vec3(1.,.02,.05)*9.:vec3(.02,.12,1.)*1.;}
 else if(vM==8){float b=step(.5,fract(TIME*2.2+vP.x));em=b<.5?vec3(.04,.18,1.)*11.:vec3(1.,.02,.05)*1.;}
 else if(vM==9){em=vC.rgb*4.;alb=vec3(0);}
 em+=vP.z*vec3(3.,1.1,.4)*(.06+.94*pow(1.-abs(dot(N,normalize(vW-cam.xyz))),2.5));
 o0=vec4(alb,(floor(ro*15.+.5)*16.+floor(me*15.+.5))/255.);o1=vec4(N*.5+.5,vP.w>.5?1.:.34);o2=em;}
