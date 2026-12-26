in vec2 q; in vec3 col; in float al; out vec4 o; void main(){float g=smoothstep(0.,.5,q.y)*smoothstep(1.,.6,q.y)*(1.-abs(q.x*2.-1.));o=vec4(col*g*al,0);}
