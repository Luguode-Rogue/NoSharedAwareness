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
#include "IAMenuLanguage.h"
struct InlineRows {
 map<string,Value> items;
 Fields input;
 string panel;
 InlineRows(const Value& list){
  auto entries=get(list,"entryList");
  for(unsigned i=0;i<entries.GetArraySize();i++){
   auto item=element(entries,i);
   if(!item.IsObject()||!item.HasMember("iaKey"))continue;
   auto key=textOf(get(item,"iaKey"));
   auto type=textOf(get(item,"type"));
   if(type=="section")panel=key;
   if(type=="textinput")input[key]=textOf(get(item,"valueString"));
   if(type=="stepper")input[key]=decimalText(float(numeric(get(item,"value"))));
   items.emplace(key,item);
  }
  if(panel!="general"&&panel!="teams"&&panel!="wildlife"&&panel!="rules"&&panel!="curves"&&panel!="diagnostics"&&panel!="slots")
   throw runtime_error("MCM editor page marker missing");
 }
 void update(Value& list,const Fields& changes,const Session& session){
  // A new render ID tells OptionsList to redraw the changed cells only.
  static unsigned render=65536;
  for(auto& [key,value]:changes){
   auto& item=items.at(key);
   auto type=textOf(get(item,"type"));
   if(type=="textinput")put(item,"valueString",value.c_str());
   else if(type=="stepper")put(item,"value",stoi(value));
   else put(item,"text",value.c_str());
   if(key.starts_with("pick"))put(item,"filterFlag",stoi(key.substr(4))<int(session.shown.size())?1:2);
   put(item,"ID",++render);
  }
  if(panel=="teams"){
   auto entries=get(list,"entryList");
   for(unsigned i=0;i<entries.GetArraySize();++i){
    auto row=element(entries,i);
    if(!row.IsObject())continue;
    if(row.HasMember("iaHome"))put(row,"filterFlag",session.teamPage.empty()?1:2);
    if(row.HasMember("iaShow")){
     auto key=textOf(get(row,"iaShow"));
     put(row,"filterFlag",(key=="back"?!session.teamPage.empty():key==session.teamPage)?1:2);
    }
   }
  }
  if(panel=="general")put(items.at("activeMode"),"filterFlag",1);
  if(panel=="diagnostics"){
   for(auto& [key,row]:items)if(row.HasMember("iaShow")){
    auto group=textOf(get(row,"iaShow"));
    bool visible=group=="history"?textOf(get(items.at("history0"),"text"))!="—":
     group=="groups"?textOf(get(items.at("group0"),"text"))!="—":textOf(get(row,"text"))!="—";
    put(row,"filterFlag",visible?1:2);
   }
  }
  if(panel=="wildlife"||panel=="rules"){
   auto entries=get(list,"entryList");
   bool selected=!session.editor.empty()||!session.externalKey.empty();
   bool editing=!session.editor.empty()&&!session.managing&&!session.finding;
   bool find=session.finding&&session.targetKey.empty();
   bool home=!session.finding&&!selected;
   map<string,bool> show={
    {"back",!home},{"find",find},{"context",session.finding},
    {"animals",find&&session.browse==Session::Animals&&session.transfer.empty()},
    {"members",find&&session.browse==Session::Members},
    {"paging",find&&session.paging},{"selected",selected&&!session.finding},
    {"edit",editing&&!session.hasPreview},{"saved",editing&&!session.hasPreview&&lookup(session.data.priorLibrary,session.editor)},
    {"example",editing&&!session.hasPreview&&splitKey(session.editor).type=="Race"},
    {"preview",editing&&session.hasPreview},{"manage",session.managing},
    {"target",!session.targetKey.empty()},
    {"notice",textOf(get(items.at("notice"),"text"))!="—"}
   };
   for(unsigned i=0;i<entries.GetArraySize();++i){
    auto row=element(entries,i);
    if(!row.IsObject()||(!row.HasMember("iaShow")&&!row.HasMember("iaHome")))continue;
    bool visible=row.HasMember("iaHome")?home:show.at(textOf(get(row,"iaShow")));
    put(row,"filterFlag",visible?1:2);
   }
  }
  if(!list.Invoke("InvalidateData"))throw runtime_error("MCM InvalidateData");
 }
};
class MenuFunction final:public Scaleform::GFx::FunctionHandler {
public:
 void Call(const Params& p)override{
  // Native pages can be revisited with their entries intact. Never share a
  // selected target or a pending confirmation between different editors.

  try{
   if(p.argCount!=2)throw runtime_error("MCM wrong argument count");
   int lang=int(numeric(p.args[0]));
   auto cmd=textOf(p.args[1]);
   Value root,list;
   if(!p.movie->GetVariable(&root,"root")||!findList(get(root,"stage"),list))
    throw runtime_error("IsolatedAwareness MCM panel not found");
   if(cmd=="language"){
    auto button=element(get(list,"entryList"),0);
    if(lang<0||lang>2||numeric(get(button,"iaLanguage"))!=lang)
     throw runtime_error("Wrong language page");
    Value left;
    if(!findNavigation(get(root,"stage"),left)||!translateMenu(left,lang))
     throw runtime_error("MCM language navigation not found");
    auto& selected=language();
    auto entries=get(left,"entryList");
    put(entries,"iaLocalized",true);
    try{
     replaceFile(languagePath,"[Display]\niLanguage="+to_string(lang)+"\n");
    }catch(const exception&){
     selected=lang;
     put(button,"text",lang==0?"语言未保存，请重试":lang==1?"Language not saved. Retry":"Язык не сохранён. Повторите");
     if(!list.Invoke("InvalidateData"))note("ERROR language error display");
     throw;
    }
    selected=lang;
    put(button,"text",lang==0?"已选择简体中文":lang==1?"English selected":"Выбран русский");
    if(!list.Invoke("InvalidateData"))throw runtime_error("Language status refresh failed");
    note("MCM language=%d pages=10",lang);
    return;
   }
   lang=language();
   InlineRows rows(list);
   if(!rows.items.contains(cmd))throw runtime_error("MCM action outside current page: "+cmd);
   auto& session=sessions[rows.panel];
   auto& marker=rows.items.at(rows.panel);
   if(!marker.HasMember("iaSession")){
    session=Session{};session.lang=lang;put(marker,"iaSession",true);
   }
   session.lang=lang;
   Fields changes;
   try{
    changes=session.handle(cmd,rows.input);session.lastError={};
   }catch(const exception& e){
    note("ERROR MCM %s: %s",cmd.c_str(),e.what());
    string key=cmd=="active"?"activeMode":cmd=="search"||cmd=="next"||cmd=="prev"?"count":
     cmd=="diagnose"||cmd=="reload"||cmd=="summary"?"diag1":
     cmd.ends_with("Limits")?"limitStatus":cmd.ends_with("Slot")?"slotStatus":
     cmd.ends_with("Node")||cmd=="remove"||cmd=="insert"||cmd=="inherit"?"curveStatus":
     cmd.starts_with("pick")?"count":"notice";
    if(!session.transfer.empty()&&session.targetKey.empty())changes["target"]="—";
    changes[key]=string("ERROR   ")+e.what();session.lastError={key,changes.at(key)};
   }
   if(rows.panel=="rules"||rows.panel=="wildlife"){
    session.captions(changes);
    if(session.lastError.first=="count")changes["count"]=session.lastError.second;
   }
   rows.update(list,changes,session);
  }catch(const exception& e){
   note("ERROR MCM interface %s",e.what());
   lock_guard lock(feed.gate);feed.error=e.what();
  }
 }
};
static bool bind(Movie* movie,Value* plugin){
 try{watchLanguage(movie);}catch(const exception& e){languageError(e);return false;}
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
