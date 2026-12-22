// TESDataHandler and TESActorBaseData layout for the original 1.10.163 runtime.
struct Faction {Id form;Rule rule;int priority;string key;};
static unordered_map<Id,Faction> catalog;
static unordered_map<Id,Kind> species;
static unordered_map<Id,int> raceModes;
static unordered_map<Id,string> owners;
static Id prefix(Id x){return x>>24==0xfe?x&0xfffff000:x&0xff000000;}
static string keyOf(Id x){
 auto it=owners.find(prefix(x));if(it==owners.end())return {};
 char b[16];sprintf_s(b,"|%06X",x-prefix(x));return it->second+b;
}
static void indexData(){
 P d=at<P>(base,0x58cf080);
 if(!d)throw runtime_error("TESDataHandler not ready");
 owners.clear();species.clear();catalog.clear();
 for(int offset:{0xfc0,0xfd8})for(P m:at<Array<P>>(d,offset)){
  if(!m)continue;
  Id idx=at<UInt8>(m,0x370);
  if(idx==255)continue;
  Id pre=idx==254?0xfe000000u|(Id(at<UInt16>(m,0x372))<<12):idx<<24;
  owners[pre]=(char*)(m+0x70);
 }
 map<Id,pair<Group,int>> known;
 auto bind=[&](const char* name,Group g,initializer_list<Id> ids,int rank=20){
  for(auto& [pre,file]:owners)if(!_stricmp(file.c_str(),name))for(auto n:ids)known[pre+n]={g,rank};
 };
 const char* fo="Fallout4.esm";
 bind(fo,Raider,{0x1cbed,0x13101d,0x48641});
 bind(fo,Militia,{0x83ad0,0x2fb84,0x2f65,0xe1acc,0x4f4a4,0x74794,0x68043});
 bind(fo,Mutant,{0x58305});
 bind(fo,Gunner,{0x58303,0x994f6});
 bind(fo,Elite,{0x5de41,0x5e558});bind(fo,Elite,{0x83b31},30);
 bind(fo,Civil,{0x77c6c,0x1c4030,0x58304,0x11ea70},80);
 bind("DLCRobot.esm",Elite,{0x8b5},10);bind("DLCRobot.esm",Raider,{0x4385},10);
 bind("DLCNukaWorld.esm",Raider,{0xf43a,0xf438},10);bind("DLCNukaWorld.esm",Militia,{0xf439},10);
 bind("DLCCoast.esm",Militia,{0x4462},10);bind("DLCCoast.esm",Raider,{0x2db4,0x2db5,0x2db6},10);
 bind("DLCCoast.esm",Civil,{0x463d,0x5c7e},30);
 auto races=[&](const char* file,Kind k,initializer_list<Id> ids){
  for(auto& [pre,n]:owners)if(!_stricmp(n.c_str(),file))for(auto a:ids)species[pre+a]=k;
 };
 races(fo,Silent,{0x4716c,0x29463,0x2456d,0x5fbb1,0x636ab,0x1db4a,0xa0f2f,0xd9804,0xe12a6,0x23ffc,0xb7f91,0x64c60,0xc9acf,0x2047e,0xd77e3});
 races(fo,Pack,{0x187af9,0x90c33,0x1d810,0x3578a,0x1d698,0x7ed1d});
 races(fo,Feral,{0x6b4ec,0xa96bf});
 races(fo,Machine,{0xdfb33,0xd8417,0xb28d3,0xb1f08,0xae0b7,0xa563a,0x359f4,0x108019,0x1a6d64});
 races(fo,Synth,{0xe8d09,0x10bd65,0x2261a4});
 races("DLCCoast.esm",Pack,{0x3d077});races("DLCCoast.esm",Silent,{0x3cf1e});
 races("DLCCoast.esm",Machine,{0x33e79,0x9591});races("DLCCoast.esm",Synth,{0x42ebb});
 races("DLCRobot.esm",Machine,{0x27b9,0x1129,0x4e05,0x3deb,0xd5fb});
 races("DLCNukaWorld.esm",Silent,{0xce5e,0xaafe,0x33169,0xd329,0x4cbce,0x3e562,0x3e565});
 races("DLCworkshop01.esm",Feral,{0xa54});races("DLCworkshop01.esm",Pack,{0xc82,0xc7f,0xc7d,0xc7c,0xa5d});
 races("DLCworkshop01.esm",Silent,{0xa64,0xa63,0xa62,0xa61,0xa5f,0xa5c,0xa56,0xc78});
 races("DLCworkshop01.esm",Machine,{0xc05,0xbf7});
 const char* official[]={"Fallout4.esm","DLCRobot.esm","DLCCoast.esm","DLCNukaWorld.esm","DLCworkshop01.esm","DLCworkshop02.esm","DLCworkshop03.esm"};
 auto directory=make_shared<Directory>();
 auto record=[&](P form,const string& key,bool race,bool vanilla,Group group){
  // TESRace and TESFaction both derive TESFullName at 0x20 (classic
  // CommonLibF4 layouts). Slot 08 is GetFullName, 3A is GetFormEditorID.
  auto ed=virt<const char*>(form,0x3a);
  auto full=virt<const char*>(form+0x20,8);
  auto x=id(form);auto it=species.find(x);
  Record rec{x,key,ed?ed:"",full?full:"",race,vanilla,it!=species.end(),group,
             it==species.end()?Human:it->second};
  (race?directory->races:directory->facts).emplace(folded(key),std::move(rec));
 };
 // TESDataHandler::formArrays, ENUM_FORM_ID::kRACE = 0x11 (1.10.163).
 raceModes.clear();
 auto& raceForms=at<Array<P>>(d,0x68+17*24);
 if(!raceForms.count||!raceForms.entries)throw runtime_error("empty RACE array");
 for(auto form:raceForms){
  if(!form)continue;
  if(at<UInt8>(form,0x1a)!=17)throw runtime_error("RACE array layout mismatch");
  auto x=id(form);auto key=keyOf(x);
  if(key.empty()){note("ERROR unresolved RACE %08X",x);continue;}
  bool vanilla=false;
  for(auto n:official)if(!_stricmp(owners.at(prefix(x)).c_str(),n))vanilla=true;
  record(form,key,true,vanilla,Civil);
  auto& race=directory->races.at(folded(key));
  raceModes.emplace(x,speciesMode(cfg,race.kind,&race));
 }
 map<string,string> output;set<string> used;
 auto& facts=at<Array<P>>(d,0x68+14*24);
 if(!facts.count||!facts.entries)throw runtime_error("empty FACT array");
 for(P f:facts){
  if(!f)continue;
  if(at<UInt8>(f,0x1a)!=14)throw runtime_error("FACT array layout mismatch");
  Id x=id(f);string key=keyOf(x);if(key.empty()){note("ERROR unresolved FACT %08X",x);continue;}
  bool vanilla=false;for(auto n:official)if(!_stricmp(owners.at(prefix(x)).c_str(),n))vanilla=true;
  auto it=known.find(x);int priority=vanilla?100:50;
  Group group=vanilla?Civil:Gunner;
  if(it!=known.end()){group=it->second.first;priority=it->second.second;}
  record(f,key,false,vanilla,group);
  Rule r=cfg.group[group];
  bool selected=false;
  for(int j=0;j<int(cfg.custom.size());j++){
   auto& sec=cfg.custom[j];if(_stricmp(sec.key.c_str(),key.c_str()))continue;
   used.insert(sec.key);
   if(selected){note("OVERRIDE shadowed key=%s index=%d",key.c_str(),j);continue;}
   selected=true;
   for(auto& [k,v]:sec.values)applyField(r,k,v);
   priority=j-int(cfg.custom.size());
  }
  catalog.emplace(x,Faction{x,r,priority,key});
  const auto& rec=directory->facts.at(folded(key));
  char row[1024];snprintf(row,sizeof row,"[%s] %s %s delay=%.3g radius=%.3g curve=%d %s\n",key.c_str(),rec.edid.c_str(),rec.name.c_str(),r.delay,r.radius,r.curve,priority<0?"custom":vanilla?"base":"Gunner");
  output[key]=row;
 }
 for(auto& sec:cfg.custom)if(!used.count(sec.key))note("ERROR unmatched override [%s]",sec.key.c_str());
 ofstream out("IsolatedAwareness.Factions.txt");
 for(auto& [key,row]:output)out<<row;
 out.close();if(!out)note("ERROR writing faction directory");
 policy.compile(cfg,*directory);
 note("DIRECTORY races=%zu rules=%zu",directory->races.size(),cfg.library.size());
 {lock_guard lock(feed.gate);feed.directory=std::move(directory);}
 note("CATALOG plugins=%zu factions=%zu overrides=%zu",owners.size(),catalog.size(),used.size());
}
struct Rank{P faction;signed char rank;char pad[7];};
struct Person{
 P ref;Id who,race,faction=0;Kind kind=Human;int lv,band;Rule rule;bool dead,enemy=false,seen=false;
 vector<Id> memberships,allFactions;
 Person(P a):ref(a),who(id(a)),race(0),lv(0),band(0),rule{},dead(virt<bool>(a,0xc0,true)){}
 void readFactions(){
  P a=ref;
  P ext=at<P>(a,0x100);P changes=ext?call<P>(0x96db0,ext):0;
  auto& baseRanks=at<Array<Rank>>(at<P>(a,0xe0),0xb8);
  const Faction* best=nullptr;
  auto consider=[&](const Rank& v){
   if(!v.faction||v.rank<0)return;
   auto it=catalog.find(id(v.faction));if(it==catalog.end())return;
   auto& f=it->second;
   allFactions.push_back(f.form);
   if(f.priority<100)memberships.push_back(f.form);
   if(!best||f.priority<best->priority)best=&f;
  };
  for(auto& v:baseRanks){
   int rank;if(changes&&call<bool>(0xbd6e0,changes,v.faction,&rank))continue;
   consider(v);
  }
  if(changes)for(auto& v:at<Array<Rank>>(changes,0x20))consider(v);
  if(best){faction=best->form;rule=best->rule;}
  else rule=cfg.group[Civil];
  if(memberships.empty()&&faction)memberships.push_back(faction);
 }
 void classify(int pl){
  readFactions();
  race=id(at<P>(ref,0x418));
  lv=call<UInt16>(0xd79e90,ref);
  auto ri=species.find(race);if(ri!=species.end())kind=ri->second;
  auto mode=raceModes.find(race);
  rule.mode=mode==raceModes.end()?ability(kind):mode->second;
  if(kind==Silent)rule.sound=false;
  policy.resolve(rule,faction,race,allFactions);
  band=tier(cfg,lv,pl,rule.curve);
  scaleRule(cfg,rule,kind,band);
 }
 bool electronic()const{return kind==Machine||kind==Synth;}
};
bool sameSpace(P a,P b){
 P c=at<P>(a,0xb8),d=at<P>(b,0xb8);
 if(!c||!d)return false;
 if(c==d)return true;
 P w=at<P>(c,0xc8);return w&&w==at<P>(d,0xc8);
}
bool friends(const Person& a,const Person& b){
 for(Id x:a.memberships)if(find(b.memberships.begin(),b.memberships.end(),x)!=b.memberships.end())
  return !call<bool>(0xd91080,a.ref,b.ref)&&!call<bool>(0xd91080,b.ref,a.ref);
 return false;
}
