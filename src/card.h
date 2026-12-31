#pragma once
#include <SD.h>
#include <esp_vad.h>
#include "segments.h"

namespace card {
enum Error { OK, MOUNT, MEMORY, WRITE, AUDIO, OVERRUN, FULL };
std::atomic<int> error{OK};
std::atomic<unsigned> elapsed{0}, saved{0};
std::atomic<bool> writing{false}, done{false};
struct Files {
  File file;
  char dir[24], temp[48], finalName[48];
  size_t bytes=0;
  uint32_t stamp=0;
  bool starred=false;
  bool create() {
    snprintf(dir,sizeof dir,"/OAT-%08X%08X",unsigned(esp_random()),unsigned(esp_random()));
    return !SD.exists(dir) && SD.mkdir(dir);
  }
  bool open(uint32_t &serial) {
    serial=esp_random();
    stamp=time(nullptr);
    if(SD.totalBytes()<SD.usedBytes()+1024*1024) {error=FULL;return false;}
    snprintf(temp,sizeof temp,"%s/%06u.part",dir,saved.load()+1);
    snprintf(finalName,sizeof finalName,"%s/%06u.opus",dir,saved.load()+1);
    file=SD.open(temp,FILE_WRITE);
    bytes=0;
    writing=bool(file);
    return writing;
  }
  bool write(uint8_t *p,int n) {
    bytes+=n;
    if(n>100) delay(1); // Yield between pages when catching up on pre-roll.
    return file.write(p,n)==size_t(n);
  }
  bool commit() {
    file.flush();
    file.close();
    File check=SD.open(temp);
    bool ok=check && check.size()==bytes;
    check.close();
    if(!ok || !SD.rename(temp,finalName)) return false;
    ++saved;
    if(!outbox::queue(dir,saved,stamp,starred))outbox::queueError=true;
    starred=false;
    writing=false;
    return true;
  }
};

// PCM producer never waits on FAT or the encoder. One extra slot
// distinguishes a full ring from an empty ring.
constexpr unsigned slots=501;
Frame *fifo;
std::atomic<unsigned> rd{0},wr{0};
void capture(void*) {
  char warm[4096];
  if(mic.readBytes(warm,sizeof warm)!=sizeof warm) error=AUDIO;
  while(!stopping && !error) {
    unsigned i=wr, next=(i+1)%slots;
    if(next==rd) {error=OVERRUN;break;}
    Frame &f=fifo[i];
    if(mic.readBytes((char*)f.pcm,sizeof f)!=sizeof f) {error=AUDIO;break;}
    int level=0;
    for(auto x:f.pcm) level=max(level,abs(int(x)));
    peak=level;
    elapsed+=20;
    wr=next;
  }
  done=true;
  vTaskDelete(nullptr);
}

void process() {
  Files files;
  if(!files.create()) {error=WRITE;return;}
  fifo=(Frame*)ps_malloc(sizeof(Frame)*(slots+400));
  auto enc=(OpusEncoder*)malloc(opus_encoder_get_size(1));
  auto vad=vad_create_with_param(VAD_MODE_2,16000,20,100,100);
  if(!fifo || !enc || !vad) error=MEMORY;
  else if(!mic.begin(I2S_MODE_PDM_RX,rate,I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_MONO)) error=AUDIO;
  else {
    rd=wr=0;
    done=false;
    Segments<Files> segments(files,enc,fifo+slots);
    if(xTaskCreatePinnedToCore(capture,"pdm",8192,nullptr,5,nullptr,0)!=pdPASS) error=MEMORY;
    else {
      bool ok=true;
      while(!done || rd!=wr) {
        unsigned i=rd;
        if(i==wr) {delay(1);continue;}
        auto &f=fifo[i];
        bool voice=vad_process_with_trigger(vad,f.pcm)==VAD_SPEECH;
        if(outbox::mark.exchange(false)) {
          files.starred=true;
          voice=true; // Preserve pre-roll even if the room was quiet.
          File log=SD.open(String(files.dir)+"/marks.txt",FILE_APPEND);
          if(log && log.printf("%u ms, segment %06u\n",elapsed.load(),saved.load()+1)>0)
            ++outbox::bookmarks;
          log.close();
        }
        ok=segments.feed(f,voice);
        rd=(i+1)%slots;
        if(!ok) break;
      }
      if((!ok || !segments.finish()) && !error) error=WRITE;
      while(!done) delay(1);
    }
    mic.end();
  }
  files.file.close();
  if(!saved && !files.bytes) SD.rmdir(files.dir);
  if(vad) vad_destroy(vad);
  free(enc);
  free(fifo);
  writing=false;
}
void run() {
  xSemaphoreTake(outbox::disk,portMAX_DELAY);
  outbox::mounted=SD.begin(21);
  xSemaphoreGive(outbox::disk);
  if(!outbox::mounted) error=MOUNT;
  else process();
  xSemaphoreTake(outbox::disk,portMAX_DELAY);
  outbox::mounted=false;
  SD.end();
  pinMode(LED_BUILTIN,OUTPUT);
  digitalWrite(LED_BUILTIN,HIGH);
  xSemaphoreGive(outbox::disk);
  peak=0;
}
}
