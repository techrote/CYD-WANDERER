#include "board.h"
#include "esp_heap_caps.h"

using namespace wander;
visions::board::Display lcd;
visions::board::Touch touch;
Walk walk;
Frame frame;
constexpr int rows=8;
uint16_t *strip=nullptr;
bool ready=false,touchReady=false,pressed=false,ignore=false;
int startX=0,startY=0;
float startYaw=0;
uint32_t lastFrame=0,lastTouch=0,count=0,renderUs=0,maxUs=0;
void tap(int x,int y){
  bool ok=walk.tap(x,y);
  Serial.printf("tap x=%d y=%d accepted=%d target=%.2f,%.2f\n",x,y,ok,walk.target.x,walk.target.z);
}
void tapPoint(Point p){
  const auto q=walk.camera.transform(p);
  if(q.z<1){Serial.println("target behind camera");return;}
  tap(int(std::lround(W/2+focal*q.x/q.z)),int(std::lround(horizon+eye*focal/q.z)));
}
void status(){
  Serial.printf("scene=%u switches=%u arrivals=%u pos=%.2f,%.2f moving=%d touch=%d frames=%u render_us_mean=%u max=%u free=%u\n",
    walk.scene,walk.changes,walk.arrivals,walk.camera.p.x,walk.camera.p.z,walk.moving,touchReady,count,count?renderUs/count:0,maxUs,(unsigned)ESP.getFreeHeap());
}
void setup(){
  Serial.begin(115200);
  pinMode(21,OUTPUT);digitalWrite(21,LOW);
  strip=(uint16_t*)heap_caps_malloc(W*rows*sizeof(uint16_t),MALLOC_CAP_DMA|MALLOC_CAP_INTERNAL);
  if(!strip || !lcd.init()){Serial.println("WANDERER start failed: DMA allocation or LCD init");return;}
  lcd.setRotation(5);lcd.setColorDepth(16);lcd.setSwapBytes(false);
  if(lcd.width()!=W || lcd.height()!=H){Serial.println("WANDERER start failed: LCD dimensions");return;}
  lcd.initDMA();lcd.fillScreen(TFT_BLACK);digitalWrite(21,HIGH);
  touchReady=touch.begin();ready=true;
  Serial.printf("CYD-WANDERER crystal-001 selftest=%s touch=%d\n",selfTest()?"PASS":"FAIL",touchReady);
}
void loop(){
  if(!ready){delay(10);return;}
  const uint32_t now=millis();
  if(now-lastTouch>=12){
    lastTouch=now;
    if(touchReady){
      const auto s=touch.sample();
      if(s.valid){
        if(!s.down&&walk.needsRelease){walk.needsRelease=false;pressed=false;ignore=false;}
        else if(s.down&&!walk.needsRelease){
          if(!pressed){pressed=true;ignore=false;startX=s.x;startY=s.y;startYaw=walk.camera.yaw;}
          if(abs(s.x-startX)>12)ignore=true;
          if(ignore)walk.camera.angle(std::max(-0.65f,std::min(0.65f,startYaw-(s.x-startX)*0.0035f)));
        }else if(!s.down&&pressed){pressed=false;if(!ignore)tap(startX,startY);}
      }
    }else walk.needsRelease=false;
  }
  while(Serial.available()){
    const int c=Serial.read();
    if(c=='?')status();
    // Fixed commissioning inputs, not an independent movement/scene path.
    if(c=='o')tapPoint({-1.7f,7.2f});
    if(c=='c')tapPoint({-3.2f,14.4f});
    if(c=='l')tapPoint(gate);
    if(c=='w')tap(290,115);
  }
  if(now-lastFrame<40){delay(1);return;}
  const float dt=lastFrame?float(now-lastFrame)*0.001f:0.04f;
  lastFrame=now;
  const auto before=walk.arrivals;
  if(walk.step(dt))Serial.printf("no-reset scene switch=%u generation=%u\n",walk.scene,walk.changes);
  else if(walk.arrivals!=before)Serial.printf("arrived %.2f,%.2f\n",walk.camera.p.x,walk.camera.p.z);
  const auto begin=micros();
  frame.build(walk,now);
  lcd.startWrite();
  for(int y=0;y<H;y+=rows){
    for(int k=0;k<rows;++k)frame.row(y+k,strip+k*W);
    lcd.pushImage(0,y,W,rows,strip);
  }
  lcd.endWrite();
  const uint32_t elapsed=micros()-begin;
  if(count>=100000){count=0;renderUs=0;maxUs=0;}
  ++count;renderUs+=elapsed;maxUs=std::max(maxUs,elapsed);
}

