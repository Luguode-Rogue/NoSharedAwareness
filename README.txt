Isolated Awareness / 孤立警戒系统 v14.5 · build 19
PassingRogue · Fallout 4 PC 1.10.163.0 only

Install
Use the matching F4SE and launch through its loader. In MCM, open 孤立警戒系统 and choose 设置, Settings or Настройки. All three pages share the same settings. Install this archive with MO2, keeping F4SE and MCM at the mod root. For manual installation, merge both folders into Data. The plugin checks the exact runtime version. NG and AE are unsupported.

Upgrade
Back up customized INIs first. Replace the previous version and keep only one IsolatedAwareness.dll active. Merge your custom settings into the new files. Check MO2 overrides if your menu values differ from the defaults.

Gameplay
Reports depend on faction, species and level. Direct sightings, last known positions and warnings carry different information. Nearby allied machines can share live sightings. Finding a body can alert allies without naming the killer. The game controls search and movement.

v14.5 limits body discovery to 10 m. NPCs in combat or search ignore body alerts. Each scan reports the nearest new body per observer. Each sender plays at most one cue per tick. Defaults use fixed level thresholds 20/40, normal corpse alerts (0) and trajectory logging off. Set iBodyMode to 1 for observation only or 2 for personal alert only. Reload a save from before the encounter when comparing modes.
IsolatedAwareness-v14.log and IsolatedAwareness.Factions.txt are written relative to the game directory. The log includes aggregate PERF timings in microseconds.

安装与升级
仅支持 PC 版 1.10.163.0。使用匹配的 F4SE 启动游戏，MCM 入口为「孤立警戒系统」，设置、Settings 和 Настройки 三页共用同一套参数。MO2 直接安装本压缩包，手动安装则把 F4SE 和 MCM 两个目录合并到 Data。升级前备份自定义 INI，替换旧版，只启用一份 DLL。把自定义项合并到新配置中，注意 MO2 的覆盖文件。

玩法与设置
阵营、种族和等级决定警报传播。直接目击、最后位置和危险警告提供不同情报。附近的友方机器能共享实时目击。发现尸体可引起警觉，尸体警告不提供凶手位置。搜索和移动由游戏 AI 决定。
v14.5 仅在 10 米内发现尸体，战斗或搜索时忽略尸体警告。每人每轮只报告最近的一具新尸体，同一发送者每轮最多播放一次示警音效。默认固定等级分界为 20 和 40，尸体模式 0 正常，详细轨迹关闭。模式 1 仅观察，模式 2 仅自身警觉。切换模式做对照时请读事前存档。
第三方阵营默认采用枪手参数。可在 MCM 或 F4SE/Plugins/IsolatedAwareness.Overrides.ini 配置，文件优先。阵营编号见游戏目录下的 IsolatedAwareness.Factions.txt。日志 IsolatedAwareness-v14.log 内的 PERF 按微秒汇总耗时。
