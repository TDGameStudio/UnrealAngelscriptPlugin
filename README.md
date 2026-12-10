# Unreal AngelScript

English | [简体中文](README_ZH.md)

A source plugin that integrates a reconstructed AngelScript language stack with **Unreal Engine 5**. Derived from Hazelight's Unreal AngelScript integration, it provides a standalone compiler and VM, UHT-driven declarative bindings, editor hot reload, debugging, module caching, and optional Static/Runtime JIT compilation — **without modifying Unreal Engine source code**.

## Key Features

- **Reconstructed Language Stack (`AngelscriptCore`)**: Standalone lexer, Unreal-aware preprocessor/AST lowering, parser, semantic analyzer, bytecode compiler, and VM with C++-aligned syntax.
- **Native Unreal Integration**: Deep `UObject`, `AActor`, `UActorComponent`, `UInterface`, Blueprint, World/PIE, and GC integration owned by `UAngelscriptSubsystem` and `FAngelscriptEngine`, verified across Editor, Development, and Shipping builds (including Cook & Packaging).
- **UHT-Driven Declarative Bindings**: Automatically generates Unreal module bindings via `AngelscriptUHTTool` and [DefaultAngelscriptBindings.ini](Config/DefaultAngelscriptBindings.ini). `Engine`, `UMG`, `EnhancedInput`, `GameplayTags`, `AIModule`, and `NavigationSystem` are enabled out of the box, with ready-made presets for optional modules.
- **Fast Iteration**: Multi-threaded parallel compilation, asynchronous Editor hot reload with file watching, source code navigation, and a built-in TCP debug server.
- **Module Cache & Offline Tooling**: Single-file module compilation cache (`ModuleCache.aspack`) and a zero-UE-DLL offline toolchain (`AngelscriptCLI` / `AngelscriptTool.dll` with Python and Node.js wrappers) for static checking and symbol inspection.
- **Tiered Execution & JIT**: Built-in Bytecode VM and AOT **StaticJIT** (`BytecodeJIT` / `TypedASTJIT`), plus optional **RuntimeJIT** backend plugins (`AngelscriptMIRJIT` / `AngelscriptLLVMJIT`).

## Supported Targets

| Target | Status | Notes |
| --- | --- | --- |
| **Unreal Engine** | **UE 5.8** *(Verified Baseline)* | Standard source plugin with zero engine source patches. Other UE 5.x versions are not continuously tested yet and may require minor API adjustments. |
| **Platform** | **Windows (Win64)** | Verified across Editor, Development Game, and Shipping Game (including Cook & Packaging). |
| **Other Platforms** | *Unverified* | Linux, macOS, and console targets are not yet part of the verified test baseline. |

Additional prerequisites:
- C++ compiler toolchain matching the target Unreal Engine build.
- Engine plugins `EnhancedInput` (Runtime) and `PropertyBindingUtils` (Editor), declared in `Angelscript.uplugin`.

## Quick Start

### 1. Install the Plugin

Place this repository at `Plugins/Angelscript` inside your Unreal Engine project:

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

Enable `Angelscript` in your `.uproject`, regenerate project files, and build your project's Editor target.

### 2. Configure Script Source Roots

Create a script directory (for example, `Scripts/` beside your `.uproject`) and register it in `Config/DefaultEngine.ini`:

```ini
[/Script/AngelscriptRuntime.AngelscriptSettings]
+RuntimeSourceRoots="Scripts"
```

Relative paths resolve from the project directory; absolute paths are also supported. The same setting is exposed as **Runtime Source Roots** in **Project Settings -> Angelscript** (requires restart). When `RuntimeSourceRoots` is empty, the runtime initializes host definitions without scanning legacy script roots.

### 3. Write Your First Script

Create `Scripts/HelloBeaconActor.as`:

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

Launch the Editor. `UAngelscriptSubsystem` automatically compiles and publishes script types to `/Script/Angelscript` during `UEngine::Init()`, making them immediately available to Blueprints, levels, and C++. Editing and saving `.as` files triggers asynchronous hot reload in the Editor.

From C++, access the primary engine instance or subscribe to lifecycle hooks via `UAngelscriptSubsystem`:

- `UAngelscriptSubsystem::Get()` / `UAngelscriptSubsystem::GetPrimaryEngine()`
- `UAngelscriptSubsystem::OnSubsystemInitialized()` / `OnSubsystemDeinitializing()`

## Configuration

### Compile & Binding Mode

Host overrides live in `Config/DefaultAngelscriptCompileOptions.ini` (plugin defaults in [DefaultAngelscriptCompileOptions.ini](Config/DefaultAngelscriptCompileOptions.ini)):

```ini
[/Script/AngelscriptRuntime.AngelscriptCompileOptions]
BindingMode=UHTGenerated
bAutoRefreshBindings=true
bCompileAngelscriptTests=false
```

### Module Binding Rules

[DefaultAngelscriptBindings.ini](Config/DefaultAngelscriptBindings.ini) controls which Unreal modules are exposed to AngelScript, along with per-module whitelist/blacklist rules, value-type operator bindings, and non-`UPROPERTY` field/global opt-ins.

Default runtime modules enabled out of the box:

- `Engine`, `UMG`, `EnhancedInput`, `GameplayTags`, `AIModule`, `NavigationSystem`

Ready-made presets are also included for optional modules (`Niagara`, `MovieScene`, `LevelSequence`, `AudioMixer`, `Foliage`, `Landscape`, `CinematicCamera`, `AnimGraphRuntime`, `PhysicsCore`, `UnrealEd`, `UMGEditor`, etc.) — activate them in your project's `Config/DefaultAngelscriptBindings.ini` via `+BindingModules=<ModuleName>`.

## JIT Compilation

Unreal AngelScript supports a tiered execution model so projects can balance iteration speed against native-class runtime throughput:

1. **Bytecode VM (Built-in Default)**: Zero JIT compile latency, full debugger support, and instant hot reload.
2. **StaticJIT (Built-in AOT)**: Generates C++ code at build time via two backends — `BytecodeJIT` (bytecode-lowering C++) and `TypedASTJIT` (typed AST C++ with direct native calls for hot UE math, string, and container operations) — with deterministic symbol tables and incremental sharding. Best suited for Shipping targets requiring zero runtime JIT overhead.
3. **RuntimeJIT (Optional Companion Plugins)**: Compiles script bytecode to native machine code at runtime with `ExecutionEpoch`-safe hot reload drain and automatic VM fallback during debugging. The core `Angelscript` plugin has **no reverse dependency** on any RuntimeJIT plugin.

### RuntimeJIT Companion Plugins

| Plugin | Backend ID | Dependencies | Scope & Highlights |
| --- | --- | --- | --- |
| **AngelscriptMIRJIT** | `angelscript-mir` | `Angelscript` | Lightweight Tier-1 MIR backend. Fast compile time with zero external SDK setup; suited for Editor/Dev iteration. |
| **AngelscriptLLVMJIT** | `angelscript-llvm` | `Angelscript`, `UnrealLLVM` | Tier-2 optimizing LLVM ORC LLJIT backend. Win64 native syscalls (`sret`), object/list opcodes, and POD stack `alloca`; supports Win64 Editor, Game, and Shipping. |
| **UnrealLLVM** | *(External SDK)* | — | Reusable **LLVM 23.1.7** External SDK plugin for Unreal Engine, supplying `/MD` static libraries and DLLs (`LLVM` UBT module) for `AngelscriptLLVMJIT` or other plugins. |

### Enabling RuntimeJIT

RuntimeJIT backends are discovered automatically via `UAngelscriptRuntimeJITBackend` reflection, but remain idle by default (`as.RuntimeJIT.Backend=none`) so installing a plugin never hijacks execution unexpectedly. Select a backend via CVar, project config, or command line:

```text
-as-runtime-jit-backend=angelscript-mir
# or
-as-runtime-jit-backend=angelscript-llvm
```

## Performance

All runtime benchmarks in `Tests/TestCode/Authored/Performance/` (106 benchmarks across 13 suites) are verified for **bit-exact parity against native C++ baselines** across VM and JIT backends before timing (warmup + multi-round median).

> **Measured Environment**: Intel Core Ultra 9 285K · Windows 11 (Win64) · Unreal Engine 5.8.4 · `Development` (`scale=1`, `warmup=1`, 0 parity mismatches, 0 anchor drift warnings).

### 1. All-Backend Benchmark Timings (median ms, lower is better ↓)

| Benchmark | Category | N | C++ (ms) ↓ | VM (ms) ↓ | MIR (ms) ↓ | LLVM (ms) ↓ | BytecodeJIT (ms) ↓ | TypedASTJIT (ms) ↓ |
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

- **Compile & ModuleCache Hot-Reload** (64 modules / 1,088 functions, `[CompilePerf]`): Cold compile **`1,136.5 ms`** -> ModuleCache warm start **`299.9 ms`** -> single-file body-only Hot Reload **`56.3 ms`** (`1/64` recompiled).

### 2. Speedup vs VM (↑) & Ratio vs Native C++ (↓)

| Benchmark | MIR vs VM ↑ | LLVM vs VM ↑ | BytecodeJIT vs VM ↑ | TypedASTJIT vs VM ↑ | VM vs C++ ↓ | LLVM vs C++ ↓ | TypedASTJIT vs C++ ↓ |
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

> `—` indicates C++ target-interop suites (`CppProperty` / `CppFunction`) not yet wired into StaticJIT's standalone target. Actual timings vary by CPU, build configuration (`Development` vs `Shipping`), and workload.

### Reproduce Locally

```powershell
# Unified full-backend suite (C++ / VM / MIR / LLVM / BytecodeJIT / TypedASTJIT + CompilePerf)
# Writes UnifiedPerfReport.json & UnifiedPerfReport.md to Saved/AgentTemp/perf-runs/latest/
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunFullPerfSuite.ps1 -Build

# Or run individual suites
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunPerfTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunJITTests.ps1 -Build
```

## Architecture & Ecosystem

### Plugin Modules

| Location | Type | Role |
| --- | --- | --- |
| [AngelscriptCore](Source/AngelscriptCore/) | Runtime (`PreDefault`) | Standalone AngelScript language stack (lexer, preprocessor/lowering, parser, AST, Sema, compiler, VM) |
| [AngelscriptRuntime](Source/AngelscriptRuntime/) | Runtime (`PostDefault`) | `UAngelscriptSubsystem`, `FAngelscriptEngine`, UE reflection/type publishing, bindings, `ModuleCache`, DebugServer, StaticJIT & RuntimeJIT hooks |
| [AngelscriptEditor](Source/AngelscriptEditor/) | Editor (`PostDefault`) | File watcher hot reload, Blueprint/CDO reinstancing, source code navigation, editor menus |
| [AngelscriptUHTTool](Source/AngelscriptUHTTool/) | UHT Plugin | Unreal Header Tool exporter for declarative C++ -> AngelScript binding generation |
| [AngelscriptTest](Source/AngelscriptTest/) | Editor (`PostDefault`) | Editor CQTest / UE Automation test suites (gated by `WITH_ANGELSCRIPT_TESTS`) |
| [AngelscriptTestCode](Source/AngelscriptTestCode/) / [AngelscriptTestTypes](Source/AngelscriptTestTypes/) | Editor / DeveloperTool | Shared test corpus loader and native C++ reflection fixtures for tests |

### Optional Gameplay Extensions

- **`AngelscriptGameplayTags`** and **`AngelscriptGAS`** live in separate optional plugin repositories (currently undergoing lifecycle migration).
- See [JIT Compilation](#jit-compilation) above for the optional RuntimeJIT ecosystem (`AngelscriptMIRJIT`, `AngelscriptLLVMJIT`, `UnrealLLVM`).

## Tooling & Workflow

- **Hot Reload**: Automatic background compilation and two-stage reload on `.as` changes in the Editor (`as.HotReload.Async`), plus runtime reload requests via `UAngelscriptSubsystem::RequestRuntimeReload()`.
- **Debugger**: Built-in TCP debug server supporting breakpoints, conditional breakpoints, stepping, call stacks, variable inspection, and automatic RuntimeJIT deoptimization during debugging.
- **Module Cache (`ModuleCache.aspack`)**: Single-file cache embedding the `HostSnapshot` and per-module bytecode/definitions with strict context hashing, parallel verification, and read-only cooked + writable overlay layers.
- **Offline Toolchain ([Tools/AngelscriptTool](Tools/AngelscriptTool/))**: Monolithic zero-UE-DLL `AngelscriptCLI.exe` and `AngelscriptTool.dll` (with Python `ctypes` and Node.js bindings) that consume `ModuleCache.aspack` for offline `check`, `inspect`, and `symbols` workflows.
- **Binding Inspection ([Tools/BindingInspection](Tools/BindingInspection/README.md))**: Validate and diff exported binding manifests without starting Unreal Engine.

## Testing

The plugin uses a 4-tier test architecture (standalone `Core` / `Bind` / `Game` Catch2 Low-Level Tests + `Editor` CQTest/Automation), complemented by StaticJIT, RuntimeJIT, Performance, and offline Tool E2E suites.

Runner scripts live under `Tests/Tools/`:

```powershell
# Fast 3-tier standalone LLT (Core + Bind + Game)
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunAllTests.ps1 -Tiers Core,Bind,Game -Build

# Single LLT tier
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunCoreTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunBindTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunGameTests.ps1 -Build

# Editor tests (supports -Filter)
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunEditorTests.ps1 -Build

# StaticJIT / RuntimeJIT / Performance benchmarks
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunJITTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunRuntimeJITTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Tests\Tools\RunPerfTests.ps1 -Build
```

See the full testing documentation for suite layout, authoring rules, and corpus generation:
- [Testing Guide (English)](Source/AngelscriptTest/TESTING_GUIDE.md)
- [测试指南（简体中文）](Source/AngelscriptTest/TESTING_GUIDE_ZH.md)

> Retained legacy runtime code under `Legacy/` and `WITH_ANGELSCRIPT_UNITTESTS` remain dormant for reference only and are not activated by normal plugin startup.

## License

The plugin is distributed under the **MIT License**; the AngelScript-derived language source is distributed under the **zlib License**. See [LICENSE.md](LICENSE.md) for full terms and upstream attribution (Hazelight Games, TDGameStudio, and AngelCode).
