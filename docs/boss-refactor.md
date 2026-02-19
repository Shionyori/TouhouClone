# Boss 重构迭代记录（2026-02-17）

> 目标：同时解决“表现生硬”和“实现不易扩展”两个问题。

## Step 1：阶段转场从瞬切改为状态机

### 背景问题
- 原实现在阶段结束后很快切到下一段，体感突兀。
- 清弹、停火、入场、开火等行为混在一起，难以细调。

### 实施
- 在 Boss 核心引入 `TransitionPhase`：`ExitPause -> Reposition -> IntroPause`。
- 转场期间禁伤、禁射；到位后重置段计时并进入新攻击段。
- 暴露查询接口：
  - `isTransitioning()`
  - `getTransitionProgress()`

### 效果
- 阶段切换有明确节奏，不再硬切。
- Game/UI 层可以按进度做提示和处理。

---

## Step 2：Game 层联动转场表现

### 背景问题
- 仅 Boss 内部转场还不够，屏幕残弹会削弱“宣言空窗”体验。

### 实施
- Boss 转场时，Game 层持续清理敌弹。
- Boss UI 增加 `PHASE TRANSITION` 提示和进度条。
- 转场时血条配色与符卡名显示策略做了区分。

### 效果
- 转场期间读屏压力降低。
- 视觉反馈更接近“阶段宣言”的演出逻辑。

---

## Step 3：Boss 核心可扩展化

### 背景问题
- Boss 配置与逻辑耦合较高，新 Boss 开发要重复写大量胶水代码。

### 实施
- 增加可直接扩展的接口：
  - `addAttack(...)`
  - `BossTransitionConfig` + `setTransitionConfig(...)`
  - 生命周期钩子 `onTransitionBegin/onTransitionEnd`
  - 通用发弹 helper：`fireAimedFan/fireRing`
- 补充 `docs/BOSS_EXTENSION_GUIDE.md`。

### 效果
- 攻击段、转场参数、演出钩子解耦。
- 新 Boss 可以更快搭建并保持代码风格一致。

---

## Step 4：修复入场后“瞬移”并重做 Boss1

### 背景问题
- 入场后切入 Non-Spell 时存在首帧跳位（锚点不连续）。
- `Boss1` 的 `if/else` 链过长，可维护性差。

### 实施
- 先修复跳位：
  - 首段运动改为“以实际入场结束位置为锚点”。
  - 初始入场目标统一使用 transition 的 `repositionTarget`。
- 重做 `Boss1` 结构：
  - `PatternRuntime` 统一管理每段运行时状态。
  - 拆分为独立函数：
    - 开火：`fireNonSpell1/fireSpell1/fireNonSpell2/fireSpell2`
    - 移动：`moveNonSpell1/moveSpell1/moveNonSpell2`
  - 使用 `switch` 分发，避免长链判断。
  - `Spell1` 也改成基于入场锚点的连续轨迹，消除潜在跳位。

### 效果
- 入场与首段行为连接自然。
- Boss1 逻辑结构清晰，后续改弹幕/改移动更安全。

---

## 验证记录

- 每个阶段重构后均执行：`cmake --build build`
- 本次最终状态：构建通过。

---

## 后续建议

1. 把 `Boss1` 的 pattern 分发进一步升级为“注册表式”（`patternId -> handler`）。
2. 增加“开场渐进强度曲线”（前 1 秒稀疏，随后满强度）。
3. 后续 Boss（如 Boss2）直接按 `BossTransitionConfig + addAttack + helper` 模板实现，避免再回到硬编码风格。

# Stage 1 / Stage 2 设计说明（东方风格）

## 设计目标

- 保持“道中读谱 + Boss阶段学习”的节奏。
- Stage 1 作为教学与压力入门，Stage 2 提升密度与机动要求。
- 关卡衔接采用短过场，避免突兀切换。

## Stage 1（已完善）

### 道中结构
- A 段：侧向入场 + 基础扇形，建立“移动读法”。
- B 段：上方轨道编队 + 持续发射器，训练“安全区迁移”。
- C 段：交叉路径 + 快速针弹，强化“点位预判”。
- D 段：预 Boss 压轴（坦克/精英 + 环形压场），形成高潮。

### Boss1 设计
- 2 组 Non-Spell + SpellCard。
- 转场有停火/转位/入场空窗。
- 一符和首段运动基于入场锚点，消除首帧跳位。

## Stage 2（新增）

### 道中结构
- A 段：高位曲线编队 + 自机狙扇压，强调引导移动。
- B 段：中轴环线与交叉狙击，强调节奏切换。
- C 段：雨幕三线 + 坦克混压，强调资源管理。
- D 段：多精英预 Boss，形成高密度前奏。

### Boss2 设计
- 双阶段共 4 模式：
  - NonSpellA：针扇 + 偶数轮环弹
  - SpellA：双层旋转环 + 窄扇压制
  - NonSpellB：左/右/中三点切换 + 高频扇环
  - SpellB：双向旋环 + 高速窄针终符
- 使用统一 `Boss` helper 发弹，便于后续扩展。

## 关卡衔接机制

- 判定条件：
  - 无 Active Boss
  - 敌人列表为空
  - 当前关卡时间线事件与发射器已结束
- 触发后进入短过场（`STAGE N CLEAR`），然后自动加载下一关。
- 最终关卡结束后显示 `ALL CLEAR`。

## 后续建议

1. 在过场中加入“阶段标题 + BGM 切换”提示。
2. 为 Stage 2 增加中 Boss（可复用 Boss2 的简化版模式）。
3. 在脚本层增加“章节注释模板”，便于持续迭代平衡。