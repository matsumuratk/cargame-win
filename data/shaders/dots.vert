// distant traffic: every car on every lane, evaluated on the GPU
layout(location=0) in vec4 aL; layout(location=1) in vec4 aD; // lane: axis, fixed coord, y, dir | laneSeed, speed, spacing, length
out vec3 col; out float al; uniform float uTraffic;
float hf(float n){return fract(sin(n*12.9898)*43758.5453);}
void main(){int k=gl_VertexID/6,v=gl_VertexID%6;vec2 u=vec2((v==1||v==2||v==4)?1.:-1.,(v==2||v==4||v==5)?1.:-1.);
 float n=floor(aD.w/aD.z);gl_Position=vec4(2,2,2,1);col=vec3(0);al=0.;if(float(k)>=n)return;
 float r=fract(float(k)*.61803399+aD.x*.137);float s=mod((float(k)+r*.7)*aD.z+aL.w*aD.y*uTraffic,aD.w)-aD.w*.5;vec3 p=aL.x<.5?vec3(s,aL.z,aL.y):vec3(aL.y,aL.z,s);
 float rr=dot(p.xz,p.xz);if(rr<330.*330.){if(aL.x<.5)p.z=sign(aL.y+.01)*sqrt(330.*330.-p.x*p.x);else p.x=sign(aL.y+.01)*sqrt(330.*330.-p.z*p.z);}
 float d=length(p-cam.xyz);if(d<430.||d>4200.||cam.y>misc.y)return;vec3 dir=aL.x<.5?vec3(aL.w,0,0):vec3(0,0,aL.w);float f=dot(dir,normalize(p-cam.xyz));
 vec4 c=VP*vec4(p,1);if(c.w<=0.)return;float px=max(1.5*res.w*c.w,1.1);c.xy+=u*vec2(res.y*res.z,1.)*px*1.3;gl_Position=c;
 col=f<0.?vec3(1.,.93,.8)*1.9:vec3(1.,.06,.05)*2.0;al=(.25+.75*abs(f))*exp(-d*fogc.w*.55)*smoothstep(430.,520.,d)*min(1.,900./d+.25);}
