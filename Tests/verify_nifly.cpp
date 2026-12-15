#include "NifFile.hpp"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
#include <cassert>
using namespace nifly;
int main(int argc,char** argv){
 if(argc!=3)return 64;
 NifFile src(argv[1]), out(argv[2]);
 assert(src.IsValid()&&out.IsValid()&&src.GetRootNode()&&out.GetRootNode());
 const auto before=src.GetShapes(), after=out.GetShapes();
 assert(before.size()==after.size());
 unsigned dynamic=0, anchor=0, flame=0;
 for(size_t i=0;i<before.size();++i){
   auto* a=before[i];auto* b=after[i];
   assert(a->name.get()==b->name.get());
   std::vector<std::string> boneOld,boneNew;
   assert(src.GetShapeBoneList(a,boneOld)==1);
   assert(out.GetShapeBoneList(b,boneNew)==1);
   const auto& bone=boneNew.at(0);
   if(bone.find("Swing")!=std::string::npos){
     ++dynamic;
     if(b->name.get().find("FlameVisual")!=std::string::npos)++flame;
   }else if(bone.find("Anchor")!=std::string::npos)++anchor;
   else assert(bone==boneOld.at(0));
   std::vector<Vector3> x,y;
   assert(src.GetVertsForShape(a,x)&&out.GetVertsForShape(b,y)&&x.size()==y.size());
   assert(std::equal(x.begin(),x.end(),y.begin(),[](auto v,auto w){return v.x==w.x&&v.y==w.y&&v.z==w.z;}));
 }
 assert(dynamic>0&&anchor>0);
 assert(flame==(std::string(argv[2]).find("_OFF")==std::string::npos?1u:0u));
 std::cout<<std::filesystem::path(argv[2]).filename()<<": Nifly parsed "<<after.size()<<" unchanged vertex meshes; "<<anchor<<" anchor, "<<dynamic<<" swing, "<<flame<<" flame\n";
}
