in vec2 q; in vec4 c; flat in float k; in float eyeZ; out vec4 o; layout(binding=0) uniform sampler2D uDepth;
void main(){float r=length(q);float z=texelFetch(uDepth,ivec2(gl_FragCoord.xy),0).r;float sz=.5/max(z,1e-7);float soft=clamp((sz-eyeZ)*.5,0.,1.);
 if(k<.5){float g=exp(-r*r*5.)*smoothstep(1.,.7,r);o=vec4(c.rgb*g*c.a,0)*soft;}
 else if(k<1.5){float n=n2(q*2.5+c.rg*9.);float g=smoothstep(1.,.1,r+n*.45)*c.a*soft;o=vec4(c.rgb*g,g);}
 else if(k<2.5){float g=smoothstep(1.,0.,abs(q.x))*smoothstep(1.,.2,abs(q.y));o=vec4(c.rgb*g*c.a*soft,0);}
 else {float g=smoothstep(.16,0.,abs(r-.82));o=vec4(c.rgb*g*c.a,0);}}
