#pragma once
#include <Arduino.h>
#include <SPI.h>
struct TS_Point {int16_t x=0,y=0,z=0;};
class XPT2046_Touchscreen {
public:
 explicit XPT2046_Touchscreen(int cs){esp32_review::touchCS=cs;}
 bool begin(SPIClass&){return esp32_review::touchBeginResult;}
 void setRotation(int rotation){esp32_review::touchRotation=rotation;}
 bool touched(){return esp32_review::touched;}
 TS_Point getPoint(){return {int16_t(esp32_review::rawX),int16_t(esp32_review::rawY),int16_t(esp32_review::rawZ)};}
};
