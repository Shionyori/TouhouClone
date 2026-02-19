# TouhouClone 扩展开发指南

> 目标：统一到“弹幕发射器 + 行动路径 + 敌人数据模型”三层结构，避免继续堆叠历史兼容设计。

## 1. 新架构总览

当前推荐结构：

- **Enemy Model（敌人数据模型）**
	- 只负责：血量、移动速度、生命周期状态机。
	- 代码位置：`Enemy::ModelConfig`、`Enemy::StateMachineConfig`。

- **Path（行动路径）**
	- 只负责：几何轨迹与运动节奏（`PATH_DEFINE` + `PATH_PROFILE_DEFINE`）。
	- 代码位置：`LevelManager` 路径命令解析 + `Enemy::setWaypointPath*`。

- **Shot Emitter（弹幕发射器）**
	- 只负责：攻击模式、频率、弹型、伤害、启停。
	- 代码位置：`Enemy::ShotEmitterConfig` 与 `Enemy::tryShoot()`。

结论：不要再把弹幕参数塞进“敌人模型定义”。

---

## 2. 脚本层标准工作流

1. `ENEMY_MODEL_DEFINE`：定义模型模板（无弹幕参数）。
2. `EMITTER_DEFINE`：定义可复用弹幕组件。
3. `ENEMY_TEMPLATE_BIND_EMITTER`：组装模板默认火力（可多绑定）。
4. `ENEMY_SPAWN*`：生成实例并绑定路径。
5. `ENEMY_SET_EMITTER` / `ENEMY_SET_ALL_EMITTERS`：运行时切换持续火力阶段。
6. `ENEMY_FIRE_EMITTER` / `ENEMY_PULSE_EMITTER`：运行时做一次性或时间窗口触发。

推荐：
- 关卡稳定火力用模板绑定。
- 演出式切换用 tag 运行时命令。

---

## 3. 扩展点清单

### 3.1 新增敌人外观类型（Type）

改动点：
1. `include/Enemy.h` 增加 `enum Type`。
2. `src/Enemy.cpp` 构造函数补 `shape/hitbox`。
3. `src/LevelManager.cpp` 的 `parseEnemyType(...)` 加映射。
4. `docs/LEVEL_SCRIPT_REFERENCE.md` 更新 `TYPE` 表。

注意：Type 只做表现，不做默认发弹逻辑。

### 3.2 新增弹型（Bullet Style）

改动点：
1. `include/Bullet.h` 增加 `Bullet::Style`。
2. `src/Bullet.cpp` 补视觉与判定。
3. `src/LevelManager.cpp` 的 `parseBulletStyle(...)` 加映射。

### 3.3 新增发射器模式（AttackPattern）

改动点：
1. `include/Enemy.h` 增加 `AttackPattern`。
2. `src/LevelManager.cpp` 的 `parseAttackPattern(...)` 加映射。
3. `src/Enemy.cpp` `tryShoot()` 中补发射分支。

建议：优先在发射器层组合，不新增 Enemy 子类。

### 3.4 新增路径能力

改动点：
1. `LevelManager::loadLevelFromFile` 新增命令解析。
2. 调用 `Enemy::setWaypointPath` 或 `setWaypointPathWithProfile`。
3. 更新 `LEVEL_SCRIPT_REFERENCE` 与示例关卡。

---

## 4. 迁移原则（清理过时设计）

- 新关卡禁止新增 `ENEMY_DEFINE`（旧混合式命令）。
- 新关卡禁止新增 `SPAWN*` 旧命令。
- 尽量不在 `SPAWN_CUSTOM*` 写大串战斗参数，优先模板化。
- 关卡出现“凭空弹幕”时，优先改为 `ENEMY_*` 锚定命令。

---

## 5. 常见问题

- **敌机不发弹**：检查模板是否绑定了发射器；或运行时被 `ENEMY_SET_ALL_EMITTERS tag 0` 关闭。
- **敌机火力异常叠加**：通常是重复执行 `ENEMY_BIND_EMITTER`；可在阶段切换前明确开关状态。
- **路径没生效**：检查路径模板名、profile 名与 `easeFlag`。
- **为了新弹幕又想加新命令**：不需要。优先新增 `AttackPattern` + `EMITTER_DEFINE`，脚本触发统一走 `ENEMY_FIRE_EMITTER` / `ENEMY_PULSE_EMITTER`。

---

## 6. 最小示例（新结构）

```txt
# 1) 模型
ENEMY_MODEL_DEFINE assault_sniper SNIPER 12 0 0.50 3.20 320 1

# 2) 发射器
EMITTER_DEFINE assault_main AIMED 0.70 3 0.10 300 NEEDLE 1
EMITTER_DEFINE assault_ring RING8 1.20 1 0.00 180 RING 1 0 8 6

# 3) 模板组装
ENEMY_TEMPLATE_BIND_EMITTER assault_sniper assault_main 1
ENEMY_TEMPLATE_BIND_EMITTER assault_sniper assault_ring 0

# 4) 生成 + 切换
TIME 18.0
ENEMY_SPAWN_LINE assault_sniper 5 120 -30 90 0 assault_wave

TIME 20.0
ENEMY_SET_EMITTER assault_wave assault_ring 1
```
