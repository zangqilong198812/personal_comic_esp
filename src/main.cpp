#include <Arduino.h>
#include <ESP_I2S.h>
#include <WiFi.h>
#include <esp_http_server.h>
#include <esp_rom_crc.h>
#include <HTTPClient.h>
#include <atomic>
#include "password.h"
#include "page.h"

constexpr uint32_t rate = 16000, capacity = rate * 2 * 120;
uint8_t *wav;
std::atomic<bool> active{false}, stopping{false}, failed{false};
std::atomic<uint32_t> used{0}, peak{0};
SemaphoreHandle_t gate;
TaskHandle_t worker;
bool usb, sdMode;
uint32_t clip = 0;
I2SClass mic;
#include "outbox.h"
#include "card.h"
#include "status_light.h"
#include "button.h"
#include <driver/rtc_io.h>
#include "radio.h"
Button button;

void recorder(void *) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

    mic.setPinsPdmRx(42, 41);
    if(sdMode) {
      card::run();
      if(outbox::pending){radio::lastUse=millis();radio::force=true;}
      active=false;
      continue;
    }
    digitalWrite(LED_BUILTIN, LOW);
    bool ok = mic.begin(I2S_MODE_PDM_RX, rate, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO);
    char *pcm = (char *)wav + 44;
    uint32_t pos = 0, limit = usb ? rate*20 : capacity;
    if (ok) {
      ok = mic.readBytes(pcm, 4096) == 4096;
      while (ok && pos < limit && (!stopping || pos == 0)) {
        size_t n = min(uint32_t(2048), limit-pos);
        ok = mic.readBytes(pcm+pos, n) == n;
        if (!ok) break;
        int level = 0;
        for (size_t i=0; i<n; i+=2)
          level = max(level, abs(int(*(int16_t *)(pcm+pos+i))));
        pos += n;
        peak = level;
        used = pos;
      }
      mic.end();
    }
    digitalWrite(LED_BUILTIN, HIGH);
    peak = 0;
    failed = !ok;
    if (usb) {
      if (ok) {
        Serial.printf("PCM %u %08x\n", unsigned(pos), unsigned(esp_rom_crc32_le(0,wav+44,pos)));
        Serial.write(wav+44,pos);
        Serial.flush();
      } else Serial.println("ERR PDM");
      used = 0;
    } else {
      uint32_t header[] = {0x46464952,36+pos,0x45564157,0x20746d66,16,0x10001,
                           rate,rate*2,0x100002,0x61746164,pos};
      memcpy(wav,header,44);
    }
    active = false;
  }
}

// Call with gate held. Only the worker writes the buffer while active.
void start(bool serialMode,bool sd=false) {
  if(radio::sleepRequested || (radio::syncing && !sd))return;
  if(getCpuFrequencyMhz()!=240)setCpuFrequencyMhz(240);
  sdMode=sd;
  if(sd) {
    outbox::mark=false;outbox::bookmarks=0;
    card::elapsed=card::saved=0;
    card::error=card::OK;
  }
  usb = serialMode;
  used = 0;
  stopping = failed = false;
  ++clip;
  active = true;
  xTaskNotifyGive(worker);
}

esp_err_t handle(httpd_req_t *r) {
  char host[32], action[8];
  if (httpd_req_get_hdr_value_str(r,"Host",host,sizeof host) != ESP_OK ||
      (strcmp(host,"127.0.0.1") && strcmp(host,"192.168.4.1") && strcmp(host,"192.168.4.1:80")))
    return httpd_resp_send_err(r,HTTPD_403_FORBIDDEN,"Host");
  bool post = r->method == HTTP_POST;
  if (post && (httpd_req_get_hdr_value_str(r,"X-Sense",action,sizeof action)!=ESP_OK || strcmp(action,"1")))
    return httpd_resp_send_err(r,HTTPD_403_FORBIDDEN,"Action");
  httpd_resp_set_hdr(r,"Cache-Control","no-store");
  httpd_resp_set_hdr(r,"X-Frame-Options","DENY");
  String path(r->uri);
  if(!radio::force)radio::lastUse=millis();
  if (path == "/") {
    httpd_resp_set_type(r,"text/html; charset=utf-8");
    return httpd_resp_send(r,page,sizeof(page)-1);
  }
  xSemaphoreTake(gate,portMAX_DELAY);
  esp_err_t res;
  if(path=="/bind" || path=="/forget" || path=="/sync"){
    bool ok=!active && !radio::syncing && !radio::sleepRequested;
    if(ok && path=="/bind")ok=radio::configure(r);
    if(ok && path=="/forget"){
      ok=outbox::store.clear();
      if(ok){outbox::cfg={};outbox::pending=false;radio::result=0;outbox::queueError=false;}
    }
    if(ok && path=="/sync"){
      ok=outbox::cfg.token[0];
      if(ok){radio::lastUse=millis();radio::force=true;}
    }
    httpd_resp_set_type(r,"application/json");
    res=httpd_resp_sendstr(r,ok?"{\"ok\":true}":"{\"ok\":false}");
  } else if (path == "/clip.wav") {
    if (active || !used) res = httpd_resp_send_err(r,HTTPD_404_NOT_FOUND,"No clip");
    else {
      httpd_resp_set_type(r,"audio/wav");
      res = httpd_resp_send(r,(char *)wav,44+used);
    }
  } else {
    if (path == "/clear" && !active) { used = 0; failed = false; }
    if (path == "/sd/start" && !active && !used) {
      char stamp[16];
      if(httpd_req_get_hdr_value_str(r,"X-Oat-Time",stamp,sizeof stamp)==ESP_OK){
        timeval t={time_t(atoll(stamp)),0};
        if(t.tv_sec>=1704067200 && t.tv_sec<4102444800LL)settimeofday(&t,nullptr);
      }
      start(false,true);
    }
    if (path == "/start" && !active) start(false);
    if (path == "/stop" && active && !usb) stopping = true;
    bool running = active;
    char json[420];
    snprintf(json,sizeof json,"{\"busy\":%d,\"usb\":%d,\"ms\":%u,\"level\":%u,\"id\":%u,\"error\":%d,\"sd\":%d,\"saved\":%u,\"writing\":%d,\"sdError\":%d,\"bound\":%d,\"result\":%d,\"sent\":%u,\"marks\":%u,\"queueError\":%d}",
      int(running),int(running && usb),sdMode?card::elapsed.load():unsigned(used/32),unsigned(peak.load()),unsigned(clip),int(failed.load()),
      int(sdMode),card::saved.load(),int(card::writing.load()),card::error.load(),
      int(outbox::cfg.token[0]!=0),radio::result.load(),radio::sent.load(),outbox::bookmarks.load(),int(outbox::queueError.load()));
    httpd_resp_set_type(r,"application/json");
    res = httpd_resp_sendstr(r,json);
  }
  xSemaphoreGive(gate);
  return res;
}

void setup() {
  pinMode(LED_BUILTIN,OUTPUT);
  digitalWrite(LED_BUILTIN,HIGH);
  Serial.begin(115200);
  Serial.setTimeout(250);
  light::begin();
  gate = xSemaphoreCreateMutex();
  wav = (uint8_t *)ps_malloc(capacity+44);
  if (!wav || !gate || xTaskCreatePinnedToCore(recorder,"mic",49152,nullptr,2,&worker,1)!=pdPASS) return;
  rtc_gpio_deinit(GPIO_NUM_1);
  pinMode(D0,INPUT_PULLUP);
  WiFi.persistent(false);
  outbox::begin();
  if(!outbox::disk)return;
  xTaskCreate(radio::task,"radio",16384,nullptr,1,nullptr);
}

bool radio::openAP(){
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP("Comic-Sense",AP_PASS,6,0,1)) return false;
  httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
  cfg.lru_purge_enable = true;
  cfg.max_uri_handlers=12;
  cfg.stack_size=8192;
  if (httpd_start(&server,&cfg)!=ESP_OK) return false;
  for (const char *url : {"/","/status","/clip.wav","/start","/sd/start","/bind","/sync","/forget","/stop","/clear"}) {
    httpd_uri_t route = {};
    route.uri = url;
    route.method = (!strcmp(url,"/") || !strcmp(url,"/status") || !strcmp(url,"/clip.wav")) ? HTTP_GET : HTTP_POST;
    route.handler = handle;
    if(httpd_register_uri_handler(server,&route)!=ESP_OK){
      httpd_stop(server);server=nullptr;return false;
    }
  }
  return true;
}

void handleButton(Gesture action){
  if(action==Gesture::None || !gate || !worker)return;
  if(action==Gesture::Hotspot){radio::wantAP=true;return;}
  xSemaphoreTake(gate,portMAX_DELAY);
  if(action==Gesture::Sleep && !used && (!active || sdMode)){
    radio::sleepRequested=true;
    if(active)stopping=true;
  } else if(action==Gesture::Toggle){
    if(active && sdMode)stopping=true;
    else if(!active && !used)start(false,true);
  } else if(action==Gesture::Bookmark && active && sdMode && !stopping)outbox::mark=true;
  xSemaphoreGive(gate);
}
// USB diagnostics use the board's own HTTP server without changing Mac Wi-Fi.
void loop() {
  static bool released=false;
  bool pressed=digitalRead(D0)==LOW;
  if(!pressed)released=true;
  if(released)handleButton(button.tick(pressed,millis()));
  if(!radio::sleepRequested)light::update();
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if(cmd=="AP")radio::wantAP=true;
    if(cmd=="POWER")Serial.printf("cpu=%u wifi=%d sync=%d sent=%u active=%d\n",getCpuFrequencyMhz(),int(WiFi.getMode()),radio::result.load(),radio::sent.load(),int(active.load()));
    if (cmd == "LEDTEST") light::test();
    if (cmd == "PING" && worker) Serial.println("SENSE10");
    if (cmd == "SDCHECK" && worker) {
      xSemaphoreTake(gate,portMAX_DELAY);
      if (active || radio::syncing) Serial.println("ERR BUSY");
      else {
        if (SD.begin(21)) {
          uint64_t total = SD.totalBytes(), usedBytes = SD.usedBytes();
          Serial.printf("SD OK total=%llu free=%llu\n",total,total-usedBytes);
        } else Serial.println("ERR SD_MOUNT");
        SD.end();
        pinMode(LED_BUILTIN,OUTPUT);
        digitalWrite(LED_BUILTIN,HIGH);
      }
      xSemaphoreGive(gate);
    }
    if (cmd == "REC10" && worker) {
      xSemaphoreTake(gate,portMAX_DELAY);
      if (!active && !used && !radio::syncing) start(true);
      else Serial.println("ERR BUSY_OR_UNSAVED_CLIP");
      xSemaphoreGive(gate);
    }
    if (cmd == "INFO") Serial.printf("%s %s clients=%d\n",WiFi.softAPSSID().c_str(), WiFi.softAPIP().toString().c_str(),WiFi.softAPgetStationNum());
    if (cmd == "/" || cmd == "/status" || cmd == "/clear" || cmd == "/sd/start" || cmd == "/start" || cmd == "/stop" || cmd == "/clip.wav") {
      HTTPClient h;
      h.begin("http://127.0.0.1"+cmd);
      h.addHeader("X-Sense","1");
      int code = (cmd=="/clear" || cmd=="/sd/start" || cmd=="/start" || cmd=="/stop") ? h.POST("") : h.GET();
      Serial.printf("HTTP %d %d\n",code,h.getSize());
      if (code>0) h.writeToStream(&Serial);
      h.end();
    }
  }
  delay(15);
}
