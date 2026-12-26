in vec4 vc; in vec2 vt; out vec4 o; void main(){float g=exp(-vt.x*vt.x*5.)*(1.-smoothstep(.8,1.,abs(vt.x)));o=vec4(vc.rgb*g*vc.a+vec3(.6)*vc.a*exp(-vt.x*vt.x*50.)*max(max(vc.r,vc.g),vc.b)*.35,0);}
