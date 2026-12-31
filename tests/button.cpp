#include "../src/button.h"
#include <cassert>
#include <cstdio>

int main(){
  using G=Gesture;
  Button b;
  uint32_t t=0;
  auto tick=[&](bool raw,uint32_t dt,G expected=G::None){
    t+=dt;
    assert(b.tick(raw,t)==expected);
  };
  auto press=[&](unsigned duration,G action=G::None){
    tick(true,5); tick(true,35);
    tick(false,duration-35); tick(false,35,action);
  };
  tick(true,10);tick(false,12);tick(false,500); // bounce
  press(90);tick(false,349);tick(false,1,G::Bookmark);
  press(90);tick(false,100);press(110,G::Toggle);tick(false,500);
  press(3000,G::Hotspot);press(7999,G::Hotspot);press(8000,G::Sleep);
  t=UINT32_MAX-1500;
  press(8200,G::Sleep);
  puts("Button debounce, click, double, hold and millis wrap OK");
}
