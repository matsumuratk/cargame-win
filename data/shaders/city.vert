layout(location=0) in vec4 aPos; layout(location=1) in vec4 aHalf; layout(location=2) in uvec4 aS; // style,color,seed,shape
out vec3 vL; out vec3 vW; flat out vec3 vH; flat out uvec4 vS; out vec3 vN; flat out float vYaw; out vec2 vC;
const vec3 F[6]=vec3[6](vec3(1,0,0),vec3(-1,0,0),vec3(0,1,0),vec3(0,-1,0),vec3(0,0,1),vec3(0,0,-1));
uniform mat4 uVP;
void main(){
 vec3 p,n; vec3 H=aHalf.xyz; uint sh=aS.w; int id=gl_VertexID;
 if(sh==1u){ // 16-gon prism: 16 sides*6 + 14*3*2 caps =180 verts
  if(id<96){int s=id/6,k=id%6;float a0=(k==0||k==2||k==3)?0.:1.;float top=(k==2||k==3||k==5)?1.:0.;if(k==0){a0=0.;top=0.;}if(k==1){a0=0.;top=1.;}if(k==2){a0=1.;top=1.;}if(k==3){a0=0.;top=0.;}if(k==4){a0=1.;top=1.;}if(k==5){a0=1.;top=0.;}
   float a=(float(s)+a0)*6.2831853/16.;p=vec3(cos(a),top*2.-1.,sin(a));n=vec3(cos(a),0,sin(a));vC=vec2(a*H.x,0);}
  else{int q=id-96;int cap=q/42;q%=42;int t=q/3,k=q%3;int v=k==0?0:(cap==0?(k==1?t+2:t+1):(k==1?t+1:t+2));float a=float(v)*6.2831853/16.;p=vec3(cos(a),cap==0?1.:-1.,sin(a));n=vec3(0,cap==0?1.:-1.,0);}
 }else{ int f=id/6,k=id%6; n=F[f]; vec3 u=f<2?vec3(0,1,0):(f<4?vec3(0,0,1):vec3(1,0,0)); vec3 w=cross(n,u); vec2 c=k==0?vec2(-1,-1):k==1?vec2(1,-1):k==2?vec2(1,1):k==3?vec2(-1,-1):k==4?vec2(1,1):vec2(-1,1); p=n+u*c.x+w*c.y; }
 float tp=sh==2u?1.:mix(1.,aHalf.w,p.y*.5+.5); vec3 l=p*H*vec3(tp,1,tp); vL=l; vH=H; vS=aS; vYaw=aPos.w;
 vec3 q=l; vec3 nn=n;
 if(sh==2u){float c=cos(aHalf.w),s=sin(aHalf.w);q=vec3(l.x*c-l.y*s,l.x*s+l.y*c,l.z);nn=vec3(n.x*c-n.y*s,n.x*s+n.y*c,n.z);}
 float c=cos(aPos.w),s=sin(aPos.w); q=vec3(q.x*c+q.z*s,q.y,-q.x*s+q.z*c); nn=vec3(nn.x*c+nn.z*s,nn.y,-nn.x*s+nn.z*c);
 vN=nn; vW=q+aPos.xyz; gl_Position=uVP*vec4(vW,1);
}
