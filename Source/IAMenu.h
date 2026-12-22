#pragma once
// Only the advanced inline actions need native state. Never retain GFx objects.
namespace ia::menu {
struct Session {
 enum Search {Animals,NewFact,NewRace,Saved,Legacy,ChooseFact,ChooseRace,Suggestions,Members};
 Draft data;
 shared_ptr<const Directory> dir;
 int lang=0,playerLevel=1,pageNo=0,filter=0,typeFilter=0,group=0;
 Search browse=Animals;
 string teamPage,query,editor,comboFact,transfer,confirm;
 Fields baseline;
 pair<string,string> lastError;
 array<Fields,3> previews;
 bool hasPreview=false,hasDiagnosis=false;
 string librarySnapshot,targetKey,loadedCurve,loadedWholeCurve,loadedLimits,loadedSlot,externalKey,externalFields;
 int historyIndex=0;
 bool suggested=false;
 string transferPrompt()const{
  if(targetKey.empty())return L("请选择同类目标，尚未写入","Choose target, nothing written","Выберите цель, записи пока нет");
  return (transfer=="move"?L("确认后移除原规则","Confirm removes original","Подтверждение удалит исходное"):
    L("确认后保留原规则","Confirm keeps original","Исходное сохранится"));
 }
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
  if(cmd.starts_with("team")){
   teamPage=cmd=="teamsBack"?"":cmd;return out;
  }
  if(cmd=="active"){
   lock_guard lock(feed.gate);
   out["activeMode"]=feed.suspended?L("已暂停，详见诊断","Suspended. See diagnostics.","Остановлено. См. диагностику."):
    feed.applied?state(*feed.applied):L("尚未加载","Not loaded","Не загружено");
   return out;
  }
  auto previous=exchange(confirm,string{});
  {lock_guard lock(feed.gate);dir=feed.directory;playerLevel=max(1,feed.level);}

  if(cmd=="reload"||cmd=="diagnose"||cmd=="summary"){
   if(cmd=="diagnose"||cmd=="summary")historyIndex=integer(field(input,"eventIndex","0"),0,9);
   diagnostics(out,cmd=="reload");hasDiagnosis=true;return out;
  }
  if(cmd=="cancel"){
   editRule(cmd,input,out,previous);
   return out;
  }
  data.open();
  if(cmd=="loadLimits"||cmd=="saveLimits"||cmd=="loadSlot"||cmd=="saveSlot"){
   editSettings(cmd,input,out);
  }else if(cmd=="loadNode"||cmd=="setNode"||cmd=="insert"||cmd=="remove"||cmd=="inherit"){
   editCurve(cmd,input,out,previous);
  }else{
   if(!dir)throw runtime_error(L("请先载入存档。","Load a game first.","Загрузите игру."));
   static const map<string,Search> modesByAction={{"fact",NewFact},{"race",NewRace},{"pair",ChooseFact},{"members",Members},{"external",Legacy},{"saved",Saved},{"animals",Animals},{"suggest",Suggestions}};
   if(auto it=modesByAction.find(cmd);it!=modesByAction.end()){
    if(!editor.empty()||finding)throw runtime_error(L("请先返回","Go back first","Сначала вернитесь"));
    clearSelection(out);beginFind(it->second,out);
    if(browse==Saved||browse==Suggestions||browse==Legacy){
     Fields initial=input;initial["source"]="0";initial["query"]="";initial["record"]="0";
     search(initial,"search",out);
    }
   }
   else if(cmd=="search"||cmd=="next"||cmd=="prev")search(input,cmd,out);
   else if(cmd.starts_with("pick"))pick(integer(cmd.substr(4),0,9),input,out);
   else editRule(cmd,input,out,previous);
   if(out.contains("selected"))hasPreview=false;
   if(!out.contains("notice"))out["notice"]="—";
   if(!transfer.empty()&&targetKey.empty()){out["target"]="—";out["notice"]=transferPrompt();}
   if(cmd=="preview"){
    auto view=*this;
    for(int i=0;i<3;++i){
     view.lang=i;
     view.preview(input,previews[i]);
    }
    hasPreview=true;
    out["notice"]=L("仅为估算。点返回继续编辑，未写入。","Estimate only. Back to edit. Not saved.","Расчёт без записи. Назад к правке.");
   }
  }
  return out;
 }
};
}
