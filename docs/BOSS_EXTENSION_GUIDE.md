# Boss 系统扩展指南

本文档说明当前 `Boss` 框架的设计与扩展方式，目标是：
- 更平滑的阶段切换
- 更少重复代码
- 更容易新增 Boss 与符卡

## 1. 架构总览

`Boss` 继承自 `Enemy`，但拥有独立的“攻击段 + 转场状态机”。

核心状态：
- 攻击段数组 `mAttacks`（可包含 Non-Spell / SpellCard）
- 当前攻击段索引 `mCurrentAttackIndex`
- 段内计时器 `mTimer`
- 转场状态机 `TransitionPhase`

转场阶段（固定顺序）：
1. `ExitPause`：当前段结束后的短暂停顿（停火/无敌）
2. `Reposition`：移动到下一段入场点
3. `IntroPause`：到位后的宣言空窗
4. 进入下一攻击段

## 2. 攻击段模型

### 2.1 数据结构

`BossAttack` 字段：
- `type`: `NonSpell` / `SpellCard`
- `maxHp`, `currentHp`
- `duration`
- `patternId`
- `name`（仅符卡名）

### 2.2 添加攻击段

推荐方式：
- `addAttack(...)`：逐段添加（最灵活）
- `addPhase(...)`：一次添加 Non-Spell + SpellCard（便捷）

示例（逐段）：

```cpp
addAttack(BossAttackType::NonSpell, 600, 101, 55.f);
addAttack(BossAttackType::SpellCard, 900, 102, 60.f, "Moon Sign: ...");
```

## 3. 转场配置

可通过 `BossTransitionConfig` 定制每个 Boss 的转场观感：
- `exitPause`
- `introPause`
- `repositionTarget`
- `repositionSpeed`
- `arrivalThreshold`

示例：

```cpp
BossTransitionConfig cfg;
cfg.exitPause = sf::seconds(0.7f);
cfg.introPause = sf::seconds(1.1f);
cfg.repositionTarget = {300.f, 110.f};
cfg.repositionSpeed = 280.f;
setTransitionConfig(cfg);
```

## 4. 生命周期钩子（推荐重写点）

### 4.1 `onPhaseBegin()`

在“下一段已就绪”时调用，适合：
- 清理 pattern 局部状态
- 设置首波开火延迟
- 重置移动状态机

### 4.2 `onTransitionBegin(int clearedAttackIndex, int nextAttackIndex)`

在阶段结束并开始转场时调用，适合：
- 记录段落结算数据
- 切换演出状态

### 4.3 `onTransitionEnd(int startedAttackIndex)`

在转场完成、下一段正式开打时调用，适合：
- 开启段落专属特效
- 触发音效/播报（后续可接）

## 5. 通用发弹 Helper（减少重复）

当前建议把发弹 helper 放在 `src/Boss.cpp` 的局部实现层（而不是 `Boss` 基类接口），避免基类持续膨胀。

- `fireAimedFan(...)`
  - 按目标方向发射扇形
  - 适合 Non-Spell 的基础压制波

- `fireRing(...)`
  - 发射环形（支持 0 速度作为驻留弹）
  - 适合符卡构图与空间控制

建议在具体 Boss 实现中复用这些局部 helper，减少每个符卡重复写三角函数，同时保持基类简洁。

## 6. 新增 Boss 的推荐流程

1. 在 `src/Boss.cpp` 新建子类（如 `class Boss3 : public Boss`）
2. 构造函数中：
   - `setAppearance(...)`
   - `setTransitionConfig(...)`
   - `addAttack(...)` / `addPhase(...)`
3. 重写：
   - `onPhaseBegin()`
   - `executePattern(...)`
   - （可选）`updateMovement(...)`
4. 在 `Boss::create(...)` 中挂接 `bossId -> Boss3`
5. 在关卡脚本中使用 `BOSS` 指令触发

## 7. 实战建议（面向“还原原作手感”）

- 每段开场前 `0.8s~1.2s` 保持宣言空窗
- Non-Spell 强调“节奏点与读法”，SpellCard 强调“空间主题”
- 转场时优先保证屏幕可读性（停火 + 清弹）
- 弹幕难度建议使用“渐入曲线”（先稀后密），避免突兀峰值

## 8. 与 Game 层的配合

`Game` 当前会基于：
- `isTransitioning()`
- `getTransitionProgress()`

进行 UI 提示与敌弹清理。后续若扩展演出，可继续复用该接口而不改动关卡脚本层。
