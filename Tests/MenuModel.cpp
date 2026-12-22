// Offline model checks. No game, F4SE runtime, live INIs or save files.
// Run from the repository root after generating build/package.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;
using Id=unsigned;
using UInt64=unsigned long long;
static atomic_bool reloadConfig;
static void note(const char*,...){}
#include "../Source/IASettings.h"
struct Vec{float x,y,z;};
#include "../Source/IARouting.h"
#include "../Source/IADirectory.h"
#include "../Source/IAStore.h"
#include "../Source/IAMenu.h"
using namespace ia::menu;
static void check(bool condition,const char* message){
 if(!condition)throw runtime_error(message);
}
static string code(int i){return format("Test.esm|{:06X}",i);}
static void testDirectory(int n){
 auto d=make_shared<Directory>();
 for(int i=1;i<=n;i++){
  auto k=code(i);
  d->facts[folded(k)]={Id(i),k,"Fact"+to_string(i),"阵营"+to_string(i)};
 }
 string wolf="DLCCoast.esm|03D077";
 d->races[folded(wolf)]={0x103D077,wolf,"DLC03_MutatedWolfRace","Wolf",true,true,true,Civil,Pack};
 string rat="DLCNukaWorld.esm|00C606";
 d->races[folded(rat)]={0x200C606,rat,"DLC04_RadRatRace","Rat",true,true,false,Civil,Human};
 feed.directory=d;feed.level=30;
 Session s;
 Fields ui={{"level","45"},{"group","0"}};
 auto action=[&](string cmd){
  for(auto& [k,v]:s.handle(cmd,ui))ui[k]=v;
 };
 for(int lang=0;lang<3;lang++){
  s.lang=lang;if(!lang)action("fact");action("search");check(s.findItems().size()==size_t(n),"directory size");
 }
 if(n>10){
  for(int i=1;i<=10;++i)action("next");
  check(s.pageNo==10&&s.shown.size()==1,"last batch");
  action("prev");check(s.pageNo==9,"previous");
 }
 ui["query"]="阵营"+to_string(n);action("search");
 check(s.pageNo==0&&s.shown.size()==1,"name search");
 action("pick0");ui["DelaySeconds"]="2.25";action("preview");
 check(s.data.dirty(),"draft must change");action("cancel");
 check(!s.hasPreview&&!s.editor.empty(),"preview back retains draft");
 action("cancel");check(!s.editor.empty(),"first click protects changes");action("cancel");
 check(!s.data.dirty()&&s.editor.empty(),"cancel");
 action("fact");ui["query"]="阵营"+to_string(n);action("search");
 action("pick0");ui["DelaySeconds"]="2.25";action("save");
 bool blocked=false;
 try{action("search");}catch(const runtime_error&){blocked=true;}
 check(blocked,"editor must not search over selected rule");
 auto saved=lookup(s.data.library,"Faction:"+code(n));
 check(saved&&saved->at("DelaySeconds")=="2.25","wrong saved record");
 action("cancel");action("pair");ui["query"]="阵营"+to_string(n);action("search");action("pick0");
 check(s.browse==Session::ChooseRace&&ui.at("query").empty(),"inline pairing");
 ui["query"]=wolf;action("search");action("pick0");
 ui["Mode"]="1";action("save");
 Config c=s.data.preview();policy.compile(c,*d);
 Rule r=c.group[0];r.mode=Warning;
 policy.resolve(r,n,0x103D077,{});
 check(r.delay==2.25f&&r.mode==Quiet,"pair priority");
 // A native wildlife page has no custom-rule catalog or shared selection.
 Session wildlife;
 Fields wild={{"source","0"},{"record","0"},{"query",wolf}};
 wildlife.handle("animals",wild);
 wildlife.handle("search",wild);
 check(wildlife.shown.size()==1&&wildlife.shown.at(0).code=="Race:"+wolf,"wildlife search");
 wildlife.handle("cancel",wild);wildlife.handle("suggest",wild);wild["query"]=rat;
 wildlife.handle("search",wild);
 check(wildlife.browse==Session::Suggestions,"wildlife suggestions");
 check(wildlife.shown.size()==size_t(n==6),"wildlife excludes saved overrides");
 check(wildlife.editor.empty()&&s.editor=="Pair:"+code(n)+"?"+wolf,"independent page selections");
 action("cancel");action("suggest");ui["query"]=rat;action("search");
 if(n==6){
  action("pick0");check(ui.at("Mode")=="2","rat suggestion");action("save");
 }else{
  check(s.shown.empty(),"recommendation must respect custom rule");
  check(lookup(s.data.library,"Race:"+rat)->at("Mode")=="1","custom mode survived");
 }
 auto& slot=editSection(s.data.menu,"Slot1");slot["sFaction"]=code(1);slot["bUse"]="1";
 s.data.save();
 check(s.data.preview().custom.back().key==code(1),"legacy slot");
 for(int i=1;i<=n;++i)editSection(s.data.library,"Faction:"+code(i))["RadiusMeters"]=to_string(i);
 s.data.save();
 action("cancel");action("saved");ui["query"]="Faction:Test.esm";action("search");
 check(s.findItems().size()==size_t(n),"saved custom rule count");
 if(n>10){
  for(int i=1;i<=10;++i)action("next");
  check(s.pageNo==10,"saved rules last batch");
  auto last=s.shown.at(0);action("pick0");
  ui["RadiusMeters"]="99.75";action("save");action("manage");
  check(lookup(s.data.library,last.code)->at("RadiusMeters")=="99.75","saved last batch wrong entry");
  action("delete");check(lookup(s.data.library,last.code),"premature deletion");
  action("delete");check(!lookup(s.data.library,last.code),"confirmed deletion");
 }
 cout<<n<<" records: inline search, cancel, reload, pair, recommendation and legacy slot OK\n";
}
static void run(){
 auto package=filesystem::absolute("build/package");
 auto sandbox=filesystem::absolute("build/model")/to_string(GetCurrentProcessId());
 filesystem::create_directories(sandbox/"Data/MCM/Settings");
 filesystem::create_directories(sandbox/"Data/F4SE/Plugins");
 filesystem::current_path(sandbox);
 auto create=[&](string path,string bytes){ofstream f(path,ios::binary);f<<bytes;check(bool(f),"sample write");};
 create(settings,"; keep me\r\n[Settings]\r\nbEnabled=1\r\niMedium=20 ; note\r\niHigh=40\r\n[Slot1]\r\nsFaction=\r\nbUse=0\r\nfDelay=1\r\nfRadius=7\r\n");
 create(rules,readFile((package/"F4SE/Plugins/IsolatedAwareness.Rules.ini").string()));
 create(overrides,"; empty\n");
 auto c=parse(sources());Rule raider=c.group[Raider];raider.mode=Location;
 scaleRule(c,raider,Human,tier(c,45,30,raider.curve));
 check(raider.delay==1.5f&&raider.radius==7.5f&&reachFor(c,raider.radius,true)==3.75f,"45 raider");
 c.wall=0;check(reachFor(c,7,true)==0,"wall 0");c.wall=100;check(reachFor(c,7,true)==7,"wall 100");
 check(acceptance(c,0,0)==100&&acceptance(c,0,1)==50&&acceptance(c,0,2)==0,"trust");
 check(bodyResponse(c,10)==BodyResponse::Broadcast&&bodyResponse(c,10.01f)==BodyResponse::Ignore,"body boundary");
 c.bodyMode=1;check(bodyResponse(c,5)==BodyResponse::Observe,"observe");
 c.bodyMode=2;check(bodyResponse(c,5)==BodyResponse::Personal,"finder only");
 c.bodyMode=0;c.bodyScan=false;check(bodyResponse(c,0)==BodyResponse::Ignore,"body scan disabled");c.bodyScan=true;
 deque<NetworkSample> history;
 c.syncDelay=.5f;
 check(!samplePosition(c,history,100,5,{1,2,3},true),"sync sent too early");
 check(!samplePosition(c,history,599,5,{4,5,6},true),"sync deadline");
 auto sample=samplePosition(c,history,600,5,{7,8,9},true);
 check(sample&&sample->point.x==1&&sample->point.z==3,"delayed data leaked current position");
 check(!samplePosition(c,history,1300,5,{},false)&&history.empty(),"lost sight");
 c.sync=false;check(!samplePosition(c,history,1400,5,{},true),"sync disabled");c.sync=true;
 c.isolated=true;
 check(bodyResponse(c,5)==BodyResponse::Personal&&!syncEnabled(c),"isolation of body and network");
 for(auto k:{Human,Pack,Machine,Synth})for(bool body:{true,false})
  check(!gradeFor(c,raider,k,2,body,false),"no reports when isolated");
 c.isolated=false;c.electronic=false;
 check(!gradeFor(c,raider,Synth,2,false,false),"synth block");
 c.positions=false;check(gradeFor(c,raider,Human,2,false,false)==1,"danger downgrade");
 c.warnings=false;check(!gradeFor(c,raider,Human,2,false,false),"mute warning");
 check(gradeFor(c,raider,Human,1,true,false)==1,"independent body alert");
 testDirectory(6);testDirectory(101);
 Config channels;Rule baseRule{3,5};
 check(channelRule(channels,baseRule,Human,true,false)==baseRule,"body inheritance");
 channels.relayExtra=2;channels.relayPercent=50;
 auto relayed=channelRule(channels,baseRule,Human,false,true);
 check(relayed.delay==5&&relayed.radius==2.5f,"relay radius and extra delay");
 channels.machineRange=20;channels.synthRange=10;channels.bodyRange=8;channels.bodyDelay=1;
 check(channelRule(channels,baseRule,Machine,false,false).radius==20,"robot range");
 check(channelRule(channels,baseRule,Synth,false,false).radius==10,"synth range");
 auto bodyRule=channelRule(channels,baseRule,Machine,true,false);
 check(bodyRule.delay==1&&bodyRule.radius==8,"body overrides");
 Session s;s.data.open();
 editSection(s.data.menu,"Settings")["iMedium"]="25";s.data.save();
 check(readFile(settings).find("25 ; note")!=string::npos,"preserve comment");
 Fields ui={{"curveIndex","0"},{"node","1"}};
 ui=s.handle("loadNode",ui);ui["curveIndex"]="0";ui["template"]="2";
 auto wrong=ui;wrong["node"]="2";
 bool rejected=false;
 try{s.handle("setNode",wrong);}catch(const runtime_error&){rejected=true;}
 check(rejected,"node changed after read");
 s.handle("setNode",ui);
 check(s.data.preview().curves[0][0].second==2,"curve node");
 ui["node"]="2";s.handle("loadNode",ui);s.handle("inherit",ui);
 check(s.data.preview().curves[0][0].second==2,"reset requires confirmation");
 s.handle("inherit",ui);
 check(s.data.preview().curves[0][0].second==1,"reset entire curve from second node");
 editSection(s.data.menu,"Settings")["bIsolated"]="1";s.data.save();
 auto defaults=decodeIni(settings,readFile((package/"MCM/Config/IsolatedAwareness/settings.ini").string()));
 auto initial=parse(defaults,{},s.data.baseRules,{});
 check(initial.group[Mutant].curve==2&&initial.time[2]==.5f&&initial.range[2]==1.5f,"inherit defaults");
 check(parse(sources()).isolated,"isolation persisted");
 cout<<"tier, occlusion, trust, body, delayed sync, isolation, curve and INI checks OK\n";
}
int main(){
 try{run();return 0;}
 catch(const exception& e){cerr<<e.what()<<'\n';return 1;}
}
