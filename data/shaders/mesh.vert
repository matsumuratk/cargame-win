layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in float aM;
layout(location=3) in vec4 m0; layout(location=4) in vec4 m1; layout(location=5) in vec4 m2; layout(location=6) in vec4 iC; layout(location=7) in vec4 iP;
out vec3 vW; out vec3 vN; out vec3 vL; flat out int vM; flat out vec4 vC; flat out vec4 vP;
uniform mat4 uVP;
void main(){vec3 p=aP;vW=vec3(dot(m0,vec4(p,1)),dot(m1,vec4(p,1)),dot(m2,vec4(p,1)));vN=vec3(dot(m0.xyz,aN),dot(m1.xyz,aN),dot(m2.xyz,aN));vL=aP;vM=int(aM+.5);vC=iC;vP=iP;gl_Position=uVP*vec4(vW,1);}
