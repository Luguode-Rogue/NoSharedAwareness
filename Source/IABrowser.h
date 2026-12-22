
string nameOf(const Record& rec)const{
 auto a=animals().find(folded(rec.key));
 if(a!=animals().end())return lang==0?a->second.zh:lang==1?a->second.en:a->second.ru;
 return !rec.name.empty()?rec.name:!rec.edid.empty()?rec.edid:rec.key;
}
struct Item {string label,detail,code; array<string,3> translated{};};
string keyTitle(const RuleKey& k)const{
 string out;
 for(auto rec:{dir->find(k.fact,false),dir->find(k.race,true)})if(rec){
  if(!out.empty())out+=" + ";
  out+=nameOf(*rec);
 }
 if((!k.fact.empty()&&!dir->find(k.fact,false))||(!k.race.empty()&&!dir->find(k.race,true)))
  out=L("[缺少插件或记录] ","[Missing record] ","[Нет записи] ")+k.str();
 return out;
}
bool matchesSource(const string& raw)const{
 auto key=folded(raw);
 switch(filter){
 case 0:return true;
 case 1:return key.starts_with("fallout4.esm|");
 case 2:return key.starts_with("dlccoast.esm|");
 case 3:return key.starts_with("dlcnukaworld.esm|");
 case 4:return key.starts_with("dlcworkshop");
 case 5:return !(key.starts_with("fallout4.esm|")||key.starts_with("dlccoast.esm|")||key.starts_with("dlcnukaworld.esm|")||key.starts_with("dlcworkshop")||key.starts_with("dlcrobot.esm|"));
 case 6:return key.starts_with("dlcrobot.esm|");
 }
 throw runtime_error("Invalid source");
}
vector<Item> findItems(const set<string>* only=nullptr){
 vector<Item> items;
 auto match=[this](const string& s){return query.empty()||folded(s).find(folded(trim(query)))!=string::npos;};
 if(browse==Saved){
  for(auto& s:data.library){
   auto k=splitKey(s.key);
   if(only&&!only->contains(s.key))continue;
   if(!((!k.fact.empty()&&matchesSource(k.fact))||(!k.race.empty()&&matchesSource(k.race))))continue;
   string text=k.type+"   "+keyTitle(k)+"   "+onOff(field(s.values,"Enabled","1")=="1");
   string detail=s.key;
   for(auto rec:{dir->find(k.fact,false),dir->find(k.race,true)})if(rec)detail+=" "+rec->edid;
   if(match(text+detail))items.push_back({text,detail,s.key});
  }
 }else if(browse==Suggestions){
  for(auto& [key,a]:animals()){
   auto r=dir->find(key,true);
   if(a.suggested<0||!r||r->mapped)continue;
   string code="Race:"+r->key;
   if(!matchesSource(key)||(only&&!only->contains(code)))continue;
   auto old=lookup(data.library,code);
   if(old&&(old->contains("Mode")||field(*old,"Enabled","1")=="0"))continue;
   if(match(nameOf(*r)+" "+r->edid+" "+key))
    items.push_back({nameOf(*r)+"   →   "+modes()[a.suggested],r->key+" "+r->edid,code});
  }
 }else if(browse==Legacy){
  for(size_t i=0;i<data.external.size();++i){
   auto& s=data.external[i];if(!matchesSource(s.key)||(only&&!only->contains(to_string(i))))continue;auto rec=dir->find(s.key,false);
   string label=rec?nameOf(*rec):L("缺少记录","Missing","Нет записи");
   if(match(s.key+label+(rec?rec->edid:"")))items.push_back({label+"   "+s.key,s.key,to_string(i)});
  }
 }else{
  unordered_map<string,const Fields*> saved;
  for(auto& entry:data.library)saved.emplace(folded(entry.key),&entry.values);
  auto active=data.preview();
  for(bool race:{false,true}){
   if(browse!=Animals&&race!=(browse==NewRace||browse==ChooseRace))continue;
   if(!transfer.empty()&&browse==Animals&&race)continue;
   if(browse==Animals&&((typeFilter==1&&race)||(typeFilter==2&&!race)))continue;
   for(auto& [key,rec]:(race?dir->races:dir->facts)){
    if(browse==Members&&int(rec.group)!=group)continue;
    if(browse==Animals&&(rec.official||typeFilter==3)&&!animals().contains(key))continue;
    if(!matchesSource(key))continue;
    string code=browse==ChooseFact||browse==ChooseRace?rec.key:
        (race?"Race:":browse==Animals?"Wild:":"Faction:")+rec.key;
    if(only&&!only->contains(code))continue;
    string name=nameOf(rec);
    if(!match(key+" "+rec.edid+" "+rec.name+" "+name))continue;
    auto it=saved.find(folded(code));auto m=it==saved.end()?nullptr:it->second;
    string detail=rec.key+"   "+rec.edid;
    string label=(race?L("种族   ","Race   ","Раса   "):L("阵营   ","Faction   ","Фракция   "))+name;
    if(browse!=Animals)label+="   ·   "+rec.key;
    if(browse==Animals)label+="   ·   "+rec.key.substr(0,rec.key.find('.'));
    if(race&&browse==Animals){
     int mode=speciesMode(active,rec.kind,&rec);
     if(m&&field(*m,"Enabled","1")=="1"&&m->contains("Mode"))mode=integer(m->at("Mode"),0,2);
     label+="   "+modes().at(mode);
    }
    if(m){
     if(field(*m,"Enabled","1")=="0")label+=L("   已停用","   Off","   Выкл.");
     else if(m->size()==m->count("Enabled"))label+="   "+inherited();
     else label+="   *";
    }
    items.push_back({label,detail,code});
   }
  }
 }
 return items;
}

// Cache exactly the ten keys shown, including when the underlying files change.
vector<Item> shown;
bool paging=false;
bool finding=false,managing=false,searched=false;
int total=0;
string resultCount()const{
 if(!searched)return L("名称可留空，点搜索列出全部。","Leave name blank to list all.","Пустое имя покажет всё.");
 if(!total){
  if(browse==Saved&&data.priorLibrary.empty())return L("还没有规则。返回后按阵营或种族新建。","No rules yet. Go back to create one.","Правил нет. Вернитесь для создания.");
  return L("没有匹配记录，请清空名称或更换来源。","No matches. Clear name or change source.","Нет совпадений. Смените фильтр.");
 }
 return format("{} {}   ·   {} / {}",total,L("条，点名称选择","matches, select one","записей, выберите"),pageNo+1,(total+9)/10);
}
void captions(Fields& out)const{
 if(finding){
  string title;
  switch(browse){
   case ChooseFact:title=L("第 1 步 · 选择阵营","1 · Choose faction","1 · Выберите фракцию");break;
   case ChooseRace:title=L("第 2 步 · 选择种族   ","2 · Choose race   ","2 · Выберите расу   ")+keyTitle(splitKey("Faction:"+comboFact));break;
   case Saved:title=L("我的规则","My rules","Мои правила");break;
   case Legacy:title="Overrides.ini";break;
   case Members:case NewFact:title=L("选择阵营","Choose faction","Выберите фракцию");break;
   case Animals:title=L("生物目录","Creature list","Существа");break;
   case Suggestions:title=L("未分类建议","Suggestions","Предложения");break;
   case NewRace:title=L("选择种族","Choose race","Выберите расу");break;
  }
  if(!transfer.empty())title=(transfer=="move"?L("迁移 ","Move ","Перенести "):L("复制 ","Copy ","Копировать "))+keyTitle(splitKey(editor))+" → "+title;
  out["context"]=title;
  out["count"]=resultCount();
  if(!targetKey.empty())out["target"]=keyTitle(splitKey(targetKey))+"   "+targetKey;
 }
 if(!editor.empty()){
  auto name=keyTitle(splitKey(editor));
  out["save"]=L("保存 · ","Save · ","Сохранить · ")+name;
  out["delete"]=(confirm==editor?L("确认删除 · ","Confirm delete · ","Подтвердить · "):L("删除 · ","Delete · ","Удалить · "))+name;
 }
}
void resetResults(Fields& out){
 shown.clear();paging=searched=false;pageNo=total=0;
 out["count"]=resultCount();
 for(int i=0;i<10;++i)out["pick"+to_string(i)]="—";
}
void beginFind(Search mode,Fields& out){
 finding=true;managing=false;browse=mode;
 resetResults(out);
 out["query"]="";out["source"]="0";out["record"]=mode==Animals&&transfer.empty()?"3":"0";out["notice"]="—";
}
void search(const Fields& input,const string& cmd,Fields& out){
 if(!finding||!targetKey.empty()||(!editor.empty()&&transfer.empty()))throw runtime_error(L("请先返回查找页","Return to search first","Вернитесь к поиску"));
 auto next=browse;
 int src=integer(field(input,"source","0"),0,6);
 int type=integer(field(input,"record","0"),0,3);
 int team=integer(field(input,"group","0"),0,5);
 auto q=trim(field(input,"query"));
 if(cmd=="search"||next!=browse||src!=filter||type!=typeFilter||q!=query||team!=group)pageNo=0;
 else if(cmd=="prev")--pageNo;
 else if(cmd=="next")++pageNo;
 browse=next;filter=src;typeFilter=type;query=q;group=team;
 auto list=findItems();
 int pages=max(1,int((list.size()+9)/10));
 paging=pages>1;
 pageNo=clamp(pageNo,0,pages-1);
 total=int(list.size());searched=true;out["count"]=resultCount();
 shown.clear();
 for(int n=0;n<10;n++){
  size_t offset=pageNo*10+n;
  if(offset<list.size())shown.push_back(list[offset]);
  out["pick"+to_string(n)]=offset<list.size()?list[offset].label:"—";
 }
 // Capture labels with the original search snapshot. A later save can
 // remove a suggestion from the catalog while it is still on screen.
 for(auto& hit:shown)hit.translated[lang]=hit.label;
 if(shown.empty())return;
 auto view=*this;
 view.query.clear();
 set<string> visible;for(auto& hit:shown)visible.insert(hit.code);
 for(int i=0;i<3;++i)if(i!=lang){
  view.lang=i;
  for(auto& candidate:view.findItems(&visible))
   for(auto& hit:shown)if(candidate.code==hit.code)hit.translated[i]=candidate.label;
 }
}
