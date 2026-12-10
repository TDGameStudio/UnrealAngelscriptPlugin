# AngelScript UE 5.8 Testing Guide (4-Tier LLT/Editor + JIT + Perf + Offline Tool + TestCode)

This guide is the authoritative quick reference for the active test architecture in `Project/Plugins/Angelscript`: how to run every test suite, where to place new tests, how `Tests/TestCode/` and `Source/AngelscriptTest/` are organized, and key authoring conventions.

> [!NOTE]
> The legacy `WITH_ANGELSCRIPT_UNITTESTS` gate, `Shared/AngelscriptTestMacros.h` (`ASTEST_CREATE_ENGINE()`, etc.), `FAngelscriptRuntime` wrapper, Literal Assets (`asset <Name> of <Class>`), and `Legacy/` corpus are retired/dormant. Always use `WITH_ANGELSCRIPT_TESTS` and `FAngelscriptEngine` / `UAngelscriptSubsystem`.

---

## 1. Architecture Overview

| Suite / Tier | Location | Runner / Framework | Verified Baseline | Scope |
| --- | --- | --- | ---: | --- |
| **Core** | `Tests/AngelscriptCoreTests/` | Standalone `.exe` (Catch2 LLT, 16 shards) | 1,612 cases (1,610,492 assertions) | Pure language stack (Lexer / Preprocessor / Parser / AST / Sema / Diagnostics / Compile / Bytecode / VM), Authored/Language compile gate & GeneratedCore matrix, zero UE object dependency |
| **Bind** | `Tests/AngelscriptBindTests/` | Standalone `.exe` (Catch2 LLT, 16 shards) | 1,127 cases (112,765 assertions) | CoreUObject + `AngelscriptRuntime` bindings (containers, delegates, UStructs, reflection, host capture, `ModuleCache` v2, worldless runtime) |
| **Game** | `Tests/AngelscriptGameTests/` | Standalone `.exe` (Catch2 LLT, 16 shards) | 471 cases (7,886 assertions) | Headless `UGameEngine` / `UWorld` / Actor / Component / Collision / Chaos / Network / `ModuleCache` gameplay scenarios |
| **Editor** | `Source/AngelscriptTest/` | `UnrealEditor-Cmd` (CQTest + UE Automation) | ~1,280 cases | `UnrealEd` / `AngelscriptEditor` scenarios (hot reload, PIE, Blueprint/CDO reinstancing, SourceNavigation, Widget/UMG, startup/compile perf benchmarks) |
| **StaticJIT** | `Tests/AngelscriptJITGenTests/` + `Tests/AngelscriptJITRunTests/` | Two-stage Catch2 LLT (`RunJITTests.ps1`) | Gen 7 + Run 6 (12,695 assertions) | `BytecodeJIT` + `TypedASTJIT` AOT generation (`StaticJITTestCase.json`, 1,427 modules) & 3-way VM/BytecodeJIT/TypedASTJIT parity |
| **RuntimeJIT** | `Tests/AngelscriptRuntimeJITTests/` + `AngelscriptMIRJIT` / `AngelscriptLLVMJIT` | Standalone Catch2 LLT (`RunRuntimeJITTests.ps1`) | Core 7 + MIR 6 + LLVM 6 | RuntimeJIT core contract, ExecutionEpoch drain, MIR & LLVM backends (incl. 520-module AutoCorpus + ReturnOnStack/GC) |
| **Perf** | `Tests/AngelscriptPerfTests/` | Standalone Catch2 LLT (`RunPerfTests.ps1`) | 90 runtime benchmarks + `[CompilePerf]` (727 assertions) | C++ vs VM vs MIR vs LLVM runtime benchmarks (0-mismatch parity + JSON/CSV report) & 64-module cold-compile / ModuleCache incremental reload |
| **Tool E2E** | `Tools/AngelscriptTool/Tests/` | PowerShell + `AngelscriptCLI.exe` / `AngelscriptTool.dll` | 29 checks | Standalone offline toolchain (`check` / `inspect` / `symbols`, Python `ctypes` DLL, Node.js wrapper, real UE `ModuleCache.aspack` v2) |
| **TestCodeGen** | `Tests/Tools/TestCodeGen/` | Python `unittest` + `generate_all.py` | 144+ Python tests | Dual-track `.as` corpus (`Authored/` 4 domains: `Language/`, `Containers/`, `Unreal/`, `Performance/` + Python generators → `Generated/`, incl. `Generated/JITParity/`) loaded directly from disk via `ParallelFor` (zero `.generated.cpp`) |

- **3-Tier Fast LLT Subtotal (Core + Bind + Game)**: **3,210 / 3,210 PASS** (default fast regression gate).

---

## 2. Common Commands

All core runner scripts live under `Project/Plugins/Angelscript/Tests/Tools/` (offline tool E2E under `Tools/AngelscriptTool/Tests/`):

```powershell
# 1) Full 4-tier build + run (Core + Bind + Game + Editor)
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunAllTests.ps1 -Tiers Core,Bind,Game,Editor -Build

# 2) Fast 3-tier LLT only (Core + Bind + Game, default -Jobs 16)
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunAllTests.ps1 -Tiers Core,Bind,Game -Build -Jobs 16

# 3) Single LLT tier (supports -Build, -Jobs, -Filter, -Configuration)
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunCoreTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunBindTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunGameTests.ps1 -Build

# 4) Filtered Editor tests (use '+' to combine filters; supports -Build, -Configuration, -EngineRoot)
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunEditorTests.ps1 -Build -Filter "HotReload+BlueprintEventCurrentContracts"

# 5) StaticJIT two-stage Gen + Run (supports -Stage All|Gen|Run, -CorpusProfile Default|Full, -Build)
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunJITTests.ps1 -Build

# 6) Unified all-backend perf suite (C++ / VM / MIR / LLVM / BytecodeJIT / TypedASTJIT + CompilePerf -> Saved/AgentTemp/perf-runs/latest/)
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunFullPerfSuite.ps1 -Build

# 6b) RuntimeJIT & Perf benchmarks (supports -Build, -Filter, -CaseFilter, -Config, -Scale, -Configuration, -ReportDir)
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunRuntimeJITTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunPerfTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunPerfTests.ps1 -CaseFilter "Script" -Scale "0.2"
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunPerfTests.ps1 -Filter "[CompilePerf]"

# 7) Offline AngelscriptTool E2E (CLI + Python ctypes DLL + Node.js)
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tools\AngelscriptTool\Tests\RunAngelscriptToolTests.ps1

# 8) TestCode corpus regeneration and Python unit tests (no C++ recompile needed; FAngelscriptTestCode loads .as directly from disk via ParallelFor)
python Project\Plugins\Angelscript\Tests\Tools\TestCodeGen\generate_all.py
python -m unittest discover -s Project\Plugins\Angelscript\Tests\Tools\TestCodeGen\tests
```

- **Reports**: Structured JSON summaries are written under `Saved/AgentTemp/all-tests/run-<id>/summary.json`, `Saved/AgentTemp/editor-tests/run-<id>/report/index.json`, and `Saved/AgentTemp/jit-tests/`.
- **Source Engine vs Installed Engine**: `RunEditorTests.ps1` auto-resolves the local `Engine/` source tree first and falls back to the `.uproject` engine association or explicit `-EngineRoot`.

---

## 3. Choosing the Right Tier for New Tests

Always place tests in the **fastest tier** that covers the required dependencies:

1. **Pure language / compiler / Sema / bytecode / VM** → `Tests/AngelscriptCoreTests/` (or add `.as` corpus to `Tests/TestCode/Authored/Language/` or a procedural generator under `Tests/Tools/TestCodeGen/generators/`).
2. **`FAngelscriptEngine` / UE reflection / bindings / containers / delegates / `ModuleCache` without `UWorld`** → `Tests/AngelscriptBindTests/`.
3. **`UWorld` / `AActor` / components / physics / networking without `UnrealEd`** → `Tests/AngelscriptGameTests/`.
4. **Editor-only (`UnrealEd`, PIE, Blueprint compilation/reinstancing, DirectoryWatcher hot reload, SourceNavigation, UMG Editor)** → `Source/AngelscriptTest/Bindings/<Domain>/`.
5. **StaticJIT / RuntimeJIT / Performance** → `Tests/AngelscriptJITGenTests/` + `AngelscriptJITRunTests/`, `Tests/AngelscriptRuntimeJITTests/` (or backend plugin test targets), or `Tests/AngelscriptPerfTests/`.
6. **Standalone offline CLI / C ABI DLL / Python & Node.js wrappers** → `Tools/AngelscriptTool/Tests/RunAngelscriptToolTests.ps1`.

---

## 4. Directory Map

### 4.1 `Tests/TestCode/` & `Tests/Tools/TestCodeGen/`

```text
Tests/
├── TestCode/                         # Loaded directly from disk at startup via ParallelFor (override root via AS_TESTCODE_ROOT; zero .generated.cpp)
│   ├── Authored/                     # Hand-authored .as corpus in 4 semantic domains:
│   │   ├── Language/                 # Pure AngelScript syntax/semantics
│   │   ├── Containers/               # TArray / TMap / TSet / FString / FName
│   │   ├── Unreal/                   # UObject / AActor / UClass / Blueprint / Delegates
│   │   └── Performance/              # @topic Performance benchmarks + PerfSuiteConfig.json (auto-discovered)
│   └── Generated/                    # Machine-generated .as corpus (incl. Generated/JITParity/ 12-dimension parity suite)
└── Tools/
    ├── RunAllTests.ps1 / Run*Tests.ps1
    └── TestCodeGen/
        ├── generate_all.py           # Runs all Python theme generators -> Tests/TestCode/Generated/
        ├── generators/               # Offline theme generators (core_legacy + G1-G8 matrices + jit_parity_matrix)
        └── tests/                    # Python unit & hygiene tests
```

### 4.2 `Source/AngelscriptTest/` (Editor Automation)

```text
Source/AngelscriptTest/
├── AngelscriptTest.Build.cs          # Module build rules (adds Bindings/Support to include paths)
├── Core/                             # Module entry header (AngelscriptTestModule.h)
├── Baseline/                         # Isolation baseline probe
├── Framework/                        # Shared compilation fixtures & UHT test types
├── FrameworkTests/                   # Test framework self-tests
├── NativeEngine/                     # Editor-level classgen reload tests & shared *TestSupport.h
├── Performance/                      # Startup & compile performance benchmarks (PerformanceTestUtils)
└── Bindings/                         # Editor automation tests grouped by domain
    ├── Support/                      # Shared test utils & UHT test types headers
    ├── Fixtures/                     # Shared test asset/script fixtures
    ├── Editor/                       # Editor integration, SourceNavigation, Widget/UMG
    ├── HotReload/                    # Disk hot reload, PIE reload, structural/soft reload
    ├── Blueprint/                    # BlueprintEvent, BlueprintCallable, Blueprint reinstancing & CDO
    ├── ActorAndWorld/                # Actor, DefaultComponent/OverrideComponent, World, Network, SaveGame
    ├── UClass/                       # UClass/UStruct/UEnum/UInterface/UFunction/UProperty reflection
    ├── Preprocessor/                 # UE macros, conditional directives, Fail-Closed retired syntax contracts
    ├── Types/                        # Containers, delegates, primitives/strings, FunctionLibraries
    └── Runtime/                      # UAngelscriptSubsystem / FAngelscriptEngine startup, lifecycle, GC/memory, diagnostics
```

---

## 5. Multithreading, Performance & Authoring Conventions

- **Threading switches**: Pass `-AngelscriptSingleThreaded` on the command line or toggle `as.Threading.Enabled` (plus per-stage `as.Threading.*` CVars) to reproduce deterministic single-threaded compilation/linking/reload behavior.
- **Performance benchmarks**: Use `PerformanceTestUtils` in `Source/AngelscriptTest/Performance/` for startup/compile timing and `Tests/AngelscriptPerfTests/` (`RunPerfTests.ps1`) for VM vs RuntimeJIT execution benchmarks.
- **Naming**: Never introduce `NewVersion` paths or test identities; `NativeEngine` tests use `Angelscript.UnitTest.NativeEngine.<Layer>.<Class>.<Method>`.
- **Diagnostics in Editor CQTests**: When running under `FAngelscriptEngine` (`bRuntimeContext == true`), assert structured diagnostics via `Engine.Diagnostics` / `Summary.Diagnostics` rather than `AddExpectedError` on `UE_LOG`.
- **Proof discipline**: Behavior fixes require failing proof before the fix and passing proof afterward, followed by verification across affected tiers and `codegen.py check` when touching `Tests/TestCode/`.

- **Single-owner UHT test types (`Source/AngelscriptTestTypes/`)**: Never duplicate UHT test-type headers (`UCLASS`/`USTRUCT`/`UENUM`/`UINTERFACE`) across `Source/AngelscriptTest/` and `Tests/Angelscript{Bind,Game}Tests/`. Single-tier UHT fixtures live in their owning tier; cross-tier UHT fixtures live in `Source/AngelscriptTestTypes/` (registered as `"Type": "DeveloperTool"` in `Angelscript.uplugin`, depending only on `Core`/`CoreUObject`/`Engine` with zero Shipping pollution and zero reverse dependency from `AngelscriptRuntime`). Enforced automatically by `Tests/Tools/TestCodeGen/tests/test_uht_test_header_dedup.py`.
