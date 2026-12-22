"""Generate native MCM root controls and left-hand category pages."""
from pathlib import Path
import json
root=Path(__file__).resolve().parent.parent/'_v14_test'
for folder in ('F4SE/Plugins','MCM/Config/IsolatedAwareness','MCM/Settings'):
 (root/folder).mkdir(parents=True,exist_ok=True)


pages={title:[] for title in ('全局设置','人类与组织','野生生物','生物规则编辑','电子通信','等级与倍率','尸体警戒','自定义规则','旧版五槽','诊断与重载')}
defaults={}
def strings(s):
 parts=s.split('|')
 return parts[lang] if len(parts)==3 else s
def row(kind,label,**opts):
 item=dict(type=kind,text=strings(label),groupCondition=lang+1,**opts)
 if 'iaKey' in item:item['iaKey']=str(lang)+item['iaKey']
 controls.append(item)
 return item
def heading(s):
 if controls and controls[-1]['groupCondition']==lang+1 and controls[-1]['type']!='section':row('spacer','')
 row('section',s)
def page(name,title,panel=None):
 global controls
 controls=pages[name]
 # The native bridge uses a page-local marker for each independent editor.
 row('section',title,**({'iaKey':panel} if panel else {}))
def note(s):row('text',s)
def native(name,title,value,bounds=None,choices=None,help='',section='Settings'):
 defaults.setdefault(section,{})[name]=value
 t=name[0]
 kind,source={'b':('switcher','Bool'),'i':('slider','Int'),'f':('slider','Float'),'s':('textinput','String')}[t]
 opt=dict(sourceType='ModSetting'+source)
 if section in ('Groups','Tiers') and t=='f':kind='textinputFloat'
 if bounds:opt.update(zip(('min','max','step'),bounds))
 if choices:
  kind='stepper';opt['options']=[strings(v) for v in choices]
 row(kind,title,id=name+':'+section,valueOptions=opt,help=strings(help))
def button(cmd,label,help=''):
 return row('button',label,iaKey=cmd,help=strings(help),
   action=dict(type='CallExternalFunction',plugin='IsolatedAwareness',function='Inline',params=[lang,cmd]))
def output(key,s):row('text',s,iaKey=key)
def inputbox(k,title,value='',hint=''):
 row('textinput',title,iaKey=k,valueString=value,help=strings(hint).replace("¦",chr(124)))
def choice(k,title,values,value=0,help=''):
 row('stepper',title,iaKey=k,value=value,help=strings(help),valueOptions=dict(options=[strings(v) for v in values]))

modes=['不发送|Silent|Молчать','仅危险|Danger|Опасность','最后位置|Last sighting|Позиция']
inherit='继承|Inherit|Наслед.'
yesno=['关|Off|Выкл.','开|On|Вкл.']
groups=[('Civil','居民|Civilians|Жители',4,5),('Raider','掠夺者|Raiders|Рейдеры',3,5),
 ('Militia','义勇军和守卫|Minutemen and guards|Минитмены и охрана',2,6),
 ('Mutant','超级变种人|Super mutants|Супермутанты',2,6),
 ('Gunner','枪手、铁路及第三方|Gunners, Railroad, mods|Стрелки, Подземка, моды',1,7),
 ('Elite','兄弟会及学院|Brotherhood and Institute|Братство и Институт',0.5,7)]
def rule_editor(wildlife):
 def home(cmd,title,tip):
  button(cmd,title,tip)['iaHome']=True
 if wildlife:
  home('animals','按生物名称查找|Find a creature|Найти существо','可选种族或生物阵营。第三方目录也包含其他种族。|Includes mod races beyond wildlife.|Включает и другие расы модов.')
  home('suggest','查看未分类建议|Review suggestions|Предложения','选择后可修改，保存才生效。|Review before saving.|Измените и сохраните для применения.')
 else:
  note('整组设置请到「人类与组织」。这里只改指定对象。|For whole groups use Humans and Factions.|Для целой группы откройте Люди и фракции.')
  controls[-1]['iaHome']=True
  home('saved','我的规则|My rules|Мои правила','选择已保存规则，可修改、停用、复制、迁移或删除。|Edit, disable, copy, move or delete a saved rule.|Изменить, отключить, копировать, перенести или удалить.')
  heading('新建或修改|Create or edit|Создать или изменить')
  for r in controls[-2:]:r['iaHome']=True
  home('fact','按阵营|Faction|Фракция','适用于指定阵营的成员。|Members of one faction.|Для членов одной фракции.')
  home('race','按种族|Race|Раса','同一种族可属于不同阵营。|Across factions.|Во всех фракциях.')
  home('pair','指定阵营中的某个种族|Race within a faction|Раса во фракции','先选阵营，再选种族。|Select faction then race.|Сначала фракция, затем раса.')
  heading('高级管理|Advanced|Дополнительно')
  for r in controls[-2:]:r['iaHome']=True
  home('members','按组查找阵营|Find faction by group|Поиск фракции по группе','只列出所选组的阵营。|Filter by group.|Только выбранная группа.')
  home('external','查看外部覆盖（只读）|External overrides (read only)|Внешние правила (чтение)','来自 Overrides.ini，不能在此修改。|From Overrides.ini.|Из Overrides.ini.')
 button('cancel','返回|Back|Назад','有修改时再点一次才丢弃。|Press twice to discard edits.|Дважды для сброса изменений.')['iaShow']='back'
 output('context','—')
 controls[-1]['iaShow']='context'
 output('notice','—')
 controls[-1]['iaShow']='notice'
 start=len(controls)
 choice('source','来源|Source|Источник',['全部|All|Все','本体|Base|Игра','Far Harbor','Nuka-World','Workshop','第三方|Mods|Моды','Automatron'])
 choice('record','生物目录筛选|Wildlife filter|Фильтр животных',['全部|All|Все','阵营|Factions|Фракции','种族|Races|Расы','仅已识别生物|Known animals|Известные животные'],value=3)
 choice('group','阵营组|Faction group|Группа фракций',[g[1] for g in groups],help='仅列出所选组的阵营，不会改变所属阵营。|Used for previews and group searches. Membership is unchanged.|Для примера и фильтрации. Не меняет фракцию.')
 inputbox('query','名称或编号|Name or ID|Имя или ID','','支持中文名、插件名、EditorID 或本地编号。|Name, plugin, EditorID or local ID.|Имя, плагин, EditorID или номер.')
 button('search','搜索 / 刷新结果|Search / refresh|Поиск / обновить')
 output('count','名称可留空，点搜索列出全部。|Leave name blank to list all.|Пустое имя покажет всё.')
 for r in controls[start:]:r['iaShow']={'record':'animals','group':'members'}.get(r.get('iaKey','')[1:],'find')
 for i in range(10):button('pick'+str(i),'')['iaResult']=True
 button('prev','上一批结果|Previous results|Назад')['iaShow']='paging'
 button('next','下一批结果|Next results|Далее')['iaShow']='paging'
 output('target','—')
 controls[-1]['iaShow']='target'
 button('confirmTransfer','确认复制或迁移|Confirm copy or move|Подтвердить перенос','迁移将移除原规则。|Moving removes the original.|Перенос удалит исходное правило.')['iaShow']='target'
 start=len(controls)
 output('selected','—')
 output('detail','—')
 output('status','—')
 edit=len(controls)
 choice('Enabled','启用该规则|Rule enabled|Включить правило',yesno,1,help='关掉此项会忽略整条规则。禁止发送请改发送方式。|Off ignores this rule. Use report type to silence.|Выкл. игнорирует правило. Для тишины измените тип сообщения.')
 choice('Mode','发送方式|Report type|Тип сообщения',[inherit]+modes,help='允许发送关闭时不发消息。仅危险不会报告位置。|Send must be allowed. Danger omits position.|Нужна передача. Тревога без координат.')
 for key,title in [('Send','允许发送|Send|Передавать'),('Receive','允许接收|Receive|Принимать'),('Relay','允许转述|Relay|Пересылать'),('Sound','示警音效|Sound|Звук')]:
  choice(key,title,[inherit]+yesno)
 choice('Curve','规则曲线|Rule curve|Кривая правила',[inherit,'0','1','2'])
 hint='留空继承，延迟 0～600 秒，半径 0～1000 米。|Blank inherits. 0–600 s or 0–1000 m.|Пусто — наследовать. 0–600 с или 0–1000 м.'
 inputbox('DelaySeconds','延迟（秒）|Delay (s)|Задержка (с)','',hint)
 inputbox('RadiusMeters','半径（米）|Radius (m)|Радиус (м)','',hint)
 button('save','保存|Save|Сохранить')
 button('manage','管理此规则|Manage rule|Управление','复制、迁移或删除已保存规则。|Copy, move or delete.|Копировать, перенести или удалить.')
 heading('传播预览|Estimate|Расчёт')
 choice('example','预览用阵营组|Example group|Группа примера',[g[1] for g in groups],help='仅影响估算，不更改阵营。|Estimate only.|Только для расчёта.')
 inputbox('level','预览对象等级|Preview level|Уровень','45')
 button('preview','计算传播范围|Preview range|Рассчитать радиус')
 preview=len(controls)
 output('result','—')
 output('origin','—')
 for name in ('limits','channels','signal','rights','sources'):output(name,'—')
 manage=len(controls)
 button('copy','复制到其他对象|Copy to another target|Копировать для другой цели')
 button('move','迁移到其他对象|Move to another target|Перенести на другую цель')
 button('delete','删除（点两次）|Delete (twice)|Удалить (дважды)')
 for r in controls[start:edit]:r['iaShow']='selected'
 for r in controls[edit:preview]:r['iaShow']={'example':'example','manage':'saved'}.get(r.get('iaKey','')[1:],'edit')
 for r in controls[preview:manage]:r['iaShow']='preview'
 for r in controls[manage:]:r['iaShow']='manage'

for lang in range(3):
 controls=pages['全局设置']
 heading('孤立警戒系统   /   15.6|Isolated Awareness   /   15.6|Изолированная тревога   /   15.6')
 controls[-1]['iaKey']=str(lang)+'general'
 button('active','查看当前生效模式|Show applied mode|Показать текущий режим','显示上一次载入的模式。退出菜单后应用普通设置。|Shows loaded mode. Close menu to apply settings.|Загруженный режим. Закройте меню для применения.')
 output('activeMode','—')
 controls[-1]['iaShow']='data'
 native('bEnabled','启用孤立警戒|Enable isolation|Включить изоляцию',1,help='关闭后恢复原版情报共享。|Off restores vanilla sharing.|Выкл. возвращает обычный обмен.')
 native('bIsolated','禁止一切警报传播|Block all reports|Запретить все сообщения',0,help='保持上方总开关开启。仅保留自身感知，禁止广播、转述和同步。|Keep the mod enabled. Blocks reports, relays and sync.|Оставьте мод включённым. Блокирует сообщения, пересылку и сеть.')
 note('关闭模组恢复原版共享。完全隔离需同时开启上面两项。|Off restores vanilla. Both on block all reports.|Оба включены — полная изоляция.')
 heading('警报传播|Reports|Оповещения')
 native('fRepeatSeconds','再次目击间隔（秒）|Re-report gap (s)|Повторный контакт (с)',2,(0,10,0.5),help='失去视野至少这么久，重新看见才再次报告。|Minimum time out of sight before reporting again.|Минимальное время потери цели до повторного сообщения.')
 native('bPositions','通报最后目击位置|Report last sighting|Передача позиции',1)
 native('bWarnings','发送危险警告|Danger warnings|Предупреждения',1)
 native('bSound','播放示警音效|Warning sounds|Звуки тревоги',1)
 native('iWallPercent','遮挡后保留半径 %|Occluded radius %|Радиус за преградой %',50,(0,100,5),help='0 完全阻断，100 不衰减。电子通信不受影响。|0 blocks, 100 retains full range. Electronics unaffected.|0 блокирует, 100 сохраняет радиус. Не влияет на сеть.')

 heading('二次转述 · 关闭后下方倍率与延迟无效|Relay · off ignores range and delay|Пересылка · выкл. отключает параметры')
 native('bRelay','允许二次转述|Allow one relay|Разрешить пересылку',1)
 native('iRelayPercent','转述半径倍率（%）|Relay range (%)|Радиус пересылки (%)',100,(0,200,5),help='以转述者的实际半径为基准，仅转发一次危险警告。|Based on sender range. Only one danger relay.|От радиуса отправителя. Одно предупреждение.')
 native('fRelayExtra','额外延迟（秒）|Extra delay (s)|Доп. задержка (с)',0,(0,30,.25),help='叠加在转述者自身延迟上。|Added to the relay sender delay.|Добавляется к задержке отправителя.')
 page('尸体警戒','尸体警戒|Body discovery|Обнаружение тел')
 native('bBodyScan','检测友方尸体|Detect allied bodies|Искать тела союзников',1)
 native('fBodyRadius','能看到多远的尸体（米）|Detection distance (m)|Дистанция (м)',10,(1,50,0.5))
 note('需空闲、同空间、友方且视线可达。每轮只通报最近一具。|Idle allies in sight and same space. Nearest new body per scan.|Нужны видимость и общий мир. Сообщение о ближайшем теле.')
 native('iBodyMode','发现尸体时|Reaction|Реакция',0,choices=['警觉并通报|Alert and report|Тревога и связь','仅观察|Observe|Наблюдать','仅自身警觉|Finder only|Только сам'])
 independent='-1 继承发送者数值，非负值为最终值。|−1 inherits the sender value. Other values are final.|−1 наследует значение отправителя. Иначе итоговое значение.'
 native('fBodyRange','通报半径（米，仅通报时）|Body report range (m)|Радиус сообщения (м)',-1,(-1,100,1),help=independent)
 native('fBodyDelay','尸体通报延迟（秒）|Body report delay (s)|Задержка сообщения (с)',-1,(-1,60,1),help=independent)
 native('fScanSeconds','扫描周期（秒）|Scan period (s)|Период проверки (с)',.9,(.2,5,.1),help='按游戏任务采样。缩短间隔会提高扫描频率。|Sampled on game ticks. Shorter intervals increase work.|Меньше интервал — чаще проверка.')
 native('iBodyAngle','水平视野（度）|Horizontal view (°)|Угол обзора (°)',180,(10,360,5),help='180 为前方半圆，360 为全周。始终要求视线可达。|180 front half, 360 all around. Requires sight.|180 перед собой, 360 вокруг. Нужна видимость.')
 page('电子通信','机器人与合成人|Robots and synths|Роботы и синты')
 native('bElectronic','启用电子通信|Electronic communication|Электронная связь',1)
 native('bMachineReports','机器人电子报告|Robot reports|Сообщения роботов',1)
 native('fMachineDelay','机器人延迟（秒）|Robot delay (s)|Задержка роботов (с)',0,(0,10,0.25))
 native('bSynthReports','合成人电子报告|Synth reports|Сообщения синтов',1)
 native('fSynthDelay','合成人延迟（秒）|Synth delay (s)|Задержка синтов (с)',0,(0,10,0.25))
 native('fMachineRange','机器人报告半径（米）|Robot report range (m)|Радиус роботов (м)',-1,(-1,100,1),help=independent)
 native('fSynthRange','合成人报告半径（米）|Synth report range (m)|Радиус синтов (м)',-1,(-1,100,1),help=independent)
 heading('机器同步 · 关闭独立半径时沿用发送者半径|Sync · uses sender range unless overridden|Сеть · по умолчанию радиус отправителя')
 native('bSync','同阵营机器同步|Robot network|Сеть роботов',1,help='需要电子通信与位置通报，合成人不参与。|Requires radio and positions. No synths.|Нужны связь и позиции. Без синтов.')
 native('bSyncTrust','同步检定接收概率|Apply trust to sync|Проверка шанса сети',0,help='每次目击对每个接收者只检定一次。同步需要电子通信和位置通报。|Roll once per sighting and recipient. Requires radio and positions.|Одна проверка на контакт и получателя. Нужны связь и позиции.')
 native('fSyncDelay','同步延迟（秒）|Sync delay (s)|Задержка сети (с)',0,(0,10,0.25))
 native('bOwnSyncRadius','使用独立同步半径|Separate sync range|Отдельный радиус',0)
 native('fSyncRadius','同步半径（米）|Sync radius (m)|Радиус сети (м)',7,(0,30,0.25))

 page('野生生物','群居生物与狂尸鬼|Pack animals and ferals|Стайные животные и гули')
 for key,label,mode in [
  ('Dogs','犬类与变种猎犬|Dogs and mutant hounds|Собаки и мутанты',1),
  ('MoleRats','鼹鼠|Mole rats|Кротокрысы',1),
  ('Radstags','辐射鹿|Radstags|Рад-олени',1),
  ('Wolves','变异狼|Mutant wolves|Волки',1),
  ('Ferals','狂尸鬼与发光种|Feral ghouls and glowing ones|Дикие и светящиеся гули',1),
  ('Deathclaws','死亡爪|Deathclaws|Когти смерти',0),
  ('Bears','妖怪熊|Yao guai|Яо-гаи',0),
  ('Scorpions','辐射蝎|Radscorpions|Радскорпионы',0),
  ('Mirelurks','泥沼蟹及变种|Mirelurks and variants|Болотники и подвиды',0)]:
  if key=='Deathclaws':heading('大型生物|Large creatures|Крупные существа')
  native('i'+key,label,mode,choices=modes,section='Wildlife',
   help='只改变该类生物发送的情报，不改变敌友关系。单独规则优先。开启报告不会自动开启音效。|Report type only. Rules override. Sound is separate.|Только тип сообщения. Личные правила важнее.')
 heading('其他生物|Other creatures|Прочие существа')
 native('iUnknownMode','第三方未分类种族（含人形）|Unmapped mod races|Прочие расы модов',2,choices=modes)
 native('iOfficialMode','未分类官方生物|Unmapped official animals|Прочие животные игры',0,choices=['沿用原值|Original|Как раньше']+modes,help='仅影响内置生物表里尚未分类的官方种族。|Only unmapped official races in the wildlife list.|Только известные животные игры без категории.')
 page('生物规则编辑','查找生物|Find creatures|Поиск существ','wildlife')
 rule_editor(wildlife=True)

 controls=pages['人类与组织']
 page('人类与组织','选择要调整的阵营组|Choose a faction group|Выберите группу','teams')
 for n,(_,title,_,_) in enumerate(groups):
  home=button('team'+str(n),title,'设置本组延迟、距离和权限。|Edit this group’s delay, range and permissions.|Задержка, дальность и права группы.')
  home['iaHome']=True
 button('teamsBack','返回阵营组列表|Back to groups|Назад к группам','普通设置由 MCM 保存。|MCM saves group settings.|Настройки сохраняет MCM.')['iaShow']='back'
 for n,(key,title,delay,radius) in enumerate(groups):
  start=len(controls)
  heading(title)
  def groupoption(k,label,v,*a,**kw):
   from menu_labels import hints
   field={'fDelaySeconds':'Delay','fRadiusMeters':'Radius','bSend':'Send','bReceive':'Receive','bRelay':'Relay','iCurve':'iCurve'}
   detail=kw.pop('help',None) or hints[field[k]]
   native(k[0]+key+k[1:],label,v,*a,section='Groups',help=strings(title)+' · '+strings(detail),**kw)
  groupoption('fDelaySeconds','通知延迟（秒）|Delay (s)|Задержка (с)',delay,(0,600,0.01))
  groupoption('fRadiusMeters','传播半径（米）|Radius (m)|Радиус (м)',radius,(0,1000,0.01))
  for k,label in [('bSend','允许发送|Send|Передавать'),('bReceive','允许接收|Receive|Принимать'),('bRelay','允许转述|Relay|Пересылать')]:
   groupoption(k,label,1)
  groupoption('bSound','允许示警音效|Allow sounds|Разрешить звук',1,help='还需开启全局音效。电子通信无示警声。|Requires global sounds. Electronic reports are silent.|Нужен общий звук. Радиосвязь без звука.')
  groupoption('iCurve','动态曲线（-1 继承）|Curve (-1 inherits)|Кривая (-1 из файла)',-1,(-1,2,1),help='-1 读取 Rules.ini。当前中高档分界见诊断页阵营实值。|-1 uses Rules.ini. See group thresholds in Diagnostics.|-1 из Rules.ini. Пороги групп в диагностике.')

  for r in controls[start:]:r['iaShow']='team'+str(n)
 page('等级与倍率','等级、倍率与可信度|Levels, multipliers and trust|Уровни, множители и доверие','curves')
 native('bDynamic','使用动态等级表|Dynamic levels|Динамические уровни',0)
 defaults['Settings'].update(iMedium=20,iHigh=40)
 button('loadLimits','读取固定分界|Read fixed tiers|Прочитать пороги','先读取再编辑，两项一起保存。|Read first. Save both together.|Сначала прочитайте. Сохранение обоих порогов.')
 inputbox('iMedium','固定中档起点|Medium starts at|Средний уровень','','1～65534，必须低于高档。|1–65534, below high.|1–65534, ниже высокого.')
 inputbox('iHigh','固定高档起点|High starts at|Высокий уровень','','2～65535，必须高于中档。|2–65535, above medium.|2–65535, выше среднего.')
 button('saveLimits','保存两档分界|Save both thresholds|Сохранить пороги','校验通过后一起写入。|Write both after validation.|Проверить и сохранить оба порога.')
 output('limitStatus','—')
 note('倍率由 MCM 保存。-1 继承 Rules.ini，1 为原值。|−1 inherits Rules.ini. 1 keeps base values.|−1 из Rules.ini, 1 без изменений.')
 for i,t in enumerate(['低档|Low|Низкий','中档|Medium|Средний','高档|High|Высокий']):
  heading(t)
  native(f'fDelay{i}','延迟倍率|Time multiplier|Время',-1,(-1,100,0.05),section='Tiers')
  native(f'fRadius{i}','半径倍率|Radius multiplier|Радиус',-1,(-1,100,0.05),section='Tiers')
 heading('接收概率 · 按双方档位差|Acceptance by tier gap|Шанс по разнице рангов')
 for i in range(3):
  native(f'iAccept{i}',['接收者同档或更低 %|Equal or lower %|Равный или ниже %','接收者高一档 %|One tier above %|На ранг выше %','接收者高两档 %|Two tiers above %|На два ранга выше %'][i],[100,50,0][i],(0,100,1),section='Tiers')
 heading('动态等级曲线|Level curves|Кривые уровней')
 choice('curveIndex','曲线编号|Curve|Кривая',['0','1','2'])
 inputbox('node','节点序号|Node number|Номер точки','1')
 button('loadNode','读取节点|Read node|Прочитать точку')
 output('nodeInfo','—')
 output('neighbors','—')
 inputbox('threshold','玩家等级|Player level|Уровень игрока')
 inputbox('template','模板等级|Template level|Уровень шаблона')
 button('setNode','保存节点|Save node|Сохранить точку')
 button('insert','在此后插入节点|Insert after|Вставить после')
 button('remove','删除节点（再次点击确认）|Delete node (press twice)|Удалить точку (дважды)')
 button('inherit','整条曲线恢复继承（点两次）|Reset entire curve (twice)|Сброс всей кривой (дважды)')
 output('curveStatus','—')
 page('自定义规则','自定义规则|Custom rules|Свои правила','rules')
 rule_editor(wildlife=False)
 page('旧版五槽','旧版阵营设置|Legacy faction slots|Старые слоты фракций','slots')
 note('仅用于维护旧存档的五个槽位。新规则请到「自定义规则」。|For older setups. Use Custom Rules for new entries.|Для старых настроек. Новые записи в разделе своих правил.')
 for i in range(1,6):defaults['Slot'+str(i)]=dict(sFaction='',fDelay=1,fRadius=7,bUse=0)
 choice('slotIndex','槽位编号|Slot|Слот',['1','2','3','4','5'],help='选择后点击读取。|Select then read.|Выберите и прочитайте.')
 button('loadSlot','读取所选槽|Read slot|Прочитать слот','读取会替换未保存的槽位输入。|Reading replaces the unsaved slot draft.|Загрузка заменит несохранённый ввод.')
 inputbox('sFaction','阵营标识|Faction key|Ключ фракции','','例如 Fallout4.esm¦01CBED。启用后覆盖同阵营规则。|Example Fallout4.esm¦01CBED. Overrides faction fields.|Пример Fallout4.esm¦01CBED. Выше правил фракции.')
 inputbox('fDelay','通知延迟（秒）|Delay (s)|Задержка (с)','','该阵营等待多久再通报，0～600 秒。|Faction report delay, 0–600 s.|Задержка фракции, 0–600 с.')
 inputbox('fRadius','传播半径（米）|Radius (m)|Радиус (м)','','该阵营能通知多远的友军，0～1000 米。|Faction alert range, 0–1000 m.|Дальность фракции, 0–1000 м.')
 choice('bUse','启用此槽|Enable slot|Включить слот',yesno,help='停用保留字段。|Disabling retains fields.|Отключение сохраняет поля.')
 button('saveSlot','保存所选槽|Save slot|Сохранить слот','一起保存标识、延迟、半径和开关。|Save all slot fields together.|Сохранить все поля слота.')
 output('slotStatus','—')
 page('诊断与重载','诊断与重载|Diagnostics and reload|Диагностика и загрузка','diagnostics')
 note('点刷新查看状态和记录。无记录时请先触发警报。|Refresh to see the current state and reports.|Обновите для просмотра состояния и событий.')
 start=len(controls)
 button('diagnose','刷新最近传播判定|Refresh last decision|Обновить решение')
 for n in range(4):output('diag'+str(n),'—')
 heading('阵营实值 · 中高分界与低中高档|Group thresholds and tier values|Пороги и значения групп')
 note('普通目击报告 · 延迟秒数 / 半径米数，未叠加个体规则。|Sight reports, seconds / metres, before custom rules.|Контакт, секунды / метры, до личных правил.')
 for n in range(6):output('group'+str(n),'—')
 heading('最近十条传播记录|Last ten reports|Последние десять сообщений')
 for n in range(10):output('history'+str(n),'—')
 choice('eventIndex','查看第几条|Entry number|Номер записи',[str(i) for i in range(1,11)],help='选择记录后点击下方按钮。|Choose an entry then press below.|Выберите запись и нажмите ниже.')
 button('summary','查看记录详情|Show details|Подробнее','显示该通道的代表目标及判定。|Show a representative recipient and decision.|Показать получателя и решение.')
 for n in range(4,10):output('diag'+str(n),'—')

 for idx,r in enumerate(controls[start:],start):
  key=r.get('iaKey','')[1:]
  if key!='diagnose' and key.startswith(('diag','group','history')):r['iaShow']='data'
  elif key in ('eventIndex','summary'):r['iaShow']='history'
  elif not key:r['iaShow']='groups' if idx<next(i for i,x in enumerate(controls) if x.get('iaKey')==str(lang)+'group0') else 'history'
 button('reload','重新读取配置|Reload settings|Перечитать настройки')
 heading('日志记录|Logging|Журнал')
 native('bVerbose','记录范围与阵营排除|Log exclusions|Журнал исключений',1)
 native('bBodyTrace','记录尸体事件轨迹|Trace body discoveries|Траектории при обнаружении',0)
 native('bTraceCombat','跟踪警报接收者|Track report recipients|Отслеживать получателей',1,help='记录接收后 1、4、10 秒的行动。|Log activity after 1, 4 and 10 seconds.|Запись через 1, 4 и 10 секунд.')
 native('bTracePerf','记录性能统计|Log performance|Журнал нагрузки',1,help='控制性能和周期统计日志，不影响错误报告。|Periodic statistics. Errors remain visible.|Периодическая статистика. Ошибки остаются.')
 native('bTracePosition','记录位置修正|Log position corrections|Журнал коррекции позиции',1,help='控制最终位置的详细记录。|Log final position details.|Подробности конечной позиции.')

from menu_labels import localize
menu_pages=localize(pages)
settings=[]
for section,values in defaults.items():
 settings.append('['+section+']')
 settings.extend(f'{k}={v}' for k,v in values.items())
cfg=root/'MCM/Config/IsolatedAwareness'
menu=dict(modName='IsolatedAwareness',displayName='孤立警戒系统',minMcmVersion=1,pluginRequirements=[],
          pages=menu_pages)
(cfg/'config.json').write_bytes(json.dumps(menu,ensure_ascii=False,indent=2).encode('utf8'))
for file in (cfg/'settings.ini',root/'MCM/Settings/IsolatedAwareness.ini'):
 file.write_text('\n'.join(settings)+'\n',encoding='ascii')
plugins=root/'F4SE/Plugins'
(plugins/'IsolatedAwareness.Rules.ini').write_text('''; Each pair is list threshold:actual template level. Keep both columns increasing.
[Curves]
0=1:1,4:4,9:9,14:14,21:21,30:30,39:39
1=1:8,14:14,22:22,30:30,38:38,46:46,58:58,70:70,82:82,94:94
2=1:12,16:18,22:25,28:32,35:38,42:44,48:54,58:64,68:74
[Multipliers]
Delay=1,0.75,0.5
Radius=1,1.25,1.5
[Civil]
Curve=0
[Raider]
Curve=0
[Militia]
Curve=0
[Mutant]
Curve=2
[Gunner]
Curve=1
[Elite]
Curve=1
''',encoding='ascii')
(plugins/'IsolatedAwareness.Overrides.ini').write_text('''; Stable faction key from IsolatedAwareness.Factions.txt, local ID padded to 6 hex digits.
; Only specify changed fields. First matching section wins.
; [AmericaRising2.esm|01EFAB]
; RadiusMeters=5
; DelaySeconds=1
; Curve=1
''',encoding='ascii')
