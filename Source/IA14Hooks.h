// Callbacks receive live registers only for the duration of the original call.
// Never read or retain another thread's actor array here.
static atomic<UInt64> frozen{};
static bool freezePosition(P viewer,P target,P detection){
 if(!enabled.load(memory_order_acquire)||target!=player())return false;
 lock_guard<mutex> l(snapshotLock);
 auto i=snapshots.find(id(viewer));
 if(i==snapshots.end()||i->second.live)return false;
 ++frozen;return true;
}
static bool isolate(P viewer,P target,P detection){
 if(!enabled.load(memory_order_acquire)||target!=player())return false;
 lock_guard<mutex> l(snapshotLock);
 auto i=snapshots.find(id(viewer));if(i==snapshots.end())return false;
 ++entries;return true;
}
static void finalLocation(P viewer,P target,Vec* out){
 if(!enabled.load(memory_order_acquire)||target!=player())return;
 Id k=id(viewer);Clue clue;bool trace=false;
 {
  lock_guard<mutex> l(snapshotLock);
  auto it=snapshots.find(k);if(it==snapshots.end())return;
  clue=it->second;UInt64 t=GetTickCount64();
  if(t-lastTrace[k]>=1000){trace=true;lastTrace[k]=t;}
 }
 ++consumes;Vec in=*out,actual=pos(target);
 float before=dist(in,actual);
 if(clue.live)*out=actual;
 else if(clue.grade>0&&(before<.05f||dist(in,clue.spot)>1.5f))*out=clue.spot;
 else if(before<.05f)*out=pos(viewer);
 if(dist(*out,in)>.001f)++redirects;
 if(trace)note("FINAL actor=%08X e=%llu grade=%d live=%d in_delta=%.2f out_delta=%.2f out=%.0f,%.0f,%.0f target=%.0f,%.0f,%.0f in=%.0f,%.0f,%.0f clue=%.0f,%.0f,%.0f",
 k,clue.event,clue.grade,clue.live,before,dist(*out,actual),out->x,out->y,out->z,actual.x,actual.y,actual.z,
 in.x,in.y,in.z,clue.spot.x,clue.spot.y,clue.spot.z);
}
struct Bridge: Xbyak::CodeGenerator{
 void jump(P addr){jmp(ptr[rip]);dq(addr);}
 void invoke(int entry){
  // Both intercepted sites are in x64 function bodies with aligned RSP.
  push(rax);push(rcx);push(rdx);push(r8);push(r9);push(r10);push(r11);
  sub(rsp,0x88);
  for(int i=0;i<6;i++)movdqu(ptr[rsp+32+16*i],Xbyak::Xmm(i));
  if(entry){
   // At 1027a4b the engine reuses r15d for a threat component.
   // 1027800 saved the original viewer at entry RSP+10h = RBP+6Fh.
   if(entry==2)mov(rcx,ptr[rbp+0x6f]);else mov(rcx,r15);
   mov(rdx,r12);mov(r8,rsi);mov(rax,entry==2?(P)freezePosition:(P)isolate);
  }
  else{mov(rcx,rsi);mov(rdx,r14);lea(r8,ptr[rdi+0x3c]);mov(rax,(P)finalLocation);}
  call(rax);test(al,al);
  for(int i=0;i<6;i++)movdqu(Xbyak::Xmm(i),ptr[rsp+32+16*i]);
  lea(rsp,ptr[rsp+0x88]);pop(r11);pop(r10);pop(r9);pop(r8);pop(rdx);pop(rcx);pop(rax);
 }
 Bridge(int entry){
  using namespace Xbyak;
  Label vanilla,skip;
  if(entry==2){
   test(ax,ax);jle(skip,T_NEAR);
   invoke(2);jnz(skip);
   push(rax);mov(rax,base+IA::shared.refreshValue);movss(xmm0,ptr[rax]);pop(rax);
   movss(ptr[rdi+0xac],xmm0);jump(base+IA::OG::refreshResume);
   L(skip);jump(base+IA::OG::refreshSkip);
   ready();return;
  }
  invoke(entry);
  if(entry){
   jz(vanilla);
   // Reuse game's single-observer path including both flags and actor handle.
   mov(ecx,ptr[rbp-0x71]);jump(base+IA::OG::singleObserver);
   L(vanilla);
   mov(edx,ptr[rsi+0x4c]);lea(rcx,ptr[rdi+0x10]);mov(rax,base+IA::OG::sharedCheck);call(rax);
   test(al,al);jz(skip);jump(base+IA::OG::shareResume);L(skip);jump(base+IA::OG::shareSkip);
  }else{
   or_(ebx,-1);test(byte[rdi+4],1);jz(skip);mov(rcx,ptr[r15+0xb0]);jump(base+IA::OG::locationResume);
   L(skip);jump(base+IA::OG::locationSkip);
  }
  ready();
 }
};
static bool install(){
 static const UInt8 e[]={0x8b,0x56,0x4c,0x48,0x8d,0x4f,0x10,0xe8,0x4f,0x7b,0xf3,0xff,0x84,0xc0,0x74,0x37};
 static const UInt8 c[]={0x83,0xcb,0xff,0xf6,0x47,4,1,0x0f,0x84,0x84,1,0,0,0x49,0x8b,0x8f,0xb0,0,0,0};
 struct Site{P addr;const UInt8* bytes;size_t len;};
 static const UInt8 gate[]={0x66,0x85,0xc0,0x7e,0x79,0xf3,0x0f,0x10,0x05,0x62,0xff,0xa9,0x04,0xf3,0x0f,0x11,0x87,0xac,0,0,0};
 Site sites[]={{base+IA::OG::share,e,sizeof e},{base+IA::OG::location,c,sizeof c},{base+IA::OG::refresh,gate,sizeof gate}};
 for(auto& s:sites)if(memcmp((void*)s.addr,s.bytes,s.len)){
  note("ERROR hook mismatch rva=%llx, incompatible binary or conflicting plugin",s.addr-base);return false;
 }
 static Bridge first(1),second(0),third(2);
 // VirtualProtect operates on pages. The two 1027xxx sites share one page.
 SYSTEM_INFO sys{};GetSystemInfo(&sys);
 const P size=sys.dwPageSize;
 map<P,DWORD> pages;
 for(const auto& s:sites)
  for(P page=s.addr-s.addr%size;page<s.addr+s.len;page+=size)pages.emplace(page,0);
 note("INSTALL sites=3 pages=%zu page_size=%llu",pages.size(),size);flush();
 auto restore=[&](){
  for(auto& [page,old]:pages)if(old){
   DWORD tmp;
   if(!VirtualProtect((void*)page,size,old,&tmp))
    fprintf(logFile,"ERROR page restore rva=%llx win32=%lu\n",page-base,GetLastError());
  }
 };
 for(auto& [page,old]:pages){
  DWORD previous;
  if(!VirtualProtect((void*)page,size,PAGE_EXECUTE_READWRITE,&previous)){
   DWORD error=GetLastError();restore();
   note("ERROR protect page=%llx code=%lu",page-base,error);return false;
  }
  old=previous;
 }
 // Keep every page writable until all three transfers have been installed.
 for(auto& s:sites){
  UInt8 patch[21]={0xff,0x25,0,0,0,0};P dest=(P)(&s==sites?first:&s==sites+1?second:third).getCode();
  memcpy(patch+6,&dest,8);memset(patch+14,0x90,s.len-14);
  memcpy((void*)s.addr,patch,s.len);
 }
 for(auto& [page,old]:pages)if(!FlushInstructionCache(GetCurrentProcess(),(void*)page,size))
  fprintf(logFile,"ERROR cache flush page=%llx win32=%lu\n",page-base,GetLastError());
 restore();
 for(auto& s:sites)fprintf(logFile,"HOOK rva=%llx len=%zu\n",s.addr-base,s.len);
 fflush(logFile);
 return true;
}
