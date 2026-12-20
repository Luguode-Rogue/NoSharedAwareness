"""Generate native MCM root controls and left-hand category pages."""
from pathlib import Path
import json
root=Path(__file__).resolve().parent.parent/'_v14_test'
for folder in ('F4SE/Plugins','MCM/Config/IsolatedAwareness','MCM/Settings'):
 (root/folder).mkdir(parents=True,exist_ok=True)

main=[]
pages={title:[] for title in ('人类与组织','野生生物','电子通信','等级与倍率','尸体警戒','自定义规则','诊断与恢复')}
defaults={}
def strings(s):
 parts=s.split('|')
 return parts[lang] if len(parts)==3 else s
def row(kind,label,**opts):
 item=dict(type=kind,text=strings(label),groupCondition=lang+1,**opts)
 if 'iaKey' in item:item['iaKey']=str(lang)+item['iaKey']
 controls.append(item)
 return item
def heading(s):row('section',s)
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
 row('textinput',title,iaKey=k,valueString=value,help=strings(hint))
def choice(k,title,values,value=0):
 row('stepper',title,iaKey=k,value=value,valueOptions=dict(options=[strings(v) for v in values]))

modes=['不发送|Silent|Молчать','仅危险|Danger|Опасность','最后位置|Last sighting|Позиция']
inherit='继承|Inherit|Наслед.'
yesno=['关|Off|Выкл.','开|On|Вкл.']
groups=[('Civil','居民|Civilians|Жители',4,5),('Raider','掠夺者|Raiders|Рейдеры',3,5),
 ('Militia','义勇军和守卫|Minutemen and guards|Минитмены и охрана',2,6),
 ('Mutant','超级变种人|Super mutants|Супермутанты',2,6),
 ('Gunner','枪手、铁路及第三方|Gunners, Railroad, mods|Стрелки, Подземка, моды',1,7),
 ('Elite','兄弟会及学院|Brotherhood and Institute|Братство и Институт',0.5,7)]
def rule_editor(wildlife):
 note('选择范围后点搜索，结果和编辑项都在下方。|Search and select a result to edit it below.|Выберите результат поиска для правки ниже.')
 if wildlife:
  choice('wildCatalog','查找范围|Find|Поиск',['野生生物|Wildlife|Животные','未分类建议|Suggestions|Предложения'])
 else:
  choice('catalog','查找范围|Find|Поиск',['野生生物|Wildlife|Животные','全部阵营|Factions|Фракции','全部种族|Races|Расы','已保存|Saved|Свои','Overrides.ini','组合·阵营|Pair: faction|Пара: фракция','组合·种族|Pair: race|Пара: раса','未分类建议|Suggestions|Предложения','阵营组成员|Group members|Члены группы'],value=3)
 choice('source','来源|Source|Источник',['全部|All|Все','本体|Base|Игра','Far Harbor','Nuka-World','Workshop','第三方|Mods|Моды','Automatron'])
 choice('record','生物记录类型|Wildlife type|Тип животных',['全部|All|Все','FACT','RACE'])
 choice('group','阵营组 / 预览|Group / preview|Группа / пример',[g[1] for g in groups])
 inputbox('query','名称或编号|Name or ID|Имя или ID','','支持中文名、插件名、EditorID 或本地编号。|Name, plugin, EditorID or local ID.|Имя, плагин, EditorID или номер.')
 button('search','搜索 / 刷新结果|Search / refresh|Поиск / обновить')
 output('count','尚未搜索|No search yet|Нет поиска')
 for i in range(10):button('pick'+str(i),str(i+1)+'   —')
 button('prev','上一批结果|Previous results|Назад')
 button('next','下一批结果|Next results|Далее')
 heading('规则编辑|Edit rule|Правка правила')
 output('selected','未选择记录|No selection|Нет записи')
 output('detail','—')
 output('status','—')
 choice('Enabled','启用该规则|Rule enabled|Включить правило',yesno,1)
 choice('Mode','发送方式|Report type|Тип сообщения',[inherit]+modes)
 for key,title in [('Send','允许发送|Send|Передавать'),('Receive','允许接收|Receive|Принимать'),('Relay','允许转述|Relay|Пересылать'),('Sound','示警音效|Sound|Звук')]:
  choice(key,title,[inherit]+yesno)
 choice('Curve','规则曲线|Rule curve|Кривая правила',[inherit,'0','1','2'])
 hint='留空继承。|Leave blank to inherit.|Пусто — наследовать.'
 inputbox('DelaySeconds','延迟（秒）|Delay (s)|Задержка (с)','',hint)
 inputbox('RadiusMeters','半径（米）|Radius (m)|Радиус (м)','',hint)
 inputbox('level','预览对象等级|Preview level|Уровень','45')
 button('preview','计算传播范围|Preview range|Рассчитать радиус')
 output('result','—')
 output('origin','—')
 button('save','保存此条规则|Save rule|Сохранить правило')
 button('cancel','取消此条修改|Discard edits|Отменить правки')
 button('copy','复制到下一条选中记录|Copy to next selection|Копировать в выбранную запись')
 button('move','重新绑定到下一条记录|Rebind to next selection|Переназначить запись')
 button('delete','删除此条规则（再次点击确认）|Delete rule (press twice)|Удалить правило (дважды)')
 output('notice','—')

for lang in range(3):
 controls=main
 heading('孤立警戒系统   /   15.2|Isolated Awareness   /   15.2|Изолированная тревога   /   15.2')
 native('bEnabled','启用孤立警戒|Enable isolation|Включить изоляцию',1,help='关闭后恢复原版情报共享。|Off restores vanilla sharing.|Выкл. возвращает обычный обмен.')
 native('bIsolated','禁止一切警报传播|Block all reports|Запретить все сообщения',0,help='保持上方总开关开启。仅保留自身感知，禁止广播、转述和同步。|Keep the mod enabled. Blocks reports, relays and sync.|Оставьте мод включённым. Блокирует сообщения, пересылку и сеть.')
 native('bPositions','通报最后目击位置|Report last sighting|Передача позиции',1)
 native('bWarnings','发送危险警告|Danger warnings|Предупреждения',1)
 native('bRelay','允许二次转述|Allow one relay|Разрешить пересылку',1)
 native('bSound','播放示警音效|Warning sounds|Звуки тревоги',1)
 native('iWallPercent','遮挡后保留半径 %|Occluded radius %|Радиус за преградой %',50,(0,100,5),help='0 完全阻断，100 不衰减。电子通信不受影响。|0 blocks, 100 retains full range. Electronics unaffected.|0 блокирует, 100 сохраняет радиус. Не влияет на сеть.')

 page('尸体警戒','尸体警戒|Body discovery|Обнаружение тел')
 native('bBodyScan','检测友方尸体|Detect allied bodies|Искать тела союзников',1)
 native('fBodyRadius','发现距离（米）|Detection distance (m)|Дистанция (м)',10,(1,50,0.5))
 native('iBodyMode','发现尸体时|Reaction|Реакция',0,choices=['正常|Normal|Обычно','仅观察|Observe|Наблюдать','仅自身警觉|Finder only|Только сам'])
 page('电子通信','机器人与合成人|Robots and synths|Роботы и синты')
 native('bElectronic','启用电子通信|Electronic communication|Электронная связь',1)
 native('bMachineReports','机器人电子报告|Robot reports|Сообщения роботов',1)
 native('fMachineDelay','机器人延迟（秒）|Robot delay (s)|Задержка роботов (с)',0,(0,10,0.25))
 native('bSynthReports','合成人电子报告|Synth reports|Сообщения синтов',1)
 native('fSynthDelay','合成人延迟（秒）|Synth delay (s)|Задержка синтов (с)',0,(0,10,0.25))
 native('bSync','同阵营机器同步|Robot network|Сеть роботов',1,help='独立于普通电子报告，同步延迟为零时才实时共享。|Separate from reports. Only zero delay shares live positions.|Отдельный канал. Текущая позиция только без задержки.')
 native('fSyncDelay','同步延迟（秒）|Sync delay (s)|Задержка сети (с)',0,(0,10,0.25))
 native('bOwnSyncRadius','使用独立同步半径|Separate sync range|Отдельный радиус',0)
 native('fSyncRadius','同步半径（米）|Sync radius (m)|Радиус сети (м)',7,(0,30,0.25))

 page('野生生物','野生生物与狂尸鬼|Wildlife and feral ghouls|Животные и дикие гули','wildlife')
 note('FACT 设置阵营，RACE 设置种族。组合规则可分别指定两者。|FACT sets faction, RACE sets species. Pair rules match both.|FACT — фракция, RACE — раса. Пара учитывает оба.')
 note('默认仅警告 · 犬类、鼹鼠、辐射鹿、变异狼、狂尸鬼。|Danger by default · dogs, mole rats, radstags, wolves, ferals|Предупреждают · собаки, кротокрысы, олени, волки, гули')
 note('默认不发送 · 死亡爪、妖怪熊、辐射蝎、泥沼蟹。|Silent by default · deathclaws, yao guai, radscorpions, mirelurks|Молчат · когти смерти, яо-гаи, радскорпионы, болотники')
 native('iUnknownMode','第三方未分类种族|Unmapped mod races|Прочие расы модов',2,choices=modes)
 rule_editor(wildlife=True)

 page('人类与组织','人类与组织|Factions|Фракции')
 for key,title,delay,radius in groups:
  heading(title)
  def groupoption(k,label,v,*a,**kw):native(k[0]+key+k[1:],label,v,*a,section='Groups',**kw)
  groupoption('fDelaySeconds','通知延迟（秒）|Delay (s)|Задержка (с)',delay,(0,600,0.01))
  groupoption('fRadiusMeters','传播半径（米）|Radius (m)|Радиус (м)',radius,(0,1000,0.01))
  for k,label in [('bSend','允许发送|Send|Передавать'),('bReceive','允许接收|Receive|Принимать'),('bRelay','允许转述|Relay|Пересылать')]:
   groupoption(k,label,1)
  groupoption('iCurve','动态曲线（-1 继承）|Curve (-1 inherits)|Кривая (-1 из файла)',-1,(-1,2,1))

 page('等级与倍率','等级、倍率与可信度|Levels, multipliers and trust|Уровни, множители и доверие','curves')
 native('bDynamic','使用动态等级表|Dynamic levels|Динамические уровни',0)
 native('iMedium','固定中档起点|Medium starts at|Средний уровень',20,(1,200,1))
 native('iHigh','固定高档起点|High starts at|Высокий уровень',40,(2,300,1))
 note('负倍率继承 Rules.ini。|Negative values inherit Rules.ini.|Множитель -1 берётся из Rules.ini.')
 for i,t in enumerate(['低档|Low|Низкий','中档|Medium|Средний','高档|High|Высокий']):
  heading(t)
  native(f'fDelay{i}','延迟倍率|Time multiplier|Время',-1,(-1,100,0.05),section='Tiers')
  native(f'fRadius{i}','半径倍率|Radius multiplier|Радиус',-1,(-1,100,0.05),section='Tiers')
  native(f'iAccept{i}',['接收者同档或更低 %|Equal or lower %|Равный или ниже %','接收者高一档 %|One tier above %|На ранг выше %','接收者高两档 %|Two tiers above %|На два ранга выше %'][i],[100,50,0][i],(0,100,1),section='Tiers')
 heading('动态等级曲线|Level curves|Кривые уровней')
 choice('curveIndex','曲线编号|Curve|Кривая',['0','1','2'])
 inputbox('node','节点序号|Node number|Номер точки','1')
 button('loadNode','读取节点|Read node|Прочитать точку')
 output('nodeInfo','—')
 inputbox('threshold','玩家等级|Player level|Уровень игрока')
 inputbox('template','模板等级|Template level|Уровень шаблона')
 button('setNode','保存节点|Save node|Сохранить точку')
 button('insert','在此后插入节点|Insert after|Вставить после')
 button('remove','删除节点（再次点击确认）|Delete node (press twice)|Удалить точку (дважды)')
 button('inherit','恢复曲线继承（再次点击确认）|Inherit curve (press twice)|Сброс кривой (дважды)')
 output('curveStatus','—')
 page('自定义规则','自定义规则|Custom rules|Свои правила','rules')
 rule_editor(wildlife=False)
 heading('旧版五槽|Legacy slots|Старые слоты')
 for i in range(1,6):
  slot='Slot'+str(i)
  native('sFaction',str(i)+'  '+strings('阵营标识|Faction key|Ключ фракции'),'',section=slot)
  native('fDelay','通知延迟（秒）|Delay (s)|Задержка (с)',1,(0,10,0.25),section=slot)
  native('fRadius','传播半径（米）|Radius (m)|Радиус (м)',7,(0,30,0.25),section=slot)
  native('bUse','启用此槽|Enable slot|Включить слот',0,section=slot)
 page('诊断与恢复','诊断与恢复|Diagnostics and reset|Диагностика и сброс','diagnostics')
 native('bVerbose','记录范围与阵营排除|Log exclusions|Журнал исключений',1)
 native('bBodyTrace','记录尸体事件轨迹|Trace body discoveries|Траектории при обнаружении',0)
 button('reload','重新读取配置|Reload settings|Перечитать настройки')
 button('diagnose','刷新最近传播判定|Refresh last decision|Обновить решение')
 for n in range(6):output('diag'+str(n),'—')

main.append(dict(type='section',text='语言  /  Language  /  Язык'))
for n,(key,label) in enumerate([('bChinese','简体中文'),('bEnglish','English'),('bRussian','Русский')]):
 defaults.setdefault('Display',{})[key]=int(n==0)
 switch=dict(type='switcher',text=label,id=key+':Display',groupControl=n+1,valueOptions=dict(sourceType='ModSettingBool'))
 main.append(switch)
 # MCM evaluates group visibility separately for each page.
 for rows in pages.values():
  rows.append(dict(switch,type='hiddenSwitcher'))
settings=[]
for section,values in defaults.items():
 settings.append('['+section+']')
 settings.extend(f'{k}={v}' for k,v in values.items())
cfg=root/'MCM/Config/IsolatedAwareness'
menu=dict(modName='IsolatedAwareness',displayName='孤立警戒系统',minMcmVersion=1,pluginRequirements=[],
          content=main,pages=[dict(pageDisplayName=name,content=rows) for name,rows in pages.items()])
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
