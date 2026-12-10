#pragma once

#include "../common/contracts.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace visions { class ComputeExecutor; }

namespace tangents { namespace aviator {

// Heightfield flight, not a general volumetric voxel renderer. All scene and
// render storage is owned by this object; row presentation borrows no pointers.
class Aviator {
public:
    static constexpr uint8_t OriginalSceneCount = 3, SceneCount = 8;
    static constexpr int MapSide = 128, GateCount = 5;
    static constexpr int WorldBytes = MapSide * MapSide * 3 / 2;
    static constexpr int IndexedBytes = Width * Height;
    enum class Challenge : uint8_t { Survey, Contour, Viewpoint, Landing };
    struct Gate {
        int16_t x = 0, z = 0, altitude = 0;
        uint8_t radius = 6;
        Challenge kind = Challenge::Survey;
        int16_t entryX = 0, entryZ = 0;
        uint16_t heading = 0, lengthQ8 = 0;
    };
    struct Guidance {
        float x=0, z=0, altitude=0, heading=0;
        Challenge kind=Challenge::Survey;
        uint16_t holdTicks=0, requiredTicks=0;
        bool entry=false, ready=false;
    };

    Aviator() = default;
    void reset(uint8_t scene, uint32_t seed);
    void tick(const Input& input);
    void cancelInput();
    void prepare(float alpha, const RenderSettings& settings);
    void prepareParallel(float alpha, const RenderSettings& settings,
                         visions::ComputeExecutor* executor);
    void renderRow(int y, int x, int count, uint16_t* out) const;
    Status status() const;
    WorkCounters counters() const { return work_; }
    static const char* sceneName(uint8_t scene);

    // Read-only geometry and canonical-state witnesses. Replay drivers still
    // have to move through tick(Input); these never advance or repair a game.
    int terrainHeight(int x, int z) const;
    uint8_t terrainMaterial(int x, int z) const;
    const Gate& gate(unsigned index) const { return gates_[index % GateCount]; }
    unsigned nextGate() const;
    bool cruiseEnabled() const { return cruise_; }
    Guidance guidance() const;
    bool landed() const { return landed_; }
    bool contourArmed() const { return traceArmed_; }
    bool recentContact() const {
        const uint32_t remaining=contactUntil_-ticks_;
        return scene_>=OriginalSceneCount&&collisions_>0&&remaining>0&&remaining<=90;
    }
    unsigned missionStage() const { return nextGate(); }
    unsigned missionHoldTicks() const { return holdTicks_; }
    uint32_t contourDistanceQ16() const { return traceDistance_; }
    float selectedSpeed() const { return float(selectedSpeed_) / One; }
    float verticalSpeed() const { return float(pose_.vertical) / One; }
    float yawSpeed() const { return float(pose_.yawRate)*6.283185307179586f/65536; }
    uint16_t optionalDiscoveries() const { return discovered_; }
    static constexpr unsigned DiscoveryCount=2;
    Gate discovery(unsigned index) const;
    static const char* sceneBrief(uint8_t scene);
    bool invariant() const;
    bool projectionBoundsValid() const;
    uint64_t stateHash() const;
    uint64_t worldHash() const;
    // Read-only source samples support the independent bounded-storage study;
    // no image ownership or writable pointer escapes the mode.
    uint8_t sourceIndex(int x,int y) const {
        return x>=0&&x<Width&&y>=0&&y<Height?image_[unsigned(y*Width+x)]:0;
    }
    uint8_t outputIndex(int x,int y) const {
        if(x<0||x>=Width||y<0||y>=Height)return 0;
        const auto& row=pitchRows_[unsigned(y)];
        const int sx=clamp((row.start+x*row.step)/One,0,Width-1);
        return sourceIndex(sx,row.sourceY);
    }
    static int divideReference(int numerator, int depth_q8);
    static int divideReciprocal(int numerator, int depth_q8);

private:
    static constexpr int One = 65536;
    static constexpr int OutputFocal = 176, OutputHorizon = 114;
    struct Pose {
        int32_t x = 0, z = 0, altitude = 0;
        int32_t speed = 0, vertical = 0;
        int32_t yawRate = 0, pitch = 0;
        uint16_t heading = 0;
    };
    struct PitchRow { int16_t sourceY = 0; int32_t start = 0, step = 0; };
    struct Projection {
        int16_t x = 0, y = 0, radius = 0;
        int32_t depth = 0;
        bool visible = false;
    };
    struct ColumnWork { uint16_t samples = 0, spans = 0, pixels = 0; };
    std::array<uint8_t, MapSide * MapSide> heights_{};
    std::array<uint8_t, MapSide * MapSide / 2> materials_{};
    std::array<uint8_t, IndexedBytes> image_{};
    std::array<uint16_t, 256> palette_{};
    std::array<PitchRow, Height> pitchRows_{};
    std::array<Gate, GateCount> gates_{};
    std::array<Projection, GateCount> projected_{};
    std::array<uint8_t, GateCount> activeGates_{};
    uint8_t activeGateCount_ = 0;
    std::array<std::array<uint8_t, Width>, GateCount> gateCeiling_{};
    std::array<ColumnWork, Width> columnWork_{};
    Pose pose_{}, previous_{}, frame_{};
    RenderSettings settings_{};
    WorkCounters work_{};
    uint32_t seed_ = 0, ticks_ = 0, contactUntil_ = 0;
    uint8_t scene_ = 0, visited_ = 0;
    uint16_t collisions_ = 0;
    int16_t guidanceX_ = Width / 2;
    int16_t frameFocal_ = OutputFocal, frameHorizon_ = OutputHorizon;
    int32_t selectedSpeed_ = 6 * One;
    bool cruise_ = true;
    bool traceArmed_=false, landed_=false;
    uint16_t holdTicks_=0, discovered_=0;
    uint32_t traceDistance_=0;
    uint32_t actionMessageUntil_=0;
    int32_t headingRemainder_=0;
    bool landingRefused_=false;

    void buildWorld();
    void buildExpeditionWorld();
    void updateChallenges(const Input& input);
    bool landingFootprint(int32_t x, int32_t z) const;
    Gate displayGate(unsigned index) const;
    void buildPalette();
    void storeMaterial(unsigned cell, unsigned material);
    int groundFootprint(int32_t x, int32_t z) const;
    void projectTerrain(visions::ComputeExecutor* executor);
    void projectColumns(unsigned begin, unsigned end);
    void projectGates();
    void drawGates();
    void buildPitchRows();
    void buildSky();
    void drawReticle(int y, int x, int count, uint16_t* out) const;
    uint8_t materialCode(unsigned mat, int height, int x, int z, int depth, bool lip) const;
};

static_assert(Aviator::WorldBytes == 24576, "height/material budget changed");
static_assert(Aviator::IndexedBytes == 76800, "indexed render budget changed");
static_assert(sizeof(Aviator) < 112640, "Aviator must fit its 110 KiB object budget");

}} // namespace tangents::aviator
