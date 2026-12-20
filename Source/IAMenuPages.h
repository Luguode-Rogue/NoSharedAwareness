// Curve controls and diagnostics are permanent rows in the same content array.
void editCurve(const string& cmd,const Fields& input,Fields& out,const string& previous){
 int index=integer(input.at("curveIndex"),0,2);
 string key="sCurve"+to_string(index);
 auto nodes=data.preview().curves[index];
 int pos=cmd=="inherit"?0:integer(input.at("node"),1,int(nodes.size()))-1;
 if(cmd=="inherit"||cmd=="remove"){
  string request=cmd+key+":"+to_string(pos)+":"+encodeCurve(nodes);
  if(previous!=request){
   confirm=request;
   out["curveStatus"]=L("再次点击确认","Press again to confirm","Нажмите ещё раз");return;
  }
 }
 if(cmd=="inherit"){
  if(lookup(data.menu,"Tiers"))editSection(data.menu,"Tiers").erase(key);
  nodes=data.preview().curves[index];
 }else if(cmd!="loadNode"){
  if(cmd=="remove"){
   nodes.erase(nodes.begin()+pos);
   pos=min(pos,int(nodes.size())-1);
  }else{
   pair<int,int> node{integer(input.at("threshold"),1,65535),integer(input.at("template"),1,65535)};
   if(cmd=="insert")nodes.insert(nodes.begin()+(++pos),node);
   else nodes[pos]=node;
  }
  auto value=encodeCurve(nodes);
  parseCurve(value);
  editSection(data.menu,"Tiers")[key]=value;
 }
 if(cmd!="loadNode"){data.save();reloadConfig=true;}
 out["node"]=to_string(pos+1);
 out["threshold"]=to_string(nodes.at(pos).first);out["template"]=to_string(nodes.at(pos).second);
 out["nodeInfo"]=format("{} {}   ·   {} / {}   ·   {} → {}",L("曲线","Curve","Кривая"),index,pos+1,nodes.size(),
    nodes[pos].first,nodes[pos].second);
 out["curveStatus"]=cmd=="loadNode"?"—":L("已保存","Saved","Сохранено");
}
void diagnostics(Fields& out,bool reload){
 Decision d;unsigned n;string error;
 {lock_guard lock(feed.gate);d=feed.recent;n=feed.cancelled;error=feed.error;}
 auto c=data.preview();
 if(reload)reloadConfig=true;
 for(int i=0;i<6;i++)out["diag"+to_string(i)]="—";
 out["diag0"]=state(c)+"   /   "+L("上次取消的待发项","Cancelled on last change","Снято при изменении")+"  "+to_string(n);
 if(dir)out["diag1"]=format("FACT  {}    RACE  {}    {}  {}",dir->facts.size(),dir->races.size(),L("规则","Rules","Правил"),data.library.size());
 if(d.event){
  out["diag2"]=format("#{}  {:08X} → {:08X}   {}",d.event,d.sender,d.receiver,d.result);
  out["diag3"]=d.fact+"   /   "+d.race;
  out["diag4"]=format("{} {} → {}    {} {}    {} {} s",L("档位","Tier","Ранг"),d.fromBand,d.toBand,L("情报","Grade","Данные"),d.grade,
              L("延迟","Delay","Задержка"),d.delay);
  out["diag5"]=format("{:.2f} m / {:.2f} m   {} {}   {} {}",d.distance,d.reach,L("遮挡","Blocked","Преграда"),onOff(d.wall),
    L("接收率 / 骰点","Chance / roll","Шанс / бросок"),d.chance<0?"—":format("{}% / {}",d.chance,d.roll));
 }else out["diag2"]=L("本次读档后尚无传播判定。","No decision since loading.","После загрузки решений нет.");
 if(!error.empty())out["diag0"]="ERROR   "+error;
 else if(reload)out["diag0"]=L("已请求重新读取","Reload requested","Запрошена загрузка");
}
