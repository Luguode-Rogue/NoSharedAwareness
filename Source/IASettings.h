#pragma once
#include <deque>
#include <format>
#include <optional>
#include <cctype>
#include <functional>
#include <filesystem>

// The settings file remains the owner's v14 MCM file. Rules authored in
// the browser have their own store and never rewrite a third party's INIs.
static constexpr auto settings="Data\\MCM\\Settings\\IsolatedAwareness.ini";
static constexpr auto overrides="Data\\F4SE\\Plugins\\IsolatedAwareness.Overrides.ini";
static constexpr auto rules="Data\\F4SE\\Plugins\\IsolatedAwareness.Rules.ini";
static constexpr auto userRules="Data\\MCM\\Settings\\IsolatedAwareness.UserRules.ini";
static const array<string,6> groups={"Civil","Raider","Militia","Mutant","Gunner","Elite"};
enum Group { Civil, Raider, Militia, Mutant, Gunner, Elite };
enum Kind { Human, Silent, Pack, Feral, Machine, Synth };
enum Ability { Quiet=0, Warning=1, Location=2 };
struct Rule {
 float delay=0,radius=0;
 int curve=0;
 bool send=true,receive=true,relay=true,sound=true;
 int mode=-1;  // -1 inherits from the record's communication kind.
 bool operator==(const Rule&)const=default;
};
using Fields=map<string,string>;
struct Section {
 string key;
 Fields values;
 bool operator==(const Section&)const=default;
};
using Ini=vector<Section>;
using Curve=vector<pair<int,int>>;
static constexpr array wildKeys={"iDogs","iMoleRats","iRadstags","iWolves","iFerals","iDeathclaws","iBears","iScorpions","iMirelurks"};
struct Config {
 array<int,wildKeys.size()> wildlife={Warning,Warning,Warning,Warning,Warning,Quiet,Quiet,Quiet,Quiet};
 float repeatSeconds=2,relayExtra=0,scanSeconds=.9f;
 float bodyDelay=-1,bodyRange=-1,machineRange=-1,synthRange=-1;
 int relayPercent=100,bodyAngle=180,officialMode=0;
 bool syncTrust=false,traceCombat=true,tracePerf=true,tracePosition=true;
 int bodyMode=0;
 bool bodyTrace=false,bodyScan=true;
 float bodyRadius=10;
 bool on=true,dynamic=false,sound=true,verbose=true;
 bool isolated=false,positions=true,warnings=true,relay=true;
 bool electronic=true,machineReports=true,synthReports=true,sync=true;
 float machineDelay=0,synthDelay=0,syncDelay=0,syncRadius=7;
 bool ownSyncRadius=false;
 int unknownMode=Location,wall=50;
 int accept[3]={100,50,0};
 int mid=20,high=40;
 Rule group[6]={{4,5,0},{3,5,0},{2,6,0},{2,6,2},{1,7,1},{.5f,7,1}};
 Curve curves[3];
 float time[3]={1,.75f,.5f},range[3]={1,1.25f,1.5f};
 Ini custom,library;
 bool operator==(const Config&)const=default;
};
static Config cfg;
static string trim(const string& v){
 auto i=v.find_first_not_of(" \t\r\n");
 return i==string::npos?"":v.substr(i,v.find_last_not_of(" \t\r\n")-i+1);
}
static string folded(string v){
 for(char& c:v)if(c>='A'&&c<='Z')c=char(c+32);
 return v;
}
static string decimalText(float x){return format("{}",x);}
static const Fields* lookup(const Ini& sections,const string& name){
 for(const auto& s:sections)if(!_stricmp(s.key.c_str(),name.c_str()))return &s.values;
 return nullptr;
}
static Fields& editSection(Ini& sections,const string& name){
 for(auto& s:sections)if(!_stricmp(s.key.c_str(),name.c_str()))return s.values;
 return sections.emplace_back(Section{name,{}}).values;
}
static string field(const Fields& m,const string& k,string def=""){
 auto i=m.find(k);return i==m.end()?def:i->second;
}
static string readFile(const string& path){
 ifstream f(path,ios::binary);
 if(!f)throw runtime_error("cannot open "+path);
 ostringstream bytes;bytes<<f.rdbuf();
 if(f.bad())throw runtime_error("cannot read "+path);
 return bytes.str();
}
static Ini decodeIni(const string& path,const string& bytes){
 istringstream f(bytes);Ini out;string s;int line=0;
 while(getline(f,s)){
  ++line;if(line==1&&s.starts_with("\xef\xbb\xbf"))s.erase(0,3);
  s=trim(s);
  if(s.empty()||s[0]==';'||s[0]=='#')continue;
  if(s[0]=='['&&s.find(']')!=string::npos){
   auto end=s.rfind(']');
   if(trim(s.substr(end+1)).empty()||trim(s.substr(end+1)).starts_with(";")){
    out.push_back({trim(s.substr(1,end-1)),{}});continue;
   }
  }
  size_t j=s.find('=');
  if(out.empty()||j==string::npos)throw runtime_error(path+" line "+to_string(line));
  auto& m=out.back().values;string key=trim(s.substr(0,j));
  if(key!="sFaction")s=s.substr(0,s.find(';',j+1));
  if(!m.emplace(key,trim(s.substr(j+1))).second)throw runtime_error(path+" duplicate "+key);
 }
 return out;
}
struct Files {
 string menu,base,custom,library;
 bool operator==(const Files&)const=default;
};
static Files sources(){
 Files files{readFile(settings),readFile(rules),readFile(overrides)};
 if(filesystem::exists(userRules))files.library=readFile(userRules);
 return files;
}
static float number(const string& v,float lo,float hi){
 char* end=nullptr;float x=strtof(v.c_str(),&end);
 if(end==v.c_str()||*end||!isfinite(x)||x<lo||x>hi)throw runtime_error("invalid number "+v);
 return x;
}
static int integer(const string& v,int lo,int hi){
 float x=number(v,float(lo),float(hi));
 if(int(x)!=x)throw runtime_error("expected integer "+v);
 return int(x);
}
static Curve parseCurve(const string& v){
 Curve a;istringstream input(v);string t;
 while(getline(input,t,',')){
  auto j=t.find(':');if(j==string::npos)throw runtime_error("expected threshold:level");
  int n=integer(trim(t.substr(0,j)),1,65535),lv=integer(trim(t.substr(j+1)),1,65535);
  if(!a.empty()&&(n<=a.back().first||lv<=a.back().second))throw runtime_error("curve not increasing");
  a.emplace_back(n,lv);
 }
 if(a.size()<3||v.ends_with(','))throw runtime_error("curve needs at least 3 complete rows");
 return a;
}
static string encodeCurve(const Curve& a){
 string out;
 for(auto [x,y]:a)out+=format("{}{}:{}",out.empty()?"":",",x,y);
 return out;
}
static void applyField(Rule& r,const string& k,const string& v,bool advanced=false){
 if(k=="RadiusMeters")r.radius=number(v,0,1000);
 else if(k=="DelaySeconds")r.delay=number(v,0,600);
 else if(k=="Curve")r.curve=integer(v,0,2);
 else if(advanced&&k=="Mode")r.mode=integer(v,0,2);
 else if(advanced&&k=="Send")r.send=integer(v,0,1)!=0;
 else if(advanced&&k=="Receive")r.receive=integer(v,0,1)!=0;
 else if(advanced&&k=="Relay")r.relay=integer(v,0,1)!=0;
 else if(advanced&&k=="Sound")r.sound=integer(v,0,1)!=0;
 else if(advanced&&k=="Enabled")integer(v,0,1);
 else throw runtime_error("unknown key "+k);
}
static void overlay(Rule& r,const Fields& values){
 for(auto& [k,v]:values)applyField(r,k,v,true);
}
static bool validKey(const string& k){
 auto bar=k.find('|');
 return bar!=string::npos&&bar>0&&bar+7==k.size()&&
  k.find_first_of("?\t\r\n")==string::npos&&
  all_of(k.begin()+bar+1,k.end(),[](unsigned char c){return isxdigit(c)!=0;});
}
struct RuleKey {
 string type,fact,race;
 string str()const{return type+":"+fact+(type=="Pair"?"?":"")+race;}
};
static RuleKey splitKey(const string& name){
 auto colon=name.find(':');RuleKey k{name.substr(0,colon)};
 string tail=name.substr(colon+1);auto split=tail.find('?');
 if(k.type=="Race")k.race=tail;
 else if(k.type=="Faction"||k.type=="Wild")k.fact=tail;
 else if(k.type=="Pair"&&split!=string::npos){k.fact=tail.substr(0,split);k.race=tail.substr(split+1);}
 else throw runtime_error("unknown rule type "+name);
 if((k.type!="Race"&&!validKey(k.fact))||
    ((k.type=="Race"||k.type=="Pair")&&!validKey(k.race)))throw runtime_error("invalid form key "+name);
 return k;
}
static Config parse(const Ini& menu,const Ini& library,const Ini& baseRules,const Ini& fileOverrides){
 Config c;string context;
 try{
  for(auto& sec:baseRules)for(auto& [k,v]:sec.values){
   context=string(rules)+" ["+sec.key+"] "+k;
   auto it=find(groups.begin(),groups.end(),sec.key);
   if(it!=groups.end())applyField(c.group[it-groups.begin()],k,v);
   else if(sec.key=="Curves")c.curves[integer(k,0,2)]=parseCurve(v);
   else if(sec.key=="Multipliers"){
    if(k!="Delay"&&k!="Radius")throw runtime_error(k);
    istringstream in(v);string t;
    for(int i=0;i<3;++i){
     if(!getline(in,t,','))throw runtime_error("missing multiplier");
     (k=="Delay"?c.time:c.range)[i]=number(trim(t),0,100);
    }
    if(getline(in,t,','))throw runtime_error("too many multipliers");
   }else throw runtime_error("unknown section");
  }
  for(auto& a:c.curves)if(a.size()<3)throw runtime_error("missing curve rows");
  c.custom=fileOverrides;
  for(const auto& s:c.custom)for(auto& [k,v]:s.values){
   context=string(overrides)+" ["+s.key+"] "+k;Rule r{};applyField(r,k,v);
  }
  for(auto& sec:menu){
   string prefix=string(settings)+" ["+sec.key+"] ";
   context=prefix;
   auto& m=sec.values;
   auto flag=[&](const string& k,bool& x){if(m.contains(k)){context=prefix+k;x=integer(m.at(k),0,1)!=0;}};
   auto whole=[&](const string& k,int& x,int lo,int hi){if(m.contains(k)){context=prefix+k;x=integer(m.at(k),lo,hi);}};
   auto real=[&](const string& k,float& x,float lo,float hi){if(m.contains(k)){context=prefix+k;x=number(m.at(k),lo,hi);}};
   if(!_stricmp(sec.key.c_str(),"Settings")){
    real("fRepeatSeconds",c.repeatSeconds,0,10);real("fRelayExtra",c.relayExtra,0,30);
    whole("iRelayPercent",c.relayPercent,0,200);
    real("fScanSeconds",c.scanSeconds,.2f,5);whole("iBodyAngle",c.bodyAngle,10,360);
    real("fBodyDelay",c.bodyDelay,-1,600);real("fBodyRange",c.bodyRange,-1,1000);
    real("fMachineRange",c.machineRange,-1,1000);real("fSynthRange",c.synthRange,-1,1000);
    flag("bSyncTrust",c.syncTrust);whole("iOfficialMode",c.officialMode,0,3);
    flag("bTraceCombat",c.traceCombat);flag("bTracePerf",c.tracePerf);flag("bTracePosition",c.tracePosition);
    flag("bEnabled",c.on);flag("bSound",c.sound);flag("bVerbose",c.verbose);
    flag("bBodyTrace",c.bodyTrace);flag("bBodyScan",c.bodyScan);flag("bDynamic",c.dynamic);
    flag("bIsolated",c.isolated);flag("bPositions",c.positions);flag("bWarnings",c.warnings);
    flag("bRelay",c.relay);flag("bElectronic",c.electronic);
    flag("bMachineReports",c.machineReports);flag("bSynthReports",c.synthReports);
    flag("bSync",c.sync);flag("bOwnSyncRadius",c.ownSyncRadius);
    whole("iMedium",c.mid,1,65535);whole("iHigh",c.high,2,65535);
    whole("iBodyMode",c.bodyMode,0,2);whole("iWallPercent",c.wall,0,100);
    whole("iUnknownMode",c.unknownMode,0,2);
    real("fBodyRadius",c.bodyRadius,1,50);real("fMachineDelay",c.machineDelay,0,10);
    real("fSynthDelay",c.synthDelay,0,10);real("fSyncDelay",c.syncDelay,0,10);
    real("fSyncRadius",c.syncRadius,0,30);
   }else if(sec.key=="Wildlife"){
    for(size_t i=0;i<wildKeys.size();++i)whole(wildKeys[i],c.wildlife[i],0,2);
   }else if(sec.key=="Groups"){
    for(size_t i=0;i<groups.size();++i){
     auto& r=c.group[i];auto& g=groups[i];
     real("f"+g+"DelaySeconds",r.delay,0,600);real("f"+g+"RadiusMeters",r.radius,0,1000);
     flag("b"+g+"Send",r.send);flag("b"+g+"Receive",r.receive);flag("b"+g+"Relay",r.relay);flag("b"+g+"Sound",r.sound);
     auto key="i"+g+"Curve";
     if(m.contains(key)){
      context=prefix+key;
      int choice=integer(m.at(key),-1,2);
      if(choice>=0)r.curve=choice;
     }
    }
   }else if(sec.key=="Tiers"){
    for(int i=0;i<3;++i){
     auto n=to_string(i);
     auto multiplier=[&](const string& key,float& dest){
      if(!m.contains(key))return;
      context=prefix+key;
      auto value=number(m.at(key),-1,100);
      if(value>=0)dest=value;
     };
     multiplier("fDelay"+n,c.time[i]);multiplier("fRadius"+n,c.range[i]);
     whole("iAccept"+n,c.accept[i],0,100);
     if(m.contains("sCurve"+n)){context=prefix+"sCurve"+n;c.curves[i]=parseCurve(m.at("sCurve"+n));}
    }
   }else if(sec.key.starts_with("Slot")&&field(m,"bUse")=="1"){
    if(!validKey(field(m,"sFaction")))throw runtime_error("expected plugin|local-id");
    Section slot{m.at("sFaction"),{{"RadiusMeters",field(m,"fRadius")},{"DelaySeconds",field(m,"fDelay")}}};
    Rule test;overlay(test,slot.values);c.custom.push_back(std::move(slot));
   }
  }
  context=settings;
  if(c.mid>=c.high)throw runtime_error(format("iMedium={} >= iHigh={}",c.mid,c.high));
  set<string> unique;
  for(const auto& entry:library){
   context=string(userRules)+" ["+entry.key+"]";
   splitKey(entry.key);
   if(!unique.insert(folded(entry.key)).second)throw runtime_error("duplicate rule");
   Rule test;overlay(test,entry.values);
  }
  c.library=library;
 }catch(const exception& e){throw runtime_error(context+": "+e.what());}
 return c;
}
static Config parse(const Files& f){
 return parse(decodeIni(settings,f.menu),decodeIni(userRules,f.library),decodeIni(rules,f.base),decodeIni(overrides,f.custom));
}
static pair<int,int> limitsFor(const Config& c,int pl,int curve){
 if(!c.dynamic)return {c.mid,c.high};
 auto& a=c.curves[curve];size_t i=1;
 while(i+2<a.size()&&a[i+1].first<=pl)++i;
 return {a[i].second,a[i+1].second};
}
static int tier(const Config& c,int lv,int pl,int curve){
 auto [m,h]=limitsFor(c,pl,curve);
 return lv>=h?2:lv>=m?1:0;
}
static int ability(Kind k){return k==Silent?Quiet:(k==Pack||k==Feral)?Warning:Location;}
static bool digital(Kind k){return k==Machine||k==Synth;}
static void scaleRule(const Config& c,Rule& r,Kind k,int band){
 r.radius*=c.range[band];
 r.delay=k==Machine?c.machineDelay:k==Synth?c.synthDelay:r.delay*c.time[band];
}
// Apply channel overrides after tier scaling. Machine sync keeps its own range.
static Rule channelRule(const Config& c,Rule r,Kind k,bool body,bool relay){
 if(k==Machine&&c.machineRange>=0)r.radius=c.machineRange;
 if(k==Synth&&c.synthRange>=0)r.radius=c.synthRange;
 if(body){
  if(c.bodyRange>=0)r.radius=c.bodyRange;
  if(c.bodyDelay>=0)r.delay=c.bodyDelay;
 }
 if(relay){r.radius*=c.relayPercent/100.f;r.delay+=c.relayExtra;}
 return r;
}
static int gradeFor(const Config& c,const Rule& r,Kind k,int grade,bool body,bool relay){
 if(c.isolated||!r.send||r.mode==Quiet)return 0;
 if(digital(k)&&(!c.electronic||!(k==Machine?c.machineReports:c.synthReports)))return 0;
 if(relay&&(!c.relay||!r.relay))return 0;
 if(grade==2&&(!c.positions||r.mode==Warning))grade=1;
 if(grade==1&&!body&&!c.warnings)return 0;
 return grade;
}
static int acceptance(const Config& c,int sender,int recipient){
 return c.accept[clamp(recipient-sender,0,2)];
}
static float reachFor(const Config& c,float radius,bool blocked){
 return blocked?radius*float(c.wall)/100.f:radius;
}
