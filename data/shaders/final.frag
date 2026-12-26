in vec2 uv; out vec4 o; layout(binding=0) uniform sampler2D t; layout(binding=1) uniform sampler2D b; layout(binding=2) uniform sampler2D uDepth; layout(binding=3) uniform sampler2D g1; uniform float uFade; uniform float uBlur; uniform vec2 uOut;
vec3 aces(vec3 x){return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.);}
vec2 drops(vec2 u,float asp,float k){vec2 r=vec2(0);for(int i=0;i<2;i++){float s=i==0?7.:13.;vec2 q=u*vec2(asp,1.)*s;q.y+=TIME*(i==0?.22:.05)*(1.+h11(floor(q.x))*.8);vec2 id=floor(q),f=fract(q)-.5;float h=h21(id+float(i)*17.);if(h<.80)continue;float life=fract(TIME*.23+h*7.);vec2 c=(vec2(h21(id+3.),h21(id+5.))-.5)*.55;float rad=(.05+.13*h21(id+8.))*smoothstep(0.,.1,life)*smoothstep(1.,.5,life);vec2 d=f-c;d.y*=.8;float l=length(d);if(l<rad){float e=1.-l/rad;r+=-d/rad*e*e*.030;}}return r*k;}
void main(){
 float asp=uOut.x/uOut.y;vec2 u=uv;vec2 cc=u-.5;float wet=RAIN*(cam.y<misc.y-60.?1.:0.);u+=drops(uv,asp,wet*.75);
 float z=textureLod(uDepth,u,0.).r;float fl=textureLod(g1,u,0.).a;vec4 h=invVP*vec4(u*2.-1.,max(z,1e-6),1.);vec4 p=prevVP*vec4(h.xyz/h.w,1);vec2 v=(u-(p.xy/p.w*.5+.5))*uBlur;if(fl>.9)v=vec2(0);float vl=length(v);v*=min(1.,.045/max(vl,1e-5));
 float ca=(.0007+.0010*fx.x+.006*fx.z)*dot(cc,cc)*4.;float j=ign(gl_FragCoord.xy+env.w*3.)-.5;vec3 c=vec3(0);float W=0.;
 if(vl<.0015){c=vec3(texture(t,u-cc*ca).r,texture(t,u).g,texture(t,u+cc*ca).b);vec2 px=1./vec2(textureSize(t,0));vec3 n=texture(t,u+vec2(px.x,0)).rgb+texture(t,u-vec2(px.x,0)).rgb+texture(t,u+vec2(0,px.y)).rgb+texture(t,u-vec2(0,px.y)).rgb;vec3 s=c+(c-n*.25)*.55;c=clamp(s,c*.6,c*1.5);}
 else{for(int i=0;i<8;i++){vec2 q=u+v*((float(i)+.5+j)/8.-.5);float ff=textureLod(g1,q,0.).a;float w=ff>.9?.02:1.;c+=w*vec3(textureLod(t,q-cc*ca,0.).r,textureLod(t,q,0.).g,textureLod(t,q+cc*ca,0.).b);W+=w;}c/=W;}
 vec3 bl=texture(b,u).rgb;c+=bl*.085*(1.+.6*fx.x);c*=fx.w;
 // speed lines at the frame edge while boosting
 if(fx.x>.01){float a=atan(cc.y,cc.x*asp);float r=length(cc*vec2(asp,1.));float s=n2(vec2(a*38.,TIME*9.-r*3.));c+=smoothstep(.76,1.,s)*smoothstep(.38,.95,r)*fx.x*mix(vec3(.12,.30,.36),vec3(.45,.2,.04),carF.w);}
 c=mix(c,c*vec3(1.25,.72,.6),carF.w*.35);
 float lum=dot(c,vec3(.2126,.7152,.0722));c=mix(vec3(lum),c,1.12);
 c*=1.-.5*smoothstep(.25,.95,dot(cc,cc)*2.2);c=aces(c*1.05);
 // teal shadows / warm highlights
 float L=dot(c,vec3(.33));c+=mix(vec3(-.006,.006,.012),vec3(.012,.002,-.012),smoothstep(.1,.7,L));
 c=mix(c,vec3(.7,.02,.03)*(.4+L),fx.z*smoothstep(.1,.5,dot(cc,cc)*1.6)*.75);
 c=pow(max(c,0.),vec3(1./2.2));c=mix(c,c*c*(3.-2.*c),.25);c+=(ign(gl_FragCoord.xy+env.w*5.)-.5)/160.;o=vec4(c*uFade,1);}
