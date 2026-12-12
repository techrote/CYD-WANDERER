// Host-only inspection: compile with -fno-access-control. Firmware never does.
#include "cavern.hpp"
#include <array>
#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
using tangents::cavern::Cavern;
using Clock=std::chrono::steady_clock;
static std::vector<uint16_t> render(Cavern& c,bool mesh,Cavern::MeshStats& stats){
 std::vector<uint16_t> pixels(320*240);Cavern::Projection p;
 c.startProjection(p,1,nullptr,nullptr,false,nullptr,true,true,8,Cavern::SurfaceReworked,-1,Cavern::Raster::Native);
 if(!mesh)p.mesh_=false;
 for(unsigned y=0;y<240;y+=8){c.projectThrough(p,y+8);for(unsigned row=y;row<y+8;++row)c.renderRow(row,0,320,pixels.data()+row*320);}
 stats=c.meshStats();return pixels;
}
static void ppm(const std::string& path,const std::vector<uint16_t>& p){std::ofstream o(path,std::ios::binary);o<<"P6\n320 240\n255\n";for(auto v:p){const uint8_t rgb[]={uint8_t((v>>11)*255/31),uint8_t(((v>>5)&63)*255/63),uint8_t((v&31)*255/31)};o.write(reinterpret_cast<const char*>(rgb),3);}}
int main(int argc,char**argv){const std::string out=argc>1?argv[1]:"/tmp/roofed";Cavern c;for(unsigned v:{0u,6u})for(unsigned g:{0u,3u}){c.reset();c.forestView(v);c.geometryMode(g);c.drawDistance(128);Cavern::MeshStats a,b;auto t=Clock::now();auto ref=render(c,false,a);auto t1=Clock::now();auto test=render(c,true,b);auto t2=Clock::now();unsigned diff=0;std::vector<uint16_t>d(ref.size());for(unsigned i=0;i<ref.size();++i){diff+=ref[i]!=test[i];d[i]=ref[i]!=test[i]?0xf800:0;}const auto stem=out+"-v"+std::to_string(v)+"-g"+std::to_string(g);ppm(stem+"-ref.ppm",ref);ppm(stem+"-mesh.ppm",test);ppm(stem+"-diff.ppm",d);std::cout<<"view="<<v<<" geo="<<g<<" pixels="<<diff<<" ref_us="<<std::chrono::duration<double,std::micro>(t1-t).count()<<" mesh_us="<<std::chrono::duration<double,std::micro>(t2-t1).count()<<" faces="<<b.faces<<" visible="<<b.visibleFaces<<" tri="<<b.triangles<<" fragments="<<b.fragments<<" shaded="<<b.shaded<<" build="<<a.buildUs<<" clip="<<b.clipUs<<" raster="<<b.rasterUs<<" shade="<<b.shadeUs<<" fallback="<<b.fallback<<" bytes="<<sizeof(Cavern)<<'\n';}}
