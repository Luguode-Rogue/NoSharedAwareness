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
void clearSelection(Fields& out){
 editor.clear();transfer.clear();comboFact.clear();baseline.clear();
 out["selected"]=L("未选择记录","No selection","Нет записи");
 for(auto k:{"detail","status","result","origin","notice"})out[k]="—";
 out.merge(controls({}));
}
void selectRule(const string& key,const Fields& values,Fields& out){
 auto k=splitKey(key);
 editor=key;baseline=controls(values);librarySnapshot=data.original.library;
 out.insert(baseline.begin(),baseline.end());
 out["selected"]=keyTitle(k);
 out["detail"]=key;
 auto fixed=lookup(data.preview().custom,k.fact)!=nullptr;
 out["status"]=fixed?L("外部覆盖或旧槽优先","Override or slot takes priority","Приоритет файла или слота"):
  lookup(data.library,key)?L("已保存","Saved","Сохранено"):L("新规则，尚未保存","New, unsaved","Новое правило");
 out["result"]=out["origin"]=out["notice"]="—";
}
void eraseRule(const string& key){
 erase_if(data.library,[&](auto& e){return folded(e.key)==folded(key);});
}
void pick(int index,const Fields& input,Fields& out){
 if(index>=int(shown.size()))throw runtime_error(L("请先搜索并选择有效结果","Search and select a result","Выберите результат поиска"));
 auto item=shown[index];
 auto key=item.code;
 if(!editor.empty()&&transfer.empty()){
  for(auto& [name,value]:baseline)if(input.at(name)!=value)
   throw runtime_error(L("请先保存或取消修改","Save or discard edits first","Сохраните или отмените правки"));
 }
 if(browse==ChooseFact){
  comboFact=key;
  Fields next=input;next["catalog"]="6";next["query"]="";
  out["catalog"]="6";out["query"]="";
  search(next,"search",out);out["count"]=key+"   +   RACE   /   "+out["count"];return;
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
  out["status"]=text;return;
 }
 auto k=splitKey(key);
 auto prior=lookup(data.library,key);
 Fields values=prior?*prior:Fields{};
 if(!transfer.empty()){
  if(data.original.library!=librarySnapshot)throw runtime_error("Rules changed, cancel and refresh");
  if(prior)throw runtime_error(L("目标规则已存在","Target already exists","Цель уже есть"));
  if(k.type!=splitKey(editor).type)throw runtime_error(L("请选择同类目标","Select the same rule type","Выберите тот же тип"));
  values=readRule(input);
  if(transfer=="move")eraseRule(editor);
  editSection(data.library,key)=values;
  data.save();reloadConfig=true;transfer.clear();
 }else if(browse==Suggestions){
  if(values.contains("Mode")||field(values,"Enabled","1")=="0")throw runtime_error("Rule changed, refresh");
  values["Mode"]=to_string(animals().at(folded(k.race)).suggested);
 }
 selectRule(key,values,out);
 if(browse==Suggestions&&!prior)out["status"]=L("建议值，点保存后生效","Suggested, save to apply","Рекомендация, сохраните");
}
void preview(const Fields& input,Fields& out){
 auto k=splitKey(editor);
 auto f=dir->find(k.fact,false),r=dir->find(k.race,true);
 if((!k.fact.empty()&&!f)||(!k.race.empty()&&!r))throw runtime_error("Missing record: "+editor);
 auto c=data.preview();
 int g=f?int(f->group):integer(field(input,"group","0"),0,5);
 auto kind=r?r->kind:Human;
 Rule effect=c.group[g];
 effect.mode=r&&!r->official?c.unknownMode:ability(kind);
 if(kind==Silent)effect.sound=false;
 string time=groupName(g),radius=time;
 auto merge=[&](const Fields* fields,const string& source){
  if(!fields||field(*fields,"Enabled","1")=="0")return;
  overlay(effect,*fields);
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
 out["status"]=state(c)+"   /   "+groupName(g)+"   /   "+(effect.send?modes()[effect.mode]:onOff(false))+
  L("   接收 ","   Receive ","   Приём ")+onOff(effect.receive);
 out["result"]=format("{} {}    {} s   /   {} m    {} {} m",L("档位","Tier","Ранг"),band,effect.delay,effect.radius,
  L("遮挡后","Occluded","Преграда"),reachFor(c,effect.radius,!digital(kind)));
 out["origin"]=L("延迟来源 ","Delay from ","Время от ")+time+L("   半径来源 ","   Radius from ","   Радиус от ")+radius;
}
void editRule(const string& cmd,const Fields& input,Fields& out,const string& previous){
 if(cmd=="cancel"){clearSelection(out);return;}
 if(editor.empty())throw runtime_error(L("请先选择记录","Choose a result first","Выберите запись"));
 if(librarySnapshot!=data.original.library)throw runtime_error("Rules changed, cancel and refresh");
 bool exists=lookup(data.library,editor)!=nullptr;
 if(cmd=="preview"||cmd=="save"){
  auto values=readRule(input);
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
   readRule(input);transfer=cmd;
   out["notice"]=L("选择同类目标即写入，点取消可退出","Choose a target to write or cancel","Выберите цель или отмените");
  }else throw runtime_error("Unknown MCM command "+cmd);
 }
}
