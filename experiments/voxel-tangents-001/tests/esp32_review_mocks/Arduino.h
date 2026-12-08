#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <string>

// Host-only hardware doubles. Tests include the real ESP32 adapter and queue;
// these definitions supply observations and raw samples, never game behavior.
namespace esp32_review {
inline uint64_t clockUs=0;
inline bool lcdReady=true,touchBeginResult=true,workerBeginResult=true;
inline bool touched=false;
inline int rawX=2050,rawY=2050,rawZ=1000;
inline int touchCS=-1,touchRotation=-1,displayRotation=-1,displayDepth=16;
inline int spiBus=-1,spiSclk=-1,spiMiso=-1,spiMosi=-1,spiCS=-1;
inline int lcdSclk=-1,lcdMiso=-1,lcdMosi=-1,lcdDC=-1,lcdCS=-1,lcdClock=0,lcdHost=-1;
inline int width=320,height=240;
inline unsigned clockPerSubmit=0;
inline unsigned rowJobs=0,projectionJobs=0;
inline uint32_t displayHash=2166136261u;
inline std::string lcdMessages,serialMessages,serialInput;
}
constexpr int VSPI=3,SPI2_HOST=2,SPI_DMA_CH_AUTO=-1;
constexpr int HIGH=1,LOW=0,INPUT_PULLUP=2,OUTPUT=3;
constexpr unsigned TFT_BLACK=0,TFT_ORANGE=0xfd20;
template<class T> T constrain(T x,T lo,T hi){return std::max(lo,std::min(hi,x));}
inline uint32_t millis(){return uint32_t(esp32_review::clockUs/1000);}
inline uint32_t micros(){return uint32_t(esp32_review::clockUs);}
inline void delay(unsigned ms){esp32_review::clockUs+=uint64_t(ms)*1000;}
inline void pinMode(int,int){}inline void digitalWrite(int,int){}
inline int digitalRead(int){return HIGH;}
inline void ledcSetup(int,int,int){}inline void ledcAttachPin(int,int){}inline void ledcWrite(int,int){}
struct SerialDouble {
 void begin(int){}int available(){return int(esp32_review::serialInput.size());}
 int read(){if(esp32_review::serialInput.empty())return -1;const unsigned char c=esp32_review::serialInput.front();esp32_review::serialInput.erase(0,1);return c;}
 template<class...A> int printf(const char* format,A...args){char s[2048];const int n=std::snprintf(s,sizeof(s),format,args...);esp32_review::serialMessages+=s;return n;}
 void println(const char* s){esp32_review::serialMessages+=s;esp32_review::serialMessages+='\n';}
};
inline SerialDouble Serial;
struct ESPDouble {unsigned getFreeHeap(){return 180000;}unsigned getMinFreeHeap(){return 150000;}};
inline ESPDouble ESP;
