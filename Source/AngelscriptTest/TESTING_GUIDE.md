# AngelScript UE 5.8 Testing Guide (4-Tier Architecture)

This guide is the quick reference for the active **4-tier test architecture** in `Project/Plugins/Angelscript`: how to run tests, where to place new tests, and how `Source/AngelscriptTest/` is organized.

> [!NOTE]
> The legacy `WITH_ANGELSCRIPT_UNITTESTS` gate, `Shared/AngelscriptTestMacros.h` (`ASTEST_CREATE_ENGINE()`, etc.), and `Legacy/` corpus are dormant. Always use the replacement `WITH_ANGELSCRIPT_TESTS` test suite.

---

## 1. Four-Tier Architecture Overview

| Tier | Location | Runner / Framework | Typical Tests | Typical Wall Time | Scope |
| --- | --- | --- | ---: | ---: | --- |
| **Core** | `Tests/AngelscriptCoreTests/` | Standalone `.exe` (Catch2 LLT, 16 shards) | 1,668 | ~6 s | Pure language stack (Lexer / Preprocessor / Parser / AST / Sema / Diagnostics / Compile / Bytecode / VM), zero UE object dependency |
| **Bind** | `Tests/AngelscriptBindTests/` | Standalone `.exe` (Catch2 LLT, 16 shards) | 1,112 | ~15 s | CoreUObject + `AngelscriptRuntime` bindings (containers, delegates, UStructs, reflection, host capture, worldless runtime) |
| **Game** | `Tests/AngelscriptGameTests/` | Standalone `.exe` (Catch2 LLT, 16 shards) | 466 | ~12 s | Headless `UGameEngine` / `UWorld` / Actor / Component / Collision / Chaos / Network gameplay scenarios |
| **Editor** | `Source/AngelscriptTest/` | `UnrealEditor-Cmd` (CQTest + UE Automation) | 1,281 | ~287 s | `UnrealEd` / `AngelscriptEditor` scenarios (hot reload, PIE, Blueprint/CDO reinstancing, ContentBrowser, SourceNavigation, Widget/UMG, full UClass coverage) |
| **Total** | — | `Tests/Tools/RunAllTests.ps1` | **4,527** | ~5.5 min (with build) | 100% gate baseline |

---

## 2. Common Commands

All runner scripts live under `Project/Plugins/Angelscript/Tests/Tools/`:

```powershell
# 1) Full 4-tier build + run
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunAllTests.ps1 -Tiers Core,Bind,Game,Editor -Build

# 2) Fast 3-tier LLT only (Core + Bind + Game, ~35s, skips Editor)
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunAllTests.ps1 -Tiers Core,Bind,Game -Build

# 3) Single LLT tier
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunCoreTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunBindTests.ps1 -Build
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunGameTests.ps1 -Build

# 4) Filtered Editor tests (use '+' to combine filters)
pwsh -NoProfile -ExecutionPolicy Bypass -File Project\Plugins\Angelscript\Tests\Tools\RunEditorTests.ps1 -Build -Filter "HotReload+BlueprintEventCurrentContracts"
```

- **Reports**: Structured summaries are written to `Saved/AgentTemp/all-tests/run-<id>/summary.json` and `Saved/AgentTemp/editor-tests/run-<id>/report/index.json`.

---

## 3. Choosing the Right Tier for New Tests

Always place tests in the **fastest tier** that covers the required dependencies:

1. **Pure language/compiler/VM** → `Tests/AngelscriptCoreTests/` (~6 s).
2. **UE reflection / bindings / containers / delegates without `UWorld`** → `Tests/AngelscriptBindTests/` (~15 s).
3. **`UWorld` / `AActor` / components / physics / networking without `UnrealEd`** → `Tests/AngelscriptGameTests/` (~12 s).
4. **Editor-only (`UnrealEd`, PIE, Blueprint compilation/reinstancing, DirectoryWatcher hot reload, ContentBrowser, SourceNavigation, UMG Editor)** → `Source/AngelscriptTest/Bindings/<Domain>/`.

---

## 4. `Source/AngelscriptTest/` Directory Map

```text
Source/AngelscriptTest/
├── AngelscriptTest.Build.cs          # Module build rules (adds Bindings/Support to include paths)
├── Core/                             # Module entry header (AngelscriptTestModule.h)
├── Baseline/                         # Isolation baseline probe
├── Framework/                        # Shared compilation fixtures & UHT test types
├── FrameworkTests/                   # Test framework self-tests & language generator corpus (Gold/)
├── NativeEngine/                     # Editor-level classgen reload tests & shared *TestSupport.h
└── Bindings/                         # Editor automation tests grouped by domain
    ├── Support/                      # Shared test utils & UHT test types headers
    ├── Editor/                       # Editor integration, SourceNavigation, ContentBrowser, Widget/UMG
    ├── HotReload/                    # Disk hot reload, PIE reload, structural/soft reload
    ├── Blueprint/                    # BlueprintEvent, BlueprintCallable, Blueprint reinstancing & CDO
    ├── ActorAndWorld/                # Actor, DefaultComponent/OverrideComponent, World, Network, SaveGame
    ├── UClass/                       # UClass/UStruct/UEnum/UInterface/UFunction/UProperty reflection
    ├── Preprocessor/                 # UE macros, conditional directives, literal assets
    ├── Types/                        # Containers, delegates, primitives/strings, FunctionLibraries
    └── Runtime/                      # Startup, lifecycle, GC/memory, snapshots, diagnostics
```

---

## 5. Conventions

- Never introduce `NewVersion` paths or test identities; `NativeEngine` tests use `Angelscript.UnitTest.NativeEngine.<Layer>.<Class>.<Method>`.
- In Editor CQTests running under `FAngelscriptRuntime` (`bRuntimeContext == true`), assert structured compiler warnings/errors via `Engine.Diagnostics` / `Summary.Diagnostics` rather than `AddExpectedError` on `UE_LOG`.
- Behavior fixes require failing proof before the fix and passing proof afterward, followed by full 4-tier verification on the final source.
