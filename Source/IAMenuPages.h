// Curve controls and diagnostics are permanent rows in the same content array.
void editCurve(const string& cmd,const Fields& input,Fields& out,const string& previous){
 int index=integer(input.at("curveIndex"),0,2);
 string key="sCurve"+to_string(index);
 auto nodes=data.preview().curves[index];
 int pos=cmd=="inherit"?0:integer(input.at("node"),1,int(nodes.size()))-1;
 auto stamp=[&]{return key+":"+to_string(pos)+":"+encodeCurve(nodes);};
 string curveStamp=key+":"+encodeCurve(nodes);
 if(cmd!="loadNode"&&(cmd=="inherit"?loadedWholeCurve!=curveStamp:loadedCurve!=stamp()))
  throw runtime_error(L("曲线、节点或内容已变，请重新读取","Read the target node again","Прочитайте точку заново"));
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
 loadedCurve=stamp();loadedWholeCurve=key+":"+encodeCurve(nodes);
 out["node"]=to_string(pos+1);
 out["threshold"]=to_string(nodes.at(pos).first);out["template"]=to_string(nodes.at(pos).second);
 out["nodeInfo"]=format("{} {}   ·   {} / {}   ·   {} → {}",L("曲线","Curve","Кривая"),index,pos+1,nodes.size(),
    nodes[pos].first,nodes[pos].second);
 out["neighbors"]=format("{}   ←   {}   →   {}",pos?format("{}:{}",nodes[pos-1].first,nodes[pos-1].second):"—",
   format("{}:{}",nodes[pos].first,nodes[pos].second),pos+1<int(nodes.size())?format("{}:{}",nodes[pos+1].first,nodes[pos+1].second):"—");
 out["curveStatus"]=cmd=="loadNode"?"—":L("已保存","Saved","Сохранено");
}
void editSettings(const string& cmd,const Fields& input,Fields& out){
 bool slot=cmd.ends_with("Slot");
 string section=slot?"Slot"+to_string(1+integer(input.at("slotIndex"),0,4)):"Settings";
 auto& values=editSection(data.menu,section);
 auto snapshot=[&]{
  string stamp=section;
  if(slot)for(auto key:{"sFaction","fDelay","fRadius","bUse"})stamp+=":"+field(values,key);
  else stamp+=":"+field(values,"iMedium")+":"+field(values,"iHigh");
  return stamp;
 };
 auto& loaded=slot?loadedSlot:loadedLimits;
 if(cmd.starts_with("save")){
  if(loaded!=snapshot())throw runtime_error(L("请先读取当前目标","Read the current target first","Сначала прочтите выбранную запись"));
  if(slot){
   auto id=trim(input.at("sFaction"));
   if(!validKey(id)&&(!id.empty()||input.at("bUse")=="1"))
    throw runtime_error(L("需要插件名和六位编号，例如 Fallout4.esm|01CBED","Expected Fallout4.esm|01CBED","Пример Fallout4.esm|01CBED"));
   values["sFaction"]=id;values["bUse"]=input.at("bUse");
   values["fDelay"]=decimalText(number(input.at("fDelay"),0,600));
   values["fRadius"]=decimalText(number(input.at("fRadius"),0,1000));
  }else{
   int a=integer(input.at("iMedium"),1,65535),b=integer(input.at("iHigh"),2,65535);
   if(a>=b)throw runtime_error(L("中档起点必须低于高档起点","Medium must be below high","Средний порог должен быть ниже высокого"));
   values["iMedium"]=to_string(a);values["iHigh"]=to_string(b);
  }
  data.save();reloadConfig=true;
 }
 loaded=snapshot();
 if(slot){
  out["sFaction"]=field(values,"sFaction");out["bUse"]=field(values,"bUse","0");
  out["fDelay"]=field(values,"fDelay","1");out["fRadius"]=field(values,"fRadius","7");
 }else{
  out["iMedium"]=field(values,"iMedium","20");out["iHigh"]=field(values,"iHigh","40");
 }
 out[slot?"slotStatus":"limitStatus"]=section+"   "+(cmd.starts_with("save")?L("已保存","Saved","Сохранено"):L("已读取","Loaded","Прочитано"));
}
string decisionText(const string& code)const{
 static const map<string,array<const char*,3>> labels={
  {"RESET",{"配置改变","Config changed","Смена настроек"}},{"ISOLATED",{"完全隔离","Isolated","Изоляция"}},
  {"NOSEND",{"禁止发送","Send off","Отправка выкл."}},{"SILENT",{"静默","Silent","Тишина"}},
  {"NORADIO",{"电子报告关闭","Radio off","Связь выкл."}},{"NORELAY",{"转述关闭","Relay off","Пересылка выкл."}},
  {"NOWARN",{"警告关闭","Warnings off","Тревога выкл."}},
  {"QUEUED",{"待发送","Queued","Ожидание"}},{"BLOCK",{"发送受限","Blocked","Запрет"}},
  {"ACCEPT",{"已接收","Accepted","Принято"}},{"IGNORE",{"概率拒绝","Rejected","Отказ"}},
  {"SYNC",{"同步","Sync","Сеть"}},{"RANGE",{"超距","Range","Далеко"}},
  {"WALL",{"遮挡","Blocked by wall","Преграда"}},{"OTHER",{"非友方","Not allied","Чужой"}},
  {"DISABLED",{"禁收","Receive off","Приём выкл."}},{"DIRECT",{"已有目击","Direct","Видит"}},
  {"BUSY",{"已交战","Engaged","В бою"}},{"NONE",{"无接收者","No targets","Нет целей"}},
  {"CANCEL",{"已取消","Cancelled","Отмена"}},{"BODY",{"尸体","Body","Тело"}},
  {"REPORT",{"目击","Sight","Контакт"}},{"RADIO",{"电子","Radio","Связь"}},{"RELAY",{"转述","Relay","Пересылка"}}};
 return labels.at(code).at(lang);
}
void diagnostics(Fields& out,bool reload){
 if(reload)reloadConfig=true;
 lock_guard lock(feed.gate);
 for(int i=0;i<10;i++)out["diag"+to_string(i)]="—";
 for(int i=0;i<6;i++)out["group"+to_string(i)]="—";
 auto c=feed.applied;
 string status=feed.suspended?L("已暂停","Suspended","Остановлено"):c?state(*c):L("未加载","Not loaded","Не загружено");
 out["diag0"]="15.6   /   "+status+"   #"+to_string(feed.revision)+(reload?L("   已请求重读","   Reload requested","   Запрос отправлен"):"");
 out["diag1"]=feed.error.empty()?L("上次取消数 ","Last cancelled ","Отменено ")+to_string(feed.cancelled):"ERROR "+feed.error;
 if(c){
  int level=feed.level;
  out["diag2"]=format("{} {}   ·   {}   ·   {} {}",L("玩家","Player","Игрок"),level,c->dynamic?L("动态","Dynamic","Динамика"):L("固定","Fixed","Фикс."),
    L("自定义规则","Rules","Правила"),c->library.size());
  for(int i=0;i<6;++i){
   Rule r=c->group[i];auto [m,h]=limitsFor(*c,max(1,level),r.curve);
   string line=format("{}  [{} / {}]  ",groupName(i),m,h);
   for(int band=0;band<3;++band){Rule x=r;scaleRule(*c,x,Human,band);line+=format("{:.2f}s/{:.2f}m  ",x.delay,x.radius);}
   out["group"+to_string(i)]=line;
  }
 }
 out["diag3"]=format("{} {:.0f} μs   {} {:.0f} μs   {} / {} {}",L("平均","Avg","Сред."),feed.avgUs,L("峰值","Peak","Пик"),feed.peakUs,feed.pairs,feed.rays,L("候选 / 视线","pairs / rays","пар / лучей"));
 out["diag9"]=format("FACT {}   RACE {}",feed.directory?feed.directory->facts.size():0,feed.directory?feed.directory->races.size():0);
 for(int i=0;i<10;++i){
  string key="history"+to_string(i);
  if(i>=int(feed.history.size())){out[key]="—";continue;}
  auto& d=feed.history[i];
  out[key]=format("{}. #{}   {}   {:08X} → {:08X}   {}",i+1,d.event,decisionText(d.channel),d.sender,d.receiver,decisionText(d.result));
 }
 if(historyIndex>=int(feed.history.size())){out["diag4"]=L("该位置暂无记录","No entry at this position","Нет записи");return;}
 auto& d=feed.history[historyIndex];
 out["diag4"]=format("#{}  {}  {}  {} s",d.event,decisionText(d.channel),decisionText(d.result),d.time/1000);
 out["diag5"]=d.fact+"   /   "+d.race;
 out["diag6"]=format("{} {} → {}   {} {}   {} s",L("档位","Tier","Ранг"),d.fromBand,d.toBand,L("情报","Grade","Данные"),d.grade,d.delay);
 out["diag7"]=format("{:.2f} m / {:.2f} m   {} {}   {} {}",d.distance,d.reach,L("遮挡","Blocked","Преграда"),onOff(d.wall),
    L("接收率 / 骰点","Chance / roll","Шанс / бросок"),d.chance<0?"—":format("{}% / {}",d.chance,d.roll));
 out["diag8"]=format("{} {} / {}",L("接收 / 未接收","Received / missed","Приняли / нет"),d.accepted,d.refused);

}
