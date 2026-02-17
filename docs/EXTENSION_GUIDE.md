# TouhouClone 扩展开发指南

> 目标：说明“想扩展系统时该改哪里”。

## 1. 架构速览

当前敌机系统建议按三层理解：

- **表现层（Type）**：只负责敌机外观与判定尺寸。位置：`src/Enemy.cpp` 构造函数中 `if (type == ...)` 的 shape/hitbox 设置。
- **战斗参数层（CombatConfig）**：血量、移动速度、发射节奏、弹型、伤害。位置：`include/Enemy.h` 的 `CombatConfig`。
- **状态机层（StateMachineConfig）**：进场/攻击/撤离时序。位置：`include/Enemy.h` 的 `StateMachineConfig` + `src/Enemy.cpp` 的 `update()`。

关卡脚本通过 `LevelManager` 把参数写入敌机实例。

---

## 2. 新增敌人类型（Type）

### 2.1 适用场景

当你需要新的“模型和判定尺寸”，而不是新的默认数值行为。

### 2.2 修改点

1. 在 `include/Enemy.h` 的 `enum Type` 新增枚举值（例如 `Assault`）。
2. 在 `src/Enemy.cpp` 构造函数里添加对应 `mShape` / `mHitbox` 外观与尺寸。
3. 在 `src/LevelManager.cpp` 的 `parseEnemyType(...)` 增加字符串映射（例如 `ASSAULT`）。
4. 在 `docs/LEVEL_SCRIPT_REFERENCE.md` 的 `TYPE` 列表更新新值。

### 2.3 注意

- 不要在 `Type` 分支里塞默认弹幕行为；把数值放到模板（`ENEMY_DEFINE`）或 `SPAWN_CUSTOM*`。

---

## 3. 新增敌弹样式（Bullet Style）

### 3.1 修改点

1. 在 `include/Bullet.h` 的 `Bullet::Style` 新增样式枚举。
2. 在 `src/Bullet.cpp` 的 `applyVisualStyle()` 补充绘制与判定半径。
3. 在 `src/LevelManager.cpp` 的 `parseBulletStyle(...)` 增加脚本字符串映射。
4. 若该弹型用于 Boss/敌机模板，直接在脚本里填新样式名。
5. 同步文档：`docs/LEVEL_SCRIPT_REFERENCE.md` 的 `style / bulletStyle`。

### 3.2 经验建议

- 先确定视觉半径，再调 `mHitboxRadius`，避免“看起来能躲却判定命中”。

---

## 4. 新增攻击方式（AttackPattern）

### 4.1 修改点

1. 在 `include/Enemy.h` 的 `AttackPattern` 增加枚举值。
2. 在 `src/LevelManager.cpp` 的 `parseAttackPattern(...)` 增加解析。
3. 在 `src/Enemy.cpp` 的 `tryShoot(...)` 中增加分支实现弹道生成。
4. 更新脚本文档中的 `attackPattern` 列表与示例。

### 4.2 设计建议

- 优先复用现有发射原语（扇形/环形）组合，减少重复代码。

---

## 5. 新增行动轨迹能力

### 5.1 仅新增轨迹“参数”

优先在现有路径命令上扩展（如增加 jitter / phase / speedCurve）。

- 解析入口：`src/LevelManager.cpp` 的 `SPAWN_PATH*`、`ENEMY_SPAWN_PATH`、`SPAWN_CUSTOM_PATH_USE`。
- 执行入口：`src/Enemy.cpp` 的 `setWaypointPath(...)` 与 `update()` 路径段逻辑。

### 5.2 新增轨迹“命令”

按现有 DSL 流程：

1. 在 `LevelManager::loadLevelFromFile` 增加命令分支。
2. 解析参数后写入 `mEvents.push_back(...)`。
3. 事件执行时调用 `enemy` 的现有接口（或新增接口）。
4. 更新 `docs/LEVEL_SCRIPT_REFERENCE.md` 与 `README` 命令索引。

---

## 6. 关卡脚本推荐工作流

1. 用 `ENEMY_DEFINE` 建模板（战斗+状态机参数）。
2. 用 `ENEMY_SPAWN` / `ENEMY_SPAWN_LINE` / `ENEMY_SPAWN_PATH` / `ENEMY_SPAWN_PATH_LINE` 拼波次。
3. 只有特殊个体再用 `SPAWN_CUSTOM*` 覆盖。
4. 若“全避不攻击”要可推进：确保 `retreatEnabled=1` 且 `attackSec` 合理。

### 6.1 `ENEMY_SPAWN_PATH_LINE` 适用场景

- 你想要“多机编队沿同一路径运动，但保持编队间距”。
- 该命令会对路径模板做“按生成偏移量整体平移”。

示例：

```txt
ENEMY_SPAWN_PATH_LINE orbiter 3 140 -80 40 0 175 0 0.25 2 orbit_left_exit 0.12
```

### 6.2 多段动作与速度管理（新增）

当前已支持“路径几何”和“速度/停留剖面”分离：

- 路径模板：`PATH_DEFINE`
- 运动模板：`PATH_PROFILE_DEFINE`
- 生成命令：`ENEMY_SPAWN_PATH_PROFILE` / `SPAWN_CUSTOM_PATH_PROFILE`

建议：新关卡优先使用上述“路径 + 节奏模板”命令；`SPAWN_PATH*` 与 `SPAWN_CUSTOM_PATH_USE` 作为旧脚本兼容保留，不建议继续新增使用。

示例：

```txt
PATH_DEFINE zigzag 120 120 260 180 420 120 300 260
PATH_PROFILE_DEFINE zigzag_tempo 240 0.0 140 0.2 280 0.0

ENEMY_SPAWN_PATH_PROFILE scout_side 120 -40 0 1 zigzag zigzag_tempo
```

含义：前段快进、中段减速停顿、后段再加速。

补充规则：

- 非循环路径（`loop=0`）执行期间会暂停自动撤离计时，保证多段编排完整播放。
- 循环路径（`loop=1`）不会暂停撤离计时，避免敌机永久驻场。

---

## 7. 常见坑与排查

- **敌机不发弹**：检查 `attackSec` 是否过短、`enterSec` 是否过长、`shotsPerBurst` 是否为 0（会被夹到 1）。
- **敌机不撤离**：检查 `retreatEnabled` 是否为 `0`。
- **路径不生效**：检查路径模板名是否存在，终端会输出 `[LevelScript Warning]`。
- **脚本写了新枚举但无效果**：通常是 `parse*` 映射未补齐。

---

## 8. 运行时编排命令（Tag 驱动）

若你需要“先执行 A 路径，某时刻切到 B 路径/强制撤离”，可以：

1. 在 `ENEMY_SPAWN*` 命令尾部追加 `tag`。
2. 在后续时间点用运行时命令控制该组敌机。

可用命令：

- `ENEMY_FORCE_RETREAT tag`
- `ENEMY_FORCE_ATTACK tag`
- `ENEMY_SWITCH_PATH tag pathSpeed loop holdSec easeFlag pathName [curveTension]`
- `ENEMY_SWITCH_PATH_PROFILE tag loop easeFlag pathName profileName [curveTension]`

示例：

```txt
ENEMY_SPAWN_PATH diver_fast -40 110 230 0 0.10 2 side_left_dive 0.35 diver_left_grp

TIME 41.2
ENEMY_SWITCH_PATH_PROFILE diver_left_grp 0 1 cross_l orbit_swing 0.0

TIME 42.0
ENEMY_FORCE_RETREAT diver_left_grp
```

这套流程可实现“路径 A -> 路径 B -> 强制撤离”的三段编排。

---

## 9. 最小扩展示例

```txt
# 新模板：高速短驻留突击机
ENEMY_DEFINE assault_sniper SNIPER 12 0 0.70 3 0.10 300 AIMED NEEDLE 1 0.50 3.20 320 1

TIME 18.0
ENEMY_SPAWN_LINE assault_sniper 5 120 -30 90 0
```

该例会：快速进场 -> 短时间高压攻击 -> 自动高速撤离。
