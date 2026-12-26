layout(location=0) in vec4 iP; layout(location=1) in vec4 iC; layout(location=2) in vec4 iV; // pos,size / rgba / vel stretch, kind
out vec2 q; out vec4 c; flat out float k; out float eyeZ;
void main(){vec2 u=vec2((gl_VertexID==1||gl_VertexID==2||gl_VertexID==4)?1.:-1.,(gl_VertexID==2||gl_VertexID==4||gl_VertexID==5)?1.:-1.);q=u;c=iC;k=iV.w;vec3 p=iP.xyz;float L=length(iV.xyz);
 if(L>.001){vec3 d=iV.xyz/L;vec3 s=normalize(cross(d,normalize(p-cam.xyz))+1e-5);p+=d*u.y*(L+iP.w)+s*u.x*iP.w;}else p+=(camR.xyz*u.x+camU.xyz*u.y)*iP.w;
 gl_Position=VP*vec4(p,1);eyeZ=gl_Position.w;}
