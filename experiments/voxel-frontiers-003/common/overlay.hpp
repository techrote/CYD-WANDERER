#pragma once
#include "contracts.hpp"
#include <cstring>

namespace tangents::overlay {
// Compact, authored 5x7 glyphs. Each byte is one row, MSB on the left.
inline uint8_t glyph(char c,int row) {
  static constexpr uint8_t letters[36][7]={
    {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{31,4,4,4,4,4,31},
    {7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
    {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
    {14,17,17,15,1,1,14}};
  if(c>='a'&&c<='z')c=char(c-'a'+'A');
  if(c>='A'&&c<='Z')return letters[c-'A'][row];
  if(c>='0'&&c<='9')return letters[26+c-'0'][row];
  if(c=='-')return row==3?14:0;
  if(c=='+')return row==3?14:((row==2||row==4)?4:0);
  if(c=='/')return uint8_t(1u<<(row*4/6));
  if(c==':')return row==2||row==5?4:0;
  if(c=='.')return row==6?4:0;
  if(c=='?'){static constexpr uint8_t q[7]={14,17,1,2,4,0,4};return q[row];}
  return 0;
}
inline void fill(int y,int x,int n,uint16_t* out,int bx,int by,int bw,int bh,uint16_t color) {
  if(y<by||y>=by+bh)return;
  const int lo=clamp(bx-x,0,n),hi=clamp(bx+bw-x,0,n);
  for(int i=lo;i<hi;++i)out[i]=color;
}
inline void text(int y,int x,int n,uint16_t* out,int tx,int ty,const char* value,uint16_t color,int maxChars=52) {
  if(y<ty||y>=ty+7||!value)return;
  for(int c=0;value[c]&&c<maxChars;++c) {
    const int gx=tx+c*6;if(gx>=x+n)break;if(gx+5<=x)continue;
    const uint8_t bits=glyph(value[c],y-ty);
    for(int p=0;p<5;++p)if((bits&(16u>>p))&&gx+p>=x&&gx+p<x+n)out[gx+p-x]=color;
  }
}
inline uint16_t dim(uint16_t p){return uint16_t((p&0xf7deu)>>1);}
}
