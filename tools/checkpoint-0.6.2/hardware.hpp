// Local transform conventions: +X is the axle, pivot (0,0,0) is the
// existing HDT swing/anchor coincidence; the lantern hangs down -Z.
constexpr float AxleR=.225f, BoreR=.57f, EyeR=.82f, EyeHalf=.39f, EarInner=.865f;
constexpr float shapeScale=7.65f, artOrigin=2.45f*shapeScale+2.f;
constexpr std::array<float,5> crownArt={2.22f,2.30f,2.11f,2.18f,2.33f};
const std::array<std::string,5> hardwareMat={"Wornredcopper","Elvenelectrum","TarnishedDwemerbrass","Silverfiligree","TarnishedDwemerbrass"};
const std::array<std::string,5> beltMat={"Obsidianfinishediron","Elvenelectrum","TarnishedDwemerbrass","Silverfiligree","TarnishedDwemerbrass"};
void quad(Art& a,Vector3 p,Vector3 q,Vector3 r,Vector3 t,
            Vector3 np,Vector3 nq,Vector3 nr,Vector3 nt){
 const auto j=static_cast<uint16_t>(a.p.size());assert(j<65531);
 a.p.insert(a.p.end(),{p,q,r,t});a.n.insert(a.n.end(),{np,nq,nr,nt});
 const auto n=(np+nq+nr+nt)*.25f;
 const int ax=std::abs(n.x)>std::abs(n.y)?(std::abs(n.x)>std::abs(n.z)?0:2):(std::abs(n.y)>std::abs(n.z)?1:2);
 for(auto v:{p,q,r,t})a.uv.emplace_back((ax==0?v.y:v.x)*.12f+.5f,(ax==2?v.y:v.z)*.12f+.5f);
 a.t.emplace_back(j,j+1,j+2);a.t.emplace_back(j,j+2,j+3);
}
void flat(Art& a,Vector3 p,Vector3 q,Vector3 r,Vector3 t){
 auto n=(q-p).cross(r-p);n.Normalize();quad(a,p,q,r,t,n,n,n,n);
}
void ringWall(Art& a,float x0,float x1,float r0,float r1,bool inner){ // tapered rings about +X
 constexpr float pi=3.14159265358979f;
 for(int k=0;k<24;k++){
  const float u=k*pi/12,v=(k+1)*pi/12;
  const Vector3 nu(0,std::cos(u),std::sin(u)),nv(0,std::cos(v),std::sin(v));
  const Vector3 p=Vector3(x0,0,0)+nu*r0,q=Vector3(x0,0,0)+nv*r0;
  const Vector3 r=Vector3(x1,0,0)+nv*r1,t=Vector3(x1,0,0)+nu*r1;
  // The winding and smooth normals agree in the axle cross section.
  if(!inner)quad(a,p,q,r,t,nu,nv,nv,nu);
  else quad(a,p,t,r,q,nu*(-1.f),nu*(-1.f),nv*(-1.f),nv*(-1.f));
 }
}
void ringCap(Art& a,float x,float outer,float inner,bool positive){
 const float pi=3.14159265358979f;
 for(int k=0;k<24;k++){
  const float u=k*pi/12,v=(k+1)*pi/12;
  const Vector3 n(x,0,0);
  const auto p=n+Vector3(0,std::cos(u),std::sin(u))*outer,q=n+Vector3(0,std::cos(v),std::sin(v))*outer;
  const float safe=std::max(.001f,inner);
  const auto r=n+Vector3(0,std::cos(v),std::sin(v))*safe,t=n+Vector3(0,std::cos(u),std::sin(u))*safe;
  if(positive)flat(a,p,q,r,t);else flat(a,p,t,r,q);
 }
}
void roundBar(Art& a,float x0,float x1,float r){
 ringWall(a,x0,x1,r,r,false);ringCap(a,x0,r,0,false);ringCap(a,x1,r,0,true);
}
void uprightStem(Art& a,const std::vector<std::array<float,2>>& zr){
 const float pi=3.14159265358979f;
 for(size_t j=1;j<zr.size();j++)
 for(int k=0;k<24;k++){
  const float pa=k*pi/12,pb=(k+1)*pi/12;
  const Vector3 a0(std::cos(pa),std::sin(pa),0),a1(std::cos(pb),std::sin(pb),0);
  const float dz=zr[j][0]-zr[j-1][0], dr=zr[j][1]-zr[j-1][1];assert(dz>0);
  auto na=a0*dz+Vector3(0,0,-dr),nb=a1*dz+Vector3(0,0,-dr);na.Normalize();nb.Normalize();
  const auto p=Vector3(0,0,zr[j-1][0])+a0*zr[j-1][1],q=Vector3(0,0,zr[j-1][0])+a1*zr[j-1][1];
  const auto r=Vector3(0,0,zr[j][0])+a1*zr[j][1],t=Vector3(0,0,zr[j][0])+a0*zr[j][1];
  quad(a,p,q,r,t,na,nb,nb,na);
 }
}
Art fittedEyeAt(std::string material,float z,float w){
 Art a;a.material=material;a.metal=.80f;a.rough=.33f;
 ringWall(a,-EyeHalf,EyeHalf,EyeR,EyeR,false);
 ringWall(a,-EyeHalf,EyeHalf,BoreR,BoreR,true);
 ringCap(a,-EyeHalf,EyeR,BoreR,false);ringCap(a,EyeHalf,EyeR,BoreR,true);
 const float shaft=std::max(.43f,w*.48f);
 uprightStem(a,{{z-.30f,w*.88f},{z-.09f,w},{z+.19f,w},{z+.36f,w*.88f},
                {z+.53f,w*.88f},{z+.70f,shaft*1.12f},{z+.88f,shaft*1.12f},
                {-1.18f,shaft},{-.99f,shaft*1.06f},{-.825f,.48f},{-.665f,.50f}});
 return a;
}
Art fittedEye(int family){const std::array<float,5> seat={.80f,.52f,1.13f,.67f,.70f};return fittedEyeAt(hardwareMat[family],crownArt[family]*shapeScale-artOrigin,seat[family]);}
// Low-profile forged clevis. Use the verified iron plate's belt-side
// depth but no longer copy its long upright bar into the new lanterns.
Art fittedClip(int family,Vector3 toward){
 Art a;a.material=beltMat[family];a.metal=.72f;a.rough=.38f;
 roundBar(a,-1.28f,1.28f,AxleR);
 roundBar(a,-1.275f,-1.12f,.32f);roundBar(a,1.12f,1.275f,.32f);
 roundBar(a,-1.12f,-EarInner,.855f);roundBar(a,EarInner,1.12f,.855f);
 toward.z=0;toward.Normalize();
 const auto side=Vector3(-toward.y,toward.x,0);
 auto plate=[&](Vector3 center,float hu,float hv,float z0,float z1){
  auto p=center+toward*hu+side*hv,q=center-toward*hu+side*hv,r=center-toward*hu-side*hv,t=center+toward*hu-side*hv;
  p.z=q.z=r.z=t.z=z0;auto a1=p,b1=q,c1=r,d1=t;a1.z=b1.z=c1.z=d1.z=z1;
  flat(a,p,t,r,q);flat(a,a1,b1,c1,d1);flat(a,p,q,b1,a1);flat(a,q,r,c1,b1);flat(a,r,t,d1,c1);flat(a,t,p,a1,d1);
 };
 // Back plate runs along the belt. It ends inward of the eye bore.
 plate(toward*1.58f,.25f,1.06f,-.67f,.65f);
 // Straps join the plate to both outer ears. Never bridge the eye.
 for(float xi:{-1.02f,1.02f}){
  Vector3 start(xi,0,0),end=toward*1.53f+side*(xi*.76f);
  const auto d=end-start;
  Vector3 n(-d.y,d.x,0);n.Normalize();
  if(d.length()<.01f)continue;
  const auto p=start+n*.12f,q=end+n*.17f,r=end-n*.17f,t=start-n*.12f;
  auto l=[](Vector3 v){v.z=-.43f;return v;};
  auto h=[](Vector3 v){v.z=.43f;return v;};
  flat(a,l(p),l(q),l(r),l(t));flat(a,h(p),h(t),h(r),h(q));
  flat(a,l(q),l(p),h(p),h(q));flat(a,l(r),l(q),h(q),h(r));
  flat(a,l(t),l(r),h(r),h(t));flat(a,l(p),l(t),h(t),h(p));
 }
 return a;
}
