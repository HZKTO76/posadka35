// Проверка ридера редактора на всех моделях и на заведомо битых записях.
#include <cassert>
#include <fstream>
#include <iostream>
#include <filesystem>
#include "../Source/PosadkaBake/Private/P35Mesh.h"
namespace fs=std::filesystem;
using namespace PosadkaBake;
int main(int argc,char** argv){
 assert(argc==2);
 uint64_t tris=0,verts=0,mats=0,files=0;
 uint32_t max_id=0;
 std::vector<FSection> ss;
 for(const auto& f:fs::directory_iterator(argv[1])){
  if(f.path().extension()!=".p35")continue;
  std::ifstream in(f.path(),std::ios::binary);
  std::vector<uint8_t> bytes(fs::file_size(f.path()));
  if(!in.read((char*)bytes.data(),bytes.size()))return 2;
  auto err=Parse(bytes,ss);
  if(err){std::cout<<f.path()<<" "<<err<<" "<<ss.size()<<"\n";return 3;}
  ++files;mats+=ss.size();
  for(auto& s:ss){tris+=s.NumIndices/3;verts+=s.NumVertices;max_id=std::max(max_id,s.Material);}
  if(files==1){
   assert(Parse(std::span<const uint8_t>(bytes).first(bytes.size()-1),ss));
   std::vector<uint8_t> bad=bytes;
   bad[0]=0; assert(Parse(bad,ss));bad=bytes;
   bad[4]=2; assert(Parse(bad,ss));bad=bytes;
   std::memset(bad.data()+16,0xff,4); assert(Parse(bad,ss));bad=bytes;
   std::memset(bad.data()+24,0xff,4); assert(Parse(bad,ss));bad=bytes;
   std::memset(bad.data()+36,0,12); assert(Parse(bad,ss));bad=bytes;
   std::memset(bad.data()+bad.size()-4,0xff,4); assert(Parse(bad,ss));bad=bytes;
   bad.push_back(4);assert(Parse(bad,ss));
  }
 }
 std::cout<<files<<" files "<<verts<<" vertices "<<tris<<" triangles "<<mats<<" sections max id "<<max_id<<"\n";
 return files>0?0:1;
}
