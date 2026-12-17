from pathlib import Path
import json
root=Path(__file__).parent.parent/'_v14_test'
for folder in ('F4SE/Plugins','MCM/Config/IsolatedAwareness','MCM/Settings'):
 (root/folder).mkdir(parents=True,exist_ok=True)
pages=[]
settings=[]
def page(title):
 global controls
 controls=[]
 pages.append(dict(pageDisplayName=title,content=controls))
def section(s):controls.append(dict(type="section",text=s))
def text(s):controls.append(dict(type="text",text=s))
def group(name):
 global current
 current=name
 settings.append('['+name+']')
def option(key,title,val,limits=None,help=''):
 types={'b':('switcher','Bool'),'i':('slider','Int'),'f':('slider','Float'),'s':('textinput','String')}
 t,kind=types[key[0]]
 opts=dict(sourceType='ModSetting'+kind)
 if limits:opts.update(dict(zip(('min','max','step'),limits)))
 controls.append(dict(type=t,id=key+':'+current,text=title,valueOptions=opts,help=help))
 settings.append(key+'='+str(val))
page('警戒系统 v14.5')
group('Settings')
option('bEnabled','启用孤立警戒',1,help='关闭后停止消息处理并恢复原版共享路径。')
option('bSound','播放示警音效',1,help='仅声音，不发射弹药。电子通信不播放。')
option('bVerbose','记录范围及阵营排除信息',1,help='测试时建议开启。日志 IsolatedAwareness-v14.log')
section('尸体警戒诊断')
option('iBodyMode','尸体模式',0,(0,2,1),'0 正常，1 仅观察，2 仅自身警觉。普通目击和通信始终保持原设置。')
text('0 正常　1 仅观察　2 仅自身警觉。切换后退出菜单等 3 秒，再读同一事前存档。')
option('bBodyTrace','记录尸体事件前后轨迹',0,help='平时建议关闭。开启后记录尸体事件轨迹与跟踪日志，不影响尸体模式。')
section('等级判定')
option('bDynamic','使用原版动态等级表',0,help='关闭时使用固定等级。动态等级按玩家等级和对应阵营表计算。')
option('iMedium','固定模式 · 中档起点',20,(1,200,1))
option('iHigh','固定模式 · 高档起点',40,(2,300,1))
text('中档起点必须低于高档起点。动态表与倍率在 F4SE/Plugins/IsolatedAwareness.Rules.ini 中独立设置。')
text('每两秒读取一次配置变化。配置错误时暂停处理并写入 ERROR，纠正配置后重新读取。')
page('阵营基础参数')
group('Groups')
for g,title,delay,r in [('Civil','居民',4,5),('Raider','掠夺者',3,5),('Militia','义勇军及地方守卫',2,6),('Mutant','超级变种人',2,6),('Gunner','枪手、铁路及第三方默认值',1,7),('Elite','兄弟会及学院',0.5,7)]:
 section(title)
 option('f'+g+'DelaySeconds','通知延迟（秒）',delay,(0,10,0.25))
 option('f'+g+'RadiusMeters','传播半径（米）',r,(0,30,0.25))
page('独立阵营配置')
text('从 IsolatedAwareness.Factions.txt 复制插件名和本地编号，不含方括号。先填参数再启用。可在 Overrides.ini 中添加更多阵营。文件优先于菜单。')
for i in range(1,6):
 group('Slot'+str(i))
 section('自定义阵营 '+str(i))
 option('sFaction','插件名|本地编号','',help='例如 AmericaRising2.esm|01EFAB')
 option('fDelay','通知延迟（秒）',1,(0,10,.25))
 option('fRadius','传播半径（米）',7,(0,30,.25))
 option('bUse','启用本项',0)
cfg=root/'MCM/Config/IsolatedAwareness'
(cfg/'config.json').write_text(json.dumps(dict(modName='IsolatedAwareness',displayName='孤立警戒系统 v14.5',minMcmVersion=1,pluginRequirements=[],pages=pages),ensure_ascii=False,indent=2),encoding='utf8')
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

