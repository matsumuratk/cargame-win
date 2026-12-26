in vec2 uv; out vec4 o; layout(binding=0) uniform sampler2D t; uniform vec2 px;
void main(){vec3 c=texture(t,uv).rgb*4.;c+=(texture(t,uv+vec2(px.x,0)).rgb+texture(t,uv-vec2(px.x,0)).rgb+texture(t,uv+vec2(0,px.y)).rgb+texture(t,uv-vec2(0,px.y)).rgb)*2.;c+=texture(t,uv+px).rgb+texture(t,uv-px).rgb+texture(t,uv+vec2(px.x,-px.y)).rgb+texture(t,uv+vec2(-px.x,px.y)).rgb;o=vec4(c/16.,1);}
