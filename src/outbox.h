#pragma once
#include <Preferences.h>
#include <SD.h>
#include <esp_random.h>

namespace outbox {
// Only enqueue files closed while this binding was active. Rotate queue on
// rebind, so a different owner never inherits a previous owner's backlog.
struct Config {
  char ssid[33], password[64], token[65], folder[24];
};
Config cfg{};
Preferences store;
SemaphoreHandle_t disk;
std::atomic<bool> pending{false}, queueError{false};
std::atomic<unsigned> bookmarks{0};
std::atomic<bool> mark{false};
bool mounted=false; // protected by disk
void begin(){
  disk=xSemaphoreCreateMutex();
  if(store.begin("oat",false) && store.getBytesLength("cfg")==sizeof cfg)
    store.getBytes("cfg",&cfg,sizeof cfg);
  pending=cfg.token[0];
}
bool queue(const char *dir,unsigned number,uint32_t stamp,bool starred){
  if(!cfg.token[0])return true;
  if(!SD.exists(cfg.folder) && !SD.mkdir(cfg.folder))return false;
  char name[64];
  snprintf(name,sizeof name,"%s/%s-%06u.q",cfg.folder,dir+5,number);
  String temp=String(name)+".tmp";
  File f=SD.open(temp,FILE_WRITE);
  bool ok=f && f.printf("%u %d\n",unsigned(stamp),int(starred))>0;
  f.close();
  if(!ok || !SD.rename(temp,name))return false;
  pending=true;
  return ok;
}
}
