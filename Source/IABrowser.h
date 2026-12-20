#include "IAWildlife.h"
string nameOf(const Record& rec)const{
 auto a=animals().find(folded(rec.key));
 if(a!=animals().end())return lang==0?a->second.zh:lang==1?a->second.en:a->second.ru;
 return !rec.name.empty()?rec.name:!rec.edid.empty()?rec.edid:rec.key;
}
struct Item {string label,detail,code;};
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
vector<Item> findItems(){
 vector<Item> items;
 auto match=[this](const string& s){return query.empty()||folded(s).find(folded(trim(query)))!=string::npos;};
 if(browse==Saved){
  for(auto& s:data.library){
   auto k=splitKey(s.key);string text=k.type+"   "+keyTitle(k)+"   "+onOff(field(s.values,"Enabled","1")=="1");
   string detail=s.key;
   for(auto rec:{dir->find(k.fact,false),dir->find(k.race,true)})if(rec)detail+=" "+rec->edid;
   if(match(text+detail))items.push_back({text,detail,s.key});
  }
 }else if(browse==Suggestions){
  for(auto& [key,a]:animals()){
   auto r=dir->find(key,true);
   if(a.suggested<0||!r||r->mapped)continue;
   string code="Race:"+r->key;
   auto old=lookup(data.library,code);
   if(old&&(old->contains("Mode")||field(*old,"Enabled","1")=="0"))continue;
   if(match(nameOf(*r)+" "+r->edid+" "+key))
    items.push_back({nameOf(*r)+"   →   "+modes()[a.suggested],r->key+" "+r->edid,code});
  }
 }else if(browse==Legacy){
  for(size_t i=0;i<data.external.size();++i){
   auto& s=data.external[i];auto rec=dir->find(s.key,false);
   string label=rec?nameOf(*rec):L("缺少记录","Missing","Нет записи");
   if(match(s.key+label+(rec?rec->edid:"")))items.push_back({label+"   "+s.key,s.key,to_string(i)});
  }
 }else{
  unordered_map<string,const Fields*> saved;
  for(auto& entry:data.library)saved.emplace(folded(entry.key),&entry.values);
  auto defaults=lookup(data.menu,"Settings");
  int unknown=defaults?integer(field(*defaults,"iUnknownMode","2"),0,2):Location;
  for(bool race:{false,true}){
   if(browse!=Animals&&race!=(browse==NewRace||browse==ChooseRace))continue;
   if(browse==Animals&&((typeFilter==1&&race)||(typeFilter==2&&!race)))continue;
   for(auto& [key,rec]:(race?dir->races:dir->facts)){
    if(browse==Members&&int(rec.group)!=group)continue;
    if(browse==Animals&&rec.official&&!animals().contains(key))continue;
    if(filter==1&&!key.starts_with("fallout4.esm|"))continue;
    if(filter==2&&!key.starts_with("dlccoast.esm|"))continue;
    if(filter==3&&!key.starts_with("dlcnukaworld.esm|"))continue;
    if(filter==4&&!key.starts_with("dlcworkshop"))continue;
    if(filter==5&&rec.official)continue;
    if(filter==6&&!key.starts_with("dlcrobot.esm|"))continue;
    string name=nameOf(rec);
    if(!match(key+" "+rec.edid+" "+rec.name+" "+name))continue;
    string code=browse==ChooseFact||browse==ChooseRace?rec.key:
        (race?"Race:":browse==Animals?"Wild:":"Faction:")+rec.key;
    auto it=saved.find(folded(code));auto m=it==saved.end()?nullptr:it->second;
    string detail=rec.key+"   "+rec.edid;
    string label=(race?"RACE   ":"FACT   ")+name;
    if(browse==Animals)label+="   ·   "+rec.key.substr(0,rec.key.find('.'));
    if(race&&browse==Animals){
     int mode=rec.official?ability(rec.kind):unknown;
     if(m&&field(*m,"Enabled","1")=="1"&&m->contains("Mode"))mode=integer(m->at("Mode"),0,2);
     label+="   "+modes().at(mode);
    }
    if(m)label+="   *";
    items.push_back({label,detail,code});
   }
  }
 }
 return items;
}

// Cache exactly the ten keys shown, including when the underlying files change.
vector<Item> shown;
void search(const Fields& input,const string& cmd,Fields& out){
 auto next=input.contains("wildCatalog")?
  (integer(input.at("wildCatalog"),0,1)==0?Animals:Suggestions):
  Search(integer(input.at("catalog"),0,8));
 int src=integer(field(input,"source","0"),0,6);
 int type=integer(field(input,"record","0"),0,2);
 int team=integer(field(input,"group","0"),0,5);
 auto q=trim(field(input,"query"));
 if(cmd=="search"||next!=browse||src!=filter||type!=typeFilter||q!=query||team!=group)pageNo=0;
 else if(cmd=="prev")--pageNo;
 else if(cmd=="next")++pageNo;
 browse=next;filter=src;typeFilter=type;query=q;group=team;
 auto list=findItems();
 int pages=max(1,int((list.size()+9)/10));
 pageNo=clamp(pageNo,0,pages-1);
 out["count"]=format("{}   ·   {} / {}",list.size(),pageNo+1,pages);
 shown.clear();
 for(int n=0;n<10;n++){
  size_t offset=pageNo*10+n;
  if(offset<list.size())shown.push_back(list[offset]);
  out["pick"+to_string(n)]=offset<list.size()?list[offset].label:to_string(n+1)+"   —";
 }
}
