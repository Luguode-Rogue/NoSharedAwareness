// Fallout 4 1.10.163, F4SE. All game object access runs in engine callbacks.
#include <F4SE/Impl/PCH.h>
#include <F4SE/API.h>
#include <F4SE/Interfaces.h>
#include <F4SE/Version.h>
#include "IAOffsets.h"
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
P player(){return at<P>(base,IA::shared.player);}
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
static const char* settings="Data\\MCM\\Settings\\IsolatedAwareness.ini";
static const char* overrides="Data\\F4SE\\Plugins\\IsolatedAwareness.Overrides.ini";
static const char* rules="Data\\F4SE\\Plugins\\IsolatedAwareness.Rules.ini";
static atomic_bool ready{},playing{},queued{},enabled{};
static const F4SE::TaskInterface* tasks;
static unsigned revision;
static Id epoch;
static P headNode,bodyNode;
enum Group { Civil, Raider, Militia, Mutant, Gunner, Elite };
enum Kind { Human, Silent, Pack, Feral, Machine, Synth };
struct Rule{float delay,radius;int curve;};
struct Config{
 int bodyMode=0;
 bool bodyTrace=false;
 bool on=true,dynamic=false,sound=true,verbose=true;
 int mid=20,high=40;
 Rule group[6]={{4,5,0},{3,5,0},{2,6,0},{2,6,2},{1,7,1},{.5,7,1}};
 vector<pair<int,int>> curves[3];
 float time[3]={1,.75f,.5f},range[3]={1,1.25f,1.5f};
 struct Override{string key;map<string,string> values;};
 vector<Override> custom;
};
static Config cfg;
using Ini=vector<Config::Override>;
string trim(string v){auto i=v.find_first_not_of(" \t\r\n");return i==string::npos?"":v.substr(i,v.find_last_not_of(" \t\r\n")-i+1);}
Ini readIni(string path){
 ifstream f(path);if(!f)throw runtime_error("cannot open "+path);
 Ini out;string s;int line=0;
 while(getline(f,s)){
  ++line;if(line==1&&s.substr(0,3)=="\xef\xbb\xbf")s.erase(0,3);
  s=trim(s.substr(0,s.find(';')));if(s.empty()||s[0]=='#')continue;
  if(s.front()=='['&&s.back()==']'){out.push_back({trim(s.substr(1,s.size()-2)),{}});continue;}
  size_t j=s.find('=');if(out.empty()||j==string::npos)throw runtime_error(path+" line "+to_string(line));
  auto& m=out.back().values;string key=trim(s.substr(0,j));
  if(!m.emplace(key,trim(s.substr(j+1))).second)throw runtime_error(path+" duplicate "+key);
 }
 return out;
}
float number(string v,float lo,float hi){
 char* end=nullptr;float x=strtof(v.c_str(),&end);
 if(end==v.c_str()||*end||!isfinite(x)||x<lo||x>hi)throw runtime_error("invalid number "+v);
 return x;
}
int integer(string v,int lo,int hi){
 float x=number(v,float(lo),float(hi));if(int(x)!=x)throw runtime_error("expected integer "+v);return int(x);
}
void apply(Rule& r,string k,string v){
 if(k=="RadiusMeters")r.radius=number(v,0,1000);
 else if(k=="DelaySeconds")r.delay=number(v,0,600);
 else if(k=="Curve")r.curve=integer(v,0,2);
 else throw runtime_error("unknown key "+k);
}
Config parse(){
 Config c;string context;
 try{
 context=settings;
 auto menu=readIni(settings);
 for(auto& sec:menu)if(!_stricmp(sec.key.c_str(),"Settings"))for(auto& [k,v]:sec.values){
  context=string(settings)+" "+k;
  if(k=="bEnabled")c.on=integer(v,0,1)!=0;
  if(k=="iBodyMode")c.bodyMode=integer(v,0,2);
  if(k=="bBodyTrace")c.bodyTrace=integer(v,0,1)!=0;
  if(k=="bDynamic")c.dynamic=integer(v,0,1)!=0;
  if(k=="bSound")c.sound=integer(v,0,1)!=0;
  if(k=="bVerbose")c.verbose=integer(v,0,1)!=0;
  if(k=="iMedium")c.mid=integer(v,1,65535);
  if(k=="iHigh")c.high=integer(v,1,65535);
 }
 if(c.mid>=c.high)throw runtime_error("iMedium must be below iHigh");
 const vector<string> groups={"Civil","Raider","Militia","Mutant","Gunner","Elite"};
 for(auto& sec:readIni(rules))for(auto& [k,v]:sec.values){
  context=string(rules)+" ["+sec.key+"] "+k;
  auto it=find(groups.begin(),groups.end(),sec.key);
  if(it!=groups.end())apply(c.group[it-groups.begin()],k,v);
  else if(sec.key=="Curves"){
   auto& a=c.curves[integer(k,0,2)];istringstream input(v);string t;
   while(getline(input,t,',')){
    auto j=t.find(':');if(j==string::npos)throw runtime_error("expected threshold:level");
    int n=integer(trim(t.substr(0,j)),1,65535),lv=integer(trim(t.substr(j+1)),1,65535);
    if(!a.empty()&&(n<=a.back().first||lv<=a.back().second))throw runtime_error("curve not increasing");
    a.emplace_back(n,lv);
   }
  }else if(sec.key=="Multipliers"){
   if(k!="Delay"&&k!="Radius")throw runtime_error(k);
   istringstream in(v);string t;
   for(int i=0;i<3;i++){if(!getline(in,t,','))throw runtime_error("missing multiplier");(k=="Delay"?c.time:c.range)[i]=number(trim(t),0,100);}
   if(getline(in,t,','))throw runtime_error("too many multipliers");
  }else throw runtime_error("unknown section");
 }
 for(auto& a:c.curves)if(a.size()<3)throw runtime_error("missing curve rows");
 context=overrides;c.custom=readIni(overrides);
 for(auto& sec:menu){
  context=string(settings)+" ["+sec.key+"]";
  auto& m=sec.values;
  if(sec.key=="Groups"){
   for(size_t i=0;i<groups.size();i++){
    auto& r=c.group[i];
    for(auto field:{"DelaySeconds","RadiusMeters"}){
     string name="f"+groups[i]+field;
     if(m.count(name))apply(r,field,m.at(name));
    }
   }
  }
  if(sec.key.rfind("Slot",0)==0&&m["bUse"]=="1"){
   if(m["sFaction"].find('|')==string::npos)throw runtime_error("expected plugin|local-id");
   c.custom.push_back({m["sFaction"],{{"RadiusMeters",m["fRadius"]},{"DelaySeconds",m["fDelay"]}}});
  }
 }
 for(auto& s:c.custom)for(auto& [k,v]:s.values){context=string(overrides)+" ["+s.key+"] "+k;Rule r{};apply(r,k,v);}
 }catch(const exception& e){throw runtime_error(context+": "+e.what());}
 return c;
}
int tier(int lv,int pl,int curve){
 int m=cfg.mid,h=cfg.high;
 if(cfg.dynamic){
  auto& a=cfg.curves[curve];size_t i=1;
  while(i+2<a.size()&&a[i+1].first<=pl)++i;
  m=a[i].second;h=a[i+1].second;
 }
 return lv>=h?2:lv>=m?1:0;
}
#include "IA14Catalog.h"
#include "IA14Events.h"
#include "IA14Hooks.h"

static atomic_bool reloadConfig{};
static atomic_bool configured{};
static UInt64 lastReal=0;
static bool sameCatalogRules(const Config& a,const Config& b){
 for(int i=0;i<6;++i){
  const auto& x=a.group[i];const auto& y=b.group[i];
  if(x.delay!=y.delay||x.radius!=y.radius||x.curve!=y.curve)return false;
 }
 if(a.custom.size()!=b.custom.size())return false;
 for(size_t i=0;i<a.custom.size();++i)
  if(a.custom[i].key!=b.custom[i].key||a.custom[i].values!=b.custom[i].values)return false;
 return true;
}
static bool indexed=false;
static void readConfig(){
 enabled=false;configured=false;
 auto incoming=parse();
 if(!incoming.on||!cfg.on)clearTransient();
 if(incoming.bodyMode!=cfg.bodyMode||incoming.bodyTrace!=cfg.bodyTrace)
  changeDiagnostics(incoming.bodyMode);
 bool rebuild=!indexed||!sameCatalogRules(cfg,incoming);
 activeBands.clear();cfg=std::move(incoming);
 if(rebuild){indexed=false;indexData();indexed=true;}
 note("DIAG world=%u bodyMode=%d trace=%d",epoch,cfg.bodyMode,cfg.bodyTrace);
 note("CONFIG rev=%u enabled=%d mode=%s thresholds=%d/%d sound=%d verbose=%d",++revision,cfg.on,
      cfg.dynamic?"dynamic":"fixed",cfg.mid,cfg.high,cfg.sound,cfg.verbose);
 configured=true;enabled=cfg.on&&playing.load();
}
struct Job final:F4SE::ITaskDelegate {
 void Run() override {
  stage("config");tickStart=GetTickCount64();
  try{
   if(ready&&reloadConfig.exchange(false))readConfig();
   UInt64 t=GetTickCount64(),dt=lastReal?t-lastReal:0;lastReal=t;
   P pc=player(),procs=at<P>(base,IA::shared.processLists),ui=at<P>(base,IA::shared.ui);
   if(playing&&enabled&&pc&&procs&&ui&&!at<Id>(ui,0x1e0)&&at<P>(pc,0xb8)&&at<P>(pc,0x300)){
    if(at<P>(procs)!=base+IA::OG::processVtable)throw runtime_error("unexpected ProcessLists vtable");
    bool stats=clockMs+dt>=nextStats;clockMs+=dt;
    auto start=PerfClock::now();
    tick(pc,procs);
    perf.finish(start,stats);
    if(stats)note("GATE suppressed_xyz=%llu",frozen.exchange(0));
   }else{
    static UInt64 lastWait=0;
    if(t-lastWait>10000){
     note("WAIT playing=%d enabled=%d pc=%d lists=%d ui=%d pause=%u",int(playing.load()),int(enabled.load()),!!pc,!!procs,!!ui,ui?at<Id>(ui,0x1e0):0);
     lastWait=t;
    }
   }
  }catch(const exception& e){enabled=false;configured=false;note("ERROR processing suspended: %s",e.what());}
  tickStart=0;queued=false;
 }
};
static UInt64 stamp(const char* name){
 WIN32_FILE_ATTRIBUTE_DATA a{};
 if(!GetFileAttributesExA(name,GetFileExInfoStandard,&a))return 0;
 return UInt64(a.ftLastWriteTime.dwHighDateTime)<<32|a.ftLastWriteTime.dwLowDateTime;
}
static DWORD WINAPI loop(void*){
 array<UInt64,3> last{};unsigned steps=0;
 for(;;){
  static UInt64 reported=0;
  UInt64 start=tickStart.load(),now=GetTickCount64();
  if(start&&now-start>=1500&&now-reported>=3000){
   reported=now;
   note("STALL job_ms=%llu phase=%s actor=%08X subject=%08X",now-start,phase.load(),observerId.load(),subjectId.load());
  }
  if(ready){
   if(steps++%10==0){
    array<UInt64,3> times={stamp(settings),stamp(rules),stamp(overrides)};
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
  if(!m->data){ready=false;enabled=false;playing=false;break;}
  if(!headNode)call<P>(IA::OG::internString,&headNode,"Head");
  if(!bodyNode)call<P>(IA::OG::internString,&bodyNode,"Spine2");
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
 const auto runtime=F4SE::GetRuntimeVersion();
 if(!base||!IA::supported(runtime)){
  note("ERROR no verified hook profile for runtime=%08X base=%llx",runtime.pack(),base);
  flush();return false;
 }
 IA::shared=IA::resolveShared(runtime);
 note("=== IsolatedAwareness v14.5 build=19 pid=%lu runtime=%08X log=shared-read ===",GetCurrentProcessId(),F4SE::GetRuntimeVersion().pack());flush();
 try{
  const auto m=F4SE::GetMessagingInterface();
  tasks=F4SE::GetTaskInterface();
  const auto s=F4SE::GetSerializationInterface();
  if(!m||!tasks||!s)throw runtime_error("F4SE interfaces unavailable");
  engine.seed((Id)GetTickCount64());
  if(!install()){flush();return false;}
 if(!m->RegisterListener(message)){
   note("ERROR cannot register listener; hooks inactive");flush();return true;
  }
  s->SetUniqueID(0x34314149);s->SetSaveCallback(save);s->SetLoadCallback(load);
  s->SetRevertCallback([](const Ser*){enabled=false;playing=false;clearWorld();});
  HANDLE worker=CreateThread(nullptr,0,loop,nullptr,0,nullptr);
  if(worker){CloseHandle(worker);note("LOADED build=19 listeners=ready worker=started");}
  else note("ERROR worker failed %lu",GetLastError());
  flush();return true;
 }catch(const exception& e){note("ERROR plugin load %s",e.what());flush();return false;}
}
