# Touhou Clone (C++ / SFML)

这是一个使用 C++ 和 SFML 库编写的简单弹幕射击游戏（STG）框架，模仿东方 Project 的基础玩法。

## 目录结构

- `src/`: 源代码文件 (.cpp)
- `include/`: 头文件 (.h)
- `assets/`: 游戏资源（图片、声音等）
- `CMakeLists.txt`: CMake 构建配置

## 依赖项

本项目依赖 **SFML 2.5+**。

已使用 FetchContent 集成 SFML，如果你想手动安装，请参考以下说明：

### Windows (使用 vcpkg)

如果你使用 vcpkg，可以这样安装 SFML：

```bash
vcpkg install sfml:x64-windows
```

### Linux (Ubuntu/Debian)

```bash
sudo apt-get install libsfml-dev
```

## 构建说明

使用 CMake 进行构建：

1. 创建构建目录：
   ```bash
   mkdir build
   cd build
   ```

2. 生成构建文件：
   ```bash
   cmake ..
   ```

3. 编译：
   ```bash
   cmake --build .
   ```

4. 运行：
   ```bash
   ./TouhouClone.exe
   ```

## 已实现功能
- **方向键**: 移动
- **Shift 键**: 低速模式
- **Z 键**: 射击
- **X 键**: 使用符卡
- **自机**: 基础移动和射击
- **敌机**: 基础敌人的随机生成和行为逻辑
- **弹幕**: 简单的弹幕和碰撞检测
- **得分系统**: 基础得分统计
- **关卡设计 (Stage)**: 简单的关卡流程和敌人生成 
- **Boss 战**: 关底 Boss 阶段战（转场、非符/符卡切换）
- **双关卡流程**: Stage 1 -> Stage 2 自动衔接，关卡清除后短过场进入下一关
- **道具**: 敌人掉落道具（如P点、蓝点、符卡和残机）
- **擦弹系统**: 近距离掠过敌弹可获得擦弹计数与连擦分数奖励
- **敌机生命周期**: 普通敌人默认在攻击一段时间后停火并撤离，支持“全避不攻击”推进关卡

## 暂未实现
1. **资源加载**: 使用 `sf::Texture` 和 `sf::Sprite` 替换目前的形状绘制，加载实际的角色和子弹图片。
2. **音效和音乐**: 添加背景音乐和音效。
3. **UI 界面**: 添加游戏菜单、暂停界面和游戏结束界面。
4. **更多敌人类型**: 增加不同类型的敌人和更复杂的弹幕模式。

## 关卡脚本（Level）语法

当前推荐三层结构：
- **Enemy Model（敌机模型）**：`ENEMY_MODEL_DEFINE`
- **Path（行动路径）**：`PATH_DEFINE`、`PATH_PROFILE_DEFINE`、`ENEMY_SPAWN_PATH*`
- **Emitter（弹幕发射器）**：`EMITTER_DEFINE`、`ENEMY_TEMPLATE_BIND_EMITTER`、`ENEMY_FIRE_EMITTER`、`ENEMY_PULSE_EMITTER`

设计约定：
- `TYPE` 主要用于区分外观与判定尺寸。
- 新关卡不要继续使用“敌机+弹幕混合定义”作为主路径（`ENEMY_DEFINE` 仅兼容）。
- 新弹幕优先通过 `EMITTER_DEFINE` 扩展，不新增脚本命令。

完整参考见：`docs/LEVEL_SCRIPT_REFERENCE.md`

扩展教程见：`docs/EXTENSION_GUIDE.md`（新增敌人类型/弹型/轨迹/脚本命令的修改入口与步骤）

Boss 扩展指南见：`docs/BOSS_EXTENSION_GUIDE.md`（阶段、转场、符卡模式与可扩展接口）

### 快速时间语法

- `TIME t`：把时间游标设置到绝对时间 `t`
- `WAIT dt`：时间游标向后推进 `dt`
- `AT t COMMAND ...`：在绝对时间 `t` 执行命令
- `+dt COMMAND ...`：先推进 `dt`，再执行命令
- `t COMMAND ...`：传统绝对时间写法
- `COMMAND ...`：不写时间时，默认在当前时间游标执行

加载后事件会按时间稳定排序。

### 快速命令索引

- 路径模板：`PATH_DEFINE`、`PATH_PROFILE_DEFINE`
- 发射器模板：`EMITTER_DEFINE`
- 敌机模型模板：`ENEMY_MODEL_DEFINE`
- 模板组装：`ENEMY_TEMPLATE_BIND_EMITTER`
- 生成：`ENEMY_SPAWN`、`ENEMY_SPAWN_LINE`、`ENEMY_SPAWN_PATH`、`ENEMY_SPAWN_PATH_LINE`、`ENEMY_SPAWN_PATH_PROFILE`
- 运行时编排：`ENEMY_FORCE_RETREAT`、`ENEMY_FORCE_ATTACK`、`ENEMY_SWITCH_PATH`、`ENEMY_SWITCH_PATH_PROFILE`
- 运行时火力：`ENEMY_BIND_EMITTER`、`ENEMY_SET_EMITTER`、`ENEMY_SET_ALL_EMITTERS`、`ENEMY_FIRE_EMITTER`、`ENEMY_PULSE_EMITTER`
- Boss：`BOSS`

兼容命令（不推荐新关卡使用）：`ENEMY_DEFINE`、`SPAWN*`、`SPAWN_PATH*`、`SPAWN_CUSTOM_PATH_USE`、`BARRAGE_*`、`EMITTER_*`、`ENEMY_BARRAGE_*`、`ENEMY_EMITTER_*`。

### 关键枚举

- `TYPE`：`BASIC`、`SNIPER`、`TANK`、`ELITE`
- `attackPattern`：`DOWN`、`AIMED`、`FIXED_FAN`、`AIMED_FAN`、`SPREAD3`、`SPIRAL4`、`RING8`
- `style` / `bulletStyle`：`ORB`、`NEEDLE`、`DIAMOND`、`RING`

路径模式补充：
- `ENEMY_SPAWN_PATH` / `SPAWN_CUSTOM_PATH_USE` 中 `easeFlag` 含义：
   - `0`：线性路径
   - `1`：缓动路径（ease-in-out）
   - `2`：曲线路径（Catmull-Rom 平滑）
- 曲线路径可选张力参数：
   - `ENEMY_SPAWN_PATH ... easeFlag pathName [curveTension]`
   - `SPAWN_CUSTOM_PATH_USE ... easeFlag pathName [curveTension]`
   - `SPAWN_PATH_CURVE ... holdSec [curveTension] x1 y1 ...`
   - `SPAWN_PATH_CURVE_USE ... holdSec pathName [curveTension]`
   - `curveTension` 取值建议 `0.0 ~ 1.0`：越小越圆滑，越大越接近折线。

### 脚本告警

解析阶段会输出带行号告警：

```txt
[LevelScript Warning] <file>:<line> - <message>
```

当前覆盖未知命令、时间语法错误、必填参数缺失、路径参数缺失、模板引用未定义等常见问题。

## 当前弹型能力

- 玩家：主射击、追踪弹
- 敌方：圆弹、针弹、菱弹、环弹（按敌人/Boss 模式区分）