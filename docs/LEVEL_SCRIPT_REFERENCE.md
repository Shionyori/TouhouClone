# Level 脚本语法参考（统一规范版）

> 本文档是当前实现的**唯一语法基线**。目标：统一可读性、可扩展性、可迁移性。

---

## 1. 语法设计原则

关卡脚本统一为三层：

1. **Enemy Model（敌机模型）**
   - 只描述：`TYPE`、`hp`、`moveSpeedY`、进场/攻击/撤离时序。
   - 命令：`ENEMY_MODEL_DEFINE`。

2. **Path（行动路径）**
   - 只描述：几何路径与运动节奏。
   - 命令：`PATH_DEFINE`、`PATH_PROFILE_DEFINE`、`ENEMY_SPAWN_PATH*`。

3. **Emitter（弹幕发射器）**
   - 只描述：弹幕模式、频率、弹型、伤害、扇形参数、环参数。
   - 命令：`EMITTER_DEFINE`、`ENEMY_TEMPLATE_BIND_EMITTER`、`ENEMY_FIRE_EMITTER`、`ENEMY_PULSE_EMITTER`。

核心结论：
- 新关卡不要再写“敌机参数 + 弹幕参数混合定义”。
- 新关卡不要为新弹幕增加新命令；应通过 `EMITTER_DEFINE` 扩展。

---

## 2. 书写规范（提升辨识性）

### 2.1 命名约定

- 敌机模板名：`snake_case`，前缀建议 `enemy_` 或语义名（如 `scout_fast`）。
- 发射器模板名：建议统一 `em_` 前缀（如 `em_orbit_ring`）。
- 运行时分组 tag：建议 `phaseX_*`（如 `phaseB_orbit`）。

### 2.2 行组织约定

- 一行只写一条命令。
- 波次分段使用 `TIME` + 注释标题。
- 同波次增量事件统一用 `+dt COMMAND ...`。

### 2.3 推荐顺序

每个关卡文件建议按以下顺序书写：

1. `PATH_DEFINE`
2. `PATH_PROFILE_DEFINE`
3. `EMITTER_DEFINE`
4. `ENEMY_MODEL_DEFINE`
5. `ENEMY_TEMPLATE_BIND_EMITTER`
6. 时间线事件（`TIME/WAIT/+dt/AT` + 运行命令）

---

## 3. 时间语法（统一）

- `TIME t`
- `WAIT dt`
- `AT t COMMAND ...`
- `+dt COMMAND ...`
- `t COMMAND ...`（兼容）
- `COMMAND ...`（使用当前时间游标）

说明：
- 加载后事件按时间稳定排序。
- `WAIT` 与 `+dt` 的负值按 `0` 处理。

---

## 4. 核心命令（新关卡主路径）

## 4.1 路径与节奏模板

- `PATH_DEFINE name x1 y1 x2 y2 ...`
- `PATH_PROFILE_DEFINE name speed1 hold1 speed2 hold2 ...`

## 4.2 发射器模板

- `EMITTER_DEFINE emitterName attackPattern waveIntervalSec shotsPerBurst burstIntervalSec bulletSpeed bulletStyle damage [spreadDeg] [targetX] [targetY] [ringWays] [rotationStepDeg]`

参数说明：
- `spreadDeg`：用于 `SPREAD3 / FIXED_FAN / AIMED_FAN`。
- `targetX targetY`：仅 `FIXED_FAN` 使用。
- `ringWays`：仅 `RING8` 使用。
- `rotationStepDeg`：`SPIRAL4 / RING8` 相位步进。

## 4.3 敌机模型模板

- `ENEMY_MODEL_DEFINE name TYPE hp moveSpeedY [enterSec] [attackSec] [retreatSpeedY] [retreatEnabled]`

## 4.4 模板组装

- `ENEMY_TEMPLATE_BIND_EMITTER templateName emitterName [enabled]`

## 4.5 生成命令

- `ENEMY_SPAWN name x y [tag]`
- `ENEMY_SPAWN_LINE name count startX startY stepX stepY [tag]`
- `ENEMY_SPAWN_PATH name x y pathSpeed loop holdSec easeFlag pathName [curveTension] [tag]`
- `ENEMY_SPAWN_PATH_LINE name count startX startY stepX stepY pathSpeed loop holdSec easeFlag pathName [curveTension] [tag]`
- `ENEMY_SPAWN_PATH_PROFILE name x y loop easeFlag pathName profileName [curveTension] [tag]`

## 4.6 运行时调度

- `ENEMY_FORCE_RETREAT tag`
- `ENEMY_FORCE_ATTACK tag`
- `ENEMY_SWITCH_PATH tag pathSpeed loop holdSec easeFlag pathName [curveTension]`
- `ENEMY_SWITCH_PATH_PROFILE tag loop easeFlag pathName profileName [curveTension]`

## 4.7 运行时火力控制

- `ENEMY_BIND_EMITTER tag emitterName [enabled]`
- `ENEMY_SET_EMITTER tag emitterName enabled`
- `ENEMY_SET_ALL_EMITTERS tag enabled`
- `ENEMY_FIRE_EMITTER tag emitterName [phaseAngleDeg]`
- `ENEMY_PULSE_EMITTER tag emitterName intervalSec durationSec [phaseAngleDeg]`

## 4.8 Boss

- `BOSS bossId`

---

## 5. 枚举与参数

- `TYPE`：`BASIC`、`SNIPER`、`TANK`、`ELITE`
- `attackPattern`：`DOWN`、`AIMED`、`FIXED_FAN`、`AIMED_FAN`、`SPREAD3`、`SPIRAL4`、`RING8`
- `bulletStyle/style`：`ORB`、`NEEDLE`、`DIAMOND`、`RING`
- `easeFlag`：`0`（线性）/ `1`（ease-in-out）/ `2`（曲线）
- `curveTension`：建议 `0.0 ~ 1.0`

---

## 6. 最小推荐模板

```txt
# path
PATH_DEFINE lane_a 120 120 240 160 360 160 480 120
PATH_PROFILE_DEFINE lane_tempo 220 0.00 150 0.20 240 0.00

# emitters
EMITTER_DEFINE em_lane_main AIMED_FAN 0.75 7 0.00 250 NEEDLE 1 52
EMITTER_DEFINE em_lane_ring RING8 1.10 1 0.00 180 RING 1 0 300 700 12 8

# enemy model
ENEMY_MODEL_DEFINE lane_ctrl SNIPER 10 0 0.60 6.00 260 1
ENEMY_TEMPLATE_BIND_EMITTER lane_ctrl em_lane_main 1
ENEMY_TEMPLATE_BIND_EMITTER lane_ctrl em_lane_ring 0

TIME 12.0
ENEMY_SPAWN_PATH lane_ctrl -40 100 210 0 0.10 2 lane_a 0.25 phaseA_lane

TIME 14.0
ENEMY_SET_EMITTER phaseA_lane em_lane_ring 1

TIME 16.0
ENEMY_PULSE_EMITTER phaseA_lane em_lane_ring 0.28 2.0 12
```

---

## 7. 兼容/弃用命令（仅遗留）

以下命令仍可执行，但新关卡不推荐使用：

- 旧敌机定义：`ENEMY_DEFINE`
- 旧生成：`SPAWN`、`SPAWN_LINE`
- 旧路径：`SPAWN_PATH*`、`SPAWN_CUSTOM_PATH_USE`
- 旧“按弹幕类型”命令：
  - `ENEMY_BARRAGE_FAN`、`ENEMY_BARRAGE_AIMED_FAN`、`ENEMY_BARRAGE_RING`
  - `ENEMY_EMITTER_RING`、`ENEMY_EMITTER_AIMED_FAN`
- 旧“无实体锚点”命令：`BARRAGE_*`、`EMITTER_*`

迁移原则：
- `ENEMY_BARRAGE_*` -> `ENEMY_FIRE_EMITTER`
- `ENEMY_EMITTER_*` -> `ENEMY_PULSE_EMITTER`
- `ENEMY_DEFINE` -> `ENEMY_MODEL_DEFINE + EMITTER_DEFINE + ENEMY_TEMPLATE_BIND_EMITTER`

---

## 8. 告警与排错

解析器告警格式：

```txt
[LevelScript Warning] <file>:<line> - <message>
```

常见原因：
- 模板名未定义（敌机 / 路径 / profile / emitter）
- 参数数量不足
- 时间语法错误
- 遗留命令触发弃用告警
