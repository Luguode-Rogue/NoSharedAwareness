// A result selects values in the existing editor. Never swap the MCM list.
Fields controls(const Fields& values)const{
 Fields result={{"Enabled",field(values,"Enabled","1")}};
 for(auto k:{"Mode","Send","Receive","Relay","Sound","Curve"})
  result[k]=values.contains(k)?to_string(integer(values.at(k),0,2)+1):"0";
 for(auto k:{"DelaySeconds","RadiusMeters"})result[k]=field(values,k);
 return result;
}
Fields readRule(const Fields& input)const{
 Fields result={{"Enabled",input.at("Enabled")}};
 for(auto k:{"Mode","Send","Receive","Relay","Sound","Curve"}){
  int value=integer(input.at(k),0,3);
  if(value)result[k]=to_string(value-1);
 }
 for(auto k:{"DelaySeconds","RadiusMeters"}){
  auto value=trim(input.at(k));
  if(!value.empty())result[k]=value;
 }
 Rule check;overlay(check,result);
 return result;
}
bool changed(const Fields& input)const{
 for(auto& [name,value]:baseline)if(input.at(name)!=value)return true;
 return false;
}
void clearSelection(Fields& out){
 finding=managing=hasPreview=false;resetResults(out);
 externalKey.clear();suggested=false;targetKey.clear();editor.clear();transfer.clear();comboFact.clear();baseline.clear();
 out["selected"]=L("未选择记录","No selection","Нет записи");
 for(auto k:{"detail","status","result","origin","notice","target","channels","rights","sources","signal","limits"})out[k]="—";
 out.merge(controls({}));
}
void selectRule(const string& key,const Fields& values,Fields& out){
 finding=managing=hasPreview=false;comboFact.clear();resetResults(out);
 auto k=splitKey(key);
 externalKey.clear();suggested=false;targetKey.clear();editor=key;baseline=controls(values);librarySnapshot=data.original.library;
 out.insert(baseline.begin(),baseline.end());
 out["selected"]=keyTitle(k);
 out["detail"]=key;
 auto fixed=lookup(data.preview().custom,k.fact)!=nullptr;
 out["status"]=fixed?L("外部覆盖或旧槽优先","Override or slot takes priority","Приоритет файла или слота"):
  lookup(data.library,key)?L("已保存","Saved","Сохранено"):L("新规则，尚未保存","New, unsaved","Новое правило");
 for(auto k:{"result","origin","notice","target","channels","rights","sources","signal","limits"})out[k]="—";
}
void eraseRule(const string& key){
 erase_if(data.library,[&](auto& e){return folded(e.key)==folded(key);});
}
void pick(int index,const Fields& input,Fields& out){
 if(!finding||!targetKey.empty()||index>=int(shown.size()))throw runtime_error(L("请先搜索并选择有效结果","Search and select a result","Выберите результат поиска"));
 auto item=shown[index];
 auto key=item.code;
 if(trim(input.at("query"))!=query||integer(input.at("source"),0,6)!=filter||
    (browse==Animals&&integer(input.at("record"),0,3)!=typeFilter)||
    (browse==Members&&integer(input.at("group"),0,5)!=group))
  throw runtime_error(L("筛选已变化，请重新搜索","Filters changed. Search again.","Фильтры изменены. Повторите поиск."));
 if(browse==ChooseFact){
  comboFact=key;
  beginFind(ChooseRace,out);return;
 }
 if(browse==ChooseRace){
  if(comboFact.empty())throw runtime_error(L("先选择组合阵营","Choose a pair faction first","Сначала выберите фракцию"));
  key="Pair:"+comboFact+"?"+key;
 }
 if(browse==Legacy){
  if(!transfer.empty())throw runtime_error("Overrides.ini is read-only");
  auto& ext=data.external.at(stoul(key));
  if(ext.key!=item.detail)throw runtime_error("Overrides.ini changed, refresh");
  clearSelection(out);out["selected"]=item.label;out["detail"]="Overrides.ini";
  string text;for(auto& [k,v]:ext.values)text+=k+"="+v+"   ";
  externalKey=ext.key;externalFields=text;out["status"]=text;return;
 }
 auto k=splitKey(key);
 auto prior=lookup(data.library,key);
 Fields values=prior?*prior:Fields{};
 if(!transfer.empty()){
  if(data.original.library!=librarySnapshot)throw runtime_error(L("规则已变化，请返回重选","Rules changed. Select again.","Правила изменены. Выберите заново."));
  if(prior)throw runtime_error(L("目标规则已存在","Target already exists","Цель уже есть"));
  if(k.type!=splitKey(editor).type)throw runtime_error(L("请选择同类目标","Select the same rule type","Выберите тот же тип"));
  targetKey=key;resetResults(out);out["target"]=keyTitle(k)+"   "+key;out["notice"]=transferPrompt();return;
 }else if(browse==Suggestions){
  if(values.contains("Mode")||field(values,"Enabled","1")=="0")throw runtime_error("Rule changed, refresh");
  values["Mode"]=to_string(animals().at(folded(k.race)).suggested);
 }
 selectRule(key,values,out);
 suggested=browse==Suggestions;
 if(suggested)out["status"]=L("建议值，点保存后生效","Suggested, save to apply","Рекомендация, сохраните");
}
void preview(const Fields& input,Fields& out){
 auto k=splitKey(editor);
 auto f=dir->find(k.fact,false),r=dir->find(k.race,true);
 if((!k.fact.empty()&&!f)||(!k.race.empty()&&!r))throw runtime_error("Missing record: "+editor);
 auto c=data.preview();
 int g=f?int(f->group):integer(field(input,"example","0"),0,5);
 auto kind=r?r->kind:Human;
 Rule effect=c.group[g];
 effect.mode=speciesMode(c,kind,r);
 if(kind==Silent)effect.sound=false;
 string time=groupName(g),radius=time;
 Fields origin;
 for(auto key:{"Send","Receive","Sound","Curve","Relay"})origin[key]=L("组","Group","Группа");
 origin["Mode"]=L("种族","Race","Раса");
 if(kind==Silent)origin["Sound"]=origin["Mode"];
 auto merge=[&](const Fields* fields,const string& source){
  if(!fields||field(*fields,"Enabled","1")=="0")return;
  overlay(effect,*fields);
  for(auto& [k,v]:origin)if(fields->contains(k))v=source;
  if(fields->contains("DelaySeconds"))time=source;
  if(fields->contains("RadiusMeters"))radius=source;
 };
 if(f)merge(lookup(data.library,"Wild:"+k.fact),"Wild");
 if(r)merge(lookup(data.library,"Race:"+k.race),"Race");
 if(f)merge(lookup(data.library,"Faction:"+k.fact),"Faction");
 if(f&&r)merge(lookup(data.library,editor),"Pair");
 if(f)merge(lookup(c.custom,k.fact),lookup(data.external,k.fact)?"Overrides.ini":"Slot");
 if(digital(kind))time=L("电子通信","Electronic","Сеть");
 int level=integer(input.at("level"),1,65535);
 int band=tier(c,level,playerLevel,effect.curve);
 scaleRule(c,effect,kind,band);
 auto normal=channelRule(c,effect,kind,false,false);
 auto corpse=channelRule(c,effect,kind,true,false);
 auto relay=channelRule(c,effect,kind,false,true);
 int grade=c.on?gradeFor(c,effect,kind,2,false,false):0;
 bool sync=kind==Machine&&syncEnabled(c)&&effect.send&&effect.mode==Location;
 bool body=c.on&&bodyResponse(c,0)==BodyResponse::Broadcast&&gradeFor(c,effect,kind,1,true,false);
 bool pass=c.on&&gradeFor(c,effect,kind,1,false,true);
 if((kind==Machine&&c.machineRange>=0)||(kind==Synth&&c.synthRange>=0))radius=L("电子通信","Electronic","Сеть");
 string reason=!c.on?L("原版共享","Vanilla","Игра"):c.isolated?L("完全隔离","Isolated","Изоляция"):
   !effect.send?L("组或规则禁发","Send disabled","Запрет отправки"):effect.mode==Quiet?modes()[0]:
   digital(kind)&&(!c.electronic||!(kind==Machine?c.machineReports:c.synthReports))?L("电子报告已关","Radio off","Связь выкл."):
   !grade?L("危险警告已关","Warnings off","Тревога выкл."):modes()[grade];
 out["status"]=(!r?L("普通人类示例 · ","Human example · ","Пример человека · "):!f?L("示例组 · ","Example · ","Пример · "):"")+groupName(g)+"  /  "+reason+L("   可接收 ","   Receive ","   Приём ")+onOff(c.on&&!c.isolated&&effect.receive);
 out["result"]=L("估算 Lv.","Estimate Lv.","Расчёт ур.")+to_string(level)+"   "+format("{} {}   {} s   /   {} m    {} {} m",L("理论值 · 档位","Base · tier","Расчёт · ранг"),band,normal.delay,normal.radius,
  L("遮挡后","Occluded","Преграда"),reachFor(c,normal.radius,!digital(kind)));
 auto route=[&](bool ok,const Rule& x){return ok?format("{}s / {}m",x.delay,x.radius):onOff(false);};
 out["channels"]=L("尸体 ","Body ","Тело ")+route(body,corpse)+L("   转述 ","   Relay ","   Пересылка ")+route(pass,relay);
 out["signal"]=L("同步 ","Sync ","Сеть ")+(sync?format("{}s / {}m",c.syncDelay,c.ownSyncRadius?c.syncRadius:effect.radius):onOff(false))+
   L("   音效 ","   Sound ","   Звук ")+onOff(grade&&c.sound&&effect.sound&&!digital(kind));
 out["origin"]=L("延迟 ","Delay ","Время ")+time+L("   半径 ","   Radius ","   Радиус ")+radius;
 out["rights"]=L("发送 / 接收 / 转述来源   ","Send / receive / relay   ","Отпр. / приём / перес.   ")+origin["Send"]+" / "+origin["Receive"]+" / "+origin["Relay"];
 out["sources"]=L("模式 / 音效 / 曲线来源   ","Mode / sound / curve   ","Тип / звук / кривая   ")+origin["Mode"]+" / "+origin["Sound"]+" / "+origin["Curve"];
 auto [middle,high]=limitsFor(c,playerLevel,effect.curve);
 out["limits"]=format("{} {} / {}   ·   {}",L("中高档","Mid/high","Пороги"),middle,high,
  !r?L("按普通人类示例","Human example","Пример человека"):!f?L("按示例阵营组","Example group","Пример группы"):L("按选定组合","Selected pair","Выбранная пара"));
}
void editRule(const string& cmd,const Fields& input,Fields& out,const string& previous){
 if(cmd=="cancel"){
  if(hasPreview){
   data.cancel();
   hasPreview=false;out["notice"]="—";
   out["status"]=lookup(data.library,editor)?L("已有规则，修改后请保存","Existing rule. Save edits.","Сохраните изменения."):L("新规则，尚未保存","New, unsaved","Новое правило");
   return;
  }
  if(!transfer.empty()||managing){
   data.cancel();
   transfer.clear();targetKey.clear();comboFact.clear();finding=managing=false;
   resetResults(out);out["notice"]="—";return;
  }
  if(!editor.empty()&&changed(input)&&previous!="discard:"+editor){
   confirm="discard:"+editor;
   out["notice"]=L("有未保存修改，再点返回放弃。","Unsaved changes. Back again discards.","Ещё раз назад для сброса изменений.");return;
  }
  data.cancel();clearSelection(out);return;
 }
 if(hasPreview||(finding&&targetKey.empty()))throw runtime_error(L("请先返回编辑","Return to edit first","Вернитесь к правке"));
 if(editor.empty())throw runtime_error(L("请先选择记录","Choose a result first","Выберите запись"));
 if(librarySnapshot!=data.original.library)throw runtime_error(L("规则文件已变化，请返回重选","Rules changed. Go back and reselect.","Правила изменены. Выберите заново."));
 if(managing&&cmd!="delete"&&cmd!="copy"&&cmd!="move")throw runtime_error(L("请先返回编辑","Back to edit","Назад к правке"));
 if(!managing&&(cmd=="delete"||cmd=="copy"||cmd=="move"))throw runtime_error(L("请先打开规则管理","Open management first","Откройте управление"));
 if(cmd=="manage"){
  if(changed(input))throw runtime_error(L("请先保存修改","Save edits first","Сначала сохраните изменения"));
  managing=true;out["notice"]="—";return;
 }
 if(!transfer.empty()&&cmd!="confirmTransfer")throw runtime_error(L("请先取消转移","Cancel transfer first","Отмените перенос"));
 bool exists=lookup(data.library,editor)!=nullptr;
 if(cmd=="confirmTransfer"){
  if(transfer.empty()||targetKey.empty())throw runtime_error(L("先选择来源和目标","Choose source and target","Выберите источник и цель"));
  if(!exists||lookup(data.library,targetKey))throw runtime_error(L("来源或目标已变，请返回重选","Source or target changed","Источник или цель изменены"));
  auto values=*lookup(data.library,editor);
  if(controls(values)!=controls(readRule(input)))throw runtime_error(L("源字段有修改，请先保存","Save source edits first","Сохраните правки"));
  string destination=targetKey;
  if(transfer=="move")eraseRule(editor);
  editSection(data.library,destination)=values;
  data.save();reloadConfig=true;transfer.clear();selectRule(destination,values,out);
  out["notice"]=L("已保存到目标","Destination saved","Цель сохранена");return;
 }
 if(cmd=="preview"||cmd=="save"){
  auto values=readRule(input);
  if(cmd=="save"&&values.size()==1){
   if(!exists)throw runtime_error(L("请至少修改一项，全部继承无需新建。","All inherited. Change a field first.","Все поля наследуются. Измените поле."));
   if(previous!="inherit:"+editor+values.at("Enabled")){
    confirm="inherit:"+editor+values.at("Enabled");
    out["notice"]=L("将清空覆盖并保留记录，再点保存确认。","Save again to clear overrides and keep this record.","Повторите для очистки полей без удаления записи.");return;
   }
  }
  editSection(data.library,editor)=values;
  if(cmd=="preview"){preview(input,out);return;}
  data.save();reloadConfig=true;
  transfer.clear();selectRule(editor,values,out);
  out["notice"]=L("规则已保存","Saved rule","Правило сохранено");
 }else{
  if(!exists)throw runtime_error(L("仅适用于已保存规则","Saved rules only","Только сохранённые правила"));
  if(cmd=="delete"){
   if(previous!=editor){confirm=editor;out["notice"]=L("再次点击确认删除","Press again to delete","Нажмите ещё раз для удаления");return;}
   eraseRule(editor);data.save();reloadConfig=true;clearSelection(out);
   out["notice"]=L("规则已删除","Deleted rule","Правило удалено");
  }else if(cmd=="copy"||cmd=="move"){
   if(controls(*lookup(data.library,editor))!=controls(readRule(input)))
    throw runtime_error(L("请先保存或取消修改","Save or discard edits first","Сохраните или отмените правки"));
   auto type=splitKey(editor).type;
   transfer=cmd;targetKey.clear();comboFact.clear();out["target"]="—";
   beginFind(type=="Pair"?ChooseFact:type=="Race"?NewRace:type=="Wild"?Animals:NewFact,out);
   out["notice"]=transferPrompt();
  }else throw runtime_error("Unknown MCM command "+cmd);
 }
}
