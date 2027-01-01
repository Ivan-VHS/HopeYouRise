<div align="center">

# HopeYouRise — 有界 C17 游戏引擎运行时

**用于确定性模拟、世界状态、CPU 参考渲染与便携式游戏集成的可复用运行时。**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Core-C17-171717?style=for-the-badge" alt="C17 核心" />
<img src="https://img.shields.io/badge/Simulation-deterministic-f0c94a?style=for-the-badge" alt="确定性模拟" />
<img src="https://img.shields.io/badge/Renderer-CPU%20reference-171717?style=for-the-badge" alt="CPU 参考渲染器" />
<img src="https://img.shields.io/badge/README-4_languages-f0c94a?style=for-the-badge" alt="四种语言" />
</div>

HopeYouRise（HYR）是一个可复用、独立的游戏引擎项目，而不是某一款具体游戏。其有界 C17 运行时提供确定性模拟、实体管理、CPU 参考渲染器、碰撞查询与集成契约。使用 HYR 的游戏各自拥有角色、规则、关卡、原创资源、战役和数值平衡。

## 当前运行时能力

- **世界与实体基础：**由调用方持有的世界存储、带代际标识的实体以及有界 Q16.16 固定步长模拟。
- **确定性状态：**稳定的状态哈希与可预测的绘制命令生成。
- **CPU 参考渲染器：**ARGB8888 输出、纹理注册和有界 BMP 导入。
- **碰撞基础：**2D AABB 接触响应以及 3D AABB 接触/查询原语。
- **渲染工具：**原生 CPU 2D/3D 算法与包含 35 种图形技术的有界目录。
- **动画与场景：**按 tick 驱动的精灵动画、场景序列化和编辑命令历史。
- **Rollback 基础：**快照与输入时间线，为确定性回放工作流提供基础。
- **输入运行时：**代际安全设备槽、有界输入事件、动作绑定、SOCD 处理，以及按 tick 识别 QCF/QCB/DP/charge 输入。
- **格斗模拟：**数据驱动的招式窗口、hitbox/hurtbox/pushbox 分离、clash/trade 结算、guard、hitstop、stun、取消类别与事件回执。
- **Utility AI：**特征曲线、有界动作评分、冷却准入、稳定优先级排序和带种子的平局决策。
- **粒子与摄像机：**用于效果和表现的有界运行时原语。

## 明确的范围边界

当前运行时不宣称提供完整硬件 GPU 渲染器、通用 3D 场景编辑器、任意形状连续碰撞检测、关节系统、生产级导航、完整资源烘焙/流式服务、经过认证的在线传输、匹配系统或生产级 rollback 协调器。2.5D 与 3D 路径仍分阶段推进：CPU 算法和描述符不能被视为已认证的硬件图形后端。

## 所有权与集成模型

| 层 | 责任 |
|---|---|
| HopeYouRise 运行时 | 世界、实体生命周期、固定 tick 与 CPU 参考渲染 |
| Reaper | 游戏领域策略、确定性规则、命令与回放契约 |
| Duck 宿主集成 | 显式的时钟、输入、会话、窗口、表面和设备提供方 |
| 消费游戏 | 角色阵容、关卡、战斗规则、原创资源与平衡 |
| HopeYouRise Studio | 通过版本化 C ABI 连接的 C# / .NET 10 + Avalonia 编辑器外壳 |
| VentuSample | 创意音频、DSP 与素材；HYR 不拥有混音器或音频回调 |

一个可变模拟世界必须只有一个权威所有者。游戏可以将 HYR 用作世界运行时，也可以消费 HYR 的只读表现投影；两种所有权模式不得相互竞争。

## 消费游戏内容示例

<p align="center"><img src="games/potreby/assets/archive/potreby-arena-keyart.svg" alt="Potreby consumer-game arena artwork illustrating a game that can use HopeYouRise" width="100%" /></p>
<p align="center"><img src="games/potreby/assets/archive/fighters_atlas.png" alt="Potreby consumer-game fighter atlas, not an engine editor screenshot" width="74%" /></p>
<p align="center"><sub>Example consuming-game assets under <code>games/potreby/</code>. These assets belong to the game integration and are not presented as HopeYouRise engine UI.</sub></p>

上方图像属于 `games/potreby/` 下的独立 Potreby 游戏集成。它们展示了游戏如何在使用引擎运行时的同时拥有自己的角色阵容和视觉资源；这些图像不是引擎界面截图，也不代表这些资源属于通用运行时 API。

## 桌面编辑器

HopeYouRise Studio 是一个 C# / .NET 10 + Avalonia 桌面外壳，通过版本化的 `hyr_editor_bridge` ABI 连接 C17 运行时。当前编辑功能包括世界层级、精灵创建/删除、Q16.16 变换检查器、undo/redo、固定步长播放/暂停、CPU 参考视口以及场景保存/加载。文件选择器和场景流由桌面宿主负责；原生运行时只接收有界缓冲区。

构建原生运行时与编辑器桥接层（需要 CMake 3.16+ 和 C17 编译器）：

```sh
cmake -S . -B build -DHYR_ENABLE_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

构建并运行桌面编辑器：

```sh
dotnet restore editor/HyrEditor/HyrEditor.csproj
dotnet build editor/HyrEditor/HyrEditor.csproj -c Release
dotnet run --project editor/HyrEditor/HyrEditor.csproj
```

将平台对应的 `hyr_editor_bridge` 库放入编辑器输出目录的 `native/` 文件夹，或设置 `HYR_NATIVE_LIBRARY`。详见 [editor/HyrEditor/README.md](editor/HyrEditor/README.md)。

## 构建与测试

独立原生目标没有强制性的第三方依赖。在仓库根目录运行：

```sh
cmake -S engine/hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

可选 Zig 0.17.1 数值/几何一致性测试：

```sh
zig fmt --check engine/hyr/zig/src/hyr.zig
zig test engine/hyr/zig/src/hyr.zig
```

## 仓库导航

- `engine/hyr/` — 独立 C17 运行时、版本化编辑器 ABI、公共头文件与原生测试。
- `editor/HyrEditor/` — C# / Avalonia 桌面编辑器外壳。
- `engine/hyr/zig/` — 可选 Zig 数值/几何一致性模块。
- `integrations/reaper/` — 属于 Reaper 的契约与策略源快照。
- `docs/` — 架构、成熟度、阶段路线图、游戏配置、验证和集成边界。
- `provenance/` — 上游路径、修订版本、许可证与迁移说明。

## 来源与许可

导入的 HYR/Reaper 源代码依据 Apache-2.0 许可证分发，详见 [LICENSE](LICENSE)。上游来源与文件级溯源记录在 [provenance/SOURCES.md](provenance/SOURCES.md)。具有不同复用条件的外部宿主代码仅提供链接，不会在缺少说明的情况下直接复制。

## 工程原则

只有当归属代码、契约、故障行为、测试和目标环境证据彼此一致时，能力才视为已实现。路线图条目、描述符、参考策略或未完成集成都不能证明原生提供方已经可用。

## 项目维护者

[ Ivan-VHS ](https://github.com/Ivan-VHS) · [许可证](LICENSE)
