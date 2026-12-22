// ProcessLists is sampled from an F4SE main-thread task. No reference lives
// across frames. The target hook reads only a published per-observer snapshot.
struct Clue{Vec spot{};int grade=0;UInt64 event=0;bool live=false;bool shared=false;};
static mutex snapshotLock;
static unordered_map<Id,Clue> snapshots;
static unordered_map<Id,UInt64> lastTrace;
static atomic<UInt64> entries{},consumes{},redirects{};
struct Sample {
 UInt64 time; Vec npc,pc,last; UInt64 lastTime;
 int state,alert,detect,los; Clue clue;
};
#include "IARouting.h"
struct Seen {
 Clue personal{};
 deque<NetworkSample> samples;
 bool visible=false;UInt64 since=0,absent=0;Clue clue{};
 Vec lastSight{}; UInt64 sightTime=0,lastSample=0,sightEvent=0;
 map<Id,pair<int,int>> syncRolls;
 vector<Sample> history; unsigned cursor=0;
};
struct Report {
 UInt64 serial; Id from; int grade; Vec point; UInt64 due;
 shared_ptr<set<Id>> reached;
 bool corpse,relay;
 Id bodyId;
};
static UInt64 clockMs=0;
static vector<Report> pending,work;
// Main thread owns the rolling history. Publish one snapshot per changed tick.
static deque<Decision> decisions;
static bool changedHistory=false;
static void remember(Decision d){
 d.time=clockMs;
 auto pos=find_if(decisions.begin(),decisions.end(),[&](const Decision& prev){
  return d.event==prev.event&&d.channel==prev.channel&&d.sender==prev.sender&&(d.channel!="SYNC"||d.receiver==prev.receiver);
 });
 if(pos!=decisions.end()){
  decisions.erase(pos);
 }
 decisions.push_front(std::move(d));
 if(decisions.size()>10)decisions.pop_back();
 changedHistory=true;
}
static unordered_map<Id,Clue> staging;
static unordered_map<Id,Seen> seen;
static set<pair<Id,Id>> discovered;
static set<pair<Id,Id>> watched;
static vector<Id> recentHandles;
static unordered_map<Id,Id> activeBands;
static unordered_map<Id,int> priorState;
static UInt64 serial=0,nextBody=0,nextStats=0;
static mt19937 engine;
// Worker reads only these atomic breadcrumbs if the game task stops advancing.
static atomic<UInt64> tickStart{};
static atomic<const char*> phase{"idle"};
static atomic<Id> observerId{},subjectId{};
static void stage(const char* name,Id a=0,Id b=0){
 observerId.store(a,memory_order_relaxed);subjectId.store(b,memory_order_relaxed);phase.store(name);
}
struct FollowUp {Id actor; UInt64 event,start; Vec spot; float initial; int sample; Id body; UInt64 next;};
static vector<FollowUp> observations;
using PerfClock=std::chrono::steady_clock;
struct TickMetrics {
 unsigned ticks=0,scans=0;
 UInt64 pairs=0,rays=0;
 double total=0,peak=0,body=0;
 static double us(PerfClock::time_point start){
  return std::chrono::duration<double,std::micro>(PerfClock::now()-start).count();
 }
 void finish(PerfClock::time_point start,bool emit){
  double elapsed=us(start);total+=elapsed;peak=max(peak,elapsed);++ticks;
  if(!emit)return;
  {lock_guard lock(feed.gate);feed.avgUs=total/ticks;feed.peakUs=peak;feed.pairs=pairs;feed.rays=rays;}
  if(cfg.tracePerf)note("PERF ticks=%u avg_us=%.1f peak_us=%.1f scans=%u body_total_us=%.1f pairs=%llu rays=%llu",
       ticks,total/ticks,peak,scans,body,pairs,rays);
  *this={};
 }
};
static TickMetrics perf;
static void changeDiagnostics(int mode){
 for(auto& [k,s]:seen){s.cursor=0;vector<Sample>().swap(s.history);}
 observations.erase(remove_if(observations.begin(),observations.end(),
  [](const FollowUp& o){return o.body!=0;}),observations.end());
 if(mode==cfg.bodyMode)return;
 watched.clear();
 for(auto it=pending.begin();it!=pending.end();){
  if(!it->corpse){++it;continue;}
  note("CANCEL e=%llu from=%08X body-mode-change",it->serial,it->from);
  it=pending.erase(it);
 }
}
void clearTransient(){
 perf={};
 watched.clear();
 observations.clear();
 pending.clear();work.clear();staging.clear();recentHandles.clear();seen.clear();activeBands.clear();priorState.clear();
 lock_guard<mutex> l(snapshotLock);snapshots.clear();lastTrace.clear();
}
static void cancelReports(){
 size_t n=pending.size();
 for(auto& d:decisions)if(d.result=="QUEUED"){d.result="RESET";changedHistory=true;}
 pending.clear();work.clear();
 for(auto& [id,s]:seen){
  n+=s.samples.size();s.samples.clear();s.syncRolls.clear();s.lastSample=0;
  if(s.clue.shared)s.clue=s.personal;
 }
 {
  lock_guard lock(snapshotLock);
  for(auto& [id,clue]:snapshots)if(clue.shared){
   auto it=seen.find(id);clue=it==seen.end()?Clue{}:it->second.personal;
  }
 }
 {lock_guard lock(feed.gate);feed.cancelled=unsigned(n);}
 note("RULE CHANGE cancelled=%zu",n);
}
void clearWorld(){
 {lock_guard lock(feed.gate);feed.level=0;feed.recent={};feed.cancelled=0;feed.history.clear();decisions.clear();nextBody=0;}
 clearTransient();discovered.clear();++epoch;note("WORLD reset=%u bodyMode=%d trace=%d",epoch,cfg.bodyMode,cfg.bodyTrace);}
bool ray(P a,P b,bool body=false){
 UInt8 valid=0;
 // HasDirectLOS forwards pointers to BSFixedString objects, not their entries.
 return call<bool>(0x135b6d0,a,&headNode,b,body?&bodyNode:&headNode,&valid)&&valid;
}
bool awake(P a){return call<bool>(0xd73e10,a);}
int combat(P a){return call<int>(0xdfe4e0,a);}
// Observe original AI movement without retaining actors or issuing orders.
static void track(const FollowUp& o,const Sample& x){
 note("TRACK world=%u mode=%d e=%llu actor=%08X body=%08X dt=%lld npc=%.1f,%.1f,%.1f player=%.1f,%.1f,%.1f bodyAtEvent=%.1f,%.1f,%.1f player_m=%.2f body_m=%.2f state=%d alert=%d detect=%d los=%d lastAge=%lld last=%.1f,%.1f,%.1f clueEvent=%llu grade=%d live=%d clue=%.1f,%.1f,%.1f",
 epoch,cfg.bodyMode,o.event,o.actor,o.body,(long long)x.time-(long long)o.start,
 x.npc.x,x.npc.y,x.npc.z,x.pc.x,x.pc.y,x.pc.z,o.spot.x,o.spot.y,o.spot.z,
 dist(x.npc,x.pc),dist(x.npc,o.spot),x.state,x.alert,x.detect,x.los,
 x.lastTime?(long long)(x.time-x.lastTime):-1LL,x.last.x,x.last.y,x.last.z,
 x.clue.event,x.clue.grade,x.clue.live,x.clue.spot.x,x.clue.spot.y,x.clue.spot.z);
}
static void observe(const Person& a,UInt64 event,Vec point,Id body=0){
 if(body?!cfg.bodyTrace:!cfg.traceCombat)return;
 observations.push_back({a.who,event,clockMs,point,dist(pos(a.ref),point),0,body,clockMs+500});
 if(!body||!cfg.bodyTrace)return;
 auto& s=seen.at(a.who);
 for(unsigned i=s.cursor>11?s.cursor-11:0;i<s.cursor;++i){
  const auto& x=s.history[i%s.history.size()];
  if(clockMs-x.time<=2200)track(observations.back(),x);
 }
}
static void followUp(const map<Id,Person>& people){
 constexpr UInt64 times[]={1000,4000,10000};
 for(auto it=observations.begin();it!=observations.end();){
  auto& o=*it; UInt64 age=clockMs-o.start;
  bool trace=o.body&&cfg.bodyTrace&&clockMs>=o.next;
  if(!trace&&age<times[o.sample]){++it;continue;}
  auto found=people.find(o.actor);
  if(found==people.end()||found->second.dead){
   note("FOLLOW e=%llu actor=%08X ms=%llu end=%s",o.event,o.actor,age,found==people.end()?"unloaded":"dead");
   it=observations.erase(it);continue;
  }
  const auto& a=found->second;
  auto cur=seen.find(o.actor);
  if(trace){
   if(cur==seen.end()){
    note("FOLLOW e=%llu actor=%08X ms=%llu end=nonhostile",o.event,o.actor,age);
    it=observations.erase(it);continue;
   }
   auto& s=cur->second;
   track(o,s.history[(s.cursor-1)%s.history.size()]);
   o.next=clockMs+500;
  }
  if(age<times[o.sample]){++it;continue;}
  UInt64 latest=cur==seen.end()?0:cur->second.clue.event;
  note("FOLLOW e=%llu actor=%08X ms=%llu state=%d alert=%d direct=%d current=%llu initial_m=%.2f now_m=%.2f",
   o.event,o.actor,age,combat(a.ref),awake(a.ref),a.seen,latest,o.initial,dist(pos(a.ref),o.spot));
  if(++o.sample==3)it=observations.erase(it);else ++it;
 }
}
void alert(Person& to,UInt64 event,const char* source){
 int state=combat(to.ref);bool was=awake(to.ref);
 if(!state&&!was)call<void>(0xd73df0,to.ref,true);
 note("ALERT e=%llu to=%08X via=%s state=%d before=%d after=%d",event,to.who,source,state,was,awake(to.ref));
}
void cue(Person& a,UInt64 e){
 if(!cfg.sound||!a.rule.sound||a.electronic())return;
 stage("audio",a.who);
 Id snd=a.kind==Feral?0x2321aa:a.kind==Pack?0x1a5cf3:0x12144f;
 if(a.race==0x1d810)snd=0x33f24;
 if(a.race==0x90c33)snd=0x134c97;
 if(a.race==0x7ed1d)snd=0xecaca;
 if(a.race==0xbb7d9)snd=0x21be03;
 P form=call<P>(0x152c90,snd);
 if(!form||at<UInt8>(form,0x1a)!=132||!virt<P>(a.ref,0x8c)){
  note("ERROR AUDIO e=%llu src=%08X descriptor=%08X missing descriptor or 3D",e,a.who,snd);return;
 }
 // Sound.Play's 3D path. Do not invoke the VM error reporter or Fire.
 P audio=call<P>(0x1ac9a70);
 float attenuation=call<float>(0x1accf10,audio,a.ref+0xd0);
 alignas(8) UInt64 handle=0xffffffff;
 call<void>(0x1aca5d0,audio,&handle,form+0x20,attenuation,0x10,P(0));
 call<void>(0x1ac8720,&handle,virt<P>(a.ref,0x8c));
 bool ok=call<bool>(0x1ac8040,&handle);
 note("%sAUDIO e=%llu src=%08X snd=%08X ok=%d",ok?"":"ERROR ",e,a.who,snd,ok);
}
void schedule(Person& a,int grade,Vec where,Id body,UInt64 e,shared_ptr<set<Id>> chain={}){
 bool relay=bool(chain);
 grade=gradeFor(cfg,a.rule,a.kind,grade,body!=0,relay);
 auto route=channelRule(cfg,a.rule,a.kind,body!=0,relay);
 Decision attempt{e,a.who,0,keyOf(a.faction),keyOf(a.race),grade?"QUEUED":"BLOCK",a.band,0,grade,-1,-1,0,route.radius,route.delay};
 attempt.channel=body?"BODY":relay?"RELAY":a.electronic()?"RADIO":"REPORT";
 if(!grade){
  attempt.result=cfg.isolated?"ISOLATED":!a.rule.send?"NOSEND":a.rule.mode==Quiet?"SILENT":
    a.electronic()&&(!cfg.electronic||!(a.kind==Machine?cfg.machineReports:cfg.synthReports))?"NORADIO":
    relay&&(!cfg.relay||!a.rule.relay)?"NORELAY":"NOWARN";
 }
 remember(attempt);
 if(!grade){note("BLOCK e=%llu sender=%08X isolated=%d mode=%d",e,a.who,cfg.isolated,a.rule.mode);return;}
 if(!chain){chain=make_shared<set<Id>>();chain->insert(a.who);}
 pending.push_back({e,a.who,grade,where,clockMs+UInt64(route.delay*1000),chain,body!=0,relay,body});
 note("QUEUE e=%llu from=%08X grade=%d corpse=%d delay=%.2f radius=%.2f",e,a.who,grade,body!=0,route.delay,route.radius);
}
struct Refs {
 vector<P> refs;
 ~Refs(){for(P p:refs)if(!(InterlockedDecrement(&at<LONG>(p,0x28))&0x3ff))virt<void>(p+0x20,1);}
 P get(Id h){
  P p=0;call<bool>(0xab60,&h,&p);
  if(p)refs.push_back(p);return p;
 }
};
// One bounded history per direct observer. No queued live reference and no
// access to the player's current transform when delivering delayed data.
static void syncMachines(const vector<Person*>& machines,Decision& recent){
 if(!syncEnabled(cfg))return;
 for(auto source:machines){
  auto& a=*source;auto& s=seen.at(a.who);
  auto due=samplePosition(cfg,s.samples,clockMs,s.clue.event,s.lastSight,
                          a.seen&&a.rule.send&&a.rule.mode==Location);
  if(!due)continue;
  const auto& sample=*due;
  float radius=cfg.ownSyncRadius?cfg.syncRadius:a.rule.radius;
  for(auto target:machines){
   auto& b=*target;
   if(b.seen||!b.rule.receive||a.faction!=b.faction||!sameSpace(a.ref,b.ref))continue;
   float meters=dist(pos(a.ref),pos(b.ref));
   if(meters>radius||!friends(a,b))continue;
   auto& targetState=seen.at(b.who);
   auto& dst=targetState.clue;
   if(dst.live||sample.captured<max(targetState.sightTime,targetState.lastSample))continue;
   if(sample.captured==targetState.lastSample&&dst.event>sample.event)continue;
   int chance=-1,roll=-1;
   if(cfg.syncTrust){
    auto [it,first]=s.syncRolls.try_emplace(b.who);
    if(first)it->second={acceptance(cfg,a.band,b.band),uniform_int_distribution<int>(1,100)(engine)};
    tie(chance,roll)=it->second;
    if(roll>chance){
     if(first)remember({sample.event,a.who,b.who,keyOf(a.faction),keyOf(a.race),"IGNORE",a.band,b.band,2,chance,roll,meters,radius,cfg.syncDelay,false,"SYNC",0,0,1});
     continue;
    }
   }
   targetState.lastSample=sample.captured;
   bool live=cfg.syncDelay==0;
   bool firstDelivery=dst.event!=sample.event||!dst.shared;
   if(firstDelivery){
    alert(b,sample.event,"network");
    note("SYNC e=%llu from=%08X to=%08X delay=%.3f",sample.event,a.who,b.who,cfg.syncDelay);
   }
   dst={sample.point,live?3:2,sample.event,live,true};
   if(!firstDelivery)continue;
   recent={sample.event,a.who,b.who,keyOf(a.faction),keyOf(a.race),"SYNC",
           a.band,b.band,dst.grade,chance,roll,meters,radius,cfg.syncDelay,false,"SYNC"};
   recent.accepted=1;remember(recent);
  }
 }
}
void tick(P pc,P processes){
 Decision recent;

 int pl=call<UInt16>(0xd79e90,pc);
 Refs refs;map<Id,Person> people;
 auto& high=at<Array<Id>>(processes,0x40);
 auto& handles=recentHandles;
 for(Id h:high)handles.push_back(h);
 sort(handles.begin(),handles.end());
 handles.erase(unique(handles.begin(),handles.end()),handles.end());
 refs.refs.reserve(handles.size());
 size_t kept=0;
 bool scan=cfg.bodyScan&&clockMs>=nextBody;if(scan)nextBody=clockMs+UInt64(lround(cfg.scanSeconds*1000));
 for(Id h:handles){
  stage("resolve-handle",0,h);
  P p=refs.get(h);
  if(!p||p==pc||at<UInt8>(p,0x1a)!=65||!at<P>(p,0xe0)||!sameSpace(p,pc))continue;
  if(!at<P>(p,0x300)&&!virt<bool>(p,0xc0,true))continue;
  if(!virt<P>(p,0x8c))continue;
  handles[kept++]=h;
  people.try_emplace(id(p),p);
 }
 handles.resize(kept);
 // Local pointers stay valid until the map is destroyed at tick exit.
 vector<Person*> hostile,bodies,machines;
 hostile.reserve(people.size());
 struct Finder {
  Person* actor; Vec location; float x,y;
  Id nearest=0; Vec point{}; float distance=0; unsigned count=0;
 };
 vector<Finder> finders;
 int enemies=0,visible=0,dead=0;
 for(auto& [k,a]:people){
  if(a.dead){dead++;if(scan)bodies.push_back(&a);continue;}
  stage("perception",k);
  a.enemy=call<bool>(0xd91080,a.ref,pc);
  if(!a.enemy)continue;
  stage("classify",k);
  a.classify(pl);
  hostile.push_back(&a);
  if(a.kind==Machine&&a.faction)machines.push_back(&a);
  stage("perception",k);
  ++enemies;
  Id stamp=(a.lv<<8)|a.band;
  if(activeBands[k]!=stamp){
   note("ACTOR id=%08X race=%08X kind=%d faction=%08X pl=%d lv=%d tier=%d delay=%.2f radius=%.2f",k,a.race,int(a.kind),a.faction,pl,a.lv,a.band,a.rule.delay,a.rule.radius);
   activeBands[k]=stamp;
  }
  int st=combat(a.ref);
  if(priorState[k]!=st){
   note("STATE actor=%08X old=%d now=%d alert=%d",k,priorState[k],st,awake(a.ref));
   if(st==0&&!seen[k].visible){seen[k].clue={};seen[k].personal={};seen[k].lastSample=0;}
   priorState[k]=st;
  }
  int detect=call<int>(0xdaa580,a.ref,pc,3);
  int los=detect>0?int(call<bool>(0xdaa460,a.ref,pc,3)):-1;
  a.seen=los==1;
  auto& s=seen[k];s.clue.live=false;s.personal.live=false;
  if(a.seen){
   ++visible;
   if(!s.visible){
    if(!s.since||clockMs-s.absent>=UInt64(lround(cfg.repeatSeconds*1000))){
     UInt64 e=++serial;s.clue.event=e;s.syncRolls.clear();s.sightEvent=e;
     schedule(a,2,pos(pc),false,e);
    }
    note("SIGHT e=%llu actor=%08X detection=%d",s.clue.event,k,detect);
   }
   s.clue.event=s.sightEvent;
   s.since=clockMs+1;
   s.clue.spot=pos(pc);s.clue.grade=2;s.clue.live=true;s.clue.shared=false;s.personal=s.clue;
   s.lastSight=s.clue.spot;s.sightTime=clockMs;
  }else if(s.visible){
   s.absent=clockMs;s.samples.clear();
   note("LOST e=%llu actor=%08X at=%.0f,%.0f,%.0f",s.clue.event,k,s.clue.spot.x,s.clue.spot.y,s.clue.spot.z);
  }
  s.visible=a.seen;
  if(cfg.bodyTrace){
   if(s.history.empty())s.history.resize(11);
   s.history[s.cursor%s.history.size()]={clockMs,pos(a.ref),pos(pc),s.lastSight,s.sightTime,
    st,int(awake(a.ref)),detect,los,s.clue};
   ++s.cursor;
  }
 }
 for(auto it=seen.begin();it!=seen.end();){
  auto a=people.find(it->first);
  if(a==people.end()||!a->second.enemy){activeBands.erase(it->first);priorState.erase(it->first);it=seen.erase(it);}
  else ++it;
 }
 auto bodyStart=scan?PerfClock::now():PerfClock::time_point{};
 if(!bodies.empty()){
  finders.reserve(hostile.size());
  for(auto a:hostile){
   if(priorState.at(a->who)!=0||a->seen)continue;
   float yaw=at<float>(a->ref,0xc8);
   finders.push_back({a,pos(a->ref),sinf(yaw),cosf(yaw)});
  }
  perf.pairs+=bodies.size()*finders.size();
 }
 if(!finders.empty())for(auto body:bodies){
  auto& b=*body;Id idDead=b.who;Vec v=pos(b.ref);bool loaded=false;
  for(auto& f:finders){
   auto& a=*f.actor;Id k=a.who;Vec u=f.location;
   const float meters=dist(u,v);
   auto response=bodyResponse(cfg,meters);
   if(response==BodyResponse::Ignore)continue;
   float dx=v.x-u.x,dy=v.y-u.y;
   if(cfg.bodyAngle<360&&dx*f.x+dy*f.y<(cfg.bodyAngle==180?0.f:hypotf(dx,dy)*cosf(cfg.bodyAngle*0.00872664626f)))continue;
   if(discovered.count({k,idDead})||watched.count({k,idDead}))continue;
   stage("body-relation",k,idDead);
   if(!sameSpace(a.ref,b.ref))continue;
   if(!loaded){b.readFactions();loaded=true;}
   if(!friends(a,b))continue;
   stage("body-ray",k,idDead);
   ++perf.rays;
   if(!ray(a.ref,b.ref,true))continue;
   if(response==BodyResponse::Broadcast)discovered.insert({k,idDead});
   else watched.insert({k,idDead});
   // Remember every visible body, but report only the closest one per observer.
   if(!f.count||meters<f.distance){f.nearest=idDead;f.point=v;f.distance=meters;}
   ++f.count;
  }
 }
 for(auto& f:finders)if(f.count){
  auto& a=*f.actor;UInt64 e=++serial;
  note("BODY e=%llu finder=%08X corpse=%08X d=%.2f world=%u mode=%d state=0 alert=%d count=%u",
       e,a.who,f.nearest,f.distance,epoch,cfg.bodyMode,awake(a.ref),f.count);
  observe(a,e,f.point,f.nearest);
  auto response=bodyResponse(cfg,f.distance);
  if(response==BodyResponse::Observe)continue;
  stage("body-alert",a.who,f.nearest);
  alert(a,e,"corpse");
  if(response==BodyResponse::Broadcast)schedule(a,1,f.point,f.nearest,e);
 }
 if(scan){++perf.scans;perf.body+=TickMetrics::us(bodyStart);}
 stage("network");
 syncMachines(machines,recent);
 work.clear();work.swap(pending);
 set<Id> sounded;
 for(auto& r:work){
  auto src=people.find(r.from);
  if(src==people.end()||!src->second.enemy||src->second.dead){
   remember({r.serial,r.from,0,"","","CANCEL",0,0,r.grade,-1,-1,0,0,0,false,r.corpse?"BODY":r.relay?"RELAY":"REPORT"});
   note("CANCEL e=%llu from=%08X absent/dead/nonhostile",r.serial,r.from);continue;
  }
  auto& a=src->second;
  r.grade=gradeFor(cfg,a.rule,a.kind,r.grade,r.corpse,r.relay);
  if(!r.grade)continue;
  if(r.corpse&&(a.seen||combat(a.ref)!=0)){
   remember({r.serial,r.from,0,"","","BUSY",0,0,1,-1,-1,0,0,0,false,"BODY"});
   note("CANCEL e=%llu from=%08X corpse-source-engaged",r.serial,a.who);
   continue;
  }
  if(r.grade==2&&a.seen)r.point=pos(pc);
  if(clockMs<r.due){pending.push_back(std::move(r));continue;}
  auto route=channelRule(cfg,a.rule,a.kind,r.corpse,r.relay);
  string channel=r.corpse?"BODY":r.relay?"RELAY":a.electronic()?"RADIO":"REPORT";
  Decision summary{r.serial,a.who,0,keyOf(a.faction),keyOf(a.race),"NONE",a.band,0,r.grade,-1,-1,0,route.radius,route.delay,false,channel};
  unsigned accepted=0,refused=0;
  Vec origin=pos(a.ref);
  if(r.grade==1&&!r.corpse)r.point=origin;
  note("SEND e=%llu from=%08X grade=%d location=%.0f,%.0f,%.0f",r.serial,a.who,r.grade,r.point.x,r.point.y,r.point.z);
  if(cfg.sound&&a.rule.sound&&!a.electronic()&&sounded.insert(a.who).second)cue(a,r.serial);
  for(auto receiver:hostile){
   auto& b=*receiver;Id j=b.who;
   stage("message",a.who,j);
   if(r.reached->count(j)||!sameSpace(a.ref,b.ref))continue;
   if(r.corpse&&(b.seen||priorState.at(j)!=0))continue;
   float d=dist(origin,pos(b.ref));
   auto explain=[&](const char* result,float limit,bool wall=false,int chance=-1,int roll=-1){
    if(string_view(result)=="ACCEPT")++accepted;else ++refused;
    if(accepted&&string_view(result)!="ACCEPT")return;
    summary={r.serial,a.who,j,summary.fact,summary.race,result,a.band,b.band,
            r.grade,chance,roll,d,limit,route.delay,wall,channel};
   };
   if(!b.rule.receive){explain("DISABLED",route.radius);continue;}
   if(d>route.radius){
    explain("RANGE",route.radius);
    if(cfg.verbose&&d<=route.radius+10)note("RANGE e=%llu from=%08X to=%08X d=%.2f max=%.2f",r.serial,a.who,j,d,route.radius);
    continue;
   }
   if(!friends(a,b)){explain("OTHER",route.radius);if(cfg.verbose)note("OTHER e=%llu to=%08X",r.serial,j);continue;}
   bool wall=!a.electronic()&&!ray(a.ref,b.ref);
   float reach=reachFor(cfg,route.radius,wall);
   if((wall&&!cfg.wall)||d>reach){explain("WALL",reach,wall);note("WALL e=%llu to=%08X d=%.2f max=%.2f",r.serial,j,d,reach);continue;}
   r.reached->insert(j);
   auto& clue=seen[j].clue;
   if(b.seen||clue.live){explain("DIRECT",reach,wall);note("DIRECT e=%llu to=%08X",r.serial,j);continue;}
   int chance=acceptance(cfg,a.band,b.band);
   int roll=uniform_int_distribution<int>(1,100)(engine);
   note("%s e=%llu from=%08X to=%08X grade=%d d=%.2f max=%.2f wall=%d chance=%d roll=%d",
    roll<=chance?"ACCEPT":"IGNORE",r.serial,a.who,j,r.grade,d,reach,wall,chance,roll);
   explain(roll<=chance?"ACCEPT":"IGNORE",reach,wall,chance,roll);
   if(roll>chance)continue;
   alert(b,r.serial,"report");
   observe(b,r.serial,r.point,r.bodyId);
   if(!r.corpse&&clue.event<=r.serial){
    if(r.grade==2||clue.grade<2)clue={r.grade==2?r.point:origin,r.grade,r.serial,false,true};
   }else if(r.corpse&&clue.grade<2)clue={r.point,1,r.serial,false,true};
   if(r.grade==2)schedule(b,1,origin,false,r.serial,r.reached);
  }
  summary.accepted=accepted;summary.refused=refused;
  remember(summary);
 }
 work.clear();
 stage("follow-up");followUp(people);
 auto& next=staging;
 for(auto it=next.begin();it!=next.end();){
  if(!seen.count(it->first))it=next.erase(it);else ++it;
 }
 for(auto& [j,s]:seen){
  if(s.clue.grade==3&&!s.clue.live){s.clue.grade=2;note("FREEZE actor=%08X e=%llu",j,s.clue.event);}
  next[j]=s.clue;
 }
 stage("publish");{lock_guard<mutex> l(snapshotLock);snapshots.swap(next);}
 if(clockMs>=nextStats){
  nextStats=clockMs+5000;
  if(cfg.tracePerf)note("STATS player=%d high=%u tracked=%zu hostile=%d sight=%d bodies=%d pending=%zu entry=%llu consume=%llu corrected=%llu",
   pl,high.count,people.size(),enemies,visible,dead,pending.size(),entries.exchange(0),consumes.exchange(0),redirects.exchange(0));
 }
 {lock_guard lock(feed.gate);feed.level=pl;if(changedHistory){feed.history=decisions;feed.recent=decisions.empty()?Decision{}:decisions.front();changedHistory=false;}}
 stage("release-refs");
}
