#pragma once
// Pure value copies. The menu never dereferences a TESForm or a live actor.
struct Record {
 Id id=0;
 string key,edid,name;
 bool race=false,official=false,mapped=false;
 Group group=Civil;
 Kind kind=Human;
};
struct Directory {
 map<string,Record> facts,races;
 const Record* find(const string& key,bool race)const{
  auto& bank=race?races:facts;auto it=bank.find(folded(key));
  return it==bank.end()?nullptr:&it->second;
 }
};
#include "IAWildlife.h"
static int speciesMode(const Config& c,Kind kind,const Record* race){
 if(race&&!race->official)return c.unknownMode;
 if(race&&race->mapped){
  auto it=animals().find(folded(race->key));
  if(it!=animals().end()&&!it->second.category.empty()){
   auto key=find(wildKeys.begin(),wildKeys.end(),it->second.category);
   return c.wildlife.at(key-wildKeys.begin());
  }
 }
 if(race&&!race->mapped&&c.officialMode&&animals().contains(folded(race->key)))return c.officialMode-1;
 return ability(kind);
}
struct Decision {
 UInt64 event=0;
 Id sender=0,receiver=0;
 string fact,race,result;
 int fromBand=0,toBand=0,grade=0,chance=-1,roll=-1;
 float distance=0,reach=0,delay=0;
 bool wall=false;
 string channel="REPORT";
 UInt64 time=0;
 unsigned accepted=0,refused=0;
};
struct MenuFeed {
 mutex gate;
 shared_ptr<const Directory> directory;
 string error;
 int level=0;
 unsigned cancelled=0;
 Decision recent;
 deque<Decision> history;
 shared_ptr<const Config> applied;
 unsigned revision=0;
 bool suspended=false;
 double avgUs=0,peakUs=0;
 UInt64 pairs=0,rays=0;
};
static MenuFeed feed;
struct Patch {
 optional<float> delay,radius;
 optional<int> curve,mode;
 optional<bool> send,receive,relay,sound;
 explicit Patch(const Fields& m){
  Rule r;overlay(r,m);
  if(m.contains("DelaySeconds"))delay=r.delay;
  if(m.contains("RadiusMeters"))radius=r.radius;
  if(m.contains("Curve"))curve=r.curve;
  if(m.contains("Mode"))mode=r.mode;
  if(m.contains("Send"))send=r.send;
  if(m.contains("Receive"))receive=r.receive;
  if(m.contains("Relay"))relay=r.relay;
  if(m.contains("Sound"))sound=r.sound;
 }
 void merge(Rule& r)const{
  if(delay)r.delay=*delay;
  if(radius)r.radius=*radius;
  if(curve)r.curve=*curve;
  if(mode)r.mode=*mode;
  if(send)r.send=*send;
  if(receive)r.receive=*receive;
  if(relay)r.relay=*relay;
  if(sound)r.sound=*sound;
 }
};
struct RuleIndex {
 unordered_map<Id,Patch> wild,races,factions,legacy;
 unordered_map<UInt64,Patch> pairs;
 static UInt64 pairKey(Id f,Id r){return (UInt64(f)<<32)|r;}
 void compile(const Config& c,const Directory& d){
  *this={};
  for(auto& entry:c.library){
   if(field(entry.values,"Enabled","1")=="0")continue;
   auto k=splitKey(entry.key);auto f=d.find(k.fact,false),r=d.find(k.race,true);
   if((!k.fact.empty()&&!f)||(!k.race.empty()&&!r)){
    note("RULE inactive missing record [%s]",entry.key.c_str());continue;
   }
   if(k.type=="Pair")pairs.try_emplace(pairKey(f->id,r->id),entry.values);
   else if(r)races.try_emplace(r->id,entry.values);
   else (k.type=="Wild"?wild:factions).try_emplace(f->id,entry.values);
  }
  for(auto& e:c.custom)if(auto f=d.find(e.key,false))legacy.try_emplace(f->id,e.values);
 }
 void resolve(Rule& rule,Id faction,Id race,const vector<Id>& all)const{
  // For each layer, the primary faction wins. A specific secondary
  // membership can supply a missing layer without changing friendship.
  auto choose=[&](auto& table,auto key){
   auto it=table.find(key(faction));
   if(it==table.end()&&!table.empty())for(auto f:all){
    it=table.find(key(f));if(it!=table.end())break;
   }
   if(it!=table.end())it->second.merge(rule);
  };
  choose(wild,[](Id id){return id;});
  if(auto it=races.find(race);it!=races.end())it->second.merge(rule);
  choose(factions,[](Id id){return id;});
  choose(pairs,[&](Id id){return pairKey(id,race);});
  if(auto it=legacy.find(faction);it!=legacy.end())it->second.merge(rule);
 }
};
static RuleIndex policy;
