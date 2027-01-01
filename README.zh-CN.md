<!-- HopeYouRise README · 简体中文 · top-tier repository identity v1 -->
<!-- HopeYouRise / editorial README identity 2027 -->
<div align="center">
<img src="docs/brand/readme-cover-2027.svg" alt="HopeYouRise editorial identity cover" width="100%" />
<h1>HopeYouRise — 可复用 C17 游戏引擎</h1>
<p><strong>确定性模拟、有界运行时基础组件与可移植游戏集成。</strong></p>
<p><a href="README.md">English</a> · <a href="README.uk.md">Українська</a> · <a href="README.ru.md">Русский</a> · <a href="README.zh-CN.md">简体中文</a></p>
</div>

## 项目概览

HopeYouRise（HYR）是独立、可复用的游戏引擎项目，而不是某款游戏专属应用。其有界 C17 运行时提供确定性模拟、实体管理、CPU 参考渲染器、碰撞查询和集成契约。使用 HYR 的游戏自行拥有角色、规则、关卡、自制资产、战役内容与平衡配置。

## 运行时能力

- 世界与实体基础：调用方管理的世界存储、带代际标识的实体和有界 Q16.16 固定步长模拟。
- 确定性状态：稳定状态哈希与可预测的绘制命令生成。
- CPU 参考渲染器：ARGB8888 输出、纹理注册和有界 BMP 导入。
- 碰撞基础：2D AABB 接触响应，以及 3D AABB 接触/查询原语。
- 渲染工具：原生 CPU 2D/3D 算法和包含 35 种图形技术的有界目录。
- 动画与场景：按 tick 运行的精灵动画、场景序列化和编辑命令历史。
- 回滚原语：快照与输入时间线基础，用于确定性回放工作流。
- 输入运行时：代际安全设备槽、有界输入事件、动作绑定、SOCD 解析和按 tick 识别动作指令。
- 格斗模拟：数据驱动招式窗口、hitbox/hurtbox/pushbox 分离、冲突与互换结算、防御、hitstop、眩晕、取消类别和事件回执。
- 基于有界运行时原语的 Utility AI、粒子和摄影机支架。

## 引擎集成模型

```text
游戏自有内容与规则 → Reaper 游戏策略和集成契约 → HopeYouRise C17 运行时 → 确定性模拟与 CPU 参考渲染 → 宿主提供窗口、输入、时钟和设备服务。
```

## 快速开始

独立引擎需要 CMake 3.16+ 和支持 C17 的编译器。编辑器需要 .NET 10 与兼容的 Avalonia 环境。可选 Zig 一致性验证使用 Zig 0.17.1。集成契约测试需要 Reaper CLI/runtime。

## 原生运行时构建

构建并测试独立原生运行时：

```bash
cmake -S . -B build -DHYR_ENABLE_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## 桌面编辑器

构建并运行桌面编辑器：

```bash
dotnet restore editor/HyrEditor/HyrEditor.csproj
dotnet build editor/HyrEditor/HyrEditor.csproj -c Release
dotnet run --project editor/HyrEditor/HyrEditor.csproj
```

对应平台的 hyr_editor_bridge 库必须位于编辑器输出目录的 native 子目录中，或通过 HYR_NATIVE_LIBRARY 环境变量指定。

## Reaper 一致性验证

```bash
reaper integrations/reaper/tests/portfolio_conformance.rpr
```

Optional Zig 0.17.1 numeric/geometry conformance:

```bash
zig fmt --check engine/hyr/zig/src/hyr.zig
zig test engine/hyr/zig/src/hyr.zig
```

## 范围与成熟度

当前运行时不宣称具备完整硬件 GPU 渲染器、通用 3D 场景编辑器、任意形状连续碰撞检测、关节、生产级导航、完整资产烘焙或流式服务、认证在线传输、匹配系统或生产级回滚协调器。2.5D 与 3D 路径仍属于分阶段能力：CPU 算法和描述符并不等同于经验证的硬件图形后端。

## 架构职责

HopeYouRise 负责有界世界状态、实体生命周期、固定 tick、CPU 参考渲染和引擎运行时原语。Reaper 负责游戏域策略、确定性规则、资产/构建清单与一致性编排。宿主提供时钟、输入、会话、窗口、表面和设备服务。使用引擎的游戏拥有自己的游戏内容与平衡，并保持为独立应用。

## 文档

- [Engine architecture and staged roadmap](docs/)
- [Editor project](src/editor/HyrEditor/HyrEditor.csproj)
- [Editor guide](src/editor/HyrEditor/README.md)
- [Reaper integration contracts](src/integrations/reaper/)
- [Source provenance](src/provenance/SOURCES.md)
- [License](LICENSE)

## 参与贡献与许可

Contributions should preserve the separation between engine runtime, Reaper-owned game policy, host services and consuming-game content. See [LICENSE](LICENSE) and the provenance records in [provenance/SOURCES.md](src/provenance/SOURCES.md).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). HopeYouRise 是可复用引擎。使用该引擎的游戏保持为独立项目。</sub>

## 视觉识别与证据

封面属于品牌编辑视觉，并非引擎运行截图。架构图用于解释运行时边界，不能证明游戏构建正在运行。真实画面必须注明引擎提交、使用该引擎的游戏提交、宿主平台、渲染器、内容测试夹具和执行模式。编辑器、参考渲染器和独立运行时拥有各自的成熟度与验证状态；其中一项的证据不能替代其他部分的认证。

---

> 厚积其基，方成其势。
