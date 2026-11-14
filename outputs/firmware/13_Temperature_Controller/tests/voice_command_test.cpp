#include "../voice_command.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

static unsigned checks=0;
static bool forbidAllocation=false;
void* operator new(std::size_t n){if(forbidAllocation)std::abort();if(void* p=std::malloc(n))return p;throw std::bad_alloc();}
void* operator new[](std::size_t n){return ::operator new(n);}
void operator delete(void* p) noexcept{std::free(p);}
void operator delete[](void* p) noexcept{std::free(p);}
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
using namespace voice_command;
static bool checkedParse(const char* raw,Command& out){forbidAllocation=true;bool ok=parse(raw,out);forbidAllocation=false;return ok;}
static void reject(const char* raw){
 Command out={};CHECK(checkedParse("S|valid-123|123|warmest",out));
 CHECK(!checkedParse(raw,out));CHECK(out.session[0]=='\0');CHECK(out.id[0]=='\0');CHECK(out.expiry==0);
}
int main(){
 Command out={};
 CHECK(checkedParse("S|id-123|123",out));CHECK(out.operation==Press);CHECK(out.expiry==123);
 CHECK(std::strcmp(out.session,"S")==0);CHECK(std::strcmp(out.id,"id-123")==0);CHECK(cycles(out.operation)==1);
 CHECK(checkedParse("Boot123-1|req-123|123|press",out));CHECK(out.operation==Press);
 CHECK(checkedParse("Boot123-1|req-123|123|warmest",out));CHECK(out.operation==Warmest);CHECK(cycles(out.operation)==4);
 CHECK(checkedParse("Boot123-1|req-123|123|cancel",out));CHECK(out.operation==Cancel);CHECK(cycles(out.operation)==0);
 CHECK(cycles(static_cast<Operation>(255))==0);
 // Numeric syntax accepts timer/epoch boundary values; main owns freshness.
 CHECK(checkedParse("s|a-0|0",out));CHECK(out.expiry==0);
 CHECK(checkedParse("s|a-4294967295|4294967295|cancel",out));CHECK(out.expiry==UINT32_MAX);
 CHECK(checkedParse("s|a-0000000001|1|press",out));CHECK(out.expiry==1);
 CHECK(checkedParse("s|a-1|0000000001|warmest",out));CHECK(out.expiry==1);
 // Maximum actual valid fields: session29, ID64, expiry10, operation7.
 char session[31],id[66],raw[200];std::memset(session,'S',29);session[29]=0;
 std::memset(id,'I',53);std::memcpy(id+53,"-4294967295",12);
 std::snprintf(raw,sizeof raw,"%s|%s|4294967295|warmest",session,id);
 CHECK(std::strlen(raw)==113);CHECK(checkedParse(raw,out));CHECK(std::strlen(out.session)==29);CHECK(std::strlen(out.id)==64);
 CHECK(out.expiry==UINT32_MAX);CHECK(out.operation==Warmest);
 // Fail just beyond either identity bound, even while total raw length fits.
 std::memset(session,'S',30);session[30]=0;std::snprintf(raw,sizeof raw,"%s|a-1|1|press",session);reject(raw);
 std::memset(id,'I',63);id[63]='-';id[64]='1';id[65]=0;std::snprintf(raw,sizeof raw,"s|%s|1|press",id);reject(raw);
 const char* bad[]={nullptr,"","|a-1|1","s||1","s|a-1|","s|a-1","s|a-1|1|","s|a-1|1|press|",
  "s|a-1|1|press|cancel","s|a-1|1|unknown","s|a-1|1|Press","s|a-1|1|WARMEST","s|a-1|1|Cancel",
  "s|a-1|1|press ","s|a-1|1| press","s|a-1|1\n","s|a-1|+1","s|a-1|-1","s|a-1|1.0",
  "s|a-1|0x1","s|a-1|1e0","s|a-1| 1","s|a-1|1 ","s|a-1|00000000001",
  "s|a-4294967296|4294967296","s|a-9999999999|9999999999","s|a-123|124","s|a-123|122",
  "s|a|1","s|-1|1","s|a-|1","s|a-1x|1","s|a-1-2|1","s|a-00000000001|1",
  "s_|a-1|1","s.|a-1|1","s/a|a-1|1","s:a|a-1|1","s a|a-1|1","s\t|a-1|1",
  "s|a_1-1|1","s|a.1-1|1","s|a/1-1|1","s|a:1-1|1","s|a 1-1|1","会话|a-1|1","s|请求-1|1"};
 for(const char* text:bad)reject(text);
 char length160[162];std::memset(length160,'x',160);length160[160]=0;reject(length160);
 length160[160]='x';length160[161]=0;reject(length160);
 // Every forbidden printable/control ASCII byte in either identity is rejected.
 for(unsigned v=1;v<128;++v){const char c=char(v);const bool safe=(c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-';
  if(safe)continue;
  char sample[]="sX|a-1|1|press";sample[1]=c;reject(sample);
  char sampleId[]="s|aX-1|1|press";sampleId[3]=c;reject(sampleId);
 }
 CHECK(checkedParse("-Az09|--Az09-42|42|cancel",out));CHECK(out.operation==Cancel);
 std::printf("voice command: %u checks passed; strict legacy/operations/identity/expiry/bounds/no-allocation parser\n",checks);
}
