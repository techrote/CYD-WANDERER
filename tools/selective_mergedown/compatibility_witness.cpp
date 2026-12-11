// Cross-version witness against untouched production C++ cores.
// Host native execution, not an ESP32 emulator or physical acceptance.
#include "common/input.hpp"
#if PROBE_CAVERN
#include "cavern/session.hpp"
#include "cavern/fixtures.hpp"
#else
#include "common/engine.hpp"
#include "sideworld/fixtures.hpp"
#endif
#include <array>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
using namespace tangents;
using Bytes = std::array<uint8_t, 64>;
static unsigned checks = 0;
static unsigned frontierRoundtrips = 0, frontierMigrations = 0;
static void require(bool ok, const char* label) {
  ++checks;
  if (!ok) { std::cerr << "FAIL: " << label << '\n'; std::exit(1); }
}
static Bytes read(const char* path) {
  Bytes bytes{}; std::ifstream input(path, std::ios::binary);
  input.read(reinterpret_cast<char*>(bytes.data()), bytes.size());
  require(input.gcount() == 64 && input.peek() == std::char_traits<char>::eof(), "exact 64-byte input record");
  return bytes;
}
static void write(const char* path, const Bytes& bytes) {
  std::ofstream output(path, std::ios::binary);
  output.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
  require(bool(output), "complete output record");
}
static void router() {
  for (const auto mode : {Mode::Aviator, Mode::Sideworld, Mode::Isometric}) {
    InputRouter r; r.mode(mode); r.pointer(false, 160, 120);
    r.key(Key::Right, true); require(r.consume().x == 1, "fresh key steering");
    r.modal(true); r.modal(false);
    require(r.consume().x == 0, "modal transition fences held key");
    r.key(Key::Right, true); require(r.consume().x == 0, "key repeat is not a fresh contact");
    r.key(Key::Right, false); r.key(Key::Right, true);
    require(r.consume().x == 1, "explicit key release rearms"); r.key(Key::Right, false);
    r.pointer(true, 120, 120); r.pointer(true, 180, 160);
    r.modal(true); r.modal(false); r.pointer(true, 180, 160);
    const auto held = r.consume();
    require(!held.pointerDown && !held.pointerPressed && held.x == 0 && held.y == 0, "held contact cannot survive modal roundtrip");
    r.pointer(false, 180, 160);
    require(!r.consume().pointerPressed, "release after fencing is not a tap");
    r.pointer(true, 290, 8); r.pointer(true, 160, 120);
    const auto menuCross = r.consume();
    require(!menuCross.pointerDown && menuCross.x == 0 && menuCross.y == 0, "MENU contact cannot become world input");
    r.pointer(false, 160, 120); require(r.command() == UiCommand::None, "cross-owner release cannot activate MENU");
    r.pointer(true, 160, 120); r.pointer(true, 290, 8);
    require(r.command() == UiCommand::None, "world contact cannot become MENU input");
    r.pointer(false, 290, 8); require(r.command() == UiCommand::None, "world release cannot activate MENU");
    r.cancel(); r.mode(mode); r.pointer(true, 160, 120);
    require(!r.consume().pointerDown, "invalid acquisition survives mode fencing");
    r.pointer(false, 160, 120); r.pointer(true, 160, 120);
    require(r.consume().pointerDown, "valid release plus fresh contact rearms");
  }
}
#if PROBE_CAVERN
using Game = cavern::Session;
static Bytes saved(const Game& game) { Bytes bytes{}; require(game.save(bytes.data(), bytes.size()), "CAV3 save"); return bytes; }
static void populate(Game& game) {
  cavern::fixtures::Pilot pilot; pilot.reset();
  unsigned ticks = 0;
  while (game.game().restored() == 0 && ticks++ < 16000)
    game.step(pilot.next(game.game().status(), game.game().climbing()));
  require(game.game().restored() != 0 && ticks < 16000, "ordinary route creates historical instrument checkpoint");
  game.speed(3.0f);
}
static bool load(Game& game, const Bytes& bytes) { return game.load(bytes.data(), bytes.size()); }
static void boundaries() {
  Game game; game.pointer(false, 160, 120); game.key(Key::Up, true); game.key(Key::Right, true);
  for (unsigned i = 0; i < 10; ++i) game.advance(16667);
  require(game.pause(true), "pause accepted"); const auto paused = game.game().stateHash();
  game.advance(250000); require(game.game().stateHash() == paused, "pause performs no simulation");
  require(game.pause(false), "resume accepted");
  const auto before = game.game().pose(); game.advance(16667);
  const auto after = game.game().pose();
  require(before.x == after.x && before.z == after.z && before.heading == after.heading && after.speed == 0, "resume does not replay stale movement");
  game.key(Key::Up, false); game.key(Key::Right, false);
#if HAS_CLEAN_WORLD
  require(!game.cleanView(), "HUD visible by default");
  game.pointer(true, 160, 120); game.pointer(true, 220, 90);
  require(game.bootControl() && game.cleanView(), "BOOT enters HUDless mode");
  const auto toggled = game.game().pose(); game.advance(16667);
  const auto now = game.game().pose();
  require(toggled.x == now.x && toggled.z == now.z && toggled.heading == now.heading, "BOOT fences old world contact");
  game.pointer(false, 220, 90); require(game.pause(true), "pause from HUDless mode");
  require(game.bootControl() && !game.paused() && game.cleanView(), "BOOT resumes without changing HUD selection");
  require(game.bootControl() && !game.cleanView(), "BOOT restores HUD");
#endif
  const auto bytes = saved(game); require(game.beginFrame(1), "frame opens");
  require(!load(game, bytes), "save import blocked during frame");
  const auto state = game.game().stateHash(); game.pointer(true, 220, 90); game.key(Key::Up, true); game.advance(16667);
  require(game.game().stateHash() == state, "frame ownership excludes input/simulation"); game.endFrame();
}
#else
using Game = Engine;
static Bytes saved(const Game& game) { Bytes bytes{}; require(game.exportProgress(bytes.data(), bytes.size()), "VEX2 save"); return bytes; }
static void populate(Game& game) {
  const auto& route = sideworld::fixtures::Routes[0];
  require(game.select(Mode::Sideworld, route.scene, sideworld::fixtures::Seed), "legacy Sideworld selected");
  for (unsigned tick = 0; tick < route.ticks; ++tick) game.step(sideworld::fixtures::inputAt(route, tick));
  require(game.status().complete && game.completedScenes(Mode::Sideworld) == 1, "ordinary route creates historical completion");
  for (unsigned mode = 0; mode < 3; ++mode) {
    require(game.select(Mode(mode), 3, 0xfedcba00u + mode), "select independent mode checkpoint");
    game.quality(Quality(mode)); game.calm(mode != 1); game.guidance(mode != 2);
  }
}
static bool load(Game& game, const Bytes& bytes) { return game.importProgress(bytes.data(), bytes.size()); }
static void newestJournal() {
  if (Game::sceneCountFor(Mode::Sideworld) <= 8) return;
  auto source = std::make_unique<Game>(), restored = std::make_unique<Game>();
  require(source->select(Mode::Sideworld, 8, 91), "Frontiers scene selected by public API");
  source->step({});
  const auto bytes = saved(*source);
  require(bytes[4] == 2 && bytes[44] == 'F' && bytes[45] == 'R' && bytes[47] == 2, "actual latest VEX2/FR recipe2 producer");
  require(load(*restored, bytes), "latest frontier journal imports");
  const auto again = saved(*restored);
  for (size_t i = 0; i < 60; ++i) if (i < 40 || i >= 44) require(again[i] == bytes[i], "frontier roundtrip preserves fields");
  require(CampaignProgress::get(again.data()+40) == CampaignProgress::get(bytes.data()+40)+1u, "frontier import increments revision once");
  ++frontierRoundtrips;
  // Serialized historical recipe1 fixture, not a claimed gameplay traversal.
  // East checkpoint2 with closed west shutters migrates to reachable west1.
  auto old = bytes; old[47] = 1; old[48] = 0; old[49] = 1; old[50] = old[51] = 0; old[52] = 2;
  CampaignProgress::put(old.data()+60, CampaignProgress::crc(old.data(), 60));
  require(load(*restored, old), "supported historical FR recipe1 imports");
  const auto migrated = saved(*restored);
  require(migrated[47] == 2 && migrated[48] == 0 && migrated[49] == 1 && migrated[52] == 1, "closed-gate historical checkpoint migrates safely without losing relay");
  require(restored->status().scene == 8 && restored->status().ticks == 0, "migration restores scene entrance without replay");
  ++frontierMigrations;
}
static void boundaries() {
  newestJournal();
  auto game = std::make_unique<Game>();
  for (unsigned mode = 0; mode < 3; ++mode) {
    require(game->select(Mode(mode), 0, 17), "target selected without reboot");
    game->key(Key::Right, true); game->pointer(true, 100, 100);
    require(game->pause(true), "modal pause"); const auto before = game->status();
    game->advance(200000); require(game->status().ticks == before.ticks, "modal excludes simulation");
    require(game->pause(false), "modal resume");
    const auto journal = saved(*game); require(game->beginFrame(1), "frame opens");
    require(!load(*game, journal), "save import blocked during frame");
    require(!game->nextScene(), "scene transfer blocked during frame"); game->endFrame();
    require(game->nextScene(), "scene transfer works without resetting process");
    game->key(Key::Right, false); game->pointer(false, 100, 100);
  }
}
#endif
int main(int argc, char** argv) {
  require(argc == 4, "usage: witness export|import input-or-dash output"); router(); boundaries();
  auto game = std::make_unique<Game>();
  if (std::string(argv[1]) == "export") populate(*game);
  else { require(std::string(argv[1]) == "import", "explicit import command"); const auto bytes = read(argv[2]); require(load(*game, bytes), "old-version save accepted by untouched production reader"); }
  const auto bytes = saved(*game); write(argv[3], bytes);
  for (size_t byte = 0; byte < bytes.size(); ++byte) {
    auto damaged = bytes; damaged[byte] ^= 1;
    require(!load(*game, damaged), "one-byte corruption rejected");
    require(saved(*game) == bytes, "corrupt import is atomic");
  }
  auto roundtrip = std::make_unique<Game>(); require(load(*roundtrip, bytes), "new-version roundtrip");
  auto again = saved(*roundtrip);
#if PROBE_CAVERN
  require(again == bytes, "CAV3 bytes exactly roundtrip");
#else
  for (size_t i = 0; i < 60; ++i) if (i < 40 || i >= 44) require(again[i] == bytes[i], "VEX2 fields roundtrip except declared revision and CRC");
  require(CampaignProgress::get(again.data()+40) == CampaignProgress::get(bytes.data()+40)+1u, "VEX2 import increments revision once");
#endif
  std::cout << "{\"result\":\"PASS\",\"checks\":" << checks << ",\"record_bytes\":64,\"core\":\"" << (PROBE_CAVERN ? "CAV3" : "VEX2") << "\",\"clean_world_available\":" << (HAS_CLEAN_WORLD ? "true" : "false") << ",\"frontier_v2_roundtrips\":" << frontierRoundtrips << ",\"frontier_recipe1_migrations\":" << frontierMigrations << ",\"classification\":\"native witness\",\"physical\":\"NOT RUN\"}\n";
}
