#pragma once
#include <stdint.h>
#include <string.h>
#include <opus.h>

struct Frame { int16_t pcm[320]; };

// One 20 ms CBR packet per lace, up to one second per Ogg page.
template<class Sink> class Segments {
  Sink &out;
  OpusEncoder *enc;
  Frame *ring;
  unsigned head=0, count=0, frames=0, packets=0;
  bool talking=false;
  uint32_t serial, seq, skip;
  uint8_t buf[27+50+2000];

  void put(int at, uint32_t x, int bytes=4) {
    while (bytes--) { buf[at++]=x; x>>=8; }
  }
  bool page(int flags, uint32_t granule, int n, int len) {
    memcpy(buf,"OggS",4);
    buf[4]=0; buf[5]=flags;
    put(6,granule); put(10,0); put(14,serial); put(18,seq++); put(22,0);
    buf[26]=n;
    memset(buf+27,len,n);
    int size=27+n+n*len;
    uint32_t crc=0;
    for(int i=0;i<size;i++){
      crc ^= uint32_t(buf[i])<<24;
      for(int j=0;j<8;j++) crc=(crc<<1)^((crc>>31)*0x04c11db7u);
    }
    put(22,crc);
    return out.write(buf,size);
  }
  bool begin() {
    if(opus_encoder_init(enc,16000,1,OPUS_APPLICATION_VOIP)!=OPUS_OK ||
       opus_encoder_ctl(enc,OPUS_SET_BITRATE(16000)) ||
       opus_encoder_ctl(enc,OPUS_SET_VBR(0)) ||
       opus_encoder_ctl(enc,OPUS_SET_COMPLEXITY(1))) return false;
    opus_int32 delay;
    if(opus_encoder_ctl(enc,OPUS_GET_LOOKAHEAD(&delay)) || delay>320) return false;
    skip=delay*3; // Ogg Opus granules always count 48 kHz samples.
    seq=0;
    if(!out.open(serial)) return false;
    memcpy(buf+28,"OpusHead",8);
    buf[36]=1;buf[37]=1;put(38,skip,2);put(40,16000);put(44,0,3);
    if(!page(2,0,1,19)) return false;
    memcpy(buf+28,"OpusTags",8);put(36,3);memcpy(buf+40,"Oat",3);put(43,0);
    return page(0,0,1,19);
  }
  bool encode(const Frame& f,bool last) {
    if(opus_encode(enc,f.pcm,320,buf+77+40*packets,40)!=40) return false;
    if(++packets<50 && !last) return true;
    if(packets<50) memmove(buf+27+packets,buf+77,40*packets);
    bool ok=page(last?4:0,frames*960+(last?skip:0),packets,40);
    packets=0;
    return ok;
  }
  bool close() {
    if(!frames) return true;
    static const Frame zero{};
    if(!encode(zero,true) || !out.commit()) return false;
    frames=0;
    return true;
  }
  bool drain(unsigned keep) {
    while(count>keep) {
      if(!frames && !begin()) return false;
      ++frames;
      if(!encode(ring[head],false)) return false;
      head=(head+1)%400;
      --count;
      if(frames==300*50 && !close()) return false;
    }
    return true;
  }
public:
  Segments(Sink &sink,OpusEncoder *encoder,Frame *history):out(sink),enc(encoder),ring(history){}
  bool feed(const Frame &f,bool voice) {
    ring[(head+count++)%400]=f;
    if(voice) { talking=true; return drain(0); }
    if(!talking && count>250) {head=(head+1)%400; --count;}
    // Hold the gap until speech resumes. On timeout retain 3 s and
    // make the remaining 5 s available for the next pre-roll.
    if(talking && count==400) {
      talking=false;
      return drain(250) && close();
    }
    return true;
  }
  bool finish() {return !talking || (drain(count>150?count-150:0) && close());}
};
