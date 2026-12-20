#pragma once
// Keep comments, unknown fields, section order and the user's original line
// endings. A removal is meaningful: the value inherits again on next load.
static string mergeFile(const string& original,const Ini& before,const Ini& after){
 string result,section;
 string eol=original.find("\r\n")!=string::npos?"\r\n":"\n";
 size_t offset=0;
 if(original.starts_with("\xef\xbb\xbf")){result=original.substr(0,3);offset=3;}
 set<string> emitted;
 const Fields *prev=nullptr,*next=nullptr;
 auto add=[&](const string& s){
  if(!result.empty()&&result.back()!='\n'&&result!="\xef\xbb\xbf")result+=eol;
  result+=s+eol;
 };
 auto finish=[&]{
  if(next)for(auto& [k,v]:*next)if(!prev||!prev->contains(k))add(k+"="+v);
 };
 while(offset<original.size()){
  size_t end=original.find('\n',offset);
  size_t n=end==string::npos?original.size():end+1;
  auto raw=original.substr(offset,n-offset);offset=n;
  auto line=trim(raw);
  if(line.starts_with('[')&&line.find(']')!=string::npos){
   finish();
   section=trim(line.substr(1,line.rfind(']')-1));
   emitted.insert(folded(section));prev=lookup(before,section);next=lookup(after,section);
   if(next)result+=raw;
   continue;
  }
  if(line.empty()||line[0]==';'||line[0]=='#'){result+=raw;continue;}
  if(!next)continue;
  auto sep=raw.find('=');auto k=trim(raw.substr(0,sep));
  if(!next->contains(k))continue;
  if(prev&&prev->contains(k)&&prev->at(k)==next->at(k)){result+=raw;continue;}
  auto comment=raw.find(';',sep+1);
  add(raw.substr(0,sep+1)+next->at(k)+(comment==string::npos?"":" "+trim(raw.substr(comment))));
 }
 finish();
 for(auto& s:after)if(!emitted.contains(folded(s.key))){
  add("["+s.key+"]");
  for(auto& [k,v]:s.values)add(k+"="+v);
 }
 return result;
}
static void replaceFile(const string& path,const string& bytes){
 auto temp=path+"."+to_string(GetCurrentProcessId())+".tmp";
 {
  ofstream f(temp,ios::binary|ios::trunc);
  f.write(bytes.data(),bytes.size());f.close();
  if(!f)throw runtime_error("write failed: "+temp);
 }
 if(!MoveFileExW(filesystem::path(temp).c_str(),filesystem::path(path).c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
  throw runtime_error(format("replace {} Win32={}",path,GetLastError()));
}
static mutex filesGate;
struct Draft {
 Files original;
 Ini priorMenu,priorLibrary,menu,library,baseRules,external;
 void open(){
  lock_guard lock(filesGate);
  original=sources();
  menu=priorMenu=decodeIni(settings,original.menu);
  library=priorLibrary=decodeIni(userRules,original.library);
  baseRules=decodeIni(rules,original.base);
  external=decodeIni(overrides,original.custom);
 }
 Config preview()const{return parse(menu,library,baseRules,external);}
 bool dirty()const{return menu!=priorMenu||library!=priorLibrary;}
 void cancel(){menu=priorMenu;library=priorLibrary;}
 void save(){
  bool config=menu!=priorMenu,db=library!=priorLibrary;
  if(!config&&!db)return;
  if(config&&db)throw runtime_error("Apply one editor at a time");
  auto path=config?settings:userRules;
  auto& bytes=config?original.menu:original.library;
  auto& old=config?priorMenu:priorLibrary;
  auto& changed=config?menu:library;
  auto serialized=mergeFile(bytes,old,changed);
  auto decoded=decodeIni(path,serialized);
  if(decoded!=changed)throw runtime_error(string(path)+" INI mismatch");
  preview();
  lock_guard lock(filesGate);
  if(sources()!=original)throw runtime_error("Files changed outside MCM. Reload before editing.");
  replaceFile(path,serialized);
  bytes=std::move(serialized);old=changed;
 }
};
