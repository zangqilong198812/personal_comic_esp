#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include "../src/segments.h"

struct Disk {
  FILE *file;
  unsigned number=0;
  bool open(uint32_t &serial) {
    serial=++number;
    char name[40];
    snprintf(name,sizeof name,"test-%u.opus",number);
    file=fopen(name,"wb");
    return file;
  }
  bool write(uint8_t *p,int n) {return int(fwrite(p,1,n,file))==n;}
  bool commit() {return fclose(file)==0;}
};
int main() {
  Disk disk;
  Frame ring[400], f{};
  auto enc=(OpusEncoder*)malloc(opus_encoder_get_size(1));
  Segments<Disk> s(disk,enc,ring);
  auto feed=[&](int seconds,bool voice) {
    for(int i=0;i<320;i++) f.pcm[i]=voice?int(5000*sin(i*0.15707963268)):0;
    for(int i=0;i<seconds*50;i++) assert(s.feed(f,voice));
  };
  feed(12,false);
  assert(!disk.number);
  feed(2,true);feed(8,false); // 5+2+3
  assert(disk.number==1);
  feed(296,true); // 5+296
  feed(2,false);feed(1,true);feed(6,false);
  assert(s.finish() && disk.number==3); // 300 + 7
  free(enc);
}
