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