#pragma once
#include "contracts.hpp"
#include <cmath>

namespace tangents {
enum class Mode : uint8_t { Aviator=0, Sideworld=1, Isometric=2 };
enum class Key : uint8_t { Left, Right, Up, Down, Action, Alternate, Brake, Recenter, Faster, Slower, Count };
enum class UiCommand : uint8_t { None, Menu, Resume, Restart, NextScene, Quality, Calm, Help };

// One single-contact gesture owns its region until release. No edge can leak
// through a menu/scene transition. Invalid acquisition requires a valid release.
class InputRouter {
 public:
  void mode(Mode mode) { mode_=mode; fence(); }
  void expeditionActions(bool value){expeditionActions_=value;fence();}
  void modal(bool value) { modal_=value; fence(); }
  // Roofed Atlas clean view: remove invisible menu/footer hitboxes and
  // give the full viewport to the same world drag.
  void cleanWorld(bool value) { cleanWorld_=value;fence(); }
  void fence() {
    blockedKeys_|=keys_; pressed_=0; pointerTap_=false;
    capture_=Capture::None; pointerFence_=pointerFence_||pointerDown_; dx_=dy_=0;
    command_=UiCommand::None;
  }
  void cancel() {
    blockedKeys_|=keys_; pressed_=0; pointerTap_=false;
    pointerFence_=true; capture_=Capture::None; dx_=dy_=0;command_=UiCommand::None;
  }
  void key(Key key, bool down) {
    const unsigned index=unsigned(key); if(index>=unsigned(Key::Count))return;
    const uint32_t bit=1u<<index;
    if(!down){keys_&=~bit;blockedKeys_&=~bit;return;}
    if(keys_&bit)return; // key repeat never creates another edge
    keys_|=bit;
    if(modal_||(blockedKeys_&bit))return;
    if(key==Key::Action)pressed_|=Action;
    if(key==Key::Alternate)pressed_|=Alternate;
    if(key==Key::Recenter)pressed_|=Recenter;
  }
  void pointer(bool down,int x,int y,bool valid=true) {
    if(!valid||x<0||x>=Width||y<0||y>=Height){cancel();return;}
    if(!down) {
      if(pointerDown_){const int mx=x-startX_,my=y-startY_;const unsigned finalTravel=unsigned(mx*mx+my*my);if(finalTravel>travel_)travel_=finalTravel;}
      if(pointerDown_&&!pointerFence_&&capture_!=Capture::None&&travel_<=64)release(x,y);
      pointerDown_=false;pointerFence_=false;capture_=Capture::None;jumpGesture_=false;dx_=dy_=0;return;
    }
    if(pointerFence_){pointerDown_=true;return;}
    if(!pointerDown_) {
      pointerDown_=true;startX_=lastX_=x;startY_=lastY_=y;travel_=0;jumpGesture_=false;
      if(modal_){capture_=Capture::Modal;modalRow_=(x>=30&&x<290&&y>=32&&y<224)?(y-32)/32:-1;}
      else if(cleanWorld_)capture_=Capture::World;
      else if(y<16&&x>=272)capture_=Capture::Menu;
      else if(y>=216){capture_=Capture::Footer;footer_=x/80;}
      else if(mode_==Mode::Aviator&&expeditionActions_&&x>=264&&y>=176&&y<203)capture_=Capture::Secondary;
      else if(expeditionActions_&&y<(mode_==Mode::Aviator?40:28)){capture_=Capture::None;} // new-chapter objective strip is UI, never terrain picking
      else if(y>=16){capture_=Capture::World;}
      return;
    }
    lastX_=x;lastY_=y;
    const int mx=x-startX_,my=y-startY_;
    travel_=unsigned(mx*mx+my*my)>travel_?unsigned(mx*mx+my*my):travel_;
    const bool walking=mode_==Mode::Sideworld&&
      (capture_==Capture::World||(capture_==Capture::Footer&&(footer_==0||footer_==3)));
    if(capture_==Capture::World||walking) {
      dx_=clamp(float(mx)/64.0f,-1.0f,1.0f);
      dy_=clamp(float(-my)/56.0f,-1.0f,1.0f);
      // Return near the original contact to rearm. Hysteresis lets one
      // resistive contact walk and jump repeatedly without edge chatter.
      if(walking){
        if(my>-6)jumpGesture_=false;
        if(my<=-18&&!jumpGesture_){pressed_|=Action;jumpGesture_=true;}
      }
    }
  }
  Input consume() {
    Input i;
    if(!modal_) {
      const uint32_t active=keys_&~blockedKeys_;
      const auto held=[&](Key k){return (active&(1u<<unsigned(k)))!=0;};
      i.x=float(held(Key::Right))-float(held(Key::Left));
      i.y=float(held(Key::Up))-float(held(Key::Down));
      i.throttle=float(held(Key::Faster))-float(held(Key::Slower));
      if(held(Key::Action))i.held|=Action;
      if(held(Key::Alternate))i.held|=Alternate;
      if(held(Key::Brake))i.held|=Brake;
      if(held(Key::Recenter))i.held|=Recenter;
      if(pointerDown_&&!pointerFence_&&capture_==Capture::World) {
        if(mode_==Mode::Aviator){i.x=dx_;i.y=dy_;}
        if(mode_==Mode::Sideworld){i.x=startX_<145?-1.f:(startX_>175?1.f:0.f);i.y=dy_;if(dy_>.25f)i.held|=Action;}
      }
      if(pointerDown_&&!pointerFence_&&capture_==Capture::Footer) {
        if(mode_==Mode::Aviator){if(footer_==0)i.throttle=-1;if(footer_==3)i.throttle=1;if(footer_==2)i.held|=Brake;}
        if(mode_==Mode::Sideworld){if(footer_==0)i.x=-1;if(footer_==3)i.x=1;if(footer_==0||footer_==3)i.y=dy_;if((footer_==0||footer_==3)&&dy_>.25f)i.held|=Action;}
        if(mode_==Mode::Isometric&&footer_==0)i.held|=Brake;
      }
      i.pressed=pressed_;i.pointerPressed=pointerTap_;
      i.pointerDown=pointerDown_&&!pointerFence_&&capture_==Capture::World;
      i.pointerX=int16_t(tapX_);i.pointerY=int16_t(tapY_);
    }
    pressed_=0;pointerTap_=false;return i;
  }
  UiCommand command(){const auto c=command_;command_=UiCommand::None;return c;}
  bool fenced() const{return pointerFence_||blockedKeys_;}
 private:
  enum class Capture:uint8_t{None,World,Footer,Menu,Modal,Secondary};
  void release(int x,int y) {
    jumpGesture_=false;
    if(capture_==Capture::Secondary&&x>=264&&y>=176&&y<203){pressed_|=Alternate;return;}
    if(capture_==Capture::Menu&&y<16&&x>=272){command_=UiCommand::Menu;return;}
    if(capture_==Capture::Modal) {
      if(x<30||x>=290||y<32||y>=224)return;
      const int row=(y-32)/32;if(row!=modalRow_)return;
      constexpr UiCommand commands[]={UiCommand::Resume,UiCommand::NextScene,UiCommand::Restart,UiCommand::Quality,UiCommand::Calm,UiCommand::Help};
      command_=commands[row];return;
    }
    if(capture_==Capture::Footer&&y>=216&&x/80==footer_) {
      if(mode_==Mode::Aviator&&footer_==1)pressed_|=Action;
      if(mode_==Mode::Sideworld&&footer_==1)pressed_|=Action;
      if(mode_==Mode::Sideworld&&footer_==2)pressed_|=Alternate;
      if(mode_==Mode::Isometric&&footer_==1)pressed_|=Action;
      if(mode_==Mode::Isometric&&footer_==2)pressed_|=Alternate;
      if(mode_==Mode::Isometric&&footer_==3)pressed_|=Recenter;
      return;
    }
    if(cleanWorld_&&capture_==Capture::World&&mode_==Mode::Aviator){pressed_|=Action;return;}
    if(capture_==Capture::World&&mode_==Mode::Isometric){pointerTap_=true;tapX_=x;tapY_=y;}
  }
  Mode mode_=Mode::Aviator;
  Capture capture_=Capture::None;
  UiCommand command_=UiCommand::None;
  uint32_t keys_=0,blockedKeys_=0,pressed_=0;
  bool modal_=false,pointerDown_=false,pointerFence_=false,pointerTap_=false,jumpGesture_=false;
  int startX_=0,startY_=0,lastX_=0,lastY_=0,tapX_=0,tapY_=0,footer_=0,modalRow_=-1;
  bool expeditionActions_=false,cleanWorld_=false;
  unsigned travel_=0;
  float dx_=0,dy_=0;
};
}
