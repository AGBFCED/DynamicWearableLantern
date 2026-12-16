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
// The closed fixed ring and the hanging ring pass through each other in
// perpendicular planes. Centre separation falls between |R-r| and R+r;
// both loops still follow their prior waist / swing bones.
constexpr float RingR=1.02f, EyeR=.91f, RingZ=.66f, EyeZ=-.55f;
constexpr float RingWire=.174f, EyeWire=.183f;
constexpr float kPi=3.14159265358979f;
void tube(Art& a,const std::vector<Vector3>& path,float wire,bool closed,Vector3 plane){
 constexpr int sides=10;
 const int count=path.size();assert(count>=3);
 std::vector<std::array<Vector3,sides>> points(count), normals(count);
 for(int j=0;j<count;j++){
  auto direction=path[j==count-1?(closed?0:j):j+1]-path[j==0?(closed?count-1:j):j-1];
  direction.Normalize();
  auto ortho=direction.cross(plane);ortho.Normalize();
  auto bin=direction.cross(ortho);bin.Normalize();
  for(int i=0;i<sides;i++){
   const float th=2*kPi*i/sides;
   normals[j][i]=ortho*std::cos(th)+bin*std::sin(th);
   points[j][i]=path[j]+normals[j][i]*wire;
  }
 }
 for(int j=0;j<(closed?count:count-1);j++){
  const auto k=(j+1)%count;
  for(int i=0;i<sides;i++){
   const auto v=(i+1)%sides;
   quad(a,points[j][i],points[j][v],points[k][v],points[k][i],
          normals[j][i],normals[j][v],normals[k][v],normals[k][i]);
  }
 }
 if(!closed)for(int j:{0,count-1}){
  auto cap=(j?path[j]-path[j-1]:path[0]-path[1]);cap.Normalize();
  for(int i=0;i<sides;i++){
   const int v=(i+1)%sides;
   auto q=points[j][j?i:v],r=points[j][j?v:i];
   const auto u=static_cast<uint16_t>(a.p.size());
   for(auto x:{path[j],q,r}){a.p.push_back(x);a.n.push_back(cap);a.uv.emplace_back(x.x*.12f+x.y*.02f+.5f,x.z*.12f+.5f);}
   a.t.emplace_back(u,u+1,u+2);
  }
 }
}
void chamferCollar(Art& a,Vector3 c,float w,float length){
 // Short forged feet. Angled upper step sinks into the roof, so the yoke
 // has visible seats instead of a pin ending above the lid.
 const std::array<std::pair<float,float>,4> rings={{{0,w},{.13f,w},{length-.07f,w*.77f},{length,w*.69f}}};
 for(int k=0;k<12;k++)for(size_t q=1;q<rings.size();q++){
  const float t=k*kPi/6.f,u=(k+1)*kPi/6.f;
  auto at=[&](float th,const auto& row){return c+Vector3(row.second*std::cos(th),row.second*std::sin(th),row.first);};
  flat(a,at(t,rings[q-1]),at(u,rings[q-1]),at(u,rings[q]),at(t,rings[q]));
 }
}
Art fittedEyeAt(std::string material,float roof,float foot){
 Art a;a.material=material;a.metal=.80f;a.rough=.33f;
 std::vector<Vector3> loop;
 for(int k=0;k<44;k++){const float t=2*kPi*k/44;loop.emplace_back(0,EyeR*std::cos(t),EyeZ+EyeR*std::sin(t));}
 tube(a,loop,EyeWire,true,Vector3(1,0,0));
 // Add a second, perpendicular drop link rather than leaving a long
 // rigid stalk between the ring and the lid. Its low end closes into a
 // short riveted roof seat that is visually fixed to the lantern.
 constexpr float linkTop=-.87f;
 const float linkBottom=roof+.19f;
 const float rr=std::clamp(foot*.64f,.57f,.85f);
 const auto horizontal=Vector3(.895f,.446f,0);
 std::vector<Vector3> drop;drop.reserve(48);
 for(int k=0;k<48;k++){
  const float t=2*kPi*k/48;
  drop.push_back(horizontal*(rr*std::cos(t))+Vector3(0,0,
      (linkTop+linkBottom)*.5f+(linkTop-linkBottom)*.5f*std::sin(t)));
 }
 tube(a,drop,.145f,true,Vector3(-.446f,.895f,0));
 chamferCollar(a,Vector3(0,0,roof-.26f),std::clamp(foot*.73f,.54f,.99f),.62f);
 return a;
}
Art fittedEye(int family){
 const std::array<float,5> lid={1.35f,.85f,1.93f,.94f,1.04f};
 return fittedEyeAt(hardwareMat[family],crownArt[family]*shapeScale-artOrigin,lid[family]);
}
struct HookFit {
 static constexpr float angle=.3490658504f, reach=1.42f, rootHeight=1.43f;
 static Vector3 Point(Vector3 v){
  const float c=std::cos(angle),s=std::sin(angle);
  const float y=reach*v.y,z=v.z-rootHeight;
  return Vector3(v.x,c*y-s*z,rootHeight+s*y+c*z);
 }
};
Art fittedClip(int family,Vector3,bool fitted=true,bool inwardTip=false,bool deeper=false){
 Art a;a.material=beltMat[family];a.metal=.74f;a.rough=.38f;
 std::vector<Vector3> ring,overlap;
 for(int j=0;j<56;j++){
  float th=2*kPi*j/56;
  ring.emplace_back(RingR*std::cos(th),0,RingZ+RingR*std::sin(th));
 }
 tube(a,ring,RingWire,true,Vector3(0,1,0));
 // The thin partial second turn is visible on the outer upper half.
 for(int j=0;j<=23;j++){
  float th=.17f+j*2.24f/23;
  overlap.emplace_back((RingR+.022f)*std::cos(th),-.246f,RingZ+(RingR+.022f)*std::sin(th));
 }
 tube(a,overlap,.104f,false,Vector3(0,1,0));
 // Rounded loop, folded inward toward the belt. The slot-mounted anchor
 // is retained; no lantern substitute or loosely hanging visual object.
 std::vector<Vector3> leatherFold={{0,0,1.43f},{0,.13f,1.66f},{0,.46f,1.82f},{0,.97f,1.86f},
                                 {0,1.31f,1.74f},{0,1.51f,1.44f},{0,1.57f,.98f}};
 if(fitted)for(auto& p:leatherFold)p=HookFit::Point(p);
 if(inwardTip) {
  // Retain the first five bend points. Form a continuous curled return
  // whose distal end points into the belt, never away from the pelvis.
  leatherFold.resize(5);
  leatherFold.insert(leatherFold.end(),{{0,1.94f,2.18f},{0,2.08f,1.96f},
                                        {0,2.24f,1.88f},{0,2.54f,1.91f}});
  if(deeper){
   leatherFold.resize(6);
   leatherFold.insert(leatherFold.end(),{{0,2.33f,1.98f},{0,2.81f,1.72f},
                                         {0,3.4f,1.64f},{0,4.06f,1.62f}});
  }
  const auto terminal=leatherFold.back()-leatherFold[leatherFold.size()-2];
  assert(terminal.y>.28f && std::abs(terminal.z)<.05f);
 }
 tube(a,leatherFold,.22f,false,Vector3(1,0,0));
 
 if(!inwardTip)for(int k=0;k<18;k++){
  const float t=2*kPi*k/18,u=2*kPi*(k+1)/18;
  auto at=[&](float z,float aa,float rr){auto p=Vector3(std::cos(aa)*rr,1.55f+std::sin(aa)*rr,z);return fitted?HookFit::Point(p):p;};
  flat(a,at(.78f,t,.29f),at(.78f,u,.29f),at(1.10f,u,.25f),at(1.10f,t,.25f));
 }
 return a;
}
