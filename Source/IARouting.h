#pragma once
// Pure decisions shared by the game-thread event loop and the offline model.
enum class BodyResponse { Ignore, Observe, Personal, Broadcast };
static BodyResponse bodyResponse(const Config& c,float meters){
 if(!c.bodyScan||meters>c.bodyRadius)return BodyResponse::Ignore;
 if(c.bodyMode==1)return BodyResponse::Observe;
 return c.isolated||c.bodyMode==2?BodyResponse::Personal:BodyResponse::Broadcast;
}
struct NetworkSample {UInt64 due,event;Vec point;UInt64 captured=0;};
static bool syncEnabled(const Config& c){
 return c.on&&!c.isolated&&c.electronic&&c.sync&&c.positions;
}
// One time window per sender, independent of the number of recipients.
static optional<NetworkSample> samplePosition(const Config& c,deque<NetworkSample>& samples,
 UInt64 now,UInt64 event,Vec point,bool direct){
 if(!syncEnabled(c)||!direct){samples.clear();return nullopt;}
 if(c.syncDelay==0)return NetworkSample{now,event,point,now};
 samples.push_back({now+UInt64(ceil(c.syncDelay*1000)),event,point,now});
 optional<NetworkSample> newest;
 while(!samples.empty()&&samples.front().due<=now){
  if(samples.front().event==event)newest=samples.front();
  samples.pop_front();
 }
 return newest;
}
