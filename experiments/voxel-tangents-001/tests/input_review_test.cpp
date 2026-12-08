#include "../common/input.hpp"
#include <cassert>
#include <cstdio>
using namespace tangents;

int main() {
  // A coalesced gesture can contain only down and up. Its final displacement
  // must count even if polling/browser event coalescing omitted every move.
  {
    InputRouter input;input.mode(Mode::Isometric);
    input.pointer(true,100,100);input.pointer(false,200,100);
    assert(!input.consume().pointerPressed);
    input.pointer(true,100,100);input.pointer(false,106,104);
    auto state=input.consume();assert(state.pointerPressed&&state.pointerX==106&&state.pointerY==104);
    assert(!input.consume().pointerPressed);
  }
  // Invalid acquisition cannot become a valid press just because a scene or
  // menu transition fenced the router while no pointer had yet been held.
  {
    InputRouter input;input.cancel();input.mode(Mode::Isometric);input.modal(false);
    assert(input.fenced());
    input.pointer(true,100,100);assert(input.fenced());
    input.pointer(false,100,100);assert(!input.consume().pointerPressed);
    assert(!input.fenced());
    input.pointer(true,100,100);input.pointer(false,100,100);
    assert(input.consume().pointerPressed);
  }
  // Very short movement across a modal row boundary cannot activate a row
  // different from the one captured on contact acquisition.
  {
    InputRouter input;input.modal(true);
    input.pointer(true,100,63);input.pointer(false,100,65);
    assert(input.command()==UiCommand::None);
    input.pointer(true,100,70);input.pointer(false,100,71);
    assert(input.command()==UiCommand::NextScene);
  }
  // Cancellation invalidates an already queued command as well as gameplay
  // edges. Hardware queues can encounter an invalid sample before dispatch.
  {
    InputRouter input;
    input.pointer(true,290,8);input.pointer(false,290,8);input.cancel();
    assert(input.command()==UiCommand::None);
    input.pointer(false,290,8); // physical release clears acquisition fence
    input.pointer(true,290,8);input.pointer(false,290,8);
    assert(input.command()==UiCommand::Menu);
  }
  {
    InputRouter input;input.key(Key::Right,true);assert(input.consume().x==1);
    input.mode(Mode::Sideworld);assert(input.consume().x==0);
    input.key(Key::Right,true);assert(input.consume().x==0); // repeat is not release
    input.key(Key::Right,false);input.key(Key::Right,true);assert(input.consume().x==1);
    input.key(Key::Right,false);input.key(Key::Action,true);
    auto state=input.consume();assert((state.pressed&Action)&&(state.held&Action));
    input.key(Key::Action,true);assert(input.consume().pressed==0);
    input.modal(true);assert(input.consume().held==0);
    input.modal(false);assert(input.consume().held==0);
    input.key(Key::Action,false);input.key(Key::Action,true);assert(input.consume().pressed&Action);
  }
  // The retained physical release coordinate contract: footer gestures retain
  // their captured owner and never leak a world selection or another button.
  {
    InputRouter input;input.mode(Mode::Isometric);
    input.pointer(true,120,228);input.pointer(false,120,228);
    auto state=input.consume();assert(state.pressed==Action&&!state.pointerPressed);
    input.pointer(true,79,228);input.pointer(false,81,228);
    state=input.consume();assert(state.pressed==0&&!state.pointerPressed);
    input.pointer(true,120,200);input.pointer(false,120,220);
    state=input.consume();assert(state.pressed==0&&!state.pointerPressed);
  }
  {
    InputRouter input;input.mode(Mode::Isometric);
    input.pointer(true,100,100);input.pointer(false,100,100);
    input.mode(Mode::Aviator);assert(!input.consume().pointerPressed);
  }
  std::puts("INPUT INDEPENDENT REVIEW PASS");
}
