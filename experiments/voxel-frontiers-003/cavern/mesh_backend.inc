// Included once by cavern.cpp. Independent, compile-gated native surface path.
#ifndef CAVERN_MESH_POINT_GUARD
#define CAVERN_MESH_POINT_GUARD 1
#endif
namespace tangents::cavern {
namespace {
uint64_t meshClock(){
#if defined(ARDUINO_ARCH_ESP32)
 return uint64_t(esp_timer_get_time());
#else
 return uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
#endif
}
using MeshFace=mesh::Face;
MeshFace decodeMeshFace(uint32_t word){
 MeshFace f{};const auto id=word&65535u;f.cell[0]=int(id%Cavern::SizeX);
 f.cell[2]=int((id/Cavern::SizeX)%Cavern::SizeZ);f.cell[1]=int(id/(Cavern::SizeX*Cavern::SizeZ));
 const auto face=(word>>16)&7u;f.diagonal=face==6;f.axis=int(face/2);f.side=face&1u?1:-1;
 f.u=f.axis==0?2:0;f.v=f.axis==1?2:1;f.du=int((word>>19)&255u)+1;f.dv=int(word>>27)+1;return f;
}
uint32_t encodeMeshFace(const int (&cell)[3],unsigned face,unsigned du=1,unsigned dv=1){
 const auto id=unsigned((cell[1]*Cavern::SizeZ+cell[2])*Cavern::SizeX+cell[0]);
 return id|(face<<16)|((du-1)<<19)|((dv-1)<<27);
}
bool meshWorldFace(uint32_t word,bool shaped,mesh::Polygon& p,mesh::V& normal){
 const auto face=decodeMeshFace(word);const auto x=face.cell[0],y=face.cell[1],z=face.cell[2];
 const int sx=shapeX(x),sz=shapeZ(z);normal={0,0,0};p.n=4;
 if(face.diagonal){
  const float a=sx>0?1.f:0.f,b=sz>0?1.f:0.f;
  p.p[0]={a,0,1-b};p.p[1]={1-a,0,b};p.p[2]={1-a,1,b};p.p[3]={a,1,1-b};
  normal={float(sx),0,float(sz)};
 }else{
  float n[3]={};n[face.axis]=float(face.side);normal={n[0],n[1],n[2]};
  for(unsigned i=0;i<4;++i){
   float c[3]={};c[face.axis]=face.side>0?1.f:0.f;
   c[face.u]=(i==1||i==2)?float(face.du):0;c[face.v]=i>=2?float(face.dv):0;
   p.p[i]={c[0],c[1],c[2]};
  }
  if(shaped&&!mesh::clip(p,{-float(sx),0,-float(sz)},float(1-(sx<0)-(sz<0))))return false;
 }
 for(unsigned i=0;i<p.n;++i)p.p[i]=p.p[i]+mesh::V{float(x),float(y),float(z)};
 return true;
}
}

bool Cavern::buildMesh(Projection& f){
 const auto started=meshClock();meshCount_=0;meshGeometry_=f.geometry_;meshDirty_=false;meshBuilt_=false;
 ++meshStats_.builds;
 // The indexed image is not live until projection starts. Its first 4032 B
 // are sufficient for the largest face mask, so extraction adds no stack arena.
 auto* mask=image_;
 const int dims[]={SizeX,SizeY,SizeZ};
 auto service=[&](){if(f.service_){f.service_(f.context_);++meshStats_.services;}};
 auto append=[&](uint32_t word){
  if(meshCount_==MeshCapacity){meshStats_.overflow=1;return false;}
  meshFaces_[meshCount_++]=word;return true;
 };
 for(unsigned axis=0;axis<3;++axis)for(int side:{-1,1}){
  const auto u=axis==0?2:0,v=axis==1?2:1;const auto w=dims[u],h=dims[v];
  for(int plane=0;plane<dims[axis];++plane){
   std::memset(mask,0,size_t(w*h));
   for(int j=0;j<h;++j)for(int i=0;i<w;++i){
    int c[3]={};c[axis]=plane;c[u]=i;c[v]=j;const auto m=material(c[0],c[1],c[2]);++meshStats_.buildCells;
    if(!m)continue;
    const bool shaped=f.geometry_&&shapedCell(c[0],c[1],c[2],m);
    // A triangular prism has only two non-degenerate vertical axis faces.
    if(shaped&&((axis==0&&side==shapeX(c[0]))||(axis==2&&side==shapeZ(c[2]))))continue;
    int n[3]={c[0],c[1],c[2]};n[axis]+=side;
    // All ordinary evaluated cameras remain inside the volume. External
    // boundary faces cannot be first hits, so no exterior geometry is invented.
    const bool inside=unsigned(n[axis])<unsigned(dims[axis]);
    if(!inside)continue;
    const auto nm=material(n[0],n[1],n[2]);
    const bool ns=f.geometry_&&shapedCell(n[0],n[1],n[2],nm);
    bool covers=nm&&!ns;
    if(ns)covers=(axis==0&&shapeX(n[0])==side)||(axis==2&&shapeZ(n[2])==side)||(axis==1&&shaped);
    if(!covers)mask[j*w+i]=uint8_t(m|(shaped?128u:0u));
   }
   for(int j=0;j<h;++j)for(int i=0;i<w;++i){
    const auto m=mask[j*w+i];if(!m)continue;int du=1,dv=1;
    if(!(m&128u)){
     while(i+du<w&&du<256&&mask[j*w+i+du]==m)++du;
     for(;j+dv<h&&dv<32;++dv){bool all=true;for(int k=0;k<du;++k)all&=mask[(j+dv)*w+i+k]==m;if(!all)break;}
    }
    for(int yy=0;yy<dv;++yy)std::memset(mask+(j+yy)*w+i,0,size_t(du));
    int c[3]={};c[axis]=plane;c[u]=i;c[v]=j;
    if(!append(encodeMeshFace(c,axis*2+unsigned(side>0),unsigned(du),unsigned(dv)))){
     meshStats_.buildUs=meshClock()-started;return false;
    }
   }
   if((plane&3)==3)service();
  }
 }
 if(f.geometry_)for(int y=0;y<SizeY;++y)for(int z=0;z<SizeZ;++z){
  for(int x=0;x<SizeX;++x)if(shapedCell(x,y,z,material(x,y,z))){
   const int c[3]={x,y,z};if(!append(encodeMeshFace(c,6))){meshStats_.buildUs=meshClock()-started;return false;}
  }
  if((z&15)==15)service();
 }
 meshStats_.buildUs=meshClock()-started;meshBuilt_=true;return true;
}

bool Cavern::beginMesh(Projection& f){
 meshStats_={};
 if(f.raster_!=Raster::Native||!f.valid_||f.origin_.material||f.field_>=0){meshStats_.fallback=1;return false;}
 if(meshDirty_||meshGeometry_!=f.geometry_)buildMesh(f);
 meshStats_.faces=meshCount_;
 if(!meshBuilt_){meshStats_.overflow=1;meshStats_.fallback=1;return false;}
 const auto started=meshClock();
 const mesh::V camera{f.x_,f.eye_,f.z_};
 const float planeX=160.f/220.f,planeY=120.f/220.f;
 auto view=[&](mesh::V v){v=v-camera;const float fw=f.sh_*v.x+f.ch_*v.z;
  return mesh::V{f.ch_*v.x-f.sh_*v.z,f.cp_*v.y-f.sp_*fw,f.cp_*fw+f.sp_*v.y};};
 for(unsigned id=0;id<meshCount_;++id){
  if((id&127u)==127u&&f.service_){f.service_(f.context_);++meshStats_.services;}
  meshBands_[id]=65535;mesh::Polygon p;mesh::V normal;const auto face=decodeMeshFace(meshFaces_[id]);
  const bool shaped=f.geometry_&&shapedCell(face.cell[0],face.cell[1],face.cell[2],material(face.cell[0],face.cell[1],face.cell[2]));
  if(!meshWorldFace(meshFaces_[id],shaped,p,normal)){meshStats_.fallback=1;return false;}
  if(p.n<3||mesh::dot(normal,camera-p.p[0])<=0)continue;
  for(unsigned i=0;i<p.n;++i)p.p[i]=view(p.p[i]);
  if(!mesh::clip(p,{0,0,1},-.0001f)||!mesh::clip(p,{0,0,-1},float(f.limit_))||
     !mesh::clip(p,{1,0,planeX},0)||!mesh::clip(p,{-1,0,planeX},0)||
     !mesh::clip(p,{0,1,planeY},0)||!mesh::clip(p,{0,-1,planeY},0)){
   meshStats_.fallback=1;return false;
  }
  if(p.n<3)continue;
  int minY=240*16,maxY=0;
  for(unsigned i=0;i<p.n;++i){const auto q=mesh::project(p.p[i]);minY=std::min(minY,q.y);maxY=std::max(maxY,q.y);}
  const auto lo=std::max(0,(minY-8-16+15)/16),hi=std::min(239,(maxY-8+16)/16);
  if(lo<=hi){meshBands_[id]=uint16_t(unsigned(lo/8)|(unsigned(hi/8)<<8));++meshStats_.visibleFaces;}
 }
 meshStats_.clipUs=meshClock()-started;return true;
}

Cavern::RayHit Cavern::meshHit(uint32_t word,float distance,float dx,float dy,float dz,const Projection& f)const{
 const auto face=decodeMeshFace(word);
 return meshHitResolved(face,material(face.cell[0],face.cell[1],face.cell[2]),distance,dx,dy,dz,f);
}

Cavern::RayHit Cavern::meshHitResolved(const mesh::Face& face,uint8_t m,float distance,float dx,float dy,float dz,const Projection& f)const{
 RayHit h;h.hit=true;h.steps=1;h.distance=distance;
 h.material=m;h.x=RayCell(face.cell[0]);h.y=RayCell(face.cell[1]);h.z=RayCell(face.cell[2]);
 h.diagonal=face.diagonal;h.triangulated=h.diagonal&&(f.geometry_==2||(f.geometry_==3&&((face.cell[0]^face.cell[2])&1)));
 if(face.diagonal)h.axis=std::abs(dx)>=std::abs(dz)?0:2;
 else{
  h.axis=uint8_t(face.axis);int c[3]={face.cell[0],face.cell[1],face.cell[2]};
  const float p[]={f.x_+dx*distance,f.eye_+dy*distance,f.z_+dz*distance};
  c[face.u]=clamp(int(std::floor(p[face.u])),c[face.u],c[face.u]+face.du-1);
  c[face.v]=clamp(int(std::floor(p[face.v])),c[face.v],c[face.v]+face.dv-1);
  h.x=RayCell(c[0]);h.y=RayCell(c[1]);h.z=RayCell(c[2]);
 }
 return h;
}

Cavern::RayHit Cavern::meshPixelHit(const Projection& f,unsigned x,unsigned y)const{
 const unsigned i=(y%8)*Width+x;RayHit hit;if(meshWinner_[i]==65535)return hit;
 const float v=(120.f-y-.5f)/220.f,fw=f.cp_-v*f.sp_,dy=f.sp_+v*f.cp_;
 const float u=(x+.5f-160.f)/220.f,dx=f.sh_*fw+f.ch_*u,dz=f.ch_*fw-f.sh_*u;
 const auto word=meshFaces_[meshWinner_[i]];const auto face=decodeMeshFace(word);float distance;
 if(face.diagonal){
  const mesh::V normal{float(shapeX(face.cell[0])),0,float(shapeZ(face.cell[2]))};
  const float plane=float(normal.x*face.cell[0]+normal.z*face.cell[2]+1-(normal.x<0)-(normal.z<0));
  distance=(plane-normal.x*f.x_-normal.z*f.z_)/(normal.x*dx+normal.z*dz);
 }else{
  const float origin[]={f.x_,f.eye_,f.z_},direction[]={dx,dy,dz};
  distance=(float(face.cell[face.axis]+(face.side>0))-origin[face.axis])/direction[face.axis];
 }
 return meshHit(word,distance,dx,dy,dz,f);
}

uint8_t Cavern::meshShade(const RayHit& hit,float dx,float dy,float dz,const Projection& f)const{
 const uint8_t features=f.surface_&~SurfaceScanline;
 const bool gouraud=f.vertexLight_&&hit.hit&&(hit.material!=6||LongForest)&&hit.steps;
 uint8_t color=gouraud?
  (features?shadeSurfaceVertexLit(hit,f.x_,f.eye_,f.z_,dx,dy,dz,f.cache_,features):shadeVertexLit(hit,f.x_,f.eye_,f.z_,dx,dy,dz,f.cache_)):
  f.flat_&&hit.material!=6?(hit.hit?uint8_t(std::min<unsigned>(7,hit.material)*32+hit.axis*8+unsigned(clamp(int(hit.distance/3.f),0,7))):uint8_t(0)):
  rayColor(hit,f.x_,f.eye_,f.z_,dx,dy,dz);
 if(!gouraud&&(f.surface_&SurfaceAccent)){
  const unsigned m=color/32,i=color%32;
  if(m==1||m==3||m==6)color=uint8_t(145+(m==1?0:m==3?1:2)*32+i);
  else if(m)color=uint8_t(1+(m-1-(m>6))*24+(i&7));
 }
 if constexpr(ShapeLab)if(hit.diagonal&&(color&7)<7)++color;
 if constexpr(NightForest){
  if(!hit.hit){
   color=uint8_t(clamp(int(6-dy*7.f),0,7));
   if(dx>0&&!CrystalRun){const float m=dz-.22f*dx,n=dy-.41f*dx,rad=m*m+n*n,scale=dx*dx;
    if(rad<.0013f*scale)color=16;else if(rad<.0026f*scale)color=17;}
  }else if(hit.distance>float(f.limit_-5))color=uint8_t(8+clamp(int((hit.distance-(f.limit_-5))*8.f/5),0,7));
 }
 return color;
}

bool Cavern::projectMesh(Projection& f,unsigned internalEnd){
 const unsigned end=std::min(internalEnd,f.height_);
 const mesh::V camera{f.x_,f.eye_,f.z_};
 const mesh::V right{f.ch_,0,-f.sh_},up{-f.sh_*f.sp_,f.cp_,-f.ch_*f.sp_},forward{f.sh_*f.cp_,f.sp_,f.ch_*f.cp_};
 auto view=[&](mesh::V v){v=v-camera;const float fw=f.sh_*v.x+f.ch_*v.z;
  return mesh::V{f.ch_*v.x-f.sh_*v.z,f.cp_*v.y-f.sp_*fw,f.cp_*fw+f.sp_*v.y};};
 while(f.next_<end){
  // Rasterize one owned ring strip when the caller requests it. The DDA's
  // four-row worker quantum need not make the mesh transform/clip each face
  // twice; acquisition still runs after each four shaded rows below.
  const unsigned first=f.next_,last=std::min(end,first+NativeStripRows-first%NativeStripRows),firstBand=first/8,lastBand=(last-1)/8;
  const auto rasterStart=meshClock();
  for(unsigned y=first;y<last;++y){std::fill_n(meshDepth_+(y%8)*Width,Width,0.f);std::fill_n(meshWinner_+(y%8)*Width,Width,uint16_t(65535));}
  for(unsigned id=0;id<meshCount_;++id){
   if((id&127u)==127u&&f.service_){f.service_(f.context_);++meshStats_.services;}
   ++meshStats_.testedFaces;const auto bands=meshBands_[id];
   if(bands==65535||unsigned(bands&255u)>lastBand||unsigned(bands>>8)<firstBand)continue;
   mesh::Polygon p;mesh::V normal;const auto face=decodeMeshFace(meshFaces_[id]);
   const bool shaped=f.geometry_&&shapedCell(face.cell[0],face.cell[1],face.cell[2],material(face.cell[0],face.cell[1],face.cell[2]));
   if(!meshWorldFace(meshFaces_[id],shaped,p,normal)||p.n<3)continue;
   const float denominator=mesh::dot(normal,p.p[0]-camera);
   const float qx=mesh::dot(normal,right)/(220.f*denominator),qy=-mesh::dot(normal,up)/(220.f*denominator);
   const float q0=mesh::dot(normal,forward)/denominator-159.5f*qx-119.5f*qy;
   for(unsigned i=0;i<p.n;++i)p.p[i]=view(p.p[i]);
   if(!mesh::clip(p,{0,0,1},-.0001f)||!mesh::clip(p,{0,0,-1},float(f.limit_))||
      !mesh::clip(p,{1,0,160.f/220.f},0)||!mesh::clip(p,{-1,0,160.f/220.f},0)||
      !mesh::clip(p,{0,1,120.f/220.f},0)||!mesh::clip(p,{0,-1,120.f/220.f},0)||p.n<3)continue;
   auto convert=[](mesh::V v){auto q=mesh::project(v);q.x=clamp(q.x,0,320*16);q.y=clamp(q.y,0,240*16);return q;};
   const auto a=convert(p.p[0]);
   for(unsigned k=1;k+1<p.n;++k){
    ++meshStats_.triangles;
    mesh::triangle(a,convert(p.p[k]),convert(p.p[k+1]),first,last,q0,qx,qy,[&](unsigned x,unsigned y,float q,bool boundary){
     ++meshStats_.fragments;const unsigned i=(y%8)*Width+x;
     if(boundary){
      ++meshStats_.boundaryTests;
      // Quantized edge tests are only a conservative candidate generator near
      // boundaries. Test the original continuous world face to close greedy
      // T-junction cracks and reject expanded silhouette fragments.
      const float v=(120.f-y-.5f)/220.f,fw=f.cp_-v*f.sp_,dy=f.sp_+v*f.cp_;
      const float u=(x+.5f-160.f)/220.f,dx=f.sh_*fw+f.ch_*u,dz=f.ch_*fw-f.sh_*u;
      const float distance=denominator/(normal.x*dx+normal.y*dy+normal.z*dz);
      if(!(distance>0&&distance<=float(f.limit_)))return;
      const float point[]={f.x_+distance*dx,f.eye_+distance*dy,f.z_+distance*dz};
      constexpr float epsilon=.00002f;
      if(face.diagonal){
       for(unsigned a=0;a<3;++a)if(point[a]<float(face.cell[a])-epsilon||point[a]>float(face.cell[a]+1)+epsilon)return;
      }else{
       if(point[face.u]<float(face.cell[face.u])-epsilon||point[face.u]>float(face.cell[face.u]+face.du)+epsilon||
          point[face.v]<float(face.cell[face.v])-epsilon||point[face.v]>float(face.cell[face.v]+face.dv)+epsilon)return;
       if(shaped&&local_shape::signedPlane({point[0]-face.cell[0],point[1]-face.cell[1],point[2]-face.cell[2]},shapeX(face.cell[0]),shapeZ(face.cell[2]))>epsilon)return;
      }
      q=1.f/distance;
     }
     if(q>meshDepth_[i]&&q>=1.f/float(f.limit_)){
      meshDepth_[i]=q;meshWinner_[i]=uint16_t(id);++meshStats_.depthWins;
     }
    },CAVERN_MESH_POINT_GUARD!=0);
   }
  }
  meshStats_.rasterUs+=meshClock()-rasterStart;
  const auto shadeStart=meshClock();
  struct ShadeBatch {Cavern* cave;const Projection* projection;unsigned first;};
  const auto shade=[](void* data,unsigned begin,unsigned end){
   auto& batch=*static_cast<ShadeBatch*>(data);auto& cave=*batch.cave;const auto& f=*batch.projection;
   // Scene, face descriptors, winners and lighting are immutable throughout
   // this joined batch. Each task owns distinct indexed image rows. Caches
   // below are row-local; only the caller reduces counters and services touch.
   for(unsigned slot=begin;slot<end;++slot){
    const unsigned y=batch.first+slot;
   const float v=(120.f-y-.5f)/220.f,fw=f.cp_-v*f.sp_,dy=f.sp_+v*f.cp_;
   // Every horizontal plane shares this row's dy. Preserve the exact direct
   // division, but perform it once per possible Y plane, not once per pixel.
   float horizontal[SizeY+1]{};
   if(dy!=0)for(unsigned level=0;level<=SizeY;++level)horizontal[level]=(float(level)-f.eye_)/dy;
   uint16_t previousFace=65535;MeshFace face{};uint8_t m=0;float numerator=0;int sx=0,sz=0;
   for(unsigned x=0;x<Width;++x){
    const float u=(x+.5f-160.f)/220.f,dx=f.sh_*fw+f.ch_*u,dz=f.ch_*fw-f.sh_*u;
    const unsigned i=(y%8)*Width+x;const auto id=cave.meshWinner_[i];RayHit hit;
    if(id!=65535){
     if(id!=previousFace){
      face=decodeMeshFace(cave.meshFaces_[id]);m=cave.material(face.cell[0],face.cell[1],face.cell[2]);
      if(face.diagonal){
       sx=shapeX(face.cell[0]);sz=shapeZ(face.cell[2]);
       const float plane=float(sx*face.cell[0]+sz*face.cell[2]+1-(sx<0)-(sz<0));
       numerator=plane-float(sx)*f.x_-float(sz)*f.z_;
      }else{
       const float origin[]={f.x_,f.eye_,f.z_};numerator=float(face.cell[face.axis]+(face.side>0))-origin[face.axis];
      }
      previousFace=id;
     }
     const float distance=face.diagonal?numerator/(float(sx)*dx+float(sz)*dz):
      face.axis==1?horizontal[face.cell[1]+(face.side>0)]:numerator/(face.axis==0?dx:dz);
     hit=cave.meshHitResolved(face,m,distance,dx,dy,dz,f);
    }
    cave.image_[i]=cave.meshShade(hit,dx,dy,dz,f);
   }
   }
  };
  for(unsigned row=first;row<last;row+=f.quantum_){
   const unsigned rows=std::min(f.quantum_,last-row);ShadeBatch batch{this,&f,row};
   if(MeshShadeWorker&&f.compute_){f.compute_->forRows(rows,shade,&batch);if(rows>1)++meshStats_.shadeWorkerBatches;}
   else shade(&batch,0,rows);
   ++meshStats_.shadeBatches;meshStats_.shaded+=rows*Width;
   if(f.service_){f.service_(f.context_);++meshStats_.services;}
  }
  meshStats_.shadeUs+=meshClock()-shadeStart;f.next_=last;
 }
 return true;
}
}
