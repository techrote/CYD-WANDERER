// Adapter-faithful cross-mode parity (host only). No physical or DMA claim.
// The adapter forces a full refresh before dither on mode/HUD changes.
#include "../roofed-rendering-lab-001/shared/workloads.hpp"
#include <array>
#include <fstream>
#include <iostream>
#include <thread>
#include <string>
using namespace rooflab;
using Raster=Cavern::Raster;
using Image=std::array<uint16_t,320*240>;
struct Split final:visions::ComputeExecutor{
 unsigned calls=0;
 void forRows(unsigned rows,Function f,void* context)override{
  ++calls;const unsigned half=rows/2;
  if(!half){f(context,0,rows);return;}
  std::thread worker([=]{f(context,half,rows);});f(context,0,half);worker.join();
 }
};
struct Poll{
 Session& s;std::thread::id owner=std::this_thread::get_id();unsigned calls=0;
 static void poll(void* p){
  auto& a=*static_cast<Poll*>(p);
  require(a.s.frameActive()&&std::this_thread::get_id()==a.owner,"service outside fence or owner");
  require(!a.s.reset()&&!a.s.pause(true),"frame mutation not fenced");++a.calls;
 }
};
struct Counts{unsigned steps,shapes,skips,edges,scan,service,jobs;};
static Counts capture(Session& s,Image& image,Raster raster,unsigned surface,bool cache,bool vertex,bool flat,unsigned quantum,int field,bool threaded,bool abort=false){
 s.portrait(Cavern::portraitRaster(raster));
 const auto state=s.game().stateHash();const auto scene=sceneHash(s.game()),save=saveHash(s.game());
 Cavern::Projection f;Split worker;Poll poll{s};
 require(s.beginBandedFrame(f,1.f,Poll::poll,&poll,flat,threaded?&worker:nullptr,vertex,cache,quantum,uint8_t(surface),field,raster),"mode begin rejected");
 const unsigned end=abort?8:240;
 for(unsigned y=0;y<end;y+=8){
  require(s.projectDisplayRowsThrough(int(y+8)),"mode strip incomplete");
  for(unsigned row=y;row<y+8;++row){
   // Fields select the 160x120 logical row, not the doubled LCD row.
   if(f.field_>=0&&unsigned(f.field_)!=((row/f.repeat_)&1u))continue;
   require(f.readyDisplayRow(row),"live row missing");
   s.renderRow(int(row),0,320,image.data()+row*320);
  }
  if(y&&Cavern::nativeRaster(raster)){
   require(!f.readyDisplayRow(y-1),"expired native strip visible");
   std::array<uint16_t,320> poison;poison.fill(0x3ac7);
   s.renderRow(y-1,0,320,poison.data());
   for(auto value:poison)require(value==0x3ac7,"retired row modified caller buffer");
  }
 }
 require(abort?!s.projectionComplete():s.projectionComplete(),"frame completion/abort mismatch");
 const auto& c=s.game();
 const Counts count{c.frameSteps(),c.shapeChecks(),c.emptySkipped(),c.edgeRays(),c.scanReused(),poll.calls,worker.calls};
 s.endFrame();
 require(!s.frameActive()&&c.stateHash()==state&&sceneHash(c)==scene&&saveHash(c)==save,"mode transition altered world/state/save");
 return count;
}
int main(int argc,char** argv){try{
 require(argc==3,"usage: mode-matrix <prefix> <adapter|direct>");
 const bool direct=std::string(argv[2])=="direct";
 require(direct||std::string(argv[2])=="adapter","invalid selector");
 std::ofstream rgb(std::string(argv[1])+".rgb",std::ios::binary),tsv(std::string(argv[1])+".tsv");
 require(rgb.good()&&tsv.good(),"output unavailable");
 tsv<<"case\tsequence\traster\tsurface\tcache\tvertex\tflat\tquantum\tfield\tthreaded\tabort\tsteps\tshapes\tskips\tedges\tscan\tservice\tjobs\tstate\tscene\tsave\n";
 auto population=cases(true);
 if(Cavern::CrystalRun){
  for(unsigned g:{1u,2u})for(float pitch:{-.6f,0.f,.6f}){
   Case c{};c.name="geometry"+std::to_string(g)+"-pitch"+std::to_string(pitch);
   c.geometry=g;c.range=128;c.view=6;c.cameraOverride=true;c.heading=.83f;c.pitch=pitch;c.hud=false;population.push_back(c);
  }
 }
 if(direct){
  population.clear();
  Case c{};c.name="direct-unsupported";c.view=0;c.geometry=Cavern::ShapeLab?3:0;c.range=Cavern::ShapeLab?128:Cavern::LongForest?96:48;
  c.cameraOverride=true;c.heading=.7f;c.pitch=0;population.push_back(c);
 }
 unsigned frames=0;
 for(unsigned index=0;index<population.size();++index){
  Session s;configure(s,population[index]);
  Image image{};unsigned sequence=0;
  auto take=[&](Raster raster,unsigned surface=Cavern::SurfaceReworked,bool cache=true,bool vertex=true,bool flat=false,unsigned quantum=4,int field=-1,bool threaded=false,bool abort=false){
   const auto c=capture(s,image,raster,surface,cache,vertex,flat,quantum,field,threaded,abort);
   rgb.write(reinterpret_cast<const char*>(image.data()),image.size()*sizeof(uint16_t));
   tsv<<index<<'\t'<<sequence++<<'\t'<<unsigned(raster)<<'\t'<<surface<<'\t'<<cache<<'\t'<<vertex<<'\t'<<flat<<'\t'<<quantum<<'\t'<<field<<'\t'<<threaded<<'\t'<<abort<<'\t'<<c.steps<<'\t'<<c.shapes<<'\t'<<c.skips<<'\t'<<c.edges<<'\t'<<c.scan<<'\t'<<c.service<<'\t'<<c.jobs<<'\t'<<s.game().stateHash()<<'\t'<<sceneHash(s.game())<<'\t'<<saveHash(s.game())<<'\n';++frames;
  };
  // Deliberately separate unsupported low-level Native->Noise without the
  // adapter's full refresh; do not turn it into a production admission gate.
  if(direct){take(Raster::Full);take(Raster::Native);take(Raster::Noise0);take(Raster::Noise1);continue;}
  take(Raster::Native);take(Raster::Native,Cavern::SurfaceReworked,true,true,false,8,-1,true);
  // Shape, shade, cache, flat and grid control routes retain exact output.
  take(Raster::Native,Cavern::SurfaceReworked,false);
  take(Raster::Native,Cavern::SurfaceReworked|Cavern::SurfaceMasks|Cavern::SurfaceLamps|Cavern::SurfaceAccent);
  take(Raster::Native,Cavern::SurfaceStrata|Cavern::SurfaceScanline);
  take(Raster::Native,Cavern::SurfaceNone,true,false,true);
  take(Raster::Native,Cavern::SurfaceNone,true,false,false);
  // Abort only after the synchronous joined row job has returned; the real
  // adapter also drains DMA. This test has no peripheral model.
  take(Raster::Native,Cavern::SurfaceReworked,true,true,false,4,-1,false,true);
  take(Raster::Full);take(Raster::Noise0);take(Raster::Noise1);
  take(Raster::Half);take(Raster::HalfEdges);
  take(Raster::Portrait);take(Raster::PortraitNoise0);take(Raster::PortraitNoise1);
  take(Raster::PortraitHalf);take(Raster::PortraitEdges);take(Raster::PortraitNative);
  take(Raster::Full);
  if(Cavern::CrystalRun){take(Raster::Full,Cavern::SurfaceReworked,true,true,false,4,0,true);take(Raster::Full,Cavern::SurfaceReworked,true,true,false,4,1,true);}
  // The original fixed-step controls and camera movement between fresh frames.
  for(unsigned tick=0;tick<23;++tick)s.step(scriptedInput(tick));
  take(Raster::Native);take(Raster::Full);
 }
 require(rgb.good()&&tsv.good(),"output write failure");
 std::cout<<"{\"frames\":"<<frames<<",\"host_only\":true,\"physical_run\":false,\"adapter_refresh_sequence\":"<<(direct?"false":"true")<<"}\n";
 return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
