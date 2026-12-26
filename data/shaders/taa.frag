in vec2 uv; out vec4 o; layout(binding=0) uniform sampler2D uCur; layout(binding=1) uniform sampler2D uHist; layout(binding=2) uniform sampler2D uDepth; layout(binding=3) uniform sampler2D g1; uniform vec2 uCarMove;
vec3 tm(vec3 c){return c/(1.+max(c.r,max(c.g,c.b)));}vec3 itm(vec3 c){return c/max(1.-max(c.r,max(c.g,c.b)),1e-3);}
void main(){ivec2 ip=ivec2(gl_FragCoord.xy);vec3 c=tm(max(texelFetch(uCur,ip,0).rgb,0.));vec3 m1=c,m2=c*c;float zc=0.;ivec2 best=ip;
 for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){ivec2 q=ip+ivec2(x,y);float z=texelFetch(uDepth,q,0).r;if(z>zc){zc=z;best=q;}if(x==0&&y==0)continue;vec3 s=tm(max(texelFetch(uCur,q,0).rgb,0.));m1+=s;m2+=s*s;}
 m1/=9.;m2/=9.;vec3 sd=sqrt(max(m2-m1*m1,0.));vec2 pu;float fl=texelFetch(g1,best,0).a;
 if(fl>.9)pu=uv+uCarMove;else{vec4 h=invVP*vec4(uv*2.-1.,max(zc,1e-7),1.);vec4 p=prevVP*vec4(h.xyz/h.w,1);pu=p.xy/p.w*.5+.5;}
 vec3 H=tm(max(texture(uHist,pu).rgb,0.));vec3 lo=m1-sd*1.25,hi=m1+sd*1.25;H=clamp(H,lo,hi);float w=.09;if(fl>.1)w=fl>.9?.14:.35;if(any(lessThan(pu,vec2(0)))||any(greaterThan(pu,vec2(1))))w=1.;o=vec4(itm(mix(H,c,w)),1);}
