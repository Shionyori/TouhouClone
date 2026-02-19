# Level 脚本语法参考

本文档按当前设计哲学重排：

- 先讲**三要素**（PATH / PATH_PROFILE / ENEMY）
- 再讲**推荐核心命令**与编排方法
- 最后列出**兼容/弃用命令**（保留但不建议新关卡使用）

---

## 1. 设计哲学（三要素）

当前关卡编排可抽象为 3 个基本单元 + 1 层调度：

- `PATH`（几何）
  - 定义“走哪条轨迹”。
  - 只描述空间形状，不负责速度节奏。

- `PATH_PROFILE`（节奏）
  - 定义“怎么走这条轨迹”（每段速度与停留）。
  - 只描述运动节奏，不描述敌机战斗属性。

- `ENEMY`（实体配置）
  - 定义“谁在走”（血量、发弹参数、状态机时序、外观参数）。

- `tag` + 运行时命令（调度层）
  - 定义“何时切段 / 何时撤离 / 何时强制攻击”。

推荐思路：
1) 先写 `PATH_DEFINE`（轨迹）
2) 再写 `PATH_PROFILE_DEFINE`（节奏）
3) 再写 `ENEMY_DEFINE`（敌机模板）
4) 用 `ENEMY_SPAWN_PATH_PROFILE` 组合生成
5) 用 `ENEMY_SWITCH_*` / `ENEMY_FORCE_*` 做运行时编排

---

## 2. 时间组织语法

以下写法可混用：

- `TIME t`
  - 设置时间游标到绝对时间 `t`。
- `WAIT dt`
  - 时间游标向后推进 `dt`。
- `AT t COMMAND ...`
  - 在绝对时间 `t` 执行命令。
- `+dt COMMAND ...`
  - 先推进 `dt`，再执行命令。
- `t COMMAND ...`
  - 传统绝对时间写法。
- `COMMAND ...`
  - 不写时间时，使用当前时间游标。

说明：
- 加载后事件会按时间稳定排序。
- `WAIT` 与 `+dt` 的负值会被视为 `0`（不会回退时间）。

---

## 3. 推荐核心命令（新关卡优先）

### 3.1 几何与节奏模板

- `PATH_DEFINE name x1 y1 x2 y2 ...`（作用：定义几何路径模板）
- `PATH_PROFILE_DEFINE name speed1 hold1 speed2 hold2 ...`（作用：定义分段速度/停留模板）

### 3.2 敌机模板与生成

- `ENEMY_MODEL_DEFINE name TYPE hp moveSpeedY [enterSec] [attackSec] [retreatSpeedY] [retreatEnabled]`
  - 作用：定义敌机数据模型（血量/移动 + 生命周期状态机）。

- `EMITTER_DEFINE emitterName attackPattern waveIntervalSec shotsPerBurst burstIntervalSec bulletSpeed bulletStyle damage [spreadDeg] [ringWays] [rotationStepDeg]`
  - 作用：定义可复用弹幕发生器模板。

- `ENEMY_TEMPLATE_BIND_EMITTER templateName emitterName [enabled]`
  - 作用：将发射器模板静态绑定到敌机模板（可绑定多个）。

- `ENEMY_SPAWN name x y [tag]`
  - 作用：按模板生成单体敌机。

- `ENEMY_SPAWN_LINE name count startX startY stepX stepY [tag]`
  - 作用：按模板批量生成直线/斜线编队。

### 3.3 路径化生成

- `ENEMY_SPAWN_PATH name x y pathSpeed loop holdSec easeFlag pathName [curveTension] [tag]`
  - 作用：按模板 + 路径模板生成单体路径敌机（统一速度）。

- `ENEMY_SPAWN_PATH_LINE name count startX startY stepX stepY pathSpeed loop holdSec easeFlag pathName [curveTension] [tag]`
  - 作用：按模板批量生成“同构路径偏移编队”。

- `ENEMY_SPAWN_PATH_PROFILE name x y loop easeFlag pathName profileName [curveTension] [tag]`
  - 作用：按模板 + 路径 + 节奏模板生成（推荐复杂动作）。

- `SPAWN_CUSTOM_PATH_PROFILE TYPE x y hp moveSpeedY waveIntervalSec shotsPerBurst burstIntervalSec bulletSpeed attackPattern bulletStyle damage loop easeFlag pathName profileName [curveTension] [enterSec] [attackSec] [retreatSpeedY] [retreatEnabled]`
  - 作用：一次性全参数自定义敌机并绑定分段路径节奏。

### 3.4 运行时编排（调度层）

- `ENEMY_FORCE_RETREAT tag`
  - 作用：让某个 `tag` 分组敌机立刻进入撤离态。

- `ENEMY_FORCE_ATTACK tag`
  - 作用：让某个 `tag` 分组敌机立刻进入攻击态。

- `ENEMY_SWITCH_PATH tag pathSpeed loop holdSec easeFlag pathName [curveTension]`
  - 作用：运行时给某个 `tag` 分组切换路径（统一速度）。

- `ENEMY_SWITCH_PATH_PROFILE tag loop easeFlag pathName profileName [curveTension]`
  - 作用：运行时给某个 `tag` 分组切换到“路径 + 分段节奏”。

### 3.5 发射器组合与切换（推荐）

- `ENEMY_BIND_EMITTER tag emitterName [enabled]`
  - 作用：给当前存活的 `tag` 分组敌机追加一个发射器（运行时绑定，可绑定多个）。

- `ENEMY_FIRE_EMITTER tag emitterName [phaseAngleDeg]`
  - 作用：立即触发一次指定发射器模板（按当前 `tag` 存活敌机逐个发射）。

- `ENEMY_PULSE_EMITTER tag emitterName intervalSec durationSec [phaseAngleDeg]`
  - 作用：在一段时间内按间隔周期触发指定发射器模板。

- `ENEMY_SET_EMITTER tag emitterName enabled`
  - 作用：按 `tag` 启用/禁用指定名称发射器（`enabled` 为 `0/1`）。

- `ENEMY_SET_ALL_EMITTERS tag enabled`
  - 作用：按 `tag` 一键启用/禁用全部发射器。

推荐编排流程：
1) 用 `ENEMY_MODEL_DEFINE` 定义敌机模型（只管血量/移动/生命周期）。
2) 用 `EMITTER_DEFINE` 定义基础弹幕组件。
3) 用 `ENEMY_TEMPLATE_BIND_EMITTER` 组装出模板默认火力。
4) 用 `ENEMY_BIND_EMITTER / ENEMY_SET_EMITTER` 做持续火力切换。
5) 用 `ENEMY_FIRE_EMITTER / ENEMY_PULSE_EMITTER` 做一次性或窗口型脚本触发。

---

## 4. 关键参数与规则

- `loop`：`0/1`，是否循环路径。
- `holdSec`：到达路径点后的停留时长（统一速度路径）。
- `easeFlag`：
  - `0`：线性路径
  - `1`：缓动路径（ease-in-out）
  - `2`：曲线路径（Catmull-Rom）
- `curveTension`（可选，默认 `0`）：建议 `0.0 ~ 1.0`，越小越圆滑，越大越接近折线。

编排规则：
- 敌机处于**非循环路径**（`loop=0`）执行中时，自动撤离计时会暂停，避免中途被撤离打断。
- 路径执行结束后，自动撤离计时恢复。
- 运行时编排基于 `tag` 批量控制；同名 `tag` 会作用于当前所有存活同名敌机。

---

## 5. 复杂编排示例

### 5.1 多段速度路径（快 -> 停 -> 快）

```txt
PATH_DEFINE lane_curve 120 120 240 170 360 170 480 120
PATH_PROFILE_DEFINE lane_tempo 230 0.00 150 0.25 260 0.00
EMITTER_DEFINE scout_shot DOWN 0.80 2 0.16 220 ORB 1

ENEMY_MODEL_DEFINE scout_fast BASIC 8 0 0.60 6.50 240 1
ENEMY_TEMPLATE_BIND_EMITTER scout_fast scout_shot

TIME 8.0
ENEMY_SPAWN_PATH_PROFILE scout_fast 120 -40 0 1 lane_curve lane_tempo
```

### 5.2 路径中途切段（A 路径 -> B 路径）

```txt
PATH_DEFINE entry_star 300 -60 360 40 240 90 380 140 220 200 300 260
PATH_DEFINE escape_arc  300 260 420 220 500 300 560 420
PATH_PROFILE_DEFINE escape_tempo 170 0.10 260 0.00 300 0.00
EMITTER_DEFINE elite_ring SPIRAL4 0.20 1 0.00 180 RING 1

ENEMY_MODEL_DEFINE elite_ctrl ELITE 65 0 0.80 8.00 220 1
ENEMY_TEMPLATE_BIND_EMITTER elite_ctrl elite_ring

TIME 20.0
ENEMY_SPAWN_PATH elite_ctrl 300 -60 180 0 0.10 1 entry_star 0.0 elite_a

TIME 22.4
ENEMY_SWITCH_PATH_PROFILE elite_a 0 1 escape_arc escape_tempo 0.0
```

### 5.3 分组状态机控制（强制攻击 / 强制撤离）

```txt
EMITTER_DEFINE diver_shot AIMED 0.75 2 0.14 270 NEEDLE 1
ENEMY_MODEL_DEFINE diver_ctrl SNIPER 9 0 0.55 5.20 300 1
ENEMY_TEMPLATE_BIND_EMITTER diver_ctrl diver_shot

TIME 30.0
ENEMY_SPAWN_PATH diver_ctrl -40 120 220 0 0.10 2 side_left_dive 0.35 left_grp
+0.30 ENEMY_SPAWN_PATH diver_ctrl 640 120 220 0 0.10 2 side_right_dive 0.35 right_grp

TIME 31.6
ENEMY_FORCE_RETREAT right_grp

TIME 32.2
ENEMY_FORCE_ATTACK left_grp
```

### 5.4 多发射器组合与切换

```txt
ENEMY_MODEL_DEFINE core ELITE 60 0 0.80 7.00 220 1
EMITTER_DEFINE core_base DOWN 1.20 1 0.20 210 ORB 1
EMITTER_DEFINE core_ring RING8 1.10 1 0.00 175 RING 1 0 10 6
EMITTER_DEFINE core_aim AIMED 0.45 2 0.10 280 NEEDLE 1
ENEMY_TEMPLATE_BIND_EMITTER core core_base

TIME 20.0
ENEMY_SPAWN core 300 120 boss_core
ENEMY_BIND_EMITTER boss_core core_ring 1
ENEMY_BIND_EMITTER boss_core core_aim 0

TIME 22.0
ENEMY_SET_EMITTER boss_core core_aim 1

TIME 25.0
ENEMY_SET_EMITTER boss_core core_ring 0
```

---

## 6. 兼容 / 弃用命令（放后，不推荐）

> 以下命令保留是为了兼容旧关卡；新关卡建议迁移到第 3 节核心命令。

### 6.1 旧生成命令

- `SPAWN TYPE x y`
  - 旧：按 `TYPE` 直接生成单体敌机。
  - 推荐替代：`ENEMY_MODEL_DEFINE + ENEMY_SPAWN`。

- `SPAWN_LINE TYPE count startX startY stepX stepY`
  - 旧：按 `TYPE` 批量生成直线编队。
  - 推荐替代：`ENEMY_MODEL_DEFINE + ENEMY_SPAWN_LINE`。

- `ENEMY_DEFINE ...`
  - 旧：把敌机模型参数与默认发射器参数混在一条命令中。
  - 推荐替代：`ENEMY_MODEL_DEFINE + EMITTER_DEFINE + ENEMY_TEMPLATE_BIND_EMITTER`。

### 6.2 旧路径命令

- `SPAWN_PATH TYPE x y speed loop holdSec x1 y1 x2 y2 ...`
- `SPAWN_PATH_USE TYPE x y speed loop holdSec pathName`
- `SPAWN_PATH_EASE TYPE x y speed loop holdSec x1 y1 x2 y2 ...`
- `SPAWN_PATH_EASE_USE TYPE x y speed loop holdSec pathName`
- `SPAWN_PATH_CURVE TYPE x y speed loop holdSec [curveTension] x1 y1 x2 y2 ...`
- `SPAWN_PATH_CURVE_USE TYPE x y speed loop holdSec pathName [curveTension]`
- `SPAWN_CUSTOM_PATH_USE TYPE x y hp moveSpeedY waveIntervalSec shotsPerBurst burstIntervalSec bulletSpeed attackPattern bulletStyle damage pathSpeed loop holdSec easeFlag pathName [curveTension] [enterSec] [attackSec] [retreatSpeedY] [retreatEnabled]`

推荐替代：
- 优先 `ENEMY_SPAWN_PATH*`（模板化）
- 或 `*_PATH_PROFILE*`（复杂节奏）

---

## 7. 其他命令

### 7.0 发射器模板参数

- `EMITTER_DEFINE emitterName attackPattern waveIntervalSec shotsPerBurst burstIntervalSec bulletSpeed bulletStyle damage [spreadDeg] [targetX] [targetY] [ringWays] [rotationStepDeg]`

参数说明：
- `spreadDeg`：`SPREAD3 / FIXED_FAN / AIMED_FAN` 的角度参数。
- `targetX,targetY`：`FIXED_FAN` 的目标点（其余模式可忽略）。
- `ringWays`：`RING8` 的环弹路数。
- `rotationStepDeg`：`SPIRAL4 / RING8` 每次触发相位增量。

### 7.1 敌机锚定弹幕原语（推荐）

- `ENEMY_BARRAGE_FAN tag targetX targetY count spreadDeg speed style [damage] [lifetimeSec]`
- `ENEMY_BARRAGE_AIMED_FAN tag count spreadDeg speed style [damage] [lifetimeSec]`
- `ENEMY_BARRAGE_RING tag count speed baseAngleDeg style [damage] [lifetimeSec]`

说明：
- 上述命令为兼容保留；新脚本建议优先使用 `ENEMY_FIRE_EMITTER` + `EMITTER_DEFINE`。
- 所有发弹起点来自当前存活且 `scriptTag == tag` 的敌机位置，不再使用“凭空固定坐标发弹”。
- 同名 `tag` 的多敌机会同时发弹（可用于编队齐射）。

可选参数：
- `[damage]`：默认 `1`
- `[lifetimeSec]`：默认 `0`（不限制寿命）

### 7.2 敌机锚定持续发射器（推荐）

- `ENEMY_EMITTER_RING tag count speed baseAngleDeg angleStepDeg intervalSec durationSec style [damage] [lifetimeSec]`
- `ENEMY_EMITTER_AIMED_FAN tag count spreadDeg speed intervalSec durationSec style [damage] [lifetimeSec]`

说明：
- 上述命令为兼容保留；新脚本建议优先使用 `ENEMY_PULSE_EMITTER` + `EMITTER_DEFINE`。
- 发射器每个触发周期都会按 `tag` 扫描当前存活敌机，并从其当前位置发弹。
- 这样可保证读谱锚点始终可见，避免“场景中心凭空出弹”。

可选参数：
- `[damage]`：默认 `1`
- `[lifetimeSec]`：默认 `0`

备注：
- 若 `intervalSec <= 0`，会使用内部默认间隔。
- 若 `durationSec <= 0`，会使用内部默认持续时长。

### 7.3 兼容旧命令（不推荐新关卡使用）

- `BARRAGE_FAN x y targetX targetY count spreadDeg speed style [damage] [lifetimeSec]`
- `BARRAGE_AIMED_FAN x y count spreadDeg speed style [damage] [lifetimeSec]`
- `BARRAGE_RING x y count speed baseAngleDeg style [damage] [lifetimeSec]`
- `EMITTER_RING x y count speed baseAngleDeg angleStepDeg intervalSec durationSec style [damage] [lifetimeSec]`
- `EMITTER_AIMED_FAN x y count spreadDeg speed intervalSec durationSec style [damage] [lifetimeSec]`

说明：
- 这些命令仍可执行，但会输出弃用告警。
- 新关卡应优先使用 `ENEMY_*` 版本，保证弹幕来源可预判。

### 7.4 Boss

- `BOSS bossId`

---

## 8. 枚举与取值

- `TYPE`：`BASIC`、`SNIPER`、`TANK`、`ELITE`
- `attackPattern`：`DOWN`、`AIMED`、`FIXED_FAN`、`AIMED_FAN`、`SPREAD3`、`SPIRAL4`、`RING8`
- `style` / `bulletStyle`：`ORB`、`NEEDLE`、`DIAMOND`、`RING`

---

## 9. 脚本告警

解析阶段会输出：

```txt
[LevelScript Warning] <file>:<line> - <message>
```

当前覆盖：
- 未知命令
- `TIME` / `WAIT` / `AT` / `+dt` 语法错误
- 命令必填参数缺失
- `SPAWN_PATH*` 路径点缺失
- `SPAWN_PATH_USE` / `SPAWN_PATH_EASE_USE` 引用未定义路径模板
- `SPAWN_CUSTOM_PATH_USE` / `ENEMY_SPAWN_PATH` 引用未定义路径模板
- `ENEMY_SPAWN` / `ENEMY_SPAWN_PATH` 引用未定义敌机模板
