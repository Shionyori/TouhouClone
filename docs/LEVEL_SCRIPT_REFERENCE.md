# Level 脚本语法参考

本文档归纳当前 `LevelManager` 已实现并可用的关卡脚本语法。

## 1. 时间组织语法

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

## 2. 命令总览

### 2.1 敌机基础生成

- `SPAWN TYPE x y`
- `SPAWN_LINE TYPE count startX startY stepX stepY`

### 2.2 路径模板与路径生成

- `PATH_DEFINE name x1 y1 x2 y2 ...`
- `SPAWN_PATH TYPE x y speed loop holdSec x1 y1 x2 y2 ...`
- `SPAWN_PATH_USE TYPE x y speed loop holdSec pathName`
- `SPAWN_PATH_EASE TYPE x y speed loop holdSec x1 y1 x2 y2 ...`
- `SPAWN_PATH_EASE_USE TYPE x y speed loop holdSec pathName`
- `SPAWN_PATH_CURVE TYPE x y speed loop holdSec [curveTension] x1 y1 x2 y2 ...`
- `SPAWN_PATH_CURVE_USE TYPE x y speed loop holdSec pathName [curveTension]`

参数说明：
- `loop`：`0/1`，是否循环路径。
- `holdSec`：到达路径点后的停留时长。
- `SPAWN_PATH_EASE*`：与 `SPAWN_PATH*` 相同参数，但启用缓动移动。
- `SPAWN_PATH_CURVE*`：与 `SPAWN_PATH*` 相同参数，但启用曲线插值移动（Catmull-Rom）。
- `curveTension`（可选，默认 `0`）：建议范围 `0.0 ~ 1.0`，越小越圆滑，越大越接近折线。

### 2.3 敌机参数化生成

- `SPAWN_CUSTOM TYPE x y hp moveSpeedY waveIntervalSec shotsPerBurst burstIntervalSec bulletSpeed attackPattern bulletStyle damage [enterSec] [attackSec] [retreatSpeedY] [retreatEnabled]`
- `SPAWN_CUSTOM_PATH_USE TYPE x y hp moveSpeedY waveIntervalSec shotsPerBurst burstIntervalSec bulletSpeed attackPattern bulletStyle damage pathSpeed loop holdSec easeFlag pathName [curveTension] [enterSec] [attackSec] [retreatSpeedY] [retreatEnabled]`

说明：
- `SPAWN_CUSTOM*` 用于完全参数化敌机战斗行为。
- 可选状态机参数：
  - `enterSec`：进场阶段持续时间。
  - `attackSec`：攻击阶段持续时间。
  - `retreatSpeedY`：撤离阶段纵向速度。
  - `retreatEnabled`：`0/1`，是否自动进入撤离阶段。
- `easeFlag` 路径模式：
  - `0`：线性路径
  - `1`：缓动路径（ease-in-out）
  - `2`：曲线路径（Catmull-Rom 平滑）
- 当 `easeFlag = 2` 时，可在 `pathName` 后追加可选 `curveTension`。

### 2.4 敌机模板复用（推荐）

- `ENEMY_DEFINE name TYPE hp moveSpeedY waveIntervalSec shotsPerBurst burstIntervalSec bulletSpeed attackPattern bulletStyle damage [enterSec] [attackSec] [retreatSpeedY] [retreatEnabled]`
- `ENEMY_SPAWN name x y`
- `ENEMY_SPAWN_LINE name count startX startY stepX stepY`
- `ENEMY_SPAWN_PATH name x y pathSpeed loop holdSec easeFlag pathName [curveTension]`
- `ENEMY_SPAWN_PATH_LINE name count startX startY stepX stepY pathSpeed loop holdSec easeFlag pathName [curveTension]`

说明：
- 适合复用常见敌机配置，减少长参数重复。
- 模板作用域为当前关卡文件。
- 模板可同时复用战斗参数与状态机参数（进场/攻击/撤离）。
- `ENEMY_SPAWN_LINE` 可按模板快速生成整排/斜排编队。
- `ENEMY_SPAWN_PATH_LINE` 可按模板批量生成“同构路径偏移编队”（每个敌机会在路径模板上按生成偏移量整体平移）。
- `easeFlag` 的模式定义与 `SPAWN_CUSTOM_PATH_USE` 一致（`0/1/2`）。
- 当 `easeFlag = 2` 时，可在 `pathName` 后追加可选 `curveTension`。

### 2.5 弹幕原语（一次性）

- `BARRAGE_FAN x y targetX targetY count spreadDeg speed style [damage] [lifetimeSec]`
- `BARRAGE_AIMED_FAN x y count spreadDeg speed style [damage] [lifetimeSec]`
- `BARRAGE_RING x y count speed baseAngleDeg style [damage] [lifetimeSec]`

可选参数：
- `[damage]`：默认 `1`
- `[lifetimeSec]`：默认 `0`（不限制寿命）

### 2.6 持续发射器

- `EMITTER_RING x y count speed baseAngleDeg angleStepDeg intervalSec durationSec style [damage] [lifetimeSec]`
- `EMITTER_AIMED_FAN x y count spreadDeg speed intervalSec durationSec style [damage] [lifetimeSec]`

可选参数：
- `[damage]`：默认 `1`
- `[lifetimeSec]`：默认 `0`

备注：
- 若 `intervalSec <= 0`，会使用内部默认间隔。
- 若 `durationSec <= 0`，会使用内部默认持续时长。

### 2.7 Boss

- `BOSS bossId`

---

## 3. 枚举与取值

- `TYPE`：`BASIC`、`SNIPER`、`TANK`、`ELITE`
- `attackPattern`：`DOWN`、`AIMED`、`SPREAD3`、`SPIRAL4`、`RING8`
- `style` / `bulletStyle`：`ORB`、`NEEDLE`、`DIAMOND`、`RING`

---

## 4. 典型片段

```txt
# 路径模板
PATH_DEFINE zigzag_mid 180 140 420 140 300 220

# 敌机模板
ENEMY_DEFINE sniper_fast SNIPER 10 120 1.0 1 0.0 250 AIMED NEEDLE 1

TIME 10.0
SPAWN_LINE SNIPER 9 100 -20 50 0

TIME 10.8
ENEMY_SPAWN sniper_fast 280 -20

TIME 11.5
ENEMY_SPAWN_PATH sniper_fast 300 -40 180 1 0.4 0 zigzag_mid

TIME 12.2
BARRAGE_AIMED_FAN 300 140 7 40 260 ORB 1 4.0

TIME 13.0
EMITTER_RING 300 180 12 180 0 12 0.25 3.0 RING 1 5.0
```

---

## 5. 脚本告警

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
