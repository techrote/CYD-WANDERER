#pragma once
#include <Arduino.h>
class SPIClass {
public:
 explicit SPIClass(int bus){esp32_review::spiBus=bus;}
 void begin(int sclk=-1,int miso=-1,int mosi=-1,int cs=-1){
  if(sclk>=0){esp32_review::spiSclk=sclk;esp32_review::spiMiso=miso;esp32_review::spiMosi=mosi;esp32_review::spiCS=cs;}
 }
};
