# AngelScript UE 5.8 测试指南（4 层 LLT/Editor + JIT + Perf + 离线工具 + TestCode）

本文是 `Project/Plugins/Angelscript` 现行全栈测试体系的权威速查手册，覆盖 4 层 LLT/Editor、StaticJIT、RuntimeJIT、Perf、离线工具链与双轨 TestCode 语料的运行入口、选层规则、目录职责与编写规范。

> [!NOTE]
> 旧运行时的 `WITH_ANGELSCRIPT_UNITTESTS`、`Shared/AngelscriptTestMacros.h`（`ASTEST_CREATE_ENGINE()` 等）、`FAngelscriptRuntime` 外壳、Literal Assets（`asset <Name> of <Class>`）与 `Legacy/` 语料均已退役/休眠。新测试统一使用 `WITH_ANGELSCRIPT_TESTS` 与 `FAngelscriptEngine` / `UAngelscriptSubsystem`。

---

## 1. 测试架构总览

| 测试层 / 套件 | 目标位置 | 运行形态 / 框架 | 当前基线 | 适用范围 |
| --- | --- | --- | ---: | --- |
| **Core** | `Tests/AngelscriptCoreTests/` | 独立 `.exe`（Catch2 LLT，16 分片） | 1,612 用例（1,610,492 断言） | 纯语言前端（Lexer / Preprocessor / Parser / AST / Sema / Diagnostic / Compile / Bytecode / VM）、Authored/Language 编译守门与 GeneratedCore 真机矩阵，零 UE 对象依赖 |
| **Bind** | `Tests/AngelscriptBindTests/` | 独立 `.exe`（Catch2 LLT，16 分片） | 1,127 用例（112,765 断言） | CoreUObject + `AngelscriptRuntime` 绑定层（容器、委托、UStruct、反射、Host Capture、`ModuleCache` v2、无 World 场景） |
| **Game** | `Tests/AngelscriptGameTests/` | 独立 `.exe`（Catch2 LLT，16 分片） | 471 用例（7,886 断言） | 无头 `UGameEngine` / `UWorld` / Actor / Component / Collision / Chaos / Network / `ModuleCache` 玩法场景 |
| **Editor** | `Source/AngelscriptTest/` | `UnrealEditor-Cmd`（CQTest + UE Automation） | ~1,280 用例 | 依赖 `UnrealEd` / `AngelscriptEditor` 的场景（热重载、PIE、Blueprint 蓝图/CDO、SourceNavigation、Widget/UMG、启动/编译性能基准） |
| **StaticJIT** | `Tests/AngelscriptJITGenTests/` + `Tests/AngelscriptJITRunTests/` | 两阶段 Catch2 LLT（`RunJITTests.ps1`） | Gen 7 + Run 6（12,695 断言） | `BytecodeJIT` + `TypedASTJIT` AOT 生成（`StaticJITTestCase.json` 1,427 模块）与 VM/BytecodeJIT/TypedASTJIT 三方对拍 |
| **RuntimeJIT** | `Tests/AngelscriptRuntimeJITTests/` + `AngelscriptMIRJIT` / `AngelscriptLLVMJIT` | 独立 Catch2 LLT（`RunRuntimeJITTests.ps1`） | Core 7 + MIR 6 + LLVM 6 | RuntimeJIT 核心合同、ExecutionEpoch 排空、MIR 与 LLVM 后端（含 520 模块 AutoCorpus + ReturnOnStack/GC） |
| **Perf** | `Tests/AngelscriptPerfTests/` | 独立 Catch2 LLT（`RunPerfTests.ps1`） | 90 项运行时基准 + `[CompilePerf]`（727 断言） | C++ vs VM vs MIR vs LLVM 运行时执行性能基准（零差异对拍 + JSON/CSV 报告）与 64 模块冷编译 / ModuleCache 增量热重载基准 |
| **Tool E2E** | `Tools/AngelscriptTool/Tests/` | PowerShell + `AngelscriptCLI.exe` / `AngelscriptTool.dll` | 29 项检查 | 独立离线工具链（`check` / `inspect` / `symbols`、Python `ctypes` DLL、Node.js 封装、真实 UE `ModuleCache.aspack` v2） |
| **TestCodeGen** | `Tests/Tools/TestCodeGen/` | Python `unittest` + `generate_all.py` | 144+ 项 Python 单测 | 双轨 `.as` 语料（`Authored/` 4 语义域：`Language/`、`Containers/`、`Unreal/`、`Performance/` + Python 生成器 → `Generated/`，含 `Generated/JITParity/`），由 `FAngelscriptTestCode` 启动时 `ParallelFor` 直接读盘加载（零 `.generated.cpp`） |

- **3 层快速 LLT 合计（Core + Bind + Game）**：**3,210 / 3,210 PASS**（日常开发与提交前主力快速门禁）。

---

## 2. 常用运行命令

核心运行脚本位于 `Project/Plugins/Angelscript/Tests/Tools/`（离线工具测试位于 `Tools/AngelscriptTool/Tests/`），可在工作区根目录直接运行：

```powershell
# 1) 全量 4 层（Core + Bind + Game + Editor 构建 + 运行）
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunAllTests.ps1 -Tiers Core,Bind,Game,Editor -Build

# 2) 仅跑快速 LLT 3 层（Core + Bind + Game，默认 -Jobs 16 分片并发）
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunAllTests.ps1 -Tiers Core,Bind,Game -Build -Jobs 16

# 3) 单独构建并跑某一 LLT 层（支持 -Build / -Jobs / -Filter / -Configuration）
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunCoreTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunBindTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunGameTests.ps1 -Build

# 4) 仅跑指定过滤条件的 Editor 用例（支持 '+' 组合过滤词，及 -Build / -Configuration / -EngineRoot）
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunEditorTests.ps1 -Build -Filter "HotReload+BlueprintEventCurrentContracts"

# 5) StaticJIT 两阶段 Gen + Run（支持 -Stage All|Gen|Run、-CorpusProfile Default|Full、-Build）
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunJITTests.ps1 -Build

# 6) 一键全后端统一性能基准（C++ / VM / MIR / LLVM / BytecodeJIT / TypedASTJIT + CompilePerf，归档至 Saved/AgentTemp/perf-runs/latest/）
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunFullPerfSuite.ps1 -Build

# 6b) RuntimeJIT 与 Perf 性能基准（支持 -Build / -Filter / -CaseFilter / -Config / -Scale / -Configuration / -ReportDir）
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunRuntimeJITTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunPerfTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunPerfTests.ps1 -CaseFilter "Script" -Scale "0.2"
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunPerfTests.ps1 -Filter "[CompilePerf]"

# 7) 离线工具链 AngelscriptTool E2E（CLI + Python ctypes DLL + Node.js）
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tools\AngelscriptTool\Tests\RunAngelscriptToolTests.ps1

# 8) TestCode 语料重新生成与 Python 单元测试（改 .as 无需重编 C++，FAngelscriptTestCode 启动时 ParallelFor 直接读盘）
python Project\Plugins\Angelscript\Tests\Tools\TestCodeGen\generate_all.py
python -m unittest discover -s Project\Plugins\Angelscript\Tests\Tools\TestCodeGen\tests
```

- **报告产物**：结构化 JSON 摘要自动写入 `Saved/AgentTemp/all-tests/run-<id>/summary.json`、`Saved/AgentTemp/editor-tests/run-<id>/report/index.json` 与 `Saved/AgentTemp/jit-tests/`。
- **源码引擎 vs 安装版引擎**：`RunEditorTests.ps1` 优先自动识别本地 `Engine/` 源码树，其次回退到 `.uproject` 引擎关联或显式 `-EngineRoot`。

---

## 3. 新写测试该放到哪一层？（选层决策树）

遵循**“尽可能下沉到最快层”**原则：

1. **只测词法、预处理器、语法、AST、Sema 诊断、字节码或纯 VM 执行** → 放 **`Tests/AngelscriptCoreTests/`**（或将 `.as` 语料放入 `Tests/TestCode/Authored/Language/`，组合矩阵放入 `Tests/Tools/TestCodeGen/generators/`）。
2. **需要 `FAngelscriptEngine` / `UObject` / `UStruct` / `TArray` / `TMap` / `Delegate` / `ModuleCache` / Host 绑定，但不需要 `UWorld` 或 `UnrealEd`** → 放 **`Tests/AngelscriptBindTests/`**。
3. **需要 `UWorld`、`SpawnActor`、组件生命周期、物理/碰撞、Timer/Tick、网络，但不需要编辑器** → 放 **`Tests/AngelscriptGameTests/`**。
4. **必须依赖 `WITH_EDITOR`、`UnrealEd`、PIE、Blueprint 蓝图编译/重实例化、DirectoryWatcher 热重载、SourceNavigation 或 UMG Editor** → 放 **`Source/AngelscriptTest/Bindings/<Domain>/`**。
5. **StaticJIT / RuntimeJIT / 性能基准** → 放 **`Tests/AngelscriptJITGenTests/` + `AngelscriptJITRunTests/`**、**`Tests/AngelscriptRuntimeJITTests/`**（或后端插件独立测试目标）或 **`Tests/AngelscriptPerfTests/`**。
6. **离线 CLI / C ABI DLL / Python & Node.js 封装行为** → 放 **`Tools/AngelscriptTool/Tests/RunAngelscriptToolTests.ps1`**。

---

## 4. 目录结构说明

### 4.1 `Tests/TestCode/` 与 `Tests/Tools/TestCodeGen/`

```text
Tests/
├── TestCode/                         # 启动时由 FAngelscriptTestCode ParallelFor 直接读盘加载（支持 AS_TESTCODE_ROOT 覆盖；零 .generated.cpp）
│   ├── Authored/                     # 人工手写 .as 语料（4 语义域）：
│   │   ├── Language/                 # 纯 AngelScript 语法/语义
│   │   ├── Containers/               # TArray / TMap / TSet / FString / FName
│   │   ├── Unreal/                   # UObject / AActor / UClass / Blueprint / Delegate
│   │   └── Performance/              # @topic Performance 性能基准 + PerfSuiteConfig.json（自动发现）
│   └── Generated/                    # 机器托管 .as 语料（含 Generated/JITParity/ 12 维对拍矩阵）
└── Tools/
    ├── RunAllTests.ps1 / Run*Tests.ps1
    └── TestCodeGen/
        ├── generate_all.py           # 执行全部 Python 生成器 -> Tests/TestCode/Generated/
        ├── generators/               # 离线主题生成器（core_legacy + G1–G8 组合矩阵 + jit_parity_matrix）
        └── tests/                    # Python 单元与语料卫生回归测试
```

### 4.2 `Source/AngelscriptTest/`（Editor 自动化测试）

```text
Source/AngelscriptTest/
├── AngelscriptTest.Build.cs          # 模块构建配置（自动包含 Bindings/Support）
├── Core/                             # 模块入口（AngelscriptTestModule.h）
├── Baseline/                         # 隔离基线探针（AngelscriptIsolationBaselineTests.cpp）
├── Framework/                        # 共享编译夹具与 UHT 测试类型（RuntimeCompilationTestOwner 等）
├── FrameworkTests/                   # 测试框架自测
├── NativeEngine/                     # Editor 级编译/重载测试及共享 *TestSupport.h
├── Performance/                      # 启动与编译性能基准（PerformanceTestUtils）
└── Bindings/                         # Editor 自动化测试（按功能域分组）
    ├── Support/                      # 公共夹具与 UHT 类型头（Runtime*Utils.h / Runtime*TestTypes.h）
    ├── Fixtures/                     # 共享测试资产/脚本夹具
    ├── Editor/                       # Editor 集成、SourceNavigation、Widget/UMG
    ├── HotReload/                    # 磁盘热重载、PIE 重载、文件增删与结构重载
    ├── Blueprint/                    # BlueprintEvent、BlueprintCallable、蓝图重实例化与 CDO
    ├── ActorAndWorld/                # Actor、DefaultComponent/OverrideComponent、World、Network、SaveGame
    ├── UClass/                       # UClass/UStruct/UEnum/UInterface/UFunction/UProperty 反射与元数据
    ├── Preprocessor/                 # UE 宏、条件指令与退役语法 Fail-Closed 拒绝合同测试
    ├── Types/                        # 容器（TArray/TMap/TSet）、委托、数值/字符串、FunctionLibraries
    └── Runtime/                      # UAngelscriptSubsystem / FAngelscriptEngine 启动、生命周期、GC/内存、快照与诊断
```

---

## 5. 多线程开关、性能基准与编写规范

- **多线程开关**：调试确定性单线程行为时，可在命令行传入 `-AngelscriptSingleThreaded`，或通过 `as.Threading.Enabled` 及分阶段 `as.Threading.*` CVar 控制并行编译/链接/热重载。
- **性能基准**：启动与编译耗时基准使用 `Source/AngelscriptTest/Performance/` 下的 `PerformanceTestUtils`；VM vs RuntimeJIT 执行性能基准运行 `Tests/Tools/RunPerfTests.ps1`。
- **命名规范**：禁止新引入 `NewVersion` 路径或测试身份；`NativeEngine` 命名遵循 `Angelscript.UnitTest.NativeEngine.<Layer>.<Class>.<Method>`。
- **Editor 测例（CQTest）**：在 `FAngelscriptEngine`（`bRuntimeContext == true`）下，应直接断言 `Engine.Diagnostics` / `Summary.Diagnostics` 结构化诊断，不依赖 `AddExpectedError` 匹配 `UE_LOG`。
- **先红后绿与语料同步**：任何行为修复必须保留修复前失败证明与修复后通过证明；修改 `Tests/TestCode/` 后必须通过 `codegen.py check` 与相关分层回归。

- **UHT 测试类型单所有权（`Source/AngelscriptTestTypes/`）**：禁止在 `Source/AngelscriptTest/` 与 `Tests/Angelscript{Bind,Game}Tests/` 之间复制 UHT 测试类型头文件（`UCLASS`/`USTRUCT`/`UENUM`/`UINTERFACE`）。仅单层使用的 UHT 夹具留在所属测试层；跨层共享的 UHT 夹具统一放入 `Source/AngelscriptTestTypes/`（在 `Angelscript.uplugin` 中以 `"Type": "DeveloperTool"` 注册，仅依赖 `Core`/`CoreUObject`/`Engine`，零 Shipping 污染且无 `AngelscriptRuntime` 反向依赖），并由 `Tests/Tools/TestCodeGen/tests/test_uht_test_header_dedup.py` 自动化门禁守卫。
