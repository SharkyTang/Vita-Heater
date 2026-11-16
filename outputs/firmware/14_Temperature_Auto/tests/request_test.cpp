#include "../request_policy.h"
#include <assert.h>
#include <stdio.h>
int main(){using namespace request_policy;Gate g;
assert(g.claim("a",10000,1)==Fresh);assert(g.claim("a",10000,2)==Duplicate);
assert(g.claim("old",2,3)==Stale);assert(g.claim("future",20000,3)==Stale);
assert(g.claim("bad|id",10000,3)==Invalid);assert(g.claim("",10000,3)==Invalid);
for(int i=0;i<31;++i){char id[20];snprintf(id,sizeof id,"id-%d",i);assert(g.claim(id,10000,3)==Fresh);}
assert(g.claim("extra",10000,4)==Full);assert(g.claim("a",10000,5)==Duplicate);
assert(g.claim("a",10000,10001)==Stale);assert(g.claim("new",20000,10001)==Fresh);
Gate wrap;assert(wrap.claim("w",30,UINT32_MAX-5)==Fresh);assert(wrap.claim("w",30,10)==Duplicate);assert(wrap.claim("w",30,31)==Stale);
puts("request envelope checks passed (duplicate, stale, saturation, rollover)");}
