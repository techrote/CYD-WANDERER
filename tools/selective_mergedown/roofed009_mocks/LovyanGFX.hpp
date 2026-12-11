#pragma once
#include <Arduino.h>
#include <cstdio>
#include <cstdlib>
namespace lgfx {
// This archival harness models the existing adapter path only. It must never
// turn a mock GRAM/clock operation into apparent physical probe acceptance.
[[noreturn]] inline void unsupportedHistoricalProbe(const char* operation){
 std::fprintf(stderr,"Historical009 hardware probe is not modeled: %s\n",operation);
 std::abort();
}
class Bus_SPI {
public:
 struct Config {int spi_host=0,spi_mode=0,freq_write=0,freq_read=0,dma_channel=0,pin_sclk=0,pin_mosi=0,pin_miso=0,pin_dc=0;bool spi_3wire=false,use_lock=false;};
 Config config() const{return {};}
 void setClock(uint32_t){unsupportedHistoricalProbe("Bus_SPI::setClock");}
 void config(const Config& c){esp32_review::lcdSclk=c.pin_sclk;esp32_review::lcdMosi=c.pin_mosi;esp32_review::lcdMiso=c.pin_miso;esp32_review::lcdDC=c.pin_dc;esp32_review::lcdClock=c.freq_write;esp32_review::lcdHost=c.spi_host;}
};
class Panel_ILI9341_2 {
public:
 struct Config {int pin_cs=0,pin_rst=0,pin_busy=0;bool invert=false,bus_shared=false;};
 Config config()const{return {};}
 void config(const Config& c){esp32_review::lcdCS=c.pin_cs;}
 void setBus(Bus_SPI*){}
};
class LGFX_Device {
public:
 void setPanel(Panel_ILI9341_2*){}bool init(){return esp32_review::lcdReady;}
 void setRotation(int r){esp32_review::displayRotation=r;}
 void setColorDepth(int d){esp32_review::displayDepth=d;}int getColorDepth()const{return esp32_review::displayDepth;}
 int width()const{return esp32_review::width;}int height()const{return esp32_review::height;}
 void setSwapBytes(bool){}void initDMA(){}void fillScreen(unsigned){}
 void waitDMA(){unsupportedHistoricalProbe("LGFX_Device::waitDMA");}
 void readRect(int,int,int,int,uint16_t*){unsupportedHistoricalProbe("LGFX_Device::readRect");}
 void setTextColor(unsigned){}void setTextSize(int){}void setCursor(int,int){}
 void println(const char* s){esp32_review::lcdMessages+=s;esp32_review::lcdMessages+='\n';}
};
}
