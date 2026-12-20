#pragma once
#include <Scaleform/G/GFx_Value.h>
#include <Scaleform/G/GFx_Movie.h>
#include <Scaleform/G/GFx_FunctionHandler.h>

namespace ia::menu {
using Value=Scaleform::GFx::Value;
using Movie=Scaleform::GFx::Movie;
static void put(Value& obj,const char* name,const Value& value){
 if(!obj.IsObject()||!obj.SetMember(name,value))throw runtime_error(string("MCM SetMember ")+name);
}
static Value get(const Value& obj,const char* name){
 Value v;
 if(!obj.IsObject()||!obj.GetMember(name,&v))throw runtime_error(string("MCM GetMember ")+name);
 return v;
}
static Value element(const Value& array,unsigned i){
 Value v;
 if(!array.IsArray()||!array.GetElement(i,&v))throw runtime_error("MCM entry index "+to_string(i));
 return v;
}
static double numeric(const Value& v){
 if(v.IsInt())return v.GetInt();
 if(v.IsUInt())return v.GetUInt();
 if(v.IsNumber())return v.GetNumber();
 if(v.IsBoolean())return v.GetBoolean()?1:0;
 throw runtime_error("MCM expected number");
}
static string textOf(const Value& v){
 if(!v.IsString())throw runtime_error("MCM expected text");
 return v.GetString();
}
// Find the config panel by its owned entries, independently of mouse/keyboard
// selection. A button may be clicked while the left list is still active.
static bool findList(Value node,Value& result){
 if(!node.IsObject())return false;
 if(node.HasMember("configList_mc")){
  auto list=get(node,"configList_mc");
  if(list.IsObject()&&list.HasMember("entryList")){
   auto entries=get(list,"entryList");
   if(entries.IsArray()&&entries.GetArraySize()){
    auto first=element(entries,0);
    if(first.IsObject()&&first.HasMember("modName")&&textOf(get(first,"modName"))=="IsolatedAwareness"){
     result=list;return true;
    }
   }
  }
 }
 if(!node.HasMember("numChildren"))return false;
 auto n=unsigned(numeric(get(node,"numChildren")));
 for(unsigned i=0;i<n;++i){
  Value index(i),child;
  if(!node.Invoke("getChildAt",&child,&index,1))throw runtime_error("MCM display tree child "+to_string(i));
  if(findList(child,result))return true;
 }
 return false;
}
struct InlineRows {
 map<string,Value> items;
 Fields input;
 string panel;
 InlineRows(const Value& list,int lang){
  auto entries=get(list,"entryList");
  auto prefix=to_string(lang);
  for(unsigned i=0;i<entries.GetArraySize();i++){
   auto item=element(entries,i);
   if(!item.IsObject()||!item.HasMember("iaKey"))continue;
   auto key=textOf(get(item,"iaKey"));
   if(!key.starts_with(prefix))continue;
   key.erase(0,1);
   auto type=textOf(get(item,"type"));
   if(type=="section")panel=key;
   if(type=="textinput")input[key]=textOf(get(item,"valueString"));
   if(type=="stepper")input[key]=decimalText(float(numeric(get(item,"value"))));
   items.emplace(key,item);
  }
  if(panel!="wildlife"&&panel!="rules"&&panel!="curves"&&panel!="diagnostics")
   throw runtime_error("MCM editor page marker missing");
 }
 void update(Value& list,const Fields& changes){
  // A new render ID tells OptionsList to redraw the changed cells only.
  static unsigned render=65536;
  for(auto& [key,value]:changes){
   auto& item=items.at(key);
   auto type=textOf(get(item,"type"));
   if(type=="textinput")put(item,"valueString",value.c_str());
   else if(type=="stepper")put(item,"value",stoi(value));
   else put(item,"text",value.c_str());
   put(item,"ID",++render);
  }
  if(!list.Invoke("InvalidateData"))throw runtime_error("MCM InvalidateData");
 }
};
class MenuFunction final:public Scaleform::GFx::FunctionHandler {
public:
 void Call(const Params& p)override{
  // Native pages can be revisited with their entries intact. Never share a
  // selected target or a pending confirmation between different editors.
  static map<string,array<Session,3>> sessions;
  try{
   if(p.argCount!=2)throw runtime_error("MCM wrong argument count");
   int lang=int(numeric(p.args[0]));
   auto cmd=textOf(p.args[1]);
   Value root,list;
   if(!p.movie->GetVariable(&root,"root")||!findList(get(root,"stage"),list))
    throw runtime_error("IsolatedAwareness MCM panel not found");
   InlineRows rows(list,lang);
   if(!rows.items.contains(cmd))throw runtime_error("MCM action outside current page: "+cmd);
   auto& session=sessions[rows.panel].at(lang);
   auto& marker=rows.items.at(rows.panel);
   if(!marker.HasMember("iaSession")){
    session=Session{};session.lang=lang;put(marker,"iaSession",true);
   }
   Fields changes;
   try{
    changes=session.handle(cmd,rows.input);
   }catch(const exception& e){
    note("ERROR MCM %s: %s",cmd.c_str(),e.what());
    string key=cmd=="search"||cmd=="next"||cmd=="prev"?"count":
     cmd=="diagnose"||cmd=="reload"?"diag0":
     cmd.ends_with("Node")||cmd=="remove"||cmd=="insert"||cmd=="inherit"?"curveStatus":
     cmd.starts_with("pick")?"selected":cmd=="preview"?"result":"notice";
    changes[key]=string("ERROR   ")+e.what();
   }
   rows.update(list,changes);
  }catch(const exception& e){
   note("ERROR MCM interface %s",e.what());
   lock_guard lock(feed.gate);feed.error=e.what();
  }
 }
};
static bool bind(Movie* movie,Value* plugin){
 static MenuFunction action;
 Value fn;movie->CreateFunction(&fn,&action);
 if(!plugin->SetMember("Inline",fn)){
  note("ERROR MCM cannot register Inline");return false;
 }
 return true;
}
}
static void registerMCM(){
 auto sf=F4SE::GetScaleformInterface();
 if(!sf||!sf->Register("IsolatedAwareness",ia::menu::bind))
  throw runtime_error("cannot register F4SE Scaleform interface");
}
