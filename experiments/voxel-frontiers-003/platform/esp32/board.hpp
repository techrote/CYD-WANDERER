#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <LovyanGFX.hpp>
#include <XPT2046_Touchscreen.h>
namespace tangents::board {
// Pin/orientation facts preserved from CYD-WANDER e376edd06ef5 and the native
// VISI0NS lineage. Retained Diviner MIT notice is in vendor/notices/.
struct TouchSample {int x=0,y=0;bool down=false,valid=false;};
class Display final:public lgfx::LGFX_Device {
 public:explicit Display(uint32_t readHz=8000000){auto b=bus_.config();b.spi_host=SPI2_HOST;b.spi_mode=0;b.freq_write=TANGENTS_LCD_HZ;b.freq_read=readHz;b.spi_3wire=false;b.use_lock=true;b.dma_channel=SPI_DMA_CH_AUTO;b.pin_sclk=14;b.pin_mosi=13;b.pin_miso=12;b.pin_dc=2;bus_.config(b);panel_.setBus(&bus_);auto p=panel_.config();p.pin_cs=15;p.pin_rst=-1;p.pin_busy=-1;p.invert=true;p.bus_shared=false;panel_.config(p);setPanel(&panel_);}
 void setWriteClock(uint32_t hz){bus_.setClock(hz);}
 private:lgfx::Bus_SPI bus_;lgfx::Panel_ILI9341_2 panel_;
};
class Touch {
 public:Touch():spi_(VSPI),touch_(33){}
 bool begin(){spi_.begin(25,39,32,33);ready_=touch_.begin(spi_);touch_.setRotation(0);return ready_;}
 TouchSample sample(){TouchSample s;s.valid=ready_;s.x=lastX_;s.y=lastY_;if(!ready_)return s;s.down=touch_.touched();if(s.down){const TS_Point p=touch_.getPoint();if(p.x<0||p.y<0||p.x>4095||p.y>4095||p.z<0){s.valid=false;return s;}s.x=lastX_=scale(p.y,320);s.y=lastY_=scale(4100-p.x,240);}return s;}
 private:static int scale(int raw,int extent){return constrain(raw-200,0,3700)*(extent-1)/3700;}
 SPIClass spi_;XPT2046_Touchscreen touch_;bool ready_=false;int lastX_=0,lastY_=0;
};
}
