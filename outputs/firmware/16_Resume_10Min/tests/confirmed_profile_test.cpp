#include "../confirmed_profile.h"
#include <vector>
#include <string>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
using confirmed_profile::Calibration;
using confirmed_profile::checksum;
using confirmed_profile::kRevision;
static int checks = 0;
#define CHECK(x) do { ++checks; if (!(x)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); std::exit(1); } } while (0)

struct Store {
  bool dirty=false, hasDirty=false, hasCal=false, hasRevision=false;
  uint32_t revision=0;
  Calibration cal={};
  unsigned writes=0, failWrite=0, powerCutAfter=0;
  bool dropDirtyTrue=false, corruptCalRead=false, corruptRevisionRead=false,
       omitCalRead=false, forceDirtyReadTrue=false;
  unsigned revisionReads=0;
  std::vector<std::string> order;
  uint32_t getUInt(const char* key, uint32_t fallback=0) {
    CHECK(std::strcmp(key,"confirmed_rev")==0);
    ++revisionReads;
    if(corruptRevisionRead && revisionReads>1)return 0;
    return hasRevision?revision:fallback;
  }
  bool getBool(const char* key,bool fallback=false) {
    CHECK(std::strcmp(key,"dirty")==0);
    if(forceDirtyReadTrue && writes>=4)return true;
    return hasDirty?dirty:fallback;
  }
  size_t getBytes(const char* key,void* out,size_t length) {
    CHECK(std::strcmp(key,"cal")==0);CHECK(length==sizeof cal);
    if(!hasCal||omitCalRead)return 0;
    Calibration copy=cal;if(corruptCalRead)copy.press=1201;
    std::memcpy(out,&copy,sizeof copy);return sizeof copy;
  }
  bool beginWrite(const char* operation) {
    ++writes;order.push_back(operation);return writes!=failWrite;
  }
  void endWrite(){if(writes==powerCutAfter)throw std::runtime_error("power lost");}
  size_t putBool(const char* key,bool value) {
    CHECK(std::strcmp(key,"dirty")==0);
    if(!beginWrite(value?"dirty=true":"dirty=false"))return 0;
    if(!(value&&dropDirtyTrue)){hasDirty=true;dirty=value;}
    endWrite();return sizeof(uint8_t);
  }
  size_t putBytes(const char* key,const void* data,size_t length) {
    CHECK(std::strcmp(key,"cal")==0);CHECK(length==sizeof cal);
    if(!beginWrite("cal"))return 0;
    std::memcpy(&cal,data,length);hasCal=true;endWrite();return length;
  }
  size_t putUInt(const char* key,uint32_t value) {
    CHECK(std::strcmp(key,"confirmed_rev")==0);
    if(!beginWrite("confirmed_rev"))return 0;
    revision=value;hasRevision=true;endWrite();return sizeof(uint32_t);
  }
};
static bool normalLoaderWouldEnable(const Store& s) {
  return s.hasCal&&s.hasDirty&&!s.dirty&&s.cal.magic==0x42543130UL&&
         s.cal.release>=1000&&s.cal.release<=2000&&s.cal.press>=1000&&
         s.cal.press<=2000&&s.cal.release!=s.cal.press&&s.cal.checksum==checksum(s.cal);
}
int main(){
 using namespace confirmed_profile;
 CHECK(sizeof(Calibration)==12);
 Store s;CHECK(apply(s)==Applied);CHECK(s.writes==4);CHECK(!s.dirty);
 CHECK(s.cal.magic==0x42543130UL);CHECK(s.cal.release==1000);CHECK(s.cal.press==1200);
 CHECK(s.cal.checksum==checksum(s.cal));CHECK(s.revision==kRevision);CHECK(normalLoaderWouldEnable(s));
 CHECK((s.order==std::vector<std::string>{"dirty=true","cal","confirmed_rev","dirty=false"}));
 CHECK(apply(s)==AlreadyApplied);CHECK(s.writes==4);
 // Existing marker is final even when dirty: no automatic repair or defaults.
 s.dirty=true;CHECK(apply(s)==AlreadyApplied);CHECK(s.writes==4);CHECK(s.dirty);CHECK(!normalLoaderWouldEnable(s));
 // A later calibration is owned by the user and never overwritten.
 s.cal={0x42543130UL,1110,1290,0};s.cal.checksum=checksum(s.cal);s.dirty=false;
 CHECK(apply(s)==AlreadyApplied);CHECK(s.cal.release==1110);CHECK(s.cal.press==1290);CHECK(s.writes==4);
 // A revision marker also forbids replacing missing/corrupt calibration.
 s.hasCal=false;CHECK(apply(s)==AlreadyApplied);CHECK(!s.hasCal);CHECK(s.writes==4);
 // Every failed write returns Failed; the owner must skip normal load this boot.
 for(unsigned point=1;point<=4;++point){Store f;f.failWrite=point;CHECK(apply(f)==Failed);CHECK(f.writes==point);
  if(point>1)CHECK(f.dirty);
  f.failWrite=0;
  if(point<=3){CHECK(apply(f)==Applied);CHECK(normalLoaderWouldEnable(f));}
  else {unsigned before=f.writes;CHECK(apply(f)==AlreadyApplied);CHECK(f.writes==before);CHECK(f.dirty);CHECK(!normalLoaderWouldEnable(f));}
 }
 // Simulated power loss immediately after each completed persistent write.
 for(unsigned point=1;point<=4;++point){Store p;p.powerCutAfter=point;bool cut=false;
  try{(void)apply(p);}catch(const std::runtime_error&){cut=true;}CHECK(cut);CHECK(p.writes==point);p.powerCutAfter=0;
  const unsigned before=p.writes;
  if(point<3){CHECK(apply(p)==Applied);CHECK(normalLoaderWouldEnable(p));}
  else if(point==3){CHECK(apply(p)==AlreadyApplied);CHECK(p.writes==before);CHECK(p.dirty);CHECK(!normalLoaderWouldEnable(p));}
  else {CHECK(apply(p)==AlreadyApplied);CHECK(p.writes==before);CHECK(!p.dirty);CHECK(normalLoaderWouldEnable(p));}
 }
 // Readback failures never commit dirty=false.
 Store calBad;calBad.corruptCalRead=true;CHECK(apply(calBad)==Failed);CHECK(calBad.dirty);CHECK(calBad.writes==3);
 CHECK(apply(calBad)==AlreadyApplied);CHECK(calBad.dirty);CHECK(calBad.writes==3);
 Store calMissing;calMissing.omitCalRead=true;CHECK(apply(calMissing)==Failed);CHECK(calMissing.dirty);CHECK(calMissing.writes==3);
 Store revBad;revBad.corruptRevisionRead=true;CHECK(apply(revBad)==Failed);CHECK(revBad.dirty);CHECK(revBad.writes==3);
 Store dirtyNotSet;dirtyNotSet.dropDirtyTrue=true;CHECK(apply(dirtyNotSet)==Failed);CHECK(dirtyNotSet.writes==1);CHECK(!dirtyNotSet.hasCal);
 Store dirtyNotCleared;dirtyNotCleared.forceDirtyReadTrue=true;CHECK(apply(dirtyNotCleared)==Failed);CHECK(dirtyNotCleared.writes==4);
 // Already-applied path makes no writes even if the dirty-read hook is unusual.
 Store marked;marked.hasRevision=true;marked.revision=kRevision;marked.hasDirty=true;marked.dirty=true;
 CHECK(apply(marked)==AlreadyApplied);CHECK(marked.writes==0);CHECK(marked.dirty);
 std::printf("confirmed profile: %d checks passed\n",checks);
}
