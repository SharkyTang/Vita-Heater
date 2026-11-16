#pragma once
#include <stdint.h>
#include <stddef.h>

// Syntax/identity validation only. The owner still checks UTC freshness,
// connection session, request deduplication, actuator state and calibration.
// No heap allocation and no hardware/network/persistent-state side effects.
namespace voice_command {
enum Operation { Press, Warmest, Cancel };
struct Command {
  char session[30], id[65];
  uint32_t expiry;
  Operation operation;
};
inline uint8_t cycles(Operation op) {
  switch(op) { case Press:return 1; case Warmest:return 4; case Cancel:return 0; }
  return 0;
}
namespace detail {
inline bool safe(const char* text,size_t length) {
  for(size_t i=0;i<length;++i) {
    const char c=text[i];
    if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'))return false;
  }
  return true;
}
inline bool decimal(const char* text,size_t length,uint32_t& value) {
  if(length==0||length>10)return false;
  uint32_t n=0;
  for(size_t i=0;i<length;++i) {
    if(text[i]<'0'||text[i]>'9')return false;
    const uint32_t digit=uint32_t(text[i]-'0');
    if(n>(UINT32_MAX-digit)/10UL)return false;
    n=n*10UL+digit;
  }
  value=n;return true;
}
inline bool equal(const char* text,size_t length,const char* expected) {
  size_t i=0;
  for(;i<length;++i)if(expected[i]=='\0'||text[i]!=expected[i])return false;
  return expected[i]=='\0';
}
}  // namespace detail

inline bool parse(const char* raw,Command& out) {
  // All failures leave an empty, unusable identity, even if out held an older
  // valid command. Callers must honor the bool and never use a failed parse.
  out=Command{};
  if(raw==nullptr)return false;
  size_t length=0;
  while(length<=160&&raw[length]!='\0')++length;
  if(length==0||length>160)return false;

  const char* field[4]={raw,nullptr,nullptr,nullptr};
  size_t size[4]={0,0,0,0};
  size_t count=1,start=0;
  for(size_t i=0;i<length;++i) {
    if(raw[i]=='|') {
      if(count==4)return false;
      size[count-1]=i-start;
      start=i+1;field[count++]=raw+start;
    }
  }
  size[count-1]=length-start;
  if(count!=3&&count!=4)return false;
  if(size[0]==0||size[0]>29||size[1]==0||size[1]>64)return false;
  if(!detail::safe(field[0],size[0])||!detail::safe(field[1],size[1]))return false;
  uint32_t expiry;
  if(!detail::decimal(field[2],size[2],expiry))return false;

  size_t split=size[1];
  for(size_t i=size[1];i>0;--i)if(field[1][i-1]=='-'){split=i-1;break;}
  if(split==0||split==size[1])return false;
  uint32_t embedded;
  if(!detail::decimal(field[1]+split+1,size[1]-split-1,embedded)||embedded!=expiry)return false;

  Operation operation=Press;
  if(count==4) {
    if(detail::equal(field[3],size[3],"press"))operation=Press;
    else if(detail::equal(field[3],size[3],"warmest"))operation=Warmest;
    else if(detail::equal(field[3],size[3],"cancel"))operation=Cancel;
    else return false;
  }
  Command parsed={};
  for(size_t i=0;i<size[0];++i)parsed.session[i]=field[0][i];
  for(size_t i=0;i<size[1];++i)parsed.id[i]=field[1][i];
  parsed.expiry=expiry;parsed.operation=operation;out=parsed;return true;
}
}  // namespace voice_command
