layout(binding=8) uniform sampler3D uVol;
vec3 volL(vec3 p){vec3 q=(p-volMin.xyz)/volSize.xyz;if(any(lessThan(q,vec3(0)))||any(greaterThan(q,vec3(1))))return vec3(0);vec4 c=texture(uVol,q);return c.rgb*c.a*c.a*8.;}
