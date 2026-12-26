out vec2 q; out vec3 col; out float al;
void main(){int id=gl_VertexID/6,v=gl_VertexID%6;vec2 u=vec2((v==1||v==2||v==4)?1.:0.,(v==2||v==4||v==5)?1.:0.);q=u;
 float R=id<5000?34.:90.;vec3 h=h33(vec3(float(id),float(id)*.37,7.));vec3 fall=vec3(3.,-46.-18.*h.x,2.);vec3 p=h*2.*R+fall*TIME;p=mod(p-cam.xyz+R,2.*R)-R+cam.xyz;
 vec3 rel=fall-camV.xyz*.85;float L=length(rel);vec3 d=rel/L;float ln=clamp(L*.019,.7,5.);vec3 s=normalize(cross(d,normalize(p-cam.xyz))+1e-5);float dist=length(p-cam.xyz);float w=max(.007,dist*.00085);
 p+=d*(u.y-.5)*ln+s*(u.x-.5)*2.*w;col=volL(p)*.75+vec3(.15,.20,.23)+FLASH*vec3(.6);col=min(col,vec3(1.6));al=.95*RAIN*smoothstep(R,R*.6,dist)*smoothstep(1.2,5.,dist)*(p.y>misc.y-40.?0.:1.);vec3 cq=p-(car.xyz-carF.xyz*1.5);if(dot(cq,cq)<9.)al*=.2;gl_Position=al>0.?VP*vec4(p,1):vec4(2,2,2,1);}
