from pathlib import Path
import json
root=Path(__file__).parent.parent/'_v14_test'
for folder in ('F4SE/Plugins','MCM/Config/IsolatedAwareness','MCM/Settings'):
 (root/folder).mkdir(parents=True,exist_ok=True)
pages=[]
settings=[]
# Localized pages bind to the same INI sections. Emit defaults only once.
for lang,tab in enumerate(('设置','Settings','Настройки')):
 controls=[]
 pages.append(dict(pageDisplayName=tab,content=controls))
 def section(*titles):
  if controls:controls.append(dict(type='spacer'))
  controls.append(dict(type='section',text=titles[lang]))
 def group(name):
  if lang==0:settings.append('['+name+']')
  return name
 def option(key,titles,val,hints,limits=None):
  types={'b':('switcher','Bool'),'i':('slider','Int'),'f':('slider','Float'),'s':('textinput','String')}
  t,kind=types[key[0]]
  opts=dict(sourceType='ModSetting'+kind)
  if limits:opts.update(dict(zip(('min','max','step'),limits)))
  controls.append(dict(type=t,id=key+':'+current,text=titles[lang],valueOptions=opts,help=hints[lang]))
  if lang==0:settings.append(key+'='+str(val))

 current=group('Settings')
 section('孤立警戒系统','Isolated Awareness','Изолированная тревога')
 option('bEnabled',('启用孤立警戒','Enable isolated awareness','Раздельное оповещение'),1,(
  '关闭后恢复原版情报共享。退出菜单后约 2 秒生效。',
  'Disable to restore vanilla information sharing. Allow about 2 seconds after closing the menu.',
  'Отключите, чтобы вернуть обычный обмен сведениями. Изменения вступают в силу примерно через 2 секунды после закрытия меню.'))
 option('bSound',('播放示警音效','Play warning sounds','Звуки тревоги'),1,(
  '仅播放声音，不消耗弹药。电子通信无声。关闭音效不影响消息传播。',
  'Sounds use no ammo. Electronic alerts are silent. Muting sounds does not block reports.',
  'Звук не расходует боеприпасы. Электронная связь бесшумна. Отключение звука не мешает передаче сообщений.'))
 option('bVerbose',('记录范围及阵营排除信息','Log range and faction checks','Журнал дальности и фракций'),1,(
  '在 IsolatedAwareness-v14.log 中记录因距离或阵营被排除的对象。',
  'Log recipients excluded by range or faction in IsolatedAwareness-v14.log.',
  'Записывать в IsolatedAwareness-v14.log, кто не получил сообщение из-за расстояния или фракции.'))
 section('尸体警戒','Body discovery','Обнаружение тел')
 option('iBodyMode',('尸体模式','Body alert mode','Режим тревоги'),0,(
  '0 正常，1 仅观察，2 仅发现者警觉。只检查 10 米内的友方尸体。普通目击不受影响。',
  '0 Normal, 1 Observe only, 2 Alert the finder only. Applies to allied bodies within 10 m. Direct sightings are unaffected.',
  '0 — обычный режим, 1 — только наблюдение, 2 — тревога только у нашедшего тело. Для тел союзников в радиусе 10 м. Не влияет на прямое обнаружение игрока.'),(0,2,1))
 controls.append(dict(type='text',text=('0 正常　1 仅观察　2 仅发现者警觉','0 Normal    1 Observe only    2 Finder only','0 Обычный    1 Наблюдение    2 Только нашедший')[lang]))
 option('bBodyTrace',('记录尸体事件前后轨迹','Log movement around discoveries','Запись перемещений'),0,(
  '记录发现尸体前后的轨迹，仅供排查。对比模式时退出菜单等 3 秒，再读同一事前存档。',
  'Log movement for diagnostics. To compare modes, close the menu, wait 3 seconds and reload the same save from before discovery.',
  'Запись движения для диагностики. Для сравнения режимов закройте меню, подождите 3 секунды и загрузите то же сохранение до обнаружения тела.'))
 section('等级判定','Level tiers','Уровни противников')
 option('bDynamic',('使用动态等级表','Dynamic level tiers','Динамические пороги'),0,(
  '按玩家等级和阵营表划分档位。关闭时使用下方固定分界。倍率在 IsolatedAwareness.Rules.ini 中设置。',
  'Use player level and faction tables. Turn off for fixed thresholds below. Multipliers are in IsolatedAwareness.Rules.ini.',
  'Пороги зависят от уровня игрока и фракции. Отключите для фиксированных порогов ниже. Множители заданы в IsolatedAwareness.Rules.ini.'))
 thresholds=('中档起点必须低于高档起点。配置错误会暂停处理，详见日志 ERROR。','Medium must be lower than high. Invalid settings pause processing. Check the log for ERROR.',
  'Средний порог должен быть ниже высокого. При ошибке обработка приостанавливается. Ищите ERROR в журнале.')
 option('iMedium',('固定模式 · 中档起点','Fixed · Medium tier starts at','Средний порог (фикс.)'),20,thresholds,(1,200,1))
 option('iHigh',('固定模式 · 高档起点','Fixed · High tier starts at','Высокий порог (фикс.)'),40,thresholds,(2,300,1))

 def communication(delayKey,radiusKey,delay,radius):
  option(delayKey,('通知延迟（秒）','Report delay (s)','Задержка (с)'),delay,(
   '等级倍率生效前的基础延迟。电子通信即时发送。',
   'Base delay before level modifiers. Electronic reports are instant.',
   'Базовая задержка до применения множителей уровня. Электронные сообщения передаются мгновенно.'),(0,10,.25))
  option(radiusKey,('传播半径（米）','Alert radius (m)','Радиус (м)'),radius,(
   '等级倍率生效前的基础半径。非电子通信受遮挡时半径减半。',
   'Base radius before level modifiers. Obstructions halve the range of non-electronic reports.',
   'Базовый радиус до применения множителей уровня. Преграды вдвое снижают дальность неэлектронной связи.'),(0,30,.25))
 current=group('Groups')
 for g,delay,radius,titles in [
  ('Civil',4,5,('居民','Civilians','Мирные жители')),
  ('Raider',3,5,('掠夺者','Raiders','Рейдеры')),
  ('Militia',2,6,('义勇军及地方守卫','Minutemen and guards','Минитмены и охрана')),
  ('Mutant',2,6,('超级变种人','Super mutants','Супермутанты')),
  ('Gunner',1,7,('枪手、铁路及第三方默认值','Gunners, Railroad and mod factions','Стрелки, Подземка и фракции модов')),
  ('Elite',.5,7,('兄弟会及学院','Brotherhood of Steel and Institute','Братство Стали и Институт'))]:
  section(*titles)
  communication('f'+g+'DelaySeconds','f'+g+'RadiusMeters',delay,radius)

 for i in range(1,6):
  current=group('Slot'+str(i))
  section(f'自定义阵营 {i}',f'Custom faction {i}',f'Своя фракция {i}')
  option('sFaction',('插件名|本地编号','Plugin|Local ID','Плагин|Локальный ID'),'',(
   '从 IsolatedAwareness.Factions.txt 复制标识，不含方括号。例如 AmericaRising2.esm|01EFAB',
   'Copy the key from IsolatedAwareness.Factions.txt without brackets, e.g. AmericaRising2.esm|01EFAB',
   'Скопируйте ключ из IsolatedAwareness.Factions.txt без скобок, например AmericaRising2.esm|01EFAB'))
  communication('fDelay','fRadius',1,7)
  option('bUse',('启用本项','Enable this slot','Включить этот слот'),0,(
   '先填阵营标识和参数，再启用。IsolatedAwareness.Overrides.ini 中的同名规则优先。',
   'Set the faction and values before enabling. Matching rules in IsolatedAwareness.Overrides.ini take priority.',
   'Сначала укажите фракцию и параметры. Правила из IsolatedAwareness.Overrides.ini для той же фракции имеют приоритет.'))
cfg=root/'MCM/Config/IsolatedAwareness'
menu=dict(modName='IsolatedAwareness',displayName='孤立警戒系统',minMcmVersion=1,pluginRequirements=[],pages=pages)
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

