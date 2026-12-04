# AngelScript UE 5.8 测试指南（4 层独立测试架构 + 离线工具 E2E）

本文是 `Project/Plugins/Angelscript` 现行 **4 层测试架构** 与 **离线工具链 E2E** 的权威速查手册，覆盖运行入口、新用例选层规则、目录职责与编写规范。

> [!NOTE]
> 旧运行时的 `WITH_ANGELSCRIPT_UNITTESTS`、`Shared/AngelscriptTestMacros.h`（`ASTEST_CREATE_ENGINE()` 等）与 `Legacy/` 语料均已休眠，**切勿**在新测试中引用。现行替换测试开关为 `WITH_ANGELSCRIPT_TESTS`。

---

## 1. 测试架构总览

| 测试层 | 目标位置 | 运行形态 / 框架 | 当前用例数 | 典型耗时 | 适用范围 |
| --- | --- | --- | ---: | ---: | --- |
| **Core** | `Tests/AngelscriptCoreTests/` | 独立 `.exe`（Catch2 LLT，16 分片） | 1,724 | ~6 s | 纯语言前端（Lexer / Preprocessor / Parser / AST / Sema / Diagnostic / Compile / Bytecode / VM），零 UE 对象依赖 |
| **Bind** | `Tests/AngelscriptBindTests/` | 独立 `.exe`（Catch2 LLT，16 分片） | 1,140 | ~17 s | CoreUObject + `AngelscriptRuntime` 绑定层（容器、委托、UStruct、反射、Host Capture、`ModuleCache`、无 World 场景） |
| **Game** | `Tests/AngelscriptGameTests/` | 独立 `.exe`（Catch2 LLT，16 分片） | 471 | ~13 s | 无头 `UGameEngine` / `UWorld` / Actor / Component / Collision / Chaos / Network / `ModuleCache` 玩法场景 |
| **Editor** | `Source/AngelscriptTest/` | `UnrealEditor-Cmd`（CQTest + UE Automation） | ~1,281 | ~287 s | 依赖 `UnrealEd` / `AngelscriptEditor` 的场景（热重载、PIE、Blueprint 蓝图/CDO、ContentBrowser、SourceNavigation、Widget/UMG、性能基准） |
| **Tool E2E** | `Tools/AngelscriptTool/Tests/` | PowerShell + `AngelscriptCLI.exe` / `AngelscriptTool.dll` | 29 | ~13 s | 独立离线工具链（`check` / `inspect` / `symbols`、Python `ctypes` DLL、Node.js 封装、真实 UE `ModuleCache.aspack`） |

- **3 层快速 LLT 合计**：**3,335 / 3,335 PASS**（~36 s，日常开发与提交前主力门禁）

---

## 2. 常用运行命令

所有脚本位于 `Project/Plugins/Angelscript/Tests/Tools/`（离线工具测试位于 `Tools/AngelscriptTool/Tests/`），可在工作区根目录直接运行：

```powershell
# 1) 全量 4 层（构建 + 运行）
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunAllTests.ps1 -Tiers Core,Bind,Game,Editor -Build

# 2) 仅跑快速 LLT 3 层（Core + Bind + Game，约 36 秒，跳过 Editor）
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunAllTests.ps1 -Tiers Core,Bind,Game -Build

# 3) 单独构建并跑某一层
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunCoreTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunBindTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunGameTests.ps1 -Build

# 4) 仅跑指定过滤条件的 Editor 用例（支持 '+' 组合多个过滤词）
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunEditorTests.ps1 -Build -Filter "HotReload+BlueprintEventCurrentContracts"

# 5) 离线工具链 AngelscriptTool E2E（CLI + Python ctypes DLL + Node.js）
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tools\AngelscriptTool\Tests\RunAngelscriptToolTests.ps1
```

- **报告产物**：每次运行都会自动输出结构化摘要到 `Saved/AgentTemp/all-tests/run-<id>/summary.json` 或 `Saved/AgentTemp/editor-tests/run-<id>/report/index.json`。
- **分片并行**：`Core` / `Bind` / `Game` 默认 `-Jobs 16` 分片并发执行。

---

## 3. 新写测试该放到哪一层？（选层决策树）

遵循**“尽可能下沉到最快层”**原则：

1. **只测词法、预处理器、语法、AST、Sema 诊断、字节码或纯 VM 执行** → 放 **`Tests/AngelscriptCoreTests/`**（~6 s 反馈）。
2. **需要 `FAngelscriptEngine` / `UObject` / `UStruct` / `TArray` / `TMap` / `Delegate` / `ModuleCache` / Host 绑定，但不需要 `UWorld` 或 `UnrealEd`** → 放 **`Tests/AngelscriptBindTests/`**（~17 s 反馈）。
3. **需要 `UWorld`、`SpawnActor`、组件生命周期、物理/碰撞、Timer/Tick、网络，但不需要编辑器** → 放 **`Tests/AngelscriptGameTests/`**（~13 s 反馈）。
4. **必须依赖 `WITH_EDITOR`、`UnrealEd`、PIE、Blueprint 蓝图编译/重实例化、DirectoryWatcher 热重载、ContentBrowser、SourceNavigation 或 UMG Editor** → 放 **`Source/AngelscriptTest/Bindings/<Domain>/`**。
5. **离线 CLI / C ABI DLL / Python & Node.js 封装行为** → 放 **`Tools/AngelscriptTool/Tests/RunAngelscriptToolTests.ps1`**。

---

## 4. `Source/AngelscriptTest/` 目录结构说明

```text
Source/AngelscriptTest/
├── AngelscriptTest.Build.cs          # 模块构建配置（自动包含 Bindings/Support）
├── Core/                             # 模块入口（AngelscriptTestModule.h）
├── Baseline/                         # 隔离基线探针（AngelscriptIsolationBaselineTests.cpp）
├── Framework/                        # 共享编译夹具与 UHT 测试类型（RuntimeCompilationTestOwner 等）
├── FrameworkTests/                   # 测试框架自测与语言生成器语料验证（Generate/ + Gold/）
├── NativeEngine/                     # Editor 级编译/重载测试及共享 *TestSupport.h
├── Performance/                      # 启动与编译性能基准（StartupAndCompilePerformanceTests.cpp）
└── Bindings/                         # Editor 自动化测试（按功能域分组）
    ├── Support/                      # 公共夹具与 UHT 类型头（Runtime*Utils.h / Runtime*TestTypes.h）
    ├── Fixtures/                     # 共享测试资产/脚本夹具
    ├── Editor/                       # Editor 集成、SourceNavigation、ContentBrowser、Widget/UMG
    ├── HotReload/                    # 磁盘热重载、PIE 重载、文件增删与结构重载
    ├── Blueprint/                    # BlueprintEvent、BlueprintCallable、蓝图重实例化与 CDO
    ├── ActorAndWorld/                # Actor、DefaultComponent/OverrideComponent、World、Network、SaveGame
    ├── UClass/                       # UClass/UStruct/UEnum/UInterface/UFunction/UProperty 反射与元数据
    ├── Preprocessor/                 # UE 宏、条件指令、Literal Asset 前端降级测试
    ├── Types/                        # 容器（TArray/TMap/TSet）、委托、数值/字符串、FunctionLibraries
    └── Runtime/                      # `UAngelscriptSubsystem` / `FAngelscriptEngine` 启动、生命周期、GC/内存、快照与诊断
```

---

## 5. 编写规范要点

- **禁止新引入 `NewVersion` 路径或测试身份**；`NativeEngine` 命名遵循 `Angelscript.UnitTest.NativeEngine.<Layer>.<Class>.<Method>`。
- **Editor 测例（CQTest）**：使用 `TEST_CLASS_WITH_FLAGS(..., EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)`；优先通过 `FRuntimeLiteralFixture` / `FAngelscriptEngine` 真实磁盘脚本编译路径验证，不在 `bRuntimeContext == true` 下依赖 `UE_LOG` 文本去匹配编译警告（应直接断言 `Engine.Diagnostics` / `Summary.Diagnostics` 结构化诊断）。
- **先红后绿**：任何行为修复必须保留修复前的失败证明与修复后的通过证明，提交前至少在对应受影响层及 3 层 LLT（必要时含 Editor 与 Tool E2E）完成实测。
