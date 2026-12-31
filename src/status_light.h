#pragma once
#include <esp32-hal-ledc.h>

// D1 -> prewired warm-white LED with series resistor -> GND.
namespace light {
constexpr uint8_t pin=D1;
static_assert(pin==2 && pin!=LED_BUILTIN);
bool ready=false, testing=false, wasBusy=false, success=false;
uint32_t testStart, ended;
int previous=-1;

uint8_t breathe(uint32_t ms) {
  int phase=ms%3000;
  int ramp=phase<1500 ? phase : 3000-phase;
  return 42+146*ramp*ramp/2250000;
}
uint8_t savedPulse(uint32_t ms) {
  if(ms>=1000) return 0;
  int phase=ms%500;
  return phase<200 ? phase*160/200 : (500-phase)*160/300;
}
uint8_t alarm(uint32_t ms) {return ms%300<120 ? 175 : 0;}

bool writeDuty(uint8_t value) {
  if(previous==value) return true;
  if(!ledcWrite(pin,value)) return false;
  previous=value;
  return true;
}
void begin() {
  ready=ledcAttach(pin,4000,8) && writeDuty(0);
}
void test() {
  if(!ready || active || testing) {Serial.println("ERR LED_BUSY_OR_UNAVAILABLE");return;}
  testing=true;
  testStart=millis();
  Serial.println("LED TEST");
}
void update() {
  if(!ready || !gate || !xSemaphoreTake(gate,0)) return;
  bool busy=active, sd=sdMode;
  bool fault=sd ? card::error.load()!=0 : failed.load();
  bool writing=card::writing;
  bool saved=sd ? card::saved.load()>0 : used.load()>0;
  xSemaphoreGive(gate);
  uint32_t now=millis();
  if(wasBusy && !busy) {ended=now;success=saved && !fault;}
  wasBusy=busy;
  if(busy) testing=false;
  uint8_t duty=0;
  if(testing && previous>=0 && ledcRead(pin)!=uint32_t(previous)) {
    testing=false;
    Serial.println("ERR LED_READBACK");
    previous=-1;
  }
  if(testing) {
    uint32_t t=now-testStart;
    if(t<1000) duty=22;
    else if(t<4000) duty=breathe(t-1000);
    else if(t<5000) duty=savedPulse(t-4000);
    else if(t<5900) duty=alarm(t-5000);
    else if(t>=6000) {testing=false;Serial.println("LED PWM OK");}
  } else if(fault) duty=alarm(now);
  else if(busy) duty=sd && !writing ? 22 : breathe(now);
  else if(success && now-ended<1000) duty=savedPulse(now-ended);
  else success=false;
  if(!writeDuty(duty) && testing) {testing=false;Serial.println("ERR LED_PWM");}
}
}
