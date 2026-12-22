"""One native control per setting. Only presentation fields vary by language."""
titles = [
 '全局设置|General|Общие настройки','人类与组织|Humans and Factions|Люди и фракции',
 '野生生物|Wildlife|Животные','生物规则编辑|Wildlife Rules|Правила животных','电子通信|Electronic Communication|Электронная связь',
 '等级与倍率|Levels and Multipliers|Уровни и множители','尸体警戒|Corpse Alerts|Обнаружение тел',
 '自定义规则|Custom Rules|Свои правила','旧版五槽|Legacy slots|Старые слоты','诊断与重载|Diagnostics and reload|Диагностика и загрузка']
hints = {
 'bPositions':'关闭后普通报告降为危险警告，同时停止机器同步。|Off downgrades reports to warnings and disables sync.|Выкл. оставляет предупреждения и отключает сеть.',
 'bWarnings':'关闭后不发普通警告和二次转述，尸体警报单独控制。|Off blocks danger and relay. Body alerts are separate.|Отключает тревогу и пересылку. Тела отдельно.',
 'bRelay':'允许接收者再转述一次，仍受阵营权限限制。|Allow one relay if faction permissions allow it.|Разрешить одну пересылку с учётом прав фракции.',
 'bSound':'控制报告时的示警声，不改变传播半径。|Toggle alert sounds without changing range.|Звуки сообщений не меняют радиус.',
 'bBodyScan':'允许发现友方尸体后触发警戒。|React to the discovery of allied bodies.|Реагировать на тела союзников.',
 'fBodyRadius':'仅影响发现尸体的距离，独立于警报传播半径。|Body detection distance is separate from report range.|Радиус обнаружения тел не зависит от радиуса сообщений.',
 'iBodyMode':'仅自身警觉时，发现者不会把尸体警报传给他人。|Finder only prevents sharing the body alert.|В режиме «Только сам» тревога не передаётся.',
 'bElectronic':'关闭后，普通电子报告和同阵营机器同步均停止。|Disables electronic reports and robot sync.|Отключает сообщения и сеть роботов.',
 'bMachineReports':'允许机器人通过电子通道报告。|Allow electronic reports from robots.|Разрешить сообщения роботов.',
 'bSynthReports':'允许合成人通过电子通道报告。|Allow electronic reports from synths.|Разрешить сообщения синтов.',
 'fSyncDelay':'零秒实时同步。有延迟时发送过去的采样位置。|Zero shares live positions. Delay shares a past sample.|Ноль передаёт текущую позицию, задержка — прошлую.',
 'bOwnSyncRadius':'开启后使用下方半径控制同阵营机器同步。|Use the range below for robot sync.|Использовать радиус сети ниже.',
 'fSyncRadius':'仅在启用独立同步半径时生效。|Used only with separate sync range enabled.|Действует только при отдельном радиусе сети.',
 'iUnknownMode':'为没有匹配规则的第三方种族选择报告方式。|Report mode for unmapped mod races.|Тип сообщения для рас модов без правил.',
 'bDynamic':'开启后按曲线计算等级，关闭后使用固定分档。|Use curves instead of fixed level thresholds.|Использовать кривые вместо фиксированных порогов.',
 'iMedium':'固定分档时，从这个等级起进入中档。|First medium level in fixed mode.|Начало среднего ранга при фиксированных порогах.',
 'iHigh':'固定分档时，从这个等级起进入高档。|First high level in fixed mode.|Начало высокого ранга при фиксированных порогах.',
 'Delay':'发送前等待的秒数。零表示不额外等待。|Seconds before sending. Zero adds no delay.|Задержка в секундах. Ноль — без задержки.',
 'Radius':'传播的基础距离，单位为米。|Base report distance in metres.|Базовый радиус в метрах.',
 'Send':'决定这组成员能否发出报告。|Allow members to send reports.|Разрешить группе отправлять сообщения.',
 'Receive':'决定这组成员能否接收报告。|Allow members to receive reports.|Разрешить группе получать сообщения.',
 'Relay':'还需在全局设置中允许二次转述。|Also requires global relay permission.|Требуется общее разрешение пересылки.',
 'iCurve':'选择动态等级曲线。-1 继承 Rules.ini。|Choose a level curve. -1 inherits Rules.ini.|Кривая уровня. -1 берёт значение из Rules.ini.',
 'iAccept':'按接收者与发送者的档位差设定接收概率。|Acceptance chance by tier difference.|Шанс приёма по разнице рангов.',
 'mult':'1 保持原值，-1 继承 Rules.ini。|1 keeps the base value. -1 inherits Rules.ini.|1 сохраняет значение, -1 наследует Rules.ini.',
 'sFaction':'填写阵营标识，随后启用该槽。|Enter a faction key and enable this slot.|Введите ключ фракции и включите слот.',
 'bUse':'关闭后保留槽内设置，停止应用该槽。|Disable without deleting slot values.|Отключить без удаления настроек слота.',
 'bVerbose':'将范围和阵营排除原因写入插件日志。|Log exclusions by range and faction.|Записывать причины исключения по расстоянию и фракции.',
 'bBodyTrace':'记录尸体发现过程，供排查警戒行为。|Log body discoveries for diagnostics.|Записывать обнаружение тел для диагностики.',
 'search':'按当前范围和关键字查找，每批显示十条。|Search current filters, ten results at a time.|Поиск по фильтрам, десять записей за раз.',
 'pick':'选择记录。复制或迁移时只指定目标，确认后才写入。|Select a record. Transfers require confirmation.|Выбор цели требует подтверждения переноса.',
 'preview':'仅计算预览，不保存修改。|Calculate without saving changes.|Рассчитать без сохранения.',
 'save':'仅保存当前规则，不修改其他记录。|Save only the selected rule.|Сохранить только выбранное правило.',
 'cancel':'放弃当前规则尚未保存的修改。|Discard unsaved changes to this rule.|Отменить несохранённые правки правила.',
 'transfer':'先保存源规则。选择同类目标后核对并确认，不覆盖已有规则。|Save source first. Choose a matching target then confirm.|Сохраните источник, выберите цель и подтвердите.',
 'delete':'连续点击两次才会删除。|Press twice to delete.|Нажмите дважды для удаления.',
 'reload':'重新读取磁盘上的设置和规则。|Read settings and rules from disk.|Перечитать настройки и правила с диска.',
 'diagnose':'显示最近一次传播判定的距离和接收情况。|Show distance and acceptance for the last report.|Показать расстояние и приём последнего сообщения.',
 'curve':'先读取，保持曲线和节点编号不变。至少三点，两列都要递增。|Read first. Keep target. At least three points, both columns increasing.|Сначала чтение. Минимум три точки, оба столбца возрастают.',
 'filter':'调整后点击搜索或刷新结果。|Press Search after changing filters.|После смены фильтра нажмите Поиск.',
 'rule':'仅影响当前记录。修改后点击保存此条规则。|Applies to this record. Press Save rule to apply.|Только для этой записи. Нажмите Сохранить правило.',
 'prev':'查看前十条搜索结果。|Show the previous ten results.|Показать предыдущие десять записей.',
 'next':'查看后十条搜索结果。|Show the next ten results.|Показать следующие десять записей.',
 'level':'1～65535，仅供计算预览。|1–65535, preview only.|1–65535, только расчёт.',
 'inherit':'连续点击两次，恢复 Rules.ini 中的曲线。|Press twice to restore the Rules.ini curve.|Нажмите дважды для восстановления кривой из Rules.ini.'
}

def hint(row, lang):
 if row.get('help'): return row['help']
 key,_,section=row.get('id','').partition(':')
 if section=='Groups':
  key=next(x for x in ('Delay','Radius','Send','Receive','Relay','Curve') if x in key)
  if key=='Curve': key='iCurve'
 elif section=='Tiers': key='iAccept' if key.startswith('i') else 'mult'
 elif key in ('fDelay','fMachineDelay','fSynthDelay'): key='Delay'
 elif key=='fRadius': key='Radius'
 elif not key:
  key=row['iaKey']
  if key.startswith('pick'): key='pick'
  elif key in ('move','copy'): key='transfer'
  elif key in ('curveIndex','node','loadNode','threshold','template','setNode','insert'): key='curve'
  elif key=='remove': key='delete'
  elif key in ('catalog','wildCatalog','source','record','group'): key='filter'
  elif key in ('Enabled','Mode','Send','Receive','Relay','Sound','Curve'): key='rule'
 return hints[key].split('|')[lang]

def localize(pages):
 result=[]
 for n,(title,label) in enumerate([('简体中文','切换为简体中文'),('English','Switch to English'),('Русский','Переключить на русский')]):
  action=dict(type='CallExternalFunction',plugin='IsolatedAwareness',function='Inline',params=[n,'language'])
  result.append(dict(pageDisplayName=title,content=[dict(type='button',text=label,action=action,iaLanguage=n)]))
 for (title,rows),names in zip(pages.items(),titles,strict=True):
  labels=names.split('|')
  assert title==labels[0]
  variants=[[r for r in rows if r['groupCondition']==i+1] for i in range(3)]
  content=[]
  for trio in zip(*variants,strict=True):
   translations=[]
   for lang,row in enumerate(trio):
    del row['groupCondition']
    if 'iaKey' in row: row['iaKey']=row['iaKey'][1:]
    if row['type'] not in ('section','spacer','text'): row['help']=hint(row,lang)
    part={k:row[k] for k in ('text','help') if k in row}
    if row['type']=='stepper': part['options']=row['valueOptions']['options']
    translations.append(part)
    assert all(row.get(k)==trio[0].get(k) for k in ('type','iaKey','id'))
   item=trio[0]
   if item.pop('iaResult',False) or 'iaShow' in item:item['groupCondition']=1
   item['iaLabels']=translations
   content.append(item)
  content[0]['iaTitles']=labels
  result.append(dict(pageDisplayName=labels[0],content=content))
 return result
