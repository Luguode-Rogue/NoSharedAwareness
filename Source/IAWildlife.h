// Stable local IDs, taken from the official classic master files.
// Technical records and quest factions remain searchable in the full catalog.
struct Animal {
 string zh,en,ru;
 int suggested=-1;
 string category;
};
static const map<string,Animal>& animals(){
 static const map<string,Animal> table=[]{
  map<string,Animal> result;
  auto add=[&](const char* zh,const char* en,const char* ru,initializer_list<Id> ids,
               const char* plugin="Fallout4.esm",int suggested=-1,const char* category=""){
   for(auto id:ids)result.emplace(folded(format("{}|{:06X}",plugin,id)),Animal{zh,en,ru,suggested,category});
  };
  add("犬","Dog","Собака",{0x1c4030,0x1d698},"Fallout4.esm",-1,"iDogs");
  add("恶犬","Vicious dog","Дикая собака",{0x1d15b,0x3578a},"Fallout4.esm",-1,"iDogs");
  add("掠夺者犬","Raider dog","Пёс рейдера",{0x187af9},"Fallout4.esm",-1,"iDogs");
  add("变种猎犬","Mutant hound","Мутантная гончая",{0x948b4,0x90c33},"Fallout4.esm",-1,"iDogs");
  add("鼹鼠","Mole rat","Кротокрыс",{0x31b22,0x1d810},"Fallout4.esm",-1,"iMoleRats");
  add("辐射鹿","Radstag","Рад-олень",{0x267bf,0x7ed1d},"Fallout4.esm",-1,"iRadstags");
  add("狂尸鬼","Feral ghoul","Дикий гуль",{0x77c6c,0x6b4ec},"Fallout4.esm",-1,"iFerals");
  add("发光狂尸鬼","Glowing one","Светящийся гуль",{0xa96bf},"Fallout4.esm",-1,"iFerals");
  add("死亡爪","Deathclaw","Коготь смерти",{0x1e722,0x1db4a},"Fallout4.esm",-1,"iDeathclaws");
  add("妖怪熊","Yao guai","Яо-гай",{0xb3d82,0xa0f2f},"Fallout4.esm",-1,"iBears");
  add("辐射蝎","Radscorpion","Радскорпион",{0x20b89,0x636ab},"Fallout4.esm",-1,"iScorpions");
  add("泥沼蟹","Mirelurk","Болотник",{0x2689d,0x23ffc},"Fallout4.esm",-1,"iMirelurks");
  add("泥沼蟹猎杀者","Mirelurk hunter","Болотник-охотник",{0x64c60},"Fallout4.esm",-1,"iMirelurks");
  add("泥沼蟹王","Mirelurk king","Король болотников",{0xb7f91},"Fallout4.esm",-1,"iMirelurks");
  add("泥沼蟹女王","Mirelurk queen","Матка болотников",{0xe12a6},"Fallout4.esm",-1,"iMirelurks");
  add("辐射蟑螂","Radroach","Радтаракан",{0xedce1,0x4716c});
  add("吸血虫","Bloodbug","Гнус",{0xedce2,0x2456d});
  add("辐射蝇","Bloatfly","Дутень",{0xedce3,0x29463});
  add("刺翼虫","Stingwing","Жалокрыл",{0xedce4,0x5fbb1});
  add("猫","Cat","Кошка",{0xc9acf});
  add("双头牛","Brahmin","Брамин",{0x114a64,0x2047e});
  add("大猩猩","Gorilla","Горилла",{0xd9804});
  const char* coast="DLCCoast.esm";
  add("变异狼","Mutated wolf","Волк",{0x140f1,0x3d077},coast,-1,"iWolves");
  add("刺翼虫","Stingwing","Жалокрыл",{0x3cf1e},coast);
  add("吞噬螈","Gulper","Заглот",{0x2793f,0x247c1},coast,Quiet);
  add("吞噬螈幼体","Young gulper","Молодой заглот",{0x4e28e},coast,Quiet);
  add("雾行者","Fog crawler","Туманник",{0x43223,0x14174},coast,Quiet);
  add("鮟鱇鱼","Angler","Удильщик",{0x958a,0xfeea},coast,Quiet);
  add("寄居蟹","Hermit crab","Рак-отшельник",{0x180a8},coast,Quiet);
  add("辐射鸡","Rad chicken","Рад-курица",{0x3fd66},coast,Quiet);
  add("辐射兔","Rad rabbit","Рад-кролик",{0x3ddde},coast,Quiet);
  const char* nuka="DLCNukaWorld.esm";
  add("辐射蚁","Rad ant","Рад-муравей",{0x4b063,0xce5e},nuka);
  add("洞穴蟋蟀","Cave cricket","Пещерный сверчок",{0xaafe},nuka);
  add("量子死亡爪","Quantum deathclaw","Квантовый коготь смерти",{0xd329},nuka,-1,"iDeathclaws");
  add("大猩猩","Gorilla","Горилла",{0x4cbce},nuka);
  add("刺翼虫","Stingwing","Жалокрыл",{0x33169},nuka);
  add("鳄鱼爪","Gatorclaw","Крокодилокоготь",{0x3637a},nuka,Quiet);
  add("辐射鼠","Rad rat","Рад-крыса",{0xc606},nuka,Warning);
  add("血虫","Bloodworm","Кровочервь",{0xa1a6},nuka,Quiet);
  add("双头野牛","Brahmiluff","Брамилуф",{0x23435},nuka);
  add("虫群","Swarm","Рой",{0xb028},nuka);
  const char* workshop="DLCworkshop01.esm";
  add("驯服生物","Tamed creatures","Приручённые существа",{0x859},workshop);
  add("泥沼蟹","Mirelurk","Болотник",{0xa5b},workshop,Quiet);
  add("泥沼蟹猎杀者","Mirelurk hunter","Болотник-охотник",{0xa8d},workshop,Quiet);
  add("泥沼蟹王","Mirelurk king","Король болотников",{0xa8e},workshop,Quiet);
  for(auto [id,parent]:initializer_list<pair<Id,Id>>{{0xa52,0x2047e},{0xa54,0x6b4ec},{0xa56,0xd9804},
    {0xa5c,0x636ab},{0xa5d,0x7ed1d},{0xa5f,0xa0f2f},{0xa61,0x29463},{0xa62,0x2456d},{0xa63,0x4716c},
    {0xa64,0x5fbb1},{0xc78,0x1db4a},{0xc79,0xc9acf},{0xc7c,0x3578a},{0xc7d,0x187af9},{0xc7f,0x1d810},{0xc82,0x90c33}}){
   result.emplace(format("dlcworkshop01.esm|{:06x}",id),result.at(format("fallout4.esm|{:06x}",parent)));
  }
  return result;
 }();
 return table;
}
