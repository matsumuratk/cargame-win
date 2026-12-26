in vec2 uv; out vec4 o; layout(binding=0) uniform sampler2D t; uniform vec2 px; uniform float first;
vec3 s(vec2 d){vec3 c=min(texture(t,uv+d*px).rgb,vec3(40.));if(first>.5){float l=max(c.r,max(c.g,c.b));c*=1./(1.+l*.25);}return c;}
void main(){vec3 c=s(vec2(0))*.125+(s(vec2(-1,-1))+s(vec2(1,-1))+s(vec2(-1,1))+s(vec2(1,1)))*.125;c+=(s(vec2(-2,-2))+s(vec2(2,-2))+s(vec2(-2,2))+s(vec2(2,2)))*.03125+(s(vec2(0,-2))+s(vec2(0,2))+s(vec2(-2,0))+s(vec2(2,0)))*.0625;if(first>.5){float l=max(c.r,max(c.g,c.b));c*=smoothstep(.25,1.4,l);}o=vec4(c,1);}
