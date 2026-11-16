#!/usr/bin/env python3
"""Run the actual read-only history handler with simulated HTTP output.
This checks JSON/chunking, not physical network throughput or FreeRTOS timing.
"""
from pathlib import Path
import json
import subprocess
import tempfile

root=Path(__file__).resolve().parents[1]
source=(root/'main.cpp').read_text()
start=source.index('void sendHistory()')
end=source.index('\n}\n',start)+2
handler=source[start:end]
assert not any(s in handler for s in ('xSemaphore','controller.','temperatureTick(','pressLocked(','writeAutomaticJournal('))
assert 'server.on("/history",HTTP_GET,[](){if(apOnly())sendHistory();});' in source
assert 'if(server.method()==HTTP_GET){if(!apOnly())return;if(serveUiAsset(server,server.uri()))return;}' in source
prelude=r'''
#include "temperature_history.h"
#include <string>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
static unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);std::exit(1);}}while(0)
class String {
 public:
 std::string value;
 String()=default;String(const char* s):value(s){}
 String(float n,unsigned decimals){char b[40];std::snprintf(b,sizeof b,"%.*f",int(decimals),double(n));value=b;}
 void reserve(size_t size){value.reserve(size);}size_t length()const{return value.size();}
 String& operator=(const char* s){value=s;return *this;}
 String& operator+=(const char* s){value+=s;return *this;}
 String& operator+=(char s){value+=s;return *this;}
 String& operator+=(uint32_t s){value+=std::to_string(s);return *this;}
 String& operator+=(const String& s){value+=s.value;return *this;}
};
uint32_t clockMs=0;uint32_t millis(){return clockMs;}
unsigned yields=0;void yield(){++yields;}
const int CONTENT_LENGTH_UNKNOWN=-1;
char bootSession[]="TESTSESSION";
temperature_history::History temperatureHistory;
struct Server {
 std::string output;unsigned chunks=0,maxChunk=0,disconnectAfter=0;
 bool noStore=false,unknown=false,ended=false;int status=0;
 void reset(){output.clear();chunks=maxChunk=0;noStore=unknown=ended=false;status=0;}
 void sendHeader(const char* name,const char* value){CHECK(std::string(name)=="Cache-Control");noStore=std::string(value)=="no-store";}
 void setContentLength(int length){unknown=length==CONTENT_LENGTH_UNKNOWN;}
 void send(int code,const char* type,const char* body){CHECK(std::string(type)=="application/json; charset=utf-8");CHECK(!body[0]);status=code;}
 void sendContent(const String& s){CHECK(status==200&&noStore&&unknown);maxChunk=std::max(maxChunk,unsigned(s.length()));if(s.length()){++chunks;output+=s.value;}else ended=true;}
 void sendContent(const char* s){sendContent(String(s));}
 struct Client {Server& owner;bool connected()const{return !owner.disconnectAfter||owner.chunks<owner.disconnectAfter;}};
 Client client(){return {*this};}
}server;
'''
tests=r'''
int main(){
 temperatureHistory.begin(0);sendHistory();CHECK(server.status==200&&server.ended&&server.maxChunk<768);std::puts(server.output.c_str());
 for(uint32_t i=0;i<1500;++i){clockMs=i*60000+750;temperature::Reading r={i%17!=0,19.0f+float(i)/100,clockMs,"ok"};temperatureHistory.update(r,clockMs);}
 server.reset();sendHistory();CHECK(server.ended&&server.chunks>1&&server.maxChunk<768);CHECK(yields>1);std::puts(server.output.c_str());
 server.reset();server.disconnectAfter=2;sendHistory();CHECK(server.chunks==2&&!server.ended&&server.maxChunk<768);
 std::fprintf(stderr,"history handler: %u checks passed; actual JSON/chunked handler, AP route guards, bounded chunks and disconnected client\n",checks);
}
'''
with tempfile.TemporaryDirectory(prefix='esp32-history-http-') as temp:
    cpp=Path(temp)/'history_http.cpp';cpp.write_text(prelude+'\n'+handler+'\n'+tests)
    binary=Path(temp)/'history_http'
    subprocess.run(['c++','-std=c++17','-Wall','-Wextra','-Werror','-pedantic','-I',str(root),str(cpp),'-o',str(binary)],check=True)
    result=subprocess.run([str(binary)],check=True,capture_output=True,text=True)
    empty,full=map(json.loads,result.stdout.splitlines())
    assert empty=={'session':'TESTSESSION','now_ms':0,'interval_seconds':60,'recorded_seconds':0,'points':[[0,None]]}
    assert full['session']=='TESTSESSION' and full['interval_seconds']==60 and full['recorded_seconds']==86400
    points=full['points'];assert len(points)==1440 and points[0][0]==86340 and points[-1][0]==0
    assert abs(points[0][1]-19.6)<.001 and abs(points[-1][1]-33.99)<.001
    assert any(p[1] is None for p in points) and all(p[1] is None or 19<=p[1]<=34 for p in points)
    assert all(a[0]>=b[0] for a,b in zip(points,points[1:]))
    print(result.stderr.strip())
    print('history JSON: empty/partial and full rolling 1440-point payloads parsed successfully; no actions sent')
