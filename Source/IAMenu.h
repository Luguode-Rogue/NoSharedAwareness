#pragma once
// Only the advanced inline actions need native state. Never retain GFx objects.
namespace ia::menu {
struct Session {
 enum Search {Animals,NewFact,NewRace,Saved,Legacy,ChooseFact,ChooseRace,Suggestions,Members};
 Draft data;
 shared_ptr<const Directory> dir;
 int lang=0,playerLevel=1,pageNo=0,filter=0,typeFilter=0,group=0;
 Search browse=Animals;
 string query,editor,comboFact,transfer,confirm;
 Fields baseline;
 string librarySnapshot;
 string L(const char* zh,const char* en,const char* ru)const{return lang==0?zh:lang==1?en:ru;}
 string inherited()const{return L("继承","Inherit","Наслед.");}
 string onOff(bool on)const{return on?L("开","On","Вкл."):L("关","Off","Выкл.");}
 string groupName(int n)const{
  const array labels={L("居民","Civilians","Жители"),L("掠夺者","Raiders","Рейдеры"),
   L("义勇军及地方守卫","Minutemen and guards","Минитмены и охрана"),
   L("超级变种人","Super mutants","Супермутанты"),L("枪手、铁路与第三方","Gunners, Railroad, mods","Стрелки, Подземка, моды"),
   L("兄弟会及学院","Brotherhood and Institute","Братство и Институт")};
  return labels.at(n);
 }
 vector<string> modes()const{
  return {L("不发送","Silent","Молчать"),L("仅危险","Danger","Опасность"),L("最后位置","Last sighting","Позиция")};
 }
 string state(const Config& c)const{
  return !c.on?L("原版共享","Vanilla sharing","Как в игре"):c.isolated?
   L("完全隔离","Full isolation","Полная изоляция"):L("有限传播","Limited sharing","Ограниченный обмен");
 }

 #include "IABrowser.h"
 #include "IARuleEditor.h"
 #include "IAMenuPages.h"
 Fields handle(const string& cmd,const Fields& input){
  Fields out;
  auto previous=exchange(confirm,string{});
  {lock_guard lock(feed.gate);dir=feed.directory;playerLevel=max(1,feed.level);}
  data.open();
  if(cmd=="reload"||cmd=="diagnose"){
   diagnostics(out,cmd=="reload");
  }else if(cmd=="loadNode"||cmd=="setNode"||cmd=="insert"||cmd=="remove"||cmd=="inherit"){
   editCurve(cmd,input,out,previous);
  }else{
   if(!dir)throw runtime_error(L("请先载入存档。","Load a game first.","Загрузите игру."));
   if(cmd=="search"||cmd=="next"||cmd=="prev")search(input,cmd,out);
   else if(cmd.starts_with("pick"))pick(integer(cmd.substr(4),0,9),input,out);
   else editRule(cmd,input,out,previous);
  }
  return out;
 }
};
}
