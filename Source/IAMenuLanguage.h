// Included inside ia::menu. MCM 1.39 decodeJSON creates one HelpList row
// per page. Its dataobj is the same array assigned to configList_mc.
static map<string,Session> sessions;
static constexpr auto languagePath="Data\\MCM\\Settings\\IsolatedAwareness.Language.ini";
static int& language(){
 static int value=[]{
  if(filesystem::exists(languagePath)){
   auto ini=decodeIni(languagePath,readFile(languagePath));
   auto display=lookup(ini,"Display");
   if(!display)throw runtime_error("Missing Display section in language INI");
   return integer(display->at("iLanguage"),0,2);
  }
  if(!filesystem::exists(settings))return 0;
  auto ini=decodeIni(settings,readFile(settings));
  auto display=lookup(ini,"Display");
  if(!display)return 0;
  if(field(*display,"bChinese","0")=="1")return 0;
  if(field(*display,"bEnglish","0")=="1")return 1;
  return field(*display,"bRussian","0")=="1"?2:0;
 }();
 return value;
}
static bool findNavigation(Value node,Value& list){
 if(!node.IsObject())return false;
 if(node.HasMember("HelpPanel_mc")&&node.HasMember("configPanel_mc")){
  auto panel=get(node,"HelpPanel_mc");
  if(panel.IsObject()&&panel.HasMember("HelpList_mc")){
   list=get(panel,"HelpList_mc");
   return list.IsObject()&&list.HasMember("entryList");
  }
 }
 if(!node.HasMember("numChildren"))return false;
 auto count=unsigned(numeric(get(node,"numChildren")));
 for(unsigned i=0;i<count;++i){
  Value index(i),child;
  if(!node.Invoke("getChildAt",&child,&index,1))throw runtime_error("MCM navigation child");
  if(findNavigation(child,list))return true;
 }
 return false;
}
static void translatePage(Value& rows,int lang){
 auto marker=element(rows,0);
 Fields dynamic;
 if(marker.HasMember("iaSession")){
  auto& session=sessions.at(textOf(get(marker,"iaKey")));
  session.lang=lang;
  int n=0;
  for(auto& hit:session.shown){
   hit.label=hit.translated.at(lang);
   dynamic["pick"+to_string(n++)]=hit.label;
  }
  if(!session.editor.empty()){
   auto view=session;
   Fields description;
   view.selectRule(view.editor,{},description);
   for(auto key:{"selected","detail","status"})dynamic[key]=description.at(key);
   if(session.hasPreview)for(auto& [k,v]:session.previews.at(lang))dynamic[k]=v;
  }
  if(session.suggested&&!session.hasPreview)dynamic["status"]=session.L("建议值，保存后生效","Suggested, save to apply","Рекомендация, сохраните");
  if(!session.externalKey.empty()){
   dynamic["selected"]=session.externalKey;dynamic["detail"]="Overrides.ini";dynamic["status"]=session.externalFields;
  }
  if(textOf(get(marker,"iaKey"))=="general")dynamic=session.handle("active",{});
  session.captions(dynamic);
  if(session.hasDiagnosis)session.diagnostics(dynamic,false);
  if(session.hasPreview)dynamic["notice"]=session.L("仅为估算。点返回继续编辑，未写入。","Estimate only. Back to edit. Not saved.","Расчёт без записи. Назад к правке.");
  if(!session.transfer.empty())dynamic["notice"]=session.transferPrompt();
  if(!session.lastError.first.empty())dynamic[session.lastError.first]=session.lastError.second;
  if(!session.confirm.empty())dynamic[session.editor.empty()?"curveStatus":"notice"]=session.L("再次点击确认","Press again to confirm","Нажмите ещё раз");
 }
 static unsigned serial=1000000;
 for(unsigned i=0;i<rows.GetArraySize();++i){
  auto item=element(rows,i);
  if(!item.IsObject()||!item.HasMember("iaLabels"))continue;
  auto labels=element(get(item,"iaLabels"),lang);
  string key=item.HasMember("iaKey")?textOf(get(item,"iaKey")):"";
  if(dynamic.contains(key))put(item,"text",dynamic.at(key).c_str());
  else if(key=="notice"&&marker.HasMember("iaSession"))continue;
  else if(key=="neighbors"&&marker.HasMember("iaSession"))continue;
  else if(key=="nodeInfo"&&marker.HasMember("iaSession")){
   auto info=textOf(get(item,"text"));
   if(auto space=info.find(' ');space!=string::npos)
    put(item,"text",(string(lang==0?"曲线":lang==1?"Curve":"Кривая")+info.substr(space)).c_str());
  }else if(key!="count"||!marker.HasMember("iaSession")||textOf(get(item,"text")).find('/')==string::npos)
   put(item,"text",get(labels,"text"));
  if(labels.HasMember("help"))put(item,"help",get(labels,"help"));
  if(labels.HasMember("options")){
   auto options=get(labels,"options"),values=get(item,"valueOptions");
   put(values,"options",options);
   put(item,"options",options);
  }
  put(item,"ID",++serial);
 }
}
static bool translateMenu(Value& left,int lang){
 auto entries=get(left,"entryList");
 if(!entries.IsArray())return false;
 vector<Value> pages;
 for(unsigned i=0;i<entries.GetArraySize();++i){
  auto page=element(entries,i);
  if(!page.IsObject()||!page.HasMember("modName")||!page.HasMember("dataobj"))continue;
  auto owner=get(page,"modName");
  if(!owner.IsString()||textOf(owner)!="IsolatedAwareness")continue;
  auto rows=get(page,"dataobj");
  if(!rows.IsArray()||!rows.GetArraySize())continue;
  auto first=element(rows,0);
  if(first.IsObject()&&first.HasMember("iaLanguage")){
   int n=int(numeric(get(first,"iaLanguage")));
   if(n==lang)put(first,"text",n==0?"已选择简体中文":n==1?"English selected":"Выбран русский");
   else put(first,"text",n==0?"切换为简体中文":n==1?"Switch to English":"Переключить на русский");
  }
  if(first.IsObject()&&first.HasMember("iaTitles"))pages.push_back(page);
 }
 if(pages.empty())return false;
 if(pages.size()!=10)throw runtime_error("MCM expected 10 setting pages, got "+to_string(pages.size()));
 for(auto& page:pages){
  auto rows=get(page,"dataobj"),first=element(rows,0);
  translatePage(rows,lang);
  put(page,"text",element(get(first,"iaTitles"),lang));
 }
 if(!left.Invoke("InvalidateData"))throw runtime_error("MCM HelpList refresh failed");
 return true;
}
static void languageError(const exception& e){
 note("ERROR MCM language: %s",e.what());
 lock_guard lock(feed.gate);feed.error=e.what();
}
// PauseMenu hosts the asynchronously loaded MCM movie. A fresh entryList
// appears on reopening MCM even if the same pause menu remains alive.
class RestoreLanguage final:public Scaleform::GFx::FunctionHandler {
 ULONGLONG next=0;
public:
 void Call(const Params& p)override{
  auto now=GetTickCount64();
  if(now<next)return;
  next=now+200;
  try{
   if(!language())return;
   Value root,left;
   if(!p.movie->GetVariable(&root,"root")||!findNavigation(get(root,"stage"),left))return;
   auto entries=get(left,"entryList");
   if(!entries.IsArray())return;
   if(entries.HasMember("iaLocalized")){next=now+750;return;}
   if(translateMenu(left,language()))put(entries,"iaLocalized",true);
  }catch(const exception& e){
   next=now+5000;
   languageError(e);
  }
 }
};
static void watchLanguage(Movie* movie){
 Value root;
 if(!movie->GetVariable(&root,"root")||!root.IsObject()||!root.HasMember("loaderInfo"))return;
 auto url=folded(textOf(get(get(root,"loaderInfo"),"url")));
 if(url.find("pausemenu")==string::npos&&url.find("mcm.swf")==string::npos)return;
 static RestoreLanguage listener;
 Value fn;movie->CreateFunction(&fn,&listener);
 if(!root.Invoke("addEventListener",array<Value,2>{"enterFrame",fn}))
  throw runtime_error("MCM language listener registration failed");
}
