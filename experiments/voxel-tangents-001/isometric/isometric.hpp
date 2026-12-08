#pragma once
#include "../common/contracts.hpp"
#include <cstddef>
#include <cstdint>

namespace tangents::isometric {

// A real bounded column heightfield. A column is solid from sea level to its
// top; neither the renderer nor collision pretends this can contain caves.
class Isometric {
 public:
  static constexpr uint8_t SceneCount = 1;
  static constexpr int WorldSize = 32;
  static constexpr int HalfWidth = 10, HalfDepth = 5, HeightScale = 7;
  static constexpr float RoverRadius = 0.21f;

  void reset(uint8_t scene, uint32_t seed);
  void tick(const Input&);
  void cancelInput(); // pause/focus/invalid-touch fence; never advances a tick
  void prepare(float alpha, const RenderSettings&);
  void renderRow(int y, int x, int count, uint16_t* out) const;
  Status status() const;
  WorkCounters counters() const { return work_; }
  static const char* sceneName(uint8_t) { return "Relay Mesa"; }

  // Read-only geometry witnesses. Out-of-world samples are sea/impassable.
  uint8_t heightAt(int x, int z) const;
  uint8_t materialAt(int x, int z) const;
  bool traversable(float x, float z, int fromHeight) const;
  bool pick(int screenX, int screenY, int& cellX, int& cellZ) const;
  void project(float worldX, float worldZ, float height, int& x, int& y) const;
  uint8_t relayMask() const { return relayMask_; }
  bool targetActive() const { return targetActive_; }
  bool targetBlocked() const { return targetBlocked_; }
  size_t storageBytes() const { return sizeof(*this); }
  uint16_t projectedTiles() const { return tileCount_; }

 private:
  enum Material : uint8_t { Water, Ochre, Moss, Basalt, Crystal, Road, Launch };
  struct State {
    float x=5.5f,z=5.5f,ground=2,visualHeight=2,vx=0,vz=0;
    float cameraX=5.5f,cameraZ=5.5f,cameraHeight=2;
  };
  struct Tile {
    int16_t x=0,y=0;
    uint8_t cellX=0,cellZ=0,height=0,material=0;
  };
  struct Relay { float x,z; };
  static constexpr Relay Relays[4] = {{6.5f,8.5f},{17.5f,8.5f},{26.5f,21.5f},{7.5f,25.5f}};
  static constexpr float LaunchX=5.5f,LaunchZ=5.5f;

  uint8_t heights_[WorldSize*WorldSize]{};
  uint8_t materials_[WorldSize*WorldSize]{};
  Tile tiles_[WorldSize*WorldSize]{};
  uint16_t tileCount_=0;
  State state_{},previous_{};
  float frameCameraX_=5.5f,frameCameraZ_=5.5f,frameCameraHeight_=2;
  float frameRoverX_=5.5f,frameRoverZ_=5.5f,frameRoverHeight_=2;
  float targetX_=0,targetZ_=0,checkpointX_=LaunchX,checkpointZ_=LaunchZ;
  uint32_t seed_=0,ticks_=0;
  uint16_t collisions_=0;
  uint8_t relayMask_=0;
  bool complete_=false,targetActive_=false,targetBlocked_=false;
  bool collisionLastTick_=false;
  RenderSettings settings_{};
  WorkCounters work_{};

  void buildWorld();
  bool isRoad(int x,int z) const;
  int supportHeight(float x,float z) const;
  void survey();
  void restoreCheckpoint();
  Tile projectTile(int x,int z) const;
  static bool topContains(const Tile&,int x,int y);
  static bool faceContains(const Tile&,int x,int y);
  void drawTileRow(const Tile&,int y,int x,int count,uint16_t* out) const;
  void drawObjectsRow(const Tile&,int y,int x,int count,uint16_t* out) const;
  static void span(int begin,int end,int y,int rowX,int count,uint16_t color,uint16_t* out);
  static uint16_t shade(uint16_t color,unsigned factor);
  static uint16_t topColor(uint8_t material,int x,int z,uint32_t seed);
};

} // namespace tangents::isometric
