# Unreal AngelScript

[English](README.md) | 简体中文

面向 **Unreal Engine 5** 的 AngelScript 源码插件。本项目衍生自 Hazelight 的 Unreal AngelScript 集成，采用独立重建的语言栈与 UHT 驱动的声明式绑定体系，提供完整的编译器与 VM、编辑器热重载、调试器、模块编译缓存以及可选的 Static/Runtime JIT 编译能力——**无需修改 Unreal Engine 引擎源码**。

## 核心特性

- **独立重建语言栈（`AngelscriptCore`）**：独立的词法分析器、支持 UE 宏与条件编译的前端降级管线、语法/语义分析器、字节码编译器与 VM，语法向现代 C++ / UE C++ 习惯对齐。
- **原生 Unreal 集成**：由 `UAngelscriptSubsystem` 与 `FAngelscriptEngine` 统一持有生命周期，深度集成 `UObject`、`AActor`、`UActorComponent`、`UInterface`、Blueprint、World/PIE 与 GC，已通过 Editor、Development 与 Shipping（含 Cook 与打包）实测验证。
- **UHT 驱动的声明式绑定**：通过 `AngelscriptUHTTool` 与 [DefaultAngelscriptBindings.ini](Config/DefaultAngelscriptBindings.ini) 自动生成 UE 模块绑定。开箱即启用 `Engine`、`UMG`、`EnhancedInput`、`GameplayTags`、`AIModule`、`NavigationSystem`，并内置多个常用引擎模块的现成预设。
- **高效迭代体验**：支持多线程并行编译、基于文件监视的编辑器异步热重载、源码跳转导航，以及内置 TCP 调试服务。
- **模块缓存与离线工具链**：单文件模块级编译缓存（`ModuleCache.aspack`）与零 UE 运行时 DLL 依赖的独立离线工具链（`AngelscriptCLI` / `AngelscriptTool.dll`，提供 Python 与 Node.js 封装），支持离线语法检查与符号查询。
- **分层执行与 JIT 加速**：内置字节码 VM 与 AOT **StaticJIT**（`BytecodeJIT` / `TypedASTJIT`），并支持通过可选插件接入 **RuntimeJIT** 后端（`AngelscriptMIRJIT` / `AngelscriptLLVMJIT`）。

## 支持范围与环境要求

| 维度 | 当前状态 | 说明 |
| --- | --- | --- |
| **Unreal Engine** | **UE 5.8** *（当前验证基线）* | 标准源码插件，零引擎源码改动。其他 UE 5.x 版本尚未纳入持续测试，可能需要少量 API 适配与单独验证。 |
| **平台** | **Windows (Win64)** | 已覆盖 Editor、Development Game 与 Shipping Game（含 Cook 与打包）。 |
| **其他平台** | *未验证* | Linux、macOS 与主机平台尚未纳入验证基线。 |

其他前置条件：
- 与目标 Unreal Engine 版本匹配的 C++ 编译工具链。
- 依赖引擎插件 `EnhancedInput`（Runtime）与 `PropertyBindingUtils`（Editor），已在 `Angelscript.uplugin` 中声明。

## 快速上手

### 1. 安装插件

将本仓库放置到 Unreal 工程的 `Plugins/Angelscript` 目录下：

```text
MyProject/
  MyProject.uproject
  Config/
  Plugins/
    Angelscript/
      Angelscript.uplugin
      Config/
      Source/
```

在 `.uproject` 中启用 `Angelscript`，重新生成工程文件并构建工程的 Editor 目标。

### 2. 配置脚本源码目录

创建脚本目录（例如在 `.uproject` 同级创建 `Scripts/`），并在 `Config/DefaultEngine.ini` 中配置：

```ini
[/Script/AngelscriptRuntime.AngelscriptSettings]
+RuntimeSourceRoots="Scripts"
```

相对路径默认以工程根目录为基准，同时也支持绝对路径。该配置同样暴露在 **Project Settings -> Angelscript -> Runtime Source Roots** 中（修改后需重启生效）。当配置为空时，运行时仅初始化 Host 定义，不会自动扫描旧版遗留脚本目录。

### 3. 编写第一个脚本

创建 `Scripts/HelloBeaconActor.as`：

```cpp
USTRUCT()
struct FBeaconConfig
{
    UPROPERTY()
    FString Label = "Hello AngelScript";

    UPROPERTY()
    float32 SpinSpeed = 45.0f;
}

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBeaconPulsed, FString, Label, int32, Count);

UCLASS()
class AHelloBeaconActor : AActor
{
    UPROPERTY(DefaultComponent, RootComponent)
    USceneComponent Root;

    UPROPERTY(DefaultComponent, Attach = Root)
    UStaticMeshComponent Mesh;

    UPROPERTY(EditAnywhere, Category = "Beacon")
    FBeaconConfig Config;

    UPROPERTY(Category = "Beacon")
    FOnBeaconPulsed OnPulsed;

    int32 PulseCount = 0;

    UFUNCTION(BlueprintOverride)
    void BeginPlay()
    {
        OnPulsed.AddDynamic(this, FName("HandlePulsed"));
        TriggerPulse();
    }

    UFUNCTION(BlueprintOverride)
    void Tick(float32 DeltaSeconds)
    {
        if (Mesh != nullptr)
        {
            Mesh.AddLocalRotation(FRotator(0.0, Config.SpinSpeed * DeltaSeconds, 0.0));
        }
    }

    UFUNCTION()
    void TriggerPulse()
    {
        PulseCount += 1;
        OnPulsed.Broadcast(Config.Label, PulseCount);
        OnPulseVisual(PulseCount);
    }

    UFUNCTION(BlueprintEvent)
    void OnPulseVisual(int32 Count) {}

    UFUNCTION()
    private void HandlePulsed(FString Label, int32 Count)
    {
        UKismetSystemLibrary::PrintString(FString::Format("[{}] pulse #{}", Label, Count));
    }
}
```

启动编辑器后，`UAngelscriptSubsystem` 会在 `UEngine::Init()` 阶段自动编译并将脚本类型发布到 `/Script/Angelscript`，可直接被蓝图、关卡和 C++ 使用。在编辑器中修改并保存 `.as` 文件会自动触发异步热重载。

C++ 侧可通过 `UAngelscriptSubsystem` 访问主引擎实例或订阅生命周期回调：

- `UAngelscriptSubsystem::Get()` / `UAngelscriptSubsystem::GetPrimaryEngine()`
- `UAngelscriptSubsystem::OnSubsystemInitialized()` / `OnSubsystemDeinitializing()`

## 配置说明

### 编译与绑定模式

宿主工程可在 `Config/DefaultAngelscriptCompileOptions.ini` 中覆写插件默认配置（默认值见 [DefaultAngelscriptCompileOptions.ini](Config/DefaultAngelscriptCompileOptions.ini)）：

```ini
[/Script/AngelscriptRuntime.AngelscriptCompileOptions]
BindingMode=UHTGenerated
bAutoRefreshBindings=true
bCompileAngelscriptTests=false
```

### 模块绑定规则

[DefaultAngelscriptBindings.ini](Config/DefaultAngelscriptBindings.ini) 用于声明向 AngelScript 暴露的 UE 模块、各模块的黑白名单过滤规则、值类型运算符绑定，以及非 `UPROPERTY` 字段/全局变量的按需暴露。

开箱即启用的默认运行时模块：

- `Engine`、`UMG`、`EnhancedInput`、`GameplayTags`、`AIModule`、`NavigationSystem`

同时内置了多个可选模块的现成预设（`Niagara`、`MovieScene`、`LevelSequence`、`AudioMixer`、`Foliage`、`Landscape`、`CinematicCamera`、`AnimGraphRuntime`、`PhysicsCore`、`UnrealEd`、`UMGEditor` 等），在宿主工程的 `Config/DefaultAngelscriptBindings.ini` 中添加 `+BindingModules=<模块名>` 即可启用。

## JIT 编译加速

Unreal AngelScript 提供分层执行模型，允许项目在迭代速度与极致运行时吞吐之间按需取舍：

1. **字节码 VM（内置默认）**：零 JIT 编译延迟，完整支持调试器与瞬时热重载。
2. **StaticJIT（内置 AOT）**：构建期通过双后端生成 C++ 代码——`BytecodeJIT`（字节码降级 C++）与 `TypedASTJIT`（类型化 AST C++，对高频 UE 数学、字符串与容器调用发射原生直调），配合确定性符号表与增量分片构建。适合追求零运行时 JIT 开销的 Shipping 发布包。
3. **RuntimeJIT（可选配套插件）**：运行期将脚本字节码即时编译为原生机器码，具备基于 `ExecutionEpoch` 的热重载安全排空机制，并在调试会话期间自动退让回 VM。核心 `Angelscript` 插件对任何 RuntimeJIT 插件均**无反向依赖**。

### RuntimeJIT 配套插件

| 插件 | Backend ID | 依赖 | 定位与特性 |
| --- | --- | --- | --- |
| **AngelscriptMIRJIT** | `angelscript-mir` | `Angelscript` | 轻量级 Tier-1 MIR 后端。编译极快、无需外部 SDK，适合 Editor / Development 快速迭代。 |
| **AngelscriptLLVMJIT** | `angelscript-llvm` | `Angelscript`、`UnrealLLVM` | Tier-2 优化型 LLVM ORC LLJIT 后端。支持 Win64 原生 syscall（含 `sret`）、对象/列表指令与 POD 栈 `alloca`；支持 Win64 Editor、Game 与 Shipping。 |
| **UnrealLLVM** | *（外部 SDK）* | — | 可复用的 **LLVM 23.1.7** Unreal 外部 SDK 插件，通过 UBT `LLVM` 模块提供 `/MD` 静态库与 DLL，供 `AngelscriptLLVMJIT` 或其他插件使用。 |

### 启用方式

RuntimeJIT 后端通过 `UAngelscriptRuntimeJITBackend` 反射自动发现，但默认保持休眠（`as.RuntimeJIT.Backend=none`），因此安装插件不会意外接管执行。可通过 CVar、工程配置或命令行显式切换：

```text
-as-runtime-jit-backend=angelscript-mir
# 或
-as-runtime-jit-backend=angelscript-llvm
```

## 性能对比

`Tests/TestCode/Authored/Performance/` 下的全部运行时基准（13 组 / 106 项）在计时前均会先校验 **与原生 C++ 基线结果 bit-exact 一致**（预热 + 多轮中位数采样）。

> **实测环境**：Intel Core Ultra 9 285K · Windows 11 (Win64) · Unreal Engine 5.8.4 · `Development`（`scale=1`、`warmup=1`、0 对拍差异、0 锚点漂移告警）。

### 1. 全后端基准总数据表（中位数耗时 ms，越低越好 ↓）

| 基准项 | 类别 | N | 原生 C++ (ms) ↓ | VM (ms) ↓ | MIR (ms) ↓ | LLVM (ms) ↓ | BytecodeJIT (ms) ↓ | TypedASTJIT (ms) ↓ |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `ScalarLoop` | CoreCompute | 50,000 | `0.022` | `4.243` | `0.277` | `0.023` | `0.028` | **`0.021`** |
| `RecursionCall` | CoreCompute | 26 | `0.315` | `47.623` | `3.131` | `0.754` | `57.399` | **`0.295`** |
| `UnrealMath` | CoreCompute | 10,000 | `0.015` | `32.432` | `12.571` | `0.323` | `18.861` | **`0.018`** |
| `Containers` | CoreCompute | 2,000 | `0.017` | `2.074` | `0.311` | `0.242` | `0.307` | **`0.015`** |
| `StringOps` | CoreCompute | 5,000 | `1.272` | `20.568` | `12.616` | `10.641` | `16.167` | **`1.909`** |
| `AddCall` | ScriptSelfCalls | 50,000 | `0.018` | `6.462` | `0.356` | `0.058` | `36.176` | **`0.019`** |
| `DivCall` | ScriptSelfCalls | 50,000 | `0.058` | `7.247` | `0.420` | `0.075` | `40.844` | **`0.058`** |
| `ArrayForeachAndSort` | GameplayHotspots | 500 | `0.708` | `19.660` | `2.751` | `2.515` | `2.844` | **`1.584`** |
| `MapLargeLookup` | GameplayHotspots | 20,000 | `0.025` | `9.530` | `3.715` | `3.637` | `3.638` | **`0.033`** |
| `TransformQuatChain` | GameplayHotspots | 20,000 | `0.255` | `37.419` | `17.912` | `8.185` | `20.522` | **`0.254`** |
| `GetCppFloat64` | CppProperty | 50,000 | `0.019` | `1.877` | `0.156` | **`0.020`** | — | — |
| `SetGetVectorFn` | CppFunction | 25,000 | `0.197` | `28.513` | `10.906` | **`0.229`** | — | — |
| `StaticCppCall` | CppFunction | 25,000 | `0.009` | `6.335` | `0.320` | **`0.029`** | — | — |

- **编译与 ModuleCache 热重载**（64 模块 / 1,088 函数，`[CompilePerf]`）：无缓存冷编译 **`1,136.5 ms`** -> ModuleCache 热启动 **`299.9 ms`** -> 单文件函数体热重载 **`56.3 ms`**（仅重编 `1/64`）。

### 2. 加速比（相对 VM ↑）与相对原生 C++ 倍率（↓）

| 基准项 | MIR vs VM ↑ | LLVM vs VM ↑ | BytecodeJIT vs VM ↑ | TypedASTJIT vs VM ↑ | VM vs C++ ↓ | LLVM vs C++ ↓ | TypedASTJIT vs C++ ↓ |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `ScalarLoop` | **15.33×** | **186.1×** | **144.8×** | **192.2×** | `193.7×` | **1.04×** | **0.98×** |
| `RecursionCall` | **15.21×** | **63.17×** | `0.78×` | **151.6×** | `151.3×` | `2.39×` | **0.94×** |
| `UnrealMath` | `2.58×` | **100.4×** | `1.74×` | **1,850.8×** | `2,206.3×` | `21.98×` | **1.20×** |
| `Containers` | `6.68×` | `8.58×` | `6.52×` | **136.9×** | `123.4×` | `14.39×` | **0.87×** |
| `StringOps` | `1.63×` | `1.93×` | `1.22×` | `10.35×` | `16.17×` | `8.37×` | **1.50×** |
| `AddCall` | **18.16×** | **111.4×** | `0.18×` | **346.1×** | `367.2×` | `3.30×` | **1.07×** |
| `DivCall` | **17.25×** | **96.88×** | `0.17×` | **123.2×** | `124.3×` | **1.28×** | **0.99×** |
| `ArrayForeachAndSort` | `7.15×` | `7.82×` | `7.05×` | `12.66×` | `27.77×` | `3.55×` | `2.24×` |
| `MapLargeLookup` | `2.57×` | `2.62×` | `2.63×` | **287.5×** | `384.3×` | `146.6×` | **1.34×** |
| `TransformQuatChain` | `2.09×` | `4.57×` | `1.83×` | **148.1×** | `146.6×` | `32.06×` | **0.99×** |
| `GetCppFloat64` | **12.07×** | **92.93×** | — | — | `99.31×` | **1.07×** | — |
| `SetGetVectorFn` | `2.61×` | **124.7×** | — | — | `144.7×` | **1.16×** | — |
| `StaticCppCall` | **19.83×** | **220.0×** | — | — | `674.0×` | `3.06×` | — |

> `—` 表示依赖 C++ 互操作目标对象的 `CppProperty` / `CppFunction` 套件（尚未接入 StaticJIT 独立测试目标）。具体耗时受 CPU 型号、构建配置（`Development` / `Shipping`）与业务负载影响。

### 本地一键复现

```powershell
# 一键全后端统一基准（C++ / VM / MIR / LLVM / BytecodeJIT / TypedASTJIT + CompilePerf）
# 自动归档并生成 Saved/AgentTemp/perf-runs/latest/UnifiedPerfReport.{json,md}
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunFullPerfSuite.ps1 -Build

# 或单独运行某一套件
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunPerfTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunJITTests.ps1 -Build
```

## 架构与插件生态

### 插件模块

| 目录 | 类型 | 职责 |
| --- | --- | --- |
| [AngelscriptCore](Source/AngelscriptCore/) | Runtime (`PreDefault`) | 独立 AngelScript 语言栈（词法、预处理/前端降级、语法、AST、语义分析、编译器、VM） |
| [AngelscriptRuntime](Source/AngelscriptRuntime/) | Runtime (`PostDefault`) | `UAngelscriptSubsystem`、`FAngelscriptEngine`、UE 反射/类型发布、绑定、`ModuleCache`、DebugServer、StaticJIT 与 RuntimeJIT 接入 |
| [AngelscriptEditor](Source/AngelscriptEditor/) | Editor (`PostDefault`) | 文件监视热重载、Blueprint/CDO 重实例化、源码导航、编辑器菜单扩展 |
| [AngelscriptUHTTool](Source/AngelscriptUHTTool/) | UHT 插件 | Unreal Header Tool 导出器，负责声明式 C++ -> AngelScript 绑定代码生成 |
| [AngelscriptTest](Source/AngelscriptTest/) | Editor (`PostDefault`) | 编辑器 CQTest / UE Automation 测试套件（由 `WITH_ANGELSCRIPT_TESTS` 控制） |
| [AngelscriptTestCode](Source/AngelscriptTestCode/) / [AngelscriptTestTypes](Source/AngelscriptTestTypes/) | Editor / DeveloperTool | 共享测试语料加载器与测试用原生 C++ 反射夹具 |

### 可选玩法扩展插件

- **`AngelscriptGameplayTags`** 与 **`AngelscriptGAS`** 位于独立的可选插件仓库中（生命周期迁移中）。
- RuntimeJIT 生态插件（`AngelscriptMIRJIT`、`AngelscriptLLVMJIT`、`UnrealLLVM`）详见上文 [JIT 编译加速](#jit-编译加速)。

## 工具链与工作流

- **热重载（Hot Reload）**：编辑器下监视 `.as` 文件变更并执行两段式后台异步热重载（`as.HotReload.Async`），也支持通过 `UAngelscriptSubsystem::RequestRuntimeReload()` 触发运行时重载。
- **调试器（Debugger）**：内置 TCP 调试服务，支持断点、条件断点、单步调试、调用栈与变量检查，并在调试会话期间自动令 RuntimeJIT 退让回 VM。
- **模块编译缓存（`ModuleCache.aspack`）**：单文件内嵌 `HostSnapshot` 与各模块字节码/定义，支持严格上下文哈希、并行校验，以及只读 Cooked + 可写覆盖层。
- **离线工具链（[Tools/AngelscriptTool](Tools/AngelscriptTool/)）**：零 UE 运行时 DLL 依赖的独立 `AngelscriptCLI.exe` 与 `AngelscriptTool.dll`（附带 Python `ctypes` 与 Node.js 封装），直接消费 `ModuleCache.aspack` 提供离线 `check` / `inspect` / `symbols` 能力。
- **绑定检查工具（[Tools/BindingInspection](Tools/BindingInspection/README.md)）**：无需启动 Unreal Engine 即可校验与对比导出的绑定清单。

## 测试与验证

本插件采用 4 层测试架构（独立可执行 `Core` / `Bind` / `Game` Catch2 LLT + `Editor` CQTest/Automation），并配套 StaticJIT、RuntimeJIT、性能基准与离线工具 E2E 测试套件。

测试入口脚本位于 `Tests/Tools/`：

```powershell
# 快速 3 层独立 LLT 回归（Core + Bind + Game）
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunAllTests.ps1 -Tiers Core,Bind,Game -Build

# 运行单个 LLT 层级
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunCoreTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunBindTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunGameTests.ps1 -Build

# 运行 Editor 测试（支持 -Filter 过滤）
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunEditorTests.ps1 -Build

# StaticJIT / RuntimeJIT / 性能基准测试
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunJITTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunRuntimeJITTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunPerfTests.ps1 -Build
```

完整的测试架构、用例编写规范与语料生成方式请参阅：
- [测试指南（简体中文）](Source/AngelscriptTest/TESTING_GUIDE_ZH.md)
- [Testing Guide (English)](Source/AngelscriptTest/TESTING_GUIDE.md)

> `Legacy/` 目录与 `WITH_ANGELSCRIPT_UNITTESTS` 仅作为历史参考休眠保留，正常启动插件不会激活旧版运行时。

## 许可证

本插件采用 **MIT License** 分发；源自 AngelScript 的语言栈源码采用 **zlib License** 分发。完整条款与上游归属（Hazelight Games、TDGameStudio 与 AngelCode）请参见 [LICENSE.md](LICENSE.md)。
