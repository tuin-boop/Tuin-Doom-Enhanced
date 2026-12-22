#include "../platform/lag_indicator.h"
#include <cstdio>
#include <cstdlib>
void check(bool value,const char *why){if(!value){std::fprintf(stderr,"Lag indicator: %s\n",why);std::exit(1);}}
int main(){
 LagIndicator lag;uint64_t t=1000000000ULL;
 auto frame=[&](uint64_t dt,bool allowed=true,unsigned level=1){t+=dt;return lag.sample(t,level,allowed,50);};
 frame(0);check(!frame(500000000).visible,"loading warmup triggered");
 check(!frame(4000000000ULL).visible,"hitch within first five seconds triggered");
 for(int i=0;i<60;++i)check(!frame(16666667).visible,"normal frame triggered");
 check(!frame(50000000).visible,"threshold boundary triggered");
 check(frame(70000000).visible,"slow frame did not trigger");
 auto a=frame(16000000),b=frame(16000000);check(a.x!=b.x&&a.alpha>0,"warning did not shake");
 for(int i=0;i<30;++i)check(frame(70000000).visible,"continuous lag warning disappeared");
 check(!frame(10000000,false).visible,"menu/focus loss did not hide warning");
 check(!frame(500000000).visible,"return from menu triggered warning");
 for(int i=0;i<300;++i)frame(16666667);
 check(frame(70000000).visible,"warning did not recover");
 for(int i=0;i<60;++i)b=frame(16666667);
 check(!b.visible,"warning did not expire");
 check(!frame(70000000,true,2).visible,"level load triggered warning");
 puts("PASS lag indicator: threshold, warmup, shake, sustained lag, fade, menu/focus and level reset");
}
