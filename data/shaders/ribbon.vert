layout(location=0) in vec3 p; layout(location=1) in vec4 c; layout(location=2) in vec2 t; out vec4 vc; out vec2 vt; void main(){vc=c;vt=t;gl_Position=VP*vec4(p,1);}
