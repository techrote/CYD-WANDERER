// Host-only direct arithmetic witness; production compiles cavern.cpp by itself.
#include "cavern.cpp"
#include <iostream>
int main(){
 using tangents::cavern::exactNativeU;
 unsigned differs=0;
 for(int x=0;x<320;++x){
  volatile float coord=x+.5f-160.f, denom=220.f;
  const float native=coord/denom, cached=exactNativeU(x);
  if(std::memcmp(&native,&cached,sizeof(float))!=0)return 1;
  const float shifted=exactNativeU((x+1)%320);
  differs+=std::memcmp(&native,&shifted,sizeof(float))!=0;
 }
 if(differs!=320)return 2;
 std::cout<<"320 bit-exact native columns; all 320 one-column shifts detected\n";
}
