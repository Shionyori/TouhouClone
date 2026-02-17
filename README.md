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

敌机设计约定（当前实现）：
- `TYPE` 主要用于区分外观与判定尺寸。
- 血量、移动、攻击节奏、弹型、进场/攻击/撤离状态机均可通过 `ENEMY_DEFINE` / `SPAWN_CUSTOM*` 自定义。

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

- 敌机生成（兼容旧脚本）：`SPAWN`、`SPAWN_LINE`
- 敌机参数化：`SPAWN_CUSTOM`、`SPAWN_CUSTOM_PATH_USE`
- 敌机模板：`ENEMY_DEFINE`、`ENEMY_SPAWN`、`ENEMY_SPAWN_LINE`、`ENEMY_SPAWN_PATH`、`ENEMY_SPAWN_PATH_LINE`
- 路径：`PATH_DEFINE`、`PATH_PROFILE_DEFINE`、`SPAWN_PATH`、`SPAWN_PATH_USE`、`SPAWN_PATH_EASE`、`SPAWN_PATH_EASE_USE`、`SPAWN_PATH_CURVE`、`SPAWN_PATH_CURVE_USE`、`ENEMY_SPAWN_PATH_PROFILE`、`SPAWN_CUSTOM_PATH_PROFILE`
- 运行时编排：`ENEMY_FORCE_RETREAT`、`ENEMY_FORCE_ATTACK`、`ENEMY_SWITCH_PATH`、`ENEMY_SWITCH_PATH_PROFILE`

建议：新关卡优先使用 `ENEMY_DEFINE + ENEMY_SPAWN*` 与 `*_PATH_PROFILE*`，`SPAWN*` / `SPAWN_PATH*` / `SPAWN_CUSTOM_PATH_USE` 仅兼容旧脚本。
- 弹幕：`BARRAGE_FAN`、`BARRAGE_AIMED_FAN`、`BARRAGE_RING`
- 持续发射器：`EMITTER_RING`、`EMITTER_AIMED_FAN`
- Boss：`BOSS`

### 关键枚举

- `TYPE`：`BASIC`、`SNIPER`、`TANK`、`ELITE`
- `attackPattern`：`DOWN`、`AIMED`、`SPREAD3`、`SPIRAL4`、`RING8`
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