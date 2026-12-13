#pragma once
#include "../common/contracts.hpp"
#include "visions/compute.h"
#include <cstddef>
#include <cstdint>
#include "field_rows.hpp"
#if (defined(CAVERN_LAB_BIT_DDA) || defined(CAVERN_LAB_EVENT_DDA)) && (defined(CAVERN_LAB_BIT_DDA) && defined(CAVERN_LAB_EVENT_DDA) || defined(CAVERN_LAB_FIXED_DDA) || defined(CAVERN_LAB_MIXED_DDA) || defined(CAVERN_LAB_LEAN_COST) || defined(CAVERN_LAB_COST) || defined(CAVERN_LAB_SHARED_Y) || defined(CAVERN_LAB_GROUPED_PREFIX) || defined(CAVERN_LAB_BIN_PREFIX))
#error Isolate exact integer suffix experiments
#endif
#if defined(CAVERN_LAB_FAST_Y) && !defined(CAVERN_LAB_SHARED_Y)
#error Fast Y is a prefix-only refinement of shared Y
#endif
#if (defined(CAVERN_LAB_FIXED_DDA) || defined(CAVERN_LAB_LEAN_COST)) && (defined(CAVERN_LAB_BIN_PREFIX) || defined(CAVERN_LAB_ROW_BASE) || defined(CAVERN_LAB_CORNER_STRIDE) || defined(CAVERN_LAB_FOG_SHORTCUT) || defined(CAVERN_LAB_FADE_BYPASS))
#error Keep diagnostics and approximate DDA isolated
#endif
#if defined(CAVERN_LAB_LEAN_COST)
#include "ray_lean_cost_lab.hpp"
#if defined(CAVERN_LAB_COST) || defined(CAVERN_LAB_FIXED_DDA) || defined(CAVERN_LAB_MIXED_DDA) || defined(CAVERN_LAB_SHARED_Y) || defined(CAVERN_LAB_GROUPED_PREFIX) || defined(CAVERN_LAB_AXIS_SHADE) || defined(CAVERN_LAB_MATERIAL_LUT) || defined(CAVERN_LAB_XZ_CACHE) || defined(CAVERN_LAB_NATIVE_U_TABLE)
#error Lean profiler must be measured independently of other experiments
#endif
#endif
#if defined(CAVERN_LAB_SHARED_Y) || defined(CAVERN_LAB_GROUPED_PREFIX) || defined(CAVERN_LAB_FIXED_DDA) || defined(CAVERN_LAB_MIXED_DDA) || defined(CAVERN_LAB_BIN_PREFIX) || defined(CAVERN_LAB_BIT_DDA) || defined(CAVERN_LAB_EVENT_DDA)
#include "ray_traversal_lab.hpp"
#if defined(CAVERN_LAB_FIXED_DDA) && (defined(CAVERN_LAB_MIXED_DDA) || defined(CAVERN_LAB_SHARED_Y) || defined(CAVERN_LAB_GROUPED_PREFIX) || defined(CAVERN_LAB_XZ_CACHE) || defined(CAVERN_LAB_NATIVE_U_TABLE) || defined(CAVERN_LAB_AXIS_SHADE) || defined(CAVERN_LAB_MATERIAL_LUT) || defined(CAVERN_LAB_COST))
#error Approximate fixed-point traversal is an isolated experimental backend
#endif
#endif
#if defined(CAVERN_LAB_COST)
#include "ray_cost_lab.hpp"
#if defined(CAVERN_LAB_XZ_CACHE) || defined(CAVERN_LAB_NATIVE_U_TABLE)
#error Lab cost attribution must be independently compiled
#endif
#endif
#if defined(CAVERN_LAB_XZ_CACHE) || defined(CAVERN_LAB_NATIVE_U_TABLE)
#include "ray_setup_lab.hpp"
#endif
namespace tangents::cavern {
class Cavern {
 struct RayOrigin {int cell[3];float low[3],high[3];uint8_t material;
#if defined(CAVERN_EMPTY_BRICKS)
  int emptyLow[3]{},emptyHigh[3]{};bool emptyCertified=false;
#endif
 };
public:
#if defined(CAVERN_NIGHT_FOREST)
 static constexpr bool NightForest=true;
#else
 static constexpr bool NightForest=false;
#endif
#if defined(CAVERN_NIGHTWOOD_LONG)
 static constexpr bool LongForest=true;
#else
 static constexpr bool LongForest=false;
#endif
 static_assert(!LongForest||NightForest,"Long forest must be a Nightwood target");
#if defined(CAVERN_SHAPE_LAB)
 static constexpr bool ShapeLab=true;
 using RayCell=int16_t;
#else
 static constexpr bool ShapeLab=false;
 using RayCell=int8_t;
#endif
#if defined(CAVERN_CRYSTAL_RUN)
 static constexpr bool CrystalRun=true;
#else
 static constexpr bool CrystalRun=false;
#endif
#if defined(CAVERN_LAB_NATIVE)
 // Lab-only exposure of the existing full native strip path for Nightwood and
 // Roofed Atlas comparisons. Ordinary targets retain their original raster.
 static constexpr bool LabNative=true;
#else
 static constexpr bool LabNative=false;
#endif
 static_assert(!CrystalRun||ShapeLab,"Crystal Run uses the isolated shaped-volume target");
 static constexpr float MaxCruise=CrystalRun?12.f:3.f;
 static_assert(!ShapeLab||LongForest,"Use the isolated Longwood shape target");
 static constexpr int SizeX=ShapeLab?144:LongForest?112:32,SizeZ=ShapeLab?28:32,SizeY=12;
 static constexpr unsigned MaxSteps=ShapeLab?224:LongForest?192:96;
 static constexpr int RenderWidth=160,RenderHeight=120;
 static constexpr size_t WorldBytes=LongForest?SizeX*SizeZ:SizeX*SizeZ*SizeY/2,ImageBytes=RenderWidth*RenderHeight,SaveBytes=64;
 enum Surface : uint8_t { SurfaceNone=0, SurfaceMasks=1, SurfaceLamps=2, SurfaceAccent=4, SurfaceStrata=8, SurfaceScanline=16, SurfaceReworked=32 };
 struct Pose {float x=4.5f,z=4.5f,feet=1,heading=1.57079632679f,pitch=0,speed=0;};
 struct RayHit {bool hit=false;uint8_t material=0,axis=0,steps=0;RayCell x=0,y=0,z=0;float distance=0;bool diagonal=false,triangulated=false;
#if defined(CAVERN_EMPTY_BRICKS)
  uint8_t emptySkipped=0;
#endif
 };
 static constexpr unsigned RangeCount=ShapeLab?8:LongForest?7:5;
 static unsigned rangePreset(unsigned);
 bool geometryMode(unsigned);
 unsigned geometryMode()const{return geometryMode_;}
 unsigned lastGeometryMode()const{return lastGeometryMode_;}
 uint32_t shapeChecks()const{return shapeChecks_;}
 unsigned drawDistance()const{return drawDistance_;}
 unsigned lastDrawDistance()const{return lastDrawDistance_;}
 void drawDistance(unsigned);
 bool forestView(unsigned);
#if defined(CAVERN_ATLAS_FAST)
 void atlasFast(bool value){atlasFast_=value;}
 bool atlasFast()const{return atlasFast_;}
#endif
 void reset();void tick(const Input&);void cancelInput();
 void portraitLook(float pitch){if(std::isfinite(pitch))state_.pitch=previous_.pitch=clamp(pitch,-.6f,.6f);}
 // Optional acquisition-only service after every four completed internal rows.
 // No render/simulation state may be mutated by the callback. Session fences
 // production mutation for the whole prepare/present lifetime.
 // Caller-owned lifetime, under Session's mutation fence. Only the cursor
 // changes after startProjection; one frame's camera and settings are frozen.
 enum class Raster:uint8_t {Full,Noise0,Noise1,Half,Native,HalfEdges,Portrait,PortraitHalf,PortraitNative,PortraitEdges,PortraitNoise0,PortraitNoise1,AtlasFixedHalf,AtlasFixedThird,AtlasFixedQuarter,AtlasLandscapeHalf,AtlasLandscapeThird,AtlasLandscapeQuarter};
 #if defined(CAVERN_PORTRAIT_DEMO)
 static constexpr bool PortraitDemo=true;
#if defined(CAVERN_ATLAS_FULLSCREEN)
 static constexpr unsigned PortraitView=320;
#elif defined(CAVERN_ATLAS_VIEW180)
 static constexpr unsigned PortraitView=180;
#else
 static constexpr unsigned PortraitView=200;
#endif
#else
 static constexpr bool PortraitDemo=false;
 static constexpr unsigned PortraitView=160;
#endif
 static constexpr unsigned PortraitPanel=Width-PortraitView;
 static constexpr bool atlasFixed(Raster r){return r>=Raster::AtlasFixedHalf&&r<=Raster::AtlasFixedQuarter;}
 static constexpr bool atlasLandscape(Raster r){return r>=Raster::AtlasLandscapeHalf&&r<=Raster::AtlasLandscapeQuarter;}
 static constexpr unsigned atlasDivisor(Raster r){return r==Raster::AtlasFixedQuarter||r==Raster::AtlasLandscapeQuarter?4u:r==Raster::AtlasFixedThird||r==Raster::AtlasLandscapeThird?3u:2u;}
 static constexpr Raster atlasOrientation(Raster r,bool portrait){
  if(portrait)return r;
  switch(r){
  case Raster::PortraitNative:return Raster::Native;
  case Raster::AtlasFixedHalf:return Raster::AtlasLandscapeHalf;
  case Raster::AtlasFixedThird:return Raster::AtlasLandscapeThird;
  case Raster::AtlasFixedQuarter:return Raster::AtlasLandscapeQuarter;
  default:return r;
  }
 }
 static constexpr unsigned scaledAxis(unsigned n,unsigned d){return (n+d-1u)/d;}
 // Sample the exact center of each destination block, including a short final block.
 static constexpr float atlasSample(unsigned sample,unsigned extent,unsigned step){
  const auto start=sample*step;
  return (float(start)+float(extent-start<step?extent-start:step)*.5f-float(extent)*.5f)/220.f;
 }
 unsigned portraitView()const{
#if defined(CAVERN_ATLAS_VIEWPORTS)
  return portraitView_;
#else
  return PortraitView;
#endif
 }
#if defined(CAVERN_ATLAS_VIEWPORTS)
 bool portraitView(unsigned view){
  if(view!=180&&view!=160&&view!=120)return false;
  portraitView_=view;return true;
 }
#endif
 static constexpr bool portraitRaster(Raster r){return r>=Raster::Portrait&&r<=Raster::AtlasFixedQuarter;}
 static constexpr bool nativeRaster(Raster r){return r==Raster::Native||r==Raster::PortraitNative;}
 static constexpr bool halfRaster(Raster r){return r==Raster::Half||r==Raster::HalfEdges||r==Raster::PortraitHalf||r==Raster::PortraitEdges;}
 static constexpr bool edgeRaster(Raster r){return r==Raster::HalfEdges||r==Raster::PortraitEdges;}
 static constexpr bool noiseRaster(Raster r){return r==Raster::Noise0||r==Raster::Noise1||r==Raster::PortraitNoise0||r==Raster::PortraitNoise1;}
 static constexpr bool retainNoise(unsigned x,unsigned y,bool phase){
  // Skip one in each group of four. Phases use disjoint positions.
  return x%4==((noiseColumn(x/4,y,false)&1u)^((y+(x/4))&1u))+(phase?2u:0u);
 }
 static constexpr unsigned NativeStripRows=8;
 static constexpr unsigned EdgeBudget=8*Height;
 static constexpr unsigned EdgeWitnessRows=16,HalfBytes=
#if defined(CAVERN_ATLAS_VIEW180)
   10800,
#else
   160*60,
#endif
 EdgeWitnessBase=HalfBytes,EdgeColorBase=EdgeWitnessBase+EdgeWitnessRows*160*2;
 static_assert(EdgeColorBase+NativeStripRows*Width<=ImageBytes,"edge workspace reuses the inactive half of the indexed image");
 static constexpr unsigned noiseColumn(unsigned pair,unsigned y,bool complement){
  constexpr uint32_t masks[]={0xb84ab24du,0x4d36c993u,0xaa96966au,0x695539c6u,0xd24db172u,0x35a69c69u,0x9a6c4d26u,0x65b193a5u};
  return pair*2+(((masks[y&7]>>((pair+13*(y>>3))&31))&1u)^unsigned(complement));
 }
 class Projection {
  friend class Cavern;
  const Cavern* owner_=nullptr;
  RayOrigin origin_{};
  float x_=0,eye_=0,z_=0,sh_=0,ch_=0,sp_=0,cp_=0;
  unsigned next_=0,quantum_=4,edgeNext_=0;
  int field_=-1;
  Raster raster_=Raster::Full;
  unsigned width_=RenderWidth,height_=RenderHeight,repeat_=2;
  float focalY_=110.f;
  bool valid_=false,flat_=false,vertexLight_=false,cache_=true;
#if defined(CAVERN_LAB_XZ_CACHE)
  bool xzCached_=false;
#endif
  uint8_t surface_=SurfaceNone, limit_=48, geometry_=0;
  void (*service_)(void*)=nullptr;
  void* context_=nullptr;
  visions::ComputeExecutor* compute_=nullptr;
 public:
  unsigned readyRows()const{return next_;}
  unsigned throughDisplay(unsigned end)const{
   const auto rows=(end+repeat_-1)/repeat_;
   return edgeRaster(raster_)?(rows<height_?rows+1:height_):rows;
  }
  bool displayComplete()const{return next_==height_&&(!edgeRaster(raster_)||edgeNext_==Height);}
  unsigned height()const{return height_;}
  bool readyDisplayRow(unsigned y)const{
   const unsigned row=y/repeat_;
   return row<next_&&(field_<0||fieldSelects(field_,row))&&
      (!nativeRaster(raster_)||next_-row<=NativeStripRows)&&
      (!edgeRaster(raster_)||(y<edgeNext_&&edgeNext_-y<=NativeStripRows));
  }
 };
 void startProjection(Projection&,float,void (*)(void*),void*,bool,visions::ComputeExecutor*,bool,bool,unsigned,uint8_t surface=SurfaceNone,int field=-1,Raster raster=Raster::Full);
 void projectThrough(Projection&,unsigned internalEnd);
 bool refineEdges(Projection&,unsigned displayEnd);
 unsigned edgeRays()const{return edgeRays_;}
 void prepare(float alpha,void (*service)(void*)=nullptr,void* context=nullptr,bool flatFaces=false,visions::ComputeExecutor* compute=nullptr,bool vertexLight=false,bool cornerCache=true,unsigned jobRows=4,uint8_t surface=SurfaceNone);
 void renderRow(int y,int x,int count,uint16_t*)const;
 uint8_t material(int x,int y,int z)const;
 bool traversable(float x,float feet,float z,bool requireSupport=true)const;
 RayHit ray(float x,float y,float z,float dx,float dy,float dz)const;
 Status status()const;const Pose& pose()const{return state_;}
 uint8_t restored()const{return restored_;}uint8_t discoveries()const{return discoveries_;}
 bool climbing()const{return climbDirection_==1||climbDirection_==-1;}
 int suspendedClimbDirection()const{return climbDirection_==2?1:climbDirection_==-2?-1:0;}
 float cruiseSpeed()const{return cruise_;}
 void cruiseSpeed(float);uint32_t stateHash()const;uint32_t revision()const{return revision_;}
#if defined(CAVERN_EMPTY_BRICKS)
 uint32_t emptySkipped()const{return emptySkipped_;}
 uint32_t emptyBoxChecks()const{return emptyBoxChecks_;}
 uint32_t emptyBoxCells()const{return emptyBoxCells_;}
#else
 constexpr uint32_t emptySkipped()const{return 0;}
 constexpr uint32_t emptyBoxChecks()const{return 0;}
 constexpr uint32_t emptyBoxCells()const{return 0;}
#endif
#if defined(CAVERN_LAB_COST)
 const raylab::Cost& labCost()const{return labCost_;}
#endif
#if defined(CAVERN_LAB_LEAN_COST)
 const raylab::LeanTotals& leanCost()const{return leanCost_;}
#endif
 uint32_t frameSteps()const{return frameSteps_;}uint32_t scanReused()const{return scanReused_;}uint8_t maxRaySteps()const{return maxRaySteps_;}
 bool exportProgress(uint8_t*,size_t)const;bool importProgress(const uint8_t*,size_t);
private:
 struct RayY {float delta,next;int step;float dy;
#if defined(CAVERN_LAB_SHARED_Y)
  float events[SizeY+1]{};bool prepared=false;
#if defined(CAVERN_LAB_FAST_Y)
  float prefixBound=0;bool boundPrepared=false;
#endif
#endif
 };
#if defined(CAVERN_LAB_SHARED_Y)
 static void prepareLabY(RayY& row,const RayOrigin* origin=nullptr){
  row.events[0]=row.next;
  for(unsigned i=1;i<=SizeY;++i)row.events[i]=row.events[i-1]+row.delta;
  row.prepared=true;
#if defined(CAVERN_LAB_FAST_Y) && defined(CAVERN_EMPTY_BRICKS)
  if(origin&&origin->emptyCertified){
   const unsigned n=unsigned(row.step>0?origin->emptyHigh[1]-origin->cell[1]+1:origin->cell[1]-origin->emptyLow[1]+1);
   row.prefixBound=row.next+float(n-1)*row.delta;row.boundPrepared=true;
  }
#else
  (void)origin;
#endif
 }
#endif
#if defined(CAVERN_PORTRAIT_DEMO)
 struct PortraitAxis {RayY vertical;float forward;};
 struct PortraitCache {PortraitAxis axes[PortraitView];};
 static constexpr unsigned PortraitCacheOffset=NativeStripRows*PortraitView;
#if defined(CAVERN_ATLAS_FULLSCREEN)
 static constexpr size_t AtlasImageBytes=PortraitCacheOffset+sizeof(PortraitCache);
 static_assert(AtlasImageBytes>=ImageBytes,"Fullscreen native scratch aliases the fixed raster buffer only between frames");
#else
 static_assert(PortraitCacheOffset+sizeof(PortraitCache)<=ImageBytes,"Native portrait cache fits unused indexed buffer");
#endif
 static_assert(PortraitCacheOffset%alignof(PortraitCache)==0,"Aligned portrait cache");
#endif
 struct ScanSpan { RayHit face{}; uint8_t axisCrossings=0; };
 uint8_t columnMaterial(unsigned,int)const;
 bool certifyScanSpan(const RayOrigin&,const RayY&,float,float,float,float,float,ScanSpan&)const;
 RayHit rayPrepared(const RayOrigin&,const RayY&,float,float,float,unsigned,unsigned&
#if defined(CAVERN_LAB_XZ_CACHE)
 ,const raylab::XZ* = nullptr
#endif
#if defined(CAVERN_LAB_COST)
 ,raylab::Cost* = nullptr
#endif
#if defined(CAVERN_LAB_LEAN_COST) && CAVERN_LAB_LEAN_COST>=1 && CAVERN_LAB_LEAN_COST<=4
 ,raylab::LeanRow* = nullptr
#endif
 )const;
#if defined(CAVERN_LAB_XZ_CACHE)
 raylab::XZ readLabXZ(unsigned px)const;
 static constexpr unsigned LabXZOffset=NativeStripRows*Width;
 static_assert(LabXZOffset+Width*sizeof(raylab::XZ)<=ImageBytes,"native-only scratch must fit inactive indexed-image bytes");
 static_assert(sizeof(raylab::XZ)==24,"unexpected XZ record layout");
#endif
 bool shapedCell(int,int,int,uint8_t)const;
 bool shapedRay(RayHit&,const int*,uint8_t,float,float,float,float,float,float,float,float,unsigned,unsigned&)const;
 RayHit rayLimited(float,float,float,float,float,float,float)const;
 // One bit per corner, generated from current packed geometry only before
 // an opt-in lighting frame; frozen for both projection lanes thereafter.
 static constexpr int CornerX=SizeX+1,CornerY=SizeY+1,CornerZ=SizeZ+1;
 static constexpr size_t OcclusionBytes=LongForest?1:(CornerX*CornerY*CornerZ+7)/8;
 uint8_t cornerOcclusion_[OcclusionBytes]{};bool cornerOcclusionDirty_=true;
#if defined(CAVERN_ATLAS_FAST)
 static_assert(PortraitDemo && !NightForest && SizeX==32 && SizeZ==32 && SizeY==12,"scoped Atlas renderer");
 bool atlasFast_=true;
 alignas(4) uint8_t byteCells_[SizeX*SizeY*SizeZ]{};
 alignas(4) int16_t atlasLight_[CornerX*CornerY*CornerZ]{};
 RayHit rayAtlasScalar(const RayOrigin&,const RayY&,float,float,float,const raylab::XZ*)const;
 template<unsigned Axis> uint8_t shadeAtlas(const RayHit&,float,float,float,float,float,float)const;
#endif
 void bakeOcclusion();
 int cornerOcclusion(const int (&p)[3])const;
 uint8_t shadeSurfaceVertexLit(const RayHit&,float,float,float,float,float,float,bool,uint8_t)const;
 uint16_t occupied_[LongForest?SizeX*SizeZ:1]{};
 unsigned edgeRays_=0;
 Raster imageRaster_=Raster::Full;
#if defined(CAVERN_ATLAS_VIEWPORTS)
 unsigned portraitView_=PortraitView;
#endif
 alignas(float) uint8_t cells_[WorldBytes]{};
#if defined(CAVERN_ATLAS_FULLSCREEN)
 alignas(float) uint8_t image_[AtlasImageBytes]{};
#else
 alignas(float) uint8_t image_[ImageBytes]{};
#endif
 uint16_t palette_[256]{},accentPalette_[256]{};
 bool accentFrame_=false;uint8_t drawDistance_=48,lastDrawDistance_=48,geometryMode_=0,lastGeometryMode_=0;uint32_t shapeChecks_=0;
 Pose state_{},previous_{};float cruise_=2.1f;
#if defined(CAVERN_EMPTY_BRICKS)
 uint32_t emptySkipped_=0,emptyBoxChecks_=0,emptyBoxCells_=0;
#endif
#if defined(CAVERN_LAB_COST)
 raylab::Cost labCost_{};
#endif
#if defined(CAVERN_LAB_LEAN_COST)
 raylab::LeanTotals leanCost_{};
#endif
 uint32_t ticks_=0,revision_=0,frameSteps_=0,scanReused_=0;uint16_t collisions_=0;
 uint8_t restored_=0,discoveries_=0,checkpoint_=0,maxRaySteps_=0;
 // �1 is active, �2 is suspended intent awaiting a fresh action, 0 is idle.
 int8_t climbDirection_=0,ladder_=-1;bool complete_=false,collisionLast_=false;
 void set(int,int,int,uint8_t);void carve(int,int,int,int,int,int);void build();void inspect(const Input&);
 int nearLadder(float,float)const;void recover();uint8_t rayColor(const RayHit&,float,float,float,float,float,float)const;
};
static_assert(Cavern::WorldBytes+(Cavern::LongForest?2*Cavern::SizeX*Cavern::SizeZ:0)==(Cavern::ShapeLab?12096:Cavern::LongForest?10752:6144),"Packed volume budget");
static_assert(Cavern::ImageBytes==19200,"One indexed 160x120 research image");
#if defined(CAVERN_ATLAS_FULLSCREEN)
static_assert(sizeof(Cavern)<=82*1024,"Fullscreen Atlas supports shared native scratch and fixed raster in one bounded arena");
#elif defined(CAVERN_ATLAS_FAST)
static_assert(sizeof(Cavern)<=70*1024,"Portrait Atlas dedicated 70 KiB arena");
#else
static_assert(sizeof(Cavern)<=(Cavern::LongForest?32768:28672),"Bounded cavern research arena");
#endif
}
