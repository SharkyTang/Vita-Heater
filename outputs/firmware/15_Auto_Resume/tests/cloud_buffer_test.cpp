// Uses the real Blynk 1.4.0 BlynkParam serializer. No network, device, or secrets.
// Host strings take its const-char* path; Arduino String forwards to this same
// path in BlynkParam::add(const String&). Transport/cloud delivery is not tested.
#include "../cloud_limits.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <Blynk/BlynkParam.h>

static unsigned checks=0;
#define CHECK(x) do { ++checks; if(!(x)){std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);std::exit(1);} } while(0)

static size_t serializeAndCheck(int pin,const std::string& value){
 unsigned char guarded[BLYNK_MAX_SENDBYTES+2];std::memset(guarded,0xA5,sizeof guarded);
 BlynkParam cmd(guarded+1,0,BLYNK_MAX_SENDBYTES);
 cmd.add("vw");cmd.add(pin);cmd.add_multi(value.c_str());
 const std::string pinText=std::to_string(pin);
 const size_t expected=3+pinText.size()+1+value.size()+1;
 CHECK(expected<=BLYNK_MAX_SENDBYTES);CHECK(cmd.getLength()==expected);
 CHECK(cmd[0].isValid());CHECK(std::strcmp(cmd[0].asStr(),"vw")==0);
 CHECK(cmd[1].isValid());CHECK(cmd[1].asInt()==pin);
 CHECK(cmd[2].isValid());CHECK(std::strcmp(cmd[2].asStr(),value.c_str())==0);
 CHECK(!cmd[3].isValid());CHECK(guarded[0]==0xA5);CHECK(guarded[sizeof guarded-1]==0xA5);
 // virtualWrite sends getLength()-1 bytes (omits only the final NUL).
 CHECK(cmd.getLength()-1==expected-1);
 return cmd.getLength();
}
int main(){
 CHECK(BLYNK_MAX_SENDBYTES==512);CHECK(BLYNK_MAX_READBYTES==256);
 CHECK(std::strcmp(BLYNK_VERSION,"1.4.0")==0);
 const std::string complete="按压流程完成 · 四次连按已完成 4/4 · 保存位置 1000/1200μs · 启动：系统记录为欠压复位 · 上报时运行 123456 秒 · 测量年龄 4 秒 · 试运行：正在观察连续低温";
 const std::string fault="控制故障，需现场检查 · 四次连按已完成 3/4 · 未保存校准 · 启动：软件复位，触发原因待查 · 上报时运行 4294967295 秒 · 温度无效/过期：resolution_configuration_failed · 测量年龄 4294967295 秒 · 本轮低温已观察结束；等待回升1℃后重新观察";
 CHECK(complete.size()>128);CHECK(fault.size()>128);
 const size_t completeBytes=serializeAndCheck(3,complete);
 const size_t faultBytes=serializeAndCheck(3,fault);
 // v12 publishes the saved mode and recovery wait as well. The longest old
 // fault description bounds the new status strings; include the new suffix
 // and verify that Blynk still retains the entire UTF-8 value.
 const std::string resumeSuffix=" · 保存模式 preview · 恢复等待 10800秒";
 const size_t resumeBytes=serializeAndCheck(3,fault+resumeSuffix);
 const std::string session(29,'A'),id(64,'B');
 const std::string ack="{\"session\":\""+session+"\",\"request\":\""+id+"\",\"result\":\"completed\",\"completed_cycles\":4,\"total_cycles\":4}";
 CHECK(ack.size()>128);
 const size_t ackBytes=serializeAndCheck(6,ack);
 // Longest identifier and a long negative result must also remain intact.
 serializeAndCheck(6,"{\"session\":\""+session+"\",\"request\":\""+id+"\",\"result\":\"uncalibrated\",\"completed_cycles\":0,\"total_cycles\":4}");
 // Regression witness: the old 128-byte buffer silently omits the entire value.
 char oldBuffer[128];BlynkParam old(oldBuffer,0,sizeof oldBuffer);
 old.add("vw");old.add(3);old.add(complete.c_str());
 CHECK(old.getLength()==5);CHECK(!old[2].isValid());
 // V5's admitted 160-byte value fits with the same vw/pin/NUL overhead in the
 // inbound body limit. This is body capacity; the 5-byte protocol header is separate.
 char incoming[BLYNK_MAX_READBYTES];BlynkParam in(incoming,0,sizeof incoming);
 const std::string request(160,'R');in.add("vw");in.add(5);in.add(request.c_str());
 CHECK(in.getLength()==166);CHECK(in.getLength()<BLYNK_MAX_READBYTES);
 CHECK(in[2].isValid());CHECK(std::strcmp(in[2].asStr(),request.c_str())==0);
 // Exact serializer capacity boundary, including all parameter terminators.
 serializeAndCheck(3,std::string(BLYNK_MAX_SENDBYTES-6,'x'));
 std::printf("cloud buffer: %u checks passed; V3 complete=%zu, fault=%zu, resumed-fault=%zu, V6 max receipt=%zu, V5 inbound=%zu bytes including parameter overhead\n",checks,completeBytes,faultBytes,resumeBytes,ackBytes,in.getLength());
}
