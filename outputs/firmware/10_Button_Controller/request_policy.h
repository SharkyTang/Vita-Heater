#pragma once
#include <stdint.h>
#include <string.h>
namespace request_policy {
enum Verdict { Fresh, Duplicate, Stale, Invalid, Full };
// Entries cannot be evicted while their envelope is valid. On saturation fail
// closed; therefore a duplicate can never become a new accepted action.
class Gate {
 public:
  Verdict claim(const char* id,uint32_t expires,uint32_t now) {
    if(!id || !*id || strlen(id)>64)return Invalid;
    for(const char* p=id;*p;++p)if(!((*p>='a'&&*p<='z')||(*p>='A'&&*p<='Z')||(*p>='0'&&*p<='9')||*p=='-'))return Invalid;
    const uint32_t ahead=expires-now;
    if(ahead==0 || ahead>15000)return Stale;
    int empty=-1;
    for(unsigned i=0;i<32;++i){
      if(entries_[i].id[0] && uint32_t(entries_[i].expires-now)>15000)entries_[i].id[0]=0;
      if(entries_[i].id[0] && strcmp(id,entries_[i].id)==0)return Duplicate;
      if(!entries_[i].id[0])empty=int(i);
    }
    if(empty<0)return Full;
    strcpy(entries_[empty].id,id);entries_[empty].expires=expires;return Fresh;
  }
 private:
  struct Entry {char id[65];uint32_t expires;};
  Entry entries_[32]{};
};
}
