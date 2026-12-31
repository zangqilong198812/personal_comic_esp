#pragma once
#include <esp_http_client.h>
#include <esp_crt_bundle.h>
#include <cJSON.h>
#include <time.h>
#include "outbox.h"

namespace radio {
enum Result { WAITING, CONNECTING, SENDING, COMPLETE, NETWORK, CARD, CLOCK, HTTPS, TOKEN, LIMIT, SPACE };
std::atomic<int> result{WAITING};
std::atomic<unsigned> sent{0};
std::atomic<bool> syncing{false}, wantAP{true}, sleepRequested{false}, force{false};
std::atomic<uint32_t> lastUse{0};
constexpr uint32_t idleMs=180000, retryMs=900000;
httpd_handle_t server=nullptr;
bool openAP();

bool configure(httpd_req_t *r) { // gate held, idle
  char body[768];
  if(!r->content_len || r->content_len>=sizeof body)return false;
  size_t received=0;
  while(received<r->content_len){
    int n=httpd_req_recv(r,body+received,r->content_len-received);
    if(n<=0)return false;
    received+=n;
  }
  body[received]=0;
  auto json=cJSON_Parse(body);
  if(!json)return false;
  auto field=[&](const char *name){
    auto v=cJSON_GetObjectItemCaseSensitive(json,name);
    return cJSON_IsString(v)?v->valuestring:"";
  };
  auto ssid=field("ssid"), pass=field("password"), token=field("token");
  constexpr char hexDigits[]="0123456789abcdef";
  bool valid=strlen(ssid)>0 && strlen(ssid)<=32 && strlen(pass)>=8 && strlen(pass)<=63 &&
    strlen(token)==64 && strspn(token,hexDigits)==64;
  if(valid){
    auto next=outbox::cfg;
    strcpy(next.ssid,ssid);strcpy(next.password,pass);
    if(strcmp(next.token,token)){
      snprintf(next.folder,sizeof next.folder,"/Q-%08X%08X",unsigned(esp_random()),unsigned(esp_random()));
      strcpy(next.token,token);
    }
    valid=outbox::store.putBytes("cfg",&next,sizeof next)==sizeof next;
    if(valid){outbox::cfg=next;outbox::pending=true;result=WAITING;sent=0;}
  }
  cJSON_Delete(json);
  return valid;
}

struct Item {
  char clip[24]={}, marker[64]={};
  uint32_t stamp=0;
  bool starred=false;
  char *data=nullptr;
  size_t size=0;
  ~Item(){free(data);}
};

// Hold the mount lock only during SD I/O. Never stall capture on Wi-Fi or TLS.
struct Disk {
  bool own,ok;
  Disk(){
    xSemaphoreTake(outbox::disk,portMAX_DELAY);
    own=!outbox::mounted;
    ok=!own || SD.begin(21);
  }
  ~Disk(){
    if(own){
      SD.end();
      pinMode(LED_BUILTIN,OUTPUT);digitalWrite(LED_BUILTIN,HIGH);
    }
    xSemaphoreGive(outbox::disk);
  }
};
int next(Item &item){
  Disk disk;
  if(!disk.ok)return CARD;
  if(!SD.exists(outbox::cfg.folder))return COMPLETE;
  File dir=SD.open(outbox::cfg.folder);
  if(!dir || !dir.isDirectory())return CARD;
  while(File entry=dir.openNextFile()){
    String name=entry.name();
    if(name.length()!=25 || !name.endsWith(".q") || name[16]!='-' ||
       strspn(name.c_str(),"0123456789ABCDEF")!=16 ||
       strspn(name.c_str()+17,"0123456789")!=6)continue;
    name.remove(23);
    strcpy(item.clip,name.c_str());
    snprintf(item.marker,sizeof item.marker,"%s/%s.q",outbox::cfg.folder,item.clip);
    char line[32]={};
    entry.read((uint8_t*)line,sizeof line-1);
    unsigned stamp,star;
    if(sscanf(line,"%u %u",&stamp,&star)!=2)return CARD;
    item.stamp=stamp;item.starred=star;
    char path[64];
    snprintf(path,sizeof path,"/OAT-%.16s/%s.opus",item.clip,item.clip+17);
    File audio=SD.open(path);
    if(!audio || audio.size()<100 || audio.size()>700000)return CARD;
    item.size=audio.size();
    item.data=(char*)ps_malloc(item.size);
    if(!item.data)return SPACE;
    return audio.read((uint8_t*)item.data,item.size)==item.size?SENDING:CARD;
  }
  return COMPLETE;
}
bool cancel(){return wantAP || sleepRequested;}
int connectHome(){
  result=CONNECTING;
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);
  WiFi.begin(outbox::cfg.ssid,outbox::cfg.password);
  for(int i=0;i<100 && !cancel() && WiFi.status()!=WL_CONNECTED;i++)delay(120);
  if(WiFi.status()!=WL_CONNECTED)return NETWORK;
  configTime(0,0,"pool.ntp.org","time.cloudflare.com");
  for(int i=0;i<80 && !cancel() && time(nullptr)<1704067200;i++)delay(100);
  return time(nullptr)<1704067200?CLOCK:SENDING;
}
int upload(Item &item){
  esp_http_client_config_t cfg={};
  cfg.url="https://oat.rethinking.art/api/ingest";
  cfg.method=HTTP_METHOD_POST;
  cfg.crt_bundle_attach=esp_crt_bundle_attach;
  cfg.disable_auto_redirect=true;
  cfg.timeout_ms=12000;
  auto client=esp_http_client_init(&cfg);
  if(!client)return HTTPS;
  String auth=String("Bearer ")+outbox::cfg.token;
  esp_http_client_set_header(client,"Authorization",auth.c_str());
  esp_http_client_set_header(client,"Content-Type","audio/ogg");
  esp_http_client_set_header(client,"X-Oat-Clip",item.clip);
  esp_http_client_set_header(client,"X-Oat-Time",String(item.stamp).c_str());
  esp_http_client_set_header(client,"X-Oat-Star",item.starred?"1":"0");
  esp_http_client_set_post_field(client,item.data,item.size);
  auto err=esp_http_client_perform(client);
  int code=esp_http_client_get_status_code(client);
  esp_http_client_cleanup(client);
  if(err!=ESP_OK)return HTTPS;
  if(code==401)return TOKEN;
  if(code==409 || code==429)return LIMIT;
  if(code!=201 && code!=200)return HTTPS;
  Disk disk;
  if(!disk.ok || !SD.remove(item.marker))return CARD;
  ++sent;
  return SENDING;
}
int transfer(){
  sent=0;
  outbox::pending=false;
  for(int i=0;i<10 && !cancel();i++){
    Item item;
    int state=next(item);
    if(state!=SENDING)return state;
    if(!i){
      state=connectHome();
      if(state!=SENDING)return state;
    }
    result=SENDING;
    if(cancel())break;
    state=upload(item);
    if(state!=SENDING)return state;
  }
  outbox::pending=true;
  return WAITING;
}
void task(void*){
  uint32_t checked=0,interval=0;
  for(;;){
    delay(150);
    if(sleepRequested){
      if(server){httpd_stop(server);server=nullptr;}
      WiFi.mode(WIFI_OFF);
      if(!active){
        light::writeDuty(0);
        rtc_gpio_pullup_en(GPIO_NUM_1);rtc_gpio_pulldown_dis(GPIO_NUM_1);
        esp_sleep_enable_ext0_wakeup(GPIO_NUM_1,0);
        esp_deep_sleep_start();
      }
      continue;
    }
    if(wantAP.exchange(false)){
      setCpuFrequencyMhz(240);
      force=false;
      lastUse=millis();
      if(!server && !openAP())WiFi.mode(WIFI_OFF);
    }
    if(server){
      if(!force && millis()-lastUse<idleMs)continue;
      if(force && millis()-lastUse<4000)continue;
      httpd_stop(server);server=nullptr;
      WiFi.mode(WIFI_OFF);
    }
    if(!xSemaphoreTake(gate,0))continue;
    bool due=force || (outbox::pending && millis()-checked>=interval);
    bool run=due && outbox::cfg.token[0] && (!active || sdMode) && !sleepRequested;
    if(run){syncing=true;force=false;}
    uint32_t mhz=(run || active)?240:80;
    if(getCpuFrequencyMhz()!=mhz)setCpuFrequencyMhz(mhz);
    xSemaphoreGive(gate);
    if(!run)continue;
    int state=transfer();
    WiFi.mode(WIFI_OFF);
    result=state;
    checked=millis();
    interval=state==WAITING?65000:retryMs;
    if(state!=COMPLETE)outbox::pending=true;
    syncing=false;
  }
}
}
