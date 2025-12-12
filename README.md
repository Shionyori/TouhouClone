# Touhou Clone (C++ / SFML)

这是一个使用 C++ 和 SFML 库编写的简单弹幕射击游戏（STG）框架，模仿东方 Project 的基础玩法。

## 目录结构

- `src/`: 源代码文件 (.cpp)
- `include/`: 头文件 (.hpp)
- `assets/`: 游戏资源（图片、声音等）
- `CMakeLists.txt`: CMake 构建配置

## 依赖项

本项目依赖 **SFML 2.5+**。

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
   *(注意：如果在 Windows 上使用 vcpkg，可能需要指定 toolchain file，例如：`cmake .. -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake`)*

3. 编译：
   ```bash
   cmake --build .
   ```

4. 运行：
   ```bash
   ./TouhouClone
   ```

## 玩法控制

- **方向键**: 移动
- **Z 键**: 射击

## 后续开发建议

要将其完善为一个真正的东方 Project 风格游戏，你可以考虑添加以下功能：

1.  **敌人与弹幕模式 (Danmaku Patterns)**: 创建 `Enemy` 类，并设计复杂的子弹发射算法（如圆形弹幕、螺旋弹幕）。
2.  **判定点 (Hitbox)**: 东方系列的判定点通常比角色贴图小，需要在 `Player` 类中实现精确的圆形碰撞检测。
3.  **擦弹 (Graze)**: 当子弹掠过判定点附近时增加分数。
4.  **低速模式 (Focus Mode)**: 按住 Shift 键减慢移动速度并显示判定点。
5.  **资源加载**: 使用 `sf::Texture` 和 `sf::Sprite` 替换目前的形状绘制，加载实际的角色和子弹图片。
