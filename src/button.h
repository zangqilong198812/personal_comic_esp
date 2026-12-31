#pragma once
#include <stdint.h>

enum class Gesture { None, Bookmark, Toggle, Hotspot, Sleep };
struct Button {
  uint32_t changed=0, down=0, up=0;
  bool raw=false, held=false, pending=false;
  Gesture tick(bool pressed,uint32_t now) {
    if(pressed!=raw){raw=pressed;changed=now;}
    if(raw!=held && now-changed>=35){
      held=raw;
      if(held) down=now;
      else {
        const uint32_t ms=now-down;
        if(ms>=3000){pending=false;return ms>=8000?Gesture::Sleep:Gesture::Hotspot;}
        if(pending){pending=false;return Gesture::Toggle;}
        pending=true;up=now;
      }
    }
    if(pending && !held && !raw && now-up>=350){
      pending=false;return Gesture::Bookmark;
    }
    return Gesture::None;
  }
};
