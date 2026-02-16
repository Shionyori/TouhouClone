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
- **Boss 战**: 基础的 Boss 逻辑和符卡切换
- **道具**: 敌人掉落道具（如P点、蓝点、符卡和残机）

## 暂未实现
1. **擦弹 (Graze)**: 当子弹掠过判定点附近时增加分数。
2. **资源加载**: 使用 `sf::Texture` 和 `sf::Sprite` 替换目前的形状绘制，加载实际的角色和子弹图片。
3. **音效和音乐**: 添加背景音乐和音效。
4. **UI 界面**: 添加游戏菜单、暂停界面和游戏结束界面。
5. **更多敌人类型**: 增加不同类型的敌人和更复杂的弹幕模式。

## 关卡脚本（Level）语法

### 时间组织语法（提升可读性）

- `TIME t`：把时间游标设置到绝对时间 `t`
- `WAIT dt`：时间游标向后推进 `dt`
- `+dt COMMAND ...`：先推进 `dt`，再执行命令
- `COMMAND ...`：不写时间时，默认在当前时间游标执行

以上写法与传统 `time COMMAND ...` 可混用，加载时会按时间自动排序。

- `time SPAWN TYPE x y`
- `time SPAWN_LINE TYPE count startX startY stepX stepY`
- `time BARRAGE_FAN x y targetX targetY count spreadDeg speed style [damage]`
- `time BARRAGE_AIMED_FAN x y count spreadDeg speed style [damage]`
- `time BARRAGE_RING x y count speed baseAngleDeg style [damage]`
- `time EMITTER_RING x y count speed baseAngleDeg angleStepDeg intervalSec durationSec style [damage]`
- `time EMITTER_AIMED_FAN x y count spreadDeg speed intervalSec durationSec style [damage]`
- `time BOSS bossId`

示例：

```txt
TIME 10.0
SPAWN_LINE SNIPER 9 100 -20 50 0

TIME 15.0
SPAWN SNIPER 300 -40
+0.8 BARRAGE_AIMED_FAN 300 140 7 40 260 ORB 1

TIME 22.0
EMITTER_RING 300 180 12 180 0 12 0.25 3.0 RING 1
```

上面的配置会在同一时刻生成 9 个 Sniper，起点 `(100, -20)`，每个单位向右偏移 50。

`style` 当前支持：`ORB`、`NEEDLE`、`DIAMOND`、`RING`。

`[damage]` 为可选参数，未填写时默认 `1`。

## 当前弹型能力

- 玩家：主射击、追踪弹
- 敌方：圆弹、针弹、菱弹、环弹（按敌人/Boss 模式区分）