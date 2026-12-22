// Fallout 4 1.10.163, F4SE. All game object access runs in engine callbacks.
#include <F4SE/Impl/PCH.h>
#include <F4SE/API.h>
#include <F4SE/Interfaces.h>
#include <F4SE/Version.h>
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <cstdio>
#include <share.h>
#include <cstdarg>
#include <cmath>
#include <chrono>
#include <vector>
#include <array>
#include <map>
#include <set>
#include <unordered_map>
#include <algorithm>
#include <string>
#include <sstream>
#include <fstream>
#include <atomic>
#include <mutex>
#include <memory>
#include <random>
#include <stdexcept>
using UInt8=unsigned char; using UInt16=unsigned short; using UInt32=unsigned int;
using UInt64=unsigned long long;

#include <xbyak/xbyak.h>
using namespace std;
using P=uintptr_t; using Id=UInt32;
static P base;
template<class T> T& at(P p,int off=0){return *reinterpret_cast<T*>(p+off);}
template<class T,class... A> T call(P r,A... a){return reinterpret_cast<T(*)(A...)>(base+r)(a...);}
template<class T,class... A> T virt(P p,int i,A... a){return reinterpret_cast<T(*)(P,A...)>(at<P>(at<P>(p),8*i))(p,a...);}
template<class T> struct Array{T* entries; P capacity; Id count,pad;
 T* begin()const{return entries;} T* end()const{return count?entries+count:entries;}};
Id id(P p){return p?at<Id>(p,0x14):0;}
P player(){return at<P>(base,0x5aa4388);}
struct Vec {float x,y,z;};
Vec pos(P p){return at<Vec>(p,0xd0);}
float dist(Vec a,Vec b){float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;return sqrtf(x*x+y*y+z*z)/70.f;}
static mutex logLock;
static string buffer;
static FILE* logFile;
void note(const char* fmt,...){
 char b[1200];va_list args;va_start(args,fmt);vsnprintf_s(b,sizeof b,_TRUNCATE,fmt,args);va_end(args);
 lock_guard<mutex> l(logLock);buffer+=to_string(GetTickCount64())+" "+b+"\n";
}
void flush(){
 string out;{lock_guard<mutex> l(logLock);out.swap(buffer);}
 if(!out.empty() && (fwrite(out.data(),1,out.size(),logFile)!=out.size() || fflush(logFile)))
  OutputDebugStringA("IsolatedAwareness ERROR log write failed\n");
}
#include "IASettings.h"
#include "IADirectory.h"
#include "IAStore.h"
static atomic_bool ready{},playing{},queued{},enabled{};
static const F4SE::TaskInterface* tasks;
static unsigned revision;
static Id epoch;
static P headNode,bodyNode;
#include "IA14Catalog.h"
#include "IA14Events.h"
#include "IA14Hooks.h"

static atomic_bool reloadConfig{};
static atomic_bool configured{};
static UInt64 lastReal=0;
static bool indexed=false;
static void readConfig(){
 Files files;
 {lock_guard lock(filesGate);files=sources();}
 auto incoming=parse(files);
 bool rebuild=!indexed||incoming.wildlife!=cfg.wildlife||incoming.unknownMode!=cfg.unknownMode||incoming.officialMode!=cfg.officialMode||
              incoming.custom!=cfg.custom||incoming.library!=cfg.library||
              !equal(begin(cfg.group),end(cfg.group),begin(incoming.group));
 Config previous=cfg;
 previous.bodyTrace=incoming.bodyTrace;previous.verbose=incoming.verbose;previous.sound=incoming.sound;
 previous.traceCombat=incoming.traceCombat;previous.tracePerf=incoming.tracePerf;previous.tracePosition=incoming.tracePosition;
 if(previous!=incoming){
  cancelReports();
  if(changedHistory){lock_guard lock(feed.gate);feed.history=decisions;changedHistory=false;}
 }
 if(!incoming.on||!cfg.on)clearTransient();
 if(!incoming.traceCombat)erase_if(observations,[](const FollowUp& f){return f.body==0;});
 if(incoming.bodyMode!=cfg.bodyMode||incoming.bodyTrace!=cfg.bodyTrace||incoming.bodyScan!=cfg.bodyScan)
  changeDiagnostics(incoming.bodyMode);
 if(cfg.isolated!=incoming.isolated)watched.clear();
 if(cfg.scanSeconds!=incoming.scanSeconds)nextBody=0;
 tracePositions=incoming.tracePosition;
 activeBands.clear();cfg=std::move(incoming);
 if(rebuild){indexed=false;indexData();indexed=true;}
 note("DIAG world=%u bodyMode=%d trace=%d",epoch,cfg.bodyMode,cfg.bodyTrace);
 note("CONFIG rev=%u enabled=%d isolated=%d mode=%s thresholds=%d/%d electronic=%d sync=%d radius=%.2f",
      ++revision,cfg.on,cfg.isolated,cfg.dynamic?"dynamic":"fixed",cfg.mid,cfg.high,
      cfg.electronic,cfg.sync,cfg.bodyRadius);
 {lock_guard lock(feed.gate);feed.error.clear();feed.applied=make_shared<Config>(cfg);feed.revision=revision;feed.suspended=false;}
 configured=true;enabled=cfg.on&&playing.load();
}
#include "IAMenu.h"
#include "IAMcmBridge.h"
struct Job final:F4SE::ITaskDelegate {
 void Run() override {
  stage("config");tickStart=GetTickCount64();
  try{
   if(ready&&reloadConfig.exchange(false))readConfig();
   UInt64 t=GetTickCount64(),dt=lastReal?t-lastReal:0;lastReal=t;
   P pc=player(),procs=at<P>(base,0x58cee98),ui=at<P>(base,0x58d0898);
   if(playing&&enabled&&pc&&procs&&ui&&!at<Id>(ui,0x1e0)&&at<P>(pc,0xb8)&&at<P>(pc,0x300)){
    if(at<P>(procs)!=base+0x2d46830)throw runtime_error("unexpected ProcessLists vtable");
    bool stats=clockMs+dt>=nextStats;clockMs+=dt;
    auto start=PerfClock::now();
    tick(pc,procs);
    perf.finish(start,stats);
    if(stats&&cfg.tracePerf)note("GATE suppressed_xyz=%llu",frozen.exchange(0));
   }else{
    static UInt64 lastWait=0;
    if(cfg.tracePerf&&t-lastWait>10000){
     note("WAIT playing=%d enabled=%d pc=%d lists=%d ui=%d pause=%u",int(playing.load()),int(enabled.load()),!!pc,!!procs,!!ui,ui?at<Id>(ui,0x1e0):0);
     lastWait=t;
    }
   }
  }catch(const exception& e){enabled=false;configured=false;note("ERROR processing suspended: %s",e.what());lock_guard lock(feed.gate);feed.error=e.what();feed.suspended=true;}
  tickStart=0;queued=false;
 }
};
static UInt64 stamp(const char* name){
 WIN32_FILE_ATTRIBUTE_DATA a{};
 if(!GetFileAttributesExA(name,GetFileExInfoStandard,&a))return 0;
 return UInt64(a.ftLastWriteTime.dwHighDateTime)<<32|a.ftLastWriteTime.dwLowDateTime;
}
static DWORD WINAPI loop(void*){
 array<UInt64,4> last{};unsigned steps=0;
 for(;;){
  static UInt64 reported=0;
  UInt64 start=tickStart.load(),now=GetTickCount64();
  if(start&&now-start>=1500&&now-reported>=3000){
   reported=now;
   note("STALL job_ms=%llu phase=%s actor=%08X subject=%08X",now-start,phase.load(),observerId.load(),subjectId.load());
  }
  if(ready){
   if(steps++%10==0){
    array<UInt64,4> times={stamp(settings),stamp(rules),stamp(overrides),stamp(userRules)};
    if(last!=times){last=times;reloadConfig=true;}
   }
   if((reloadConfig||playing)&&!queued.exchange(true))tasks->AddTask(new Job);
  }
  flush();Sleep(200);
 }
}
static void message(F4SE::MessagingInterface::Message* m){
 using M=F4SE::MessagingInterface;
 note("MESSAGE type=%u",m->type);
 switch(m->type){
 case M::kGameDataReady:
  indexed=false;
  {lock_guard lock(feed.gate);feed.directory.reset();}
  if(!m->data){ready=false;enabled=false;playing=false;break;}
  if(!headNode)call<P>(0x1b41d40,&headNode,"Head");
  if(!bodyNode)call<P>(0x1b41d40,&bodyNode,"Spine2");
  reloadConfig=true;ready=true;break;
 case M::kPreLoadGame:playing=false;enabled=false;clearWorld();break;
 case M::kNewGame:clearWorld();playing=true;enabled=cfg.on&&configured.load();break;
 case M::kPostLoadGame:playing=m->data!=nullptr;enabled=playing&&configured&&cfg.on;break;
 }
}
using Ser=F4SE::SerializationInterface;
static void save(const Ser* s){
 for(auto& p:discovered){
  Id pairIds[]={p.first,p.second};
  if(!s->WriteRecord(0x59444f42,1,pairIds,sizeof pairIds)){note("ERROR saving body discovery");break;}
 }
 note("SAVE discovered=%zu",discovered.size());
}
static void load(const Ser* s){
 Id type,ver,len;
 while(s->GetNextRecordInfo(type,ver,len)){
  Id pairIds[2];
  if(type!=0x59444f42||len!=8||ver!=1){note("ERROR unexpected co-save record");continue;}
  if(s->ReadRecordData(pairIds,8)!=8){note("ERROR incomplete corpse record");continue;}
  auto a=s->ResolveFormID(pairIds[0]),b=s->ResolveFormID(pairIds[1]);
  if(!a||!b){
   note("ERROR unresolved corpse record");continue;
  }
  discovered.emplace(*a,*b);
 }
 note("LOAD discovered=%zu",discovered.size());
}
bool StartPlugin(){
 // Keep the append stream open, allowing live readers but no second writer.
 logFile=_fsopen("IsolatedAwareness-v14.log","a",_SH_DENYWR);
 if(!logFile){perror("IsolatedAwareness-v14.log");OutputDebugStringA("IsolatedAwareness: cannot open log");return false;}
 base=REX::FModule::GetExecutingModule().GetBaseAddress();
 note("=== IsolatedAwareness v15.6 build=26 pid=%lu runtime=%08X log=shared-read ===",GetCurrentProcessId(),F4SE::GetRuntimeVersion().pack());flush();
 try{
  const auto m=F4SE::GetMessagingInterface();
  tasks=F4SE::GetTaskInterface();
  const auto s=F4SE::GetSerializationInterface();
  if(!m||!tasks||!s)throw runtime_error("F4SE interfaces unavailable");
  registerMCM();
  if(!install()){
   lock_guard lock(feed.gate);feed.suspended=true;feed.error="Hook installation failed. See log.";
   flush();return true;
  }
  engine.seed((Id)GetTickCount64());
  if(!m->RegisterListener(message)){
   lock_guard lock(feed.gate);feed.suspended=true;feed.error="Message listener failed";
   note("ERROR cannot register listener; hooks inactive");flush();return true;
  }
  s->SetUniqueID(0x34314149);s->SetSaveCallback(save);s->SetLoadCallback(load);
  s->SetRevertCallback([](const Ser*){enabled=false;playing=false;clearWorld();});
  HANDLE worker=CreateThread(nullptr,0,loop,nullptr,0,nullptr);
  if(worker){CloseHandle(worker);note("LOADED build=26 listeners=ready worker=started");}
  else {
   // The three installed hooks must remain resident even if task scheduling fails.
   lock_guard lock(feed.gate);feed.suspended=true;
   feed.error=format("Worker failed, Win32={}",GetLastError());
   note("ERROR %s",feed.error.c_str());
  }
  flush();return true;
 }catch(const exception& e){note("ERROR plugin load %s",e.what());flush();return false;}
}
