#include "visions/app.h"
#include "visions/population/voxel_route_audit.h"
#include <cassert>
#include <climits>
#include <iostream>
#include <vector>
using namespace visions;
static auto pose(const App& a) {
  population::VoxelRouteAudit result{};
  assert(population::inspectExpeditionRoute(*a.scene(),result));
  return result;
}
static std::vector<uint16_t> render(App& a){
  std::vector<uint16_t> buf(kWidth*kHeight);
  for(int y=0;y<kHeight;++y)a.scene()->renderSpan(0,y,kWidth,buf.data()+y*kWidth,a.renderContext());
  return buf;
}
static void start(App& app, unsigned preset,bool travel){
  assert(app.select(findScene("renaissance"),preset));
  app.setPalette(preset==0?2:6);
  app.setHud(false);
  if(travel) assert(app.scene()->beginTravel());
  else for(int i=0;i<240;++i)app.step();
}
static int crossing(App& app){
  for(int i=0;i<3000;++i){
    app.step();
    const int result=app.scene()->takeTravelExit();
    if(result>=0){assert(app.scene()->takeTravelExit()<0);return result;}
  }
  return -1;
}
int main(){
  std::vector<unsigned char> a(kSceneArenaCapacity),b(kSceneArenaCapacity);
  App stock(a.data(),a.size()),travel(b.data(),b.size());
  start(stock,0,true);start(travel,1,true);
  const auto crystal_start=pose(stock).x_q8,basalt_start=pose(travel).x_q8;
  for(int i=0;i<40;++i){stock.step();travel.step();}
  assert(pose(stock).x_q8-crystal_start==600);
  assert(pose(travel).x_q8-basalt_start==180);
  auto basalt_forward=pose(travel).x_q8;
  travel.input({true,true,160,100,1});
  travel.input({true,false,0,0,2});
  for(int i=0;i<40;++i)travel.step();
  assert(pose(travel).x_q8-basalt_forward==-180);
  assert(pose(travel).x_q8==basalt_start);
  std::cout<<"Basalt 180 vs Crystal 600 Q8/40 ticks; Basalt reverse -180"<<std::endl;
  start(stock,1,true);start(travel,1,true);
  travel.input({true,true,56,100,1});
  for(int i=0;i<40;++i){stock.step();travel.step();}
  assert(pose(travel).x_q8<pose(stock).x_q8 && pose(travel).y_q8<pose(stock).y_q8);
  start(stock,1,true);start(travel,1,true);
  travel.input({true,true,264,100,1});
  for(int i=0;i<40;++i){stock.step();travel.step();}
  assert(pose(travel).x_q8<pose(stock).x_q8 && pose(travel).y_q8>pose(stock).y_q8);
  start(travel,1,true);
  assert(crossing(travel)==0 && pose(travel).x_q8>=50*256);
  std::cout<<"Basalt steering arcs retained; slower forward portal reached"<<std::endl;
  for(unsigned preset:{0,1}){
    start(stock,preset,false);start(travel,preset,true);
    assert(render(stock)==render(travel));
  }
  start(travel,0,true);start(stock,0,true);
  int x=pose(travel).x_q8;
  travel.input({false,true,160,100,1});
  travel.step();
  assert(pose(travel).x_q8-x==15);
  start(travel,0,true);start(stock,0,true);
  travel.input({true,true,54,100,2});
  for(int i=0;i<40;++i){travel.step();stock.step();}
  auto left=pose(travel),center=pose(stock);
  assert(left.x_q8<center.x_q8 && left.y_q8<center.y_q8);
  const int straight_x=center.x_q8;
  travel.input({true,false,0,0,3});
  start(travel,0,true);start(stock,0,true);
  travel.input({true,true,265,100,4});
  for(int i=0;i<40;++i){travel.step();stock.step();}
  auto right=pose(travel);center=pose(stock);

  std::cout<<"Projected x after 40 frames (left/straight/right): "<<left.x_q8<<"/"<<center.x_q8<<"/"<<right.x_q8<<std::endl;
  std::cout<<"Y left/straight/right: "<<left.y_q8<<"/"<<center.y_q8<<"/"<<right.y_q8<<std::endl;
  assert(right.x_q8 < straight_x && left.x_q8-right.x_q8 >= -2 && left.x_q8-right.x_q8 <= 2 && right.y_q8>center.y_q8);
  travel.input({true,false,0,0,5});
  x=pose(travel).x_q8;travel.step();assert(pose(travel).x_q8>x);
  for(int i=0;i<45;++i)travel.step();
  x=pose(travel).x_q8;travel.step();assert(pose(travel).x_q8-x==15);
  travel.input({true,true,160,100,6});travel.input({true,true,161,100,7});
  x=pose(travel).x_q8;travel.step();assert(pose(travel).x_q8-x==-15);
  travel.input({true,false,0,0,8});travel.input({true,true,160,100,9});
  x=pose(travel).x_q8;travel.step();assert(pose(travel).x_q8-x==15);
  start(travel,0,true);
  const auto before_menu=travel.generation();
  travel.input({true,true,25,16,12});travel.input({true,false,25,16,13});
  assert(!travel.hud() && before_menu==travel.generation());
  assert(travel.action(Action::Hud) && travel.hud());
  travel.input({true,true,160,120,20});travel.input({true,false,160,120,25});
  assert(!travel.hud());
  x=pose(travel).x_q8;travel.step();assert(pose(travel).x_q8-x==15);
  assert(travel.action(Action::Hud) && travel.hud());
  travel.input({true,true,282,16,30});travel.input({true,false,282,16,34});
  assert(travel.generation()==before_menu+1);
  assert(travel.action(Action::Hud) && !travel.hud());
  start(travel,0,true);const auto generation=travel.generation();
  int to=crossing(travel);assert(to==1 && (pose(travel).x_q8>=45*256));
  start(travel,unsigned(to),true);assert(travel.generation()==generation+1);
  travel.input({true,true,160,100,10});travel.input({true,false,0,0,11});
  to=crossing(travel);assert(to==0 && (pose(travel).x_q8<=13*256));
  start(travel,unsigned(to),true);assert(travel.generation()==generation+2);
  assert(travel.arenaUsed()==101376);
  std::cout<<"PASS: two pixel-identical stock entrances; continuous travel; both projected course arcs; one-shot reverse; reciprocal coordinates; existing App loader increments two generations; menu input isolated from travel; arena unchanged\n";
}
