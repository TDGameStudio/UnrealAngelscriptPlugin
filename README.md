# Unreal AngelScript

A source plugin for integrating AngelScript with Unreal Engine. The project develops a reusable plugin derived from Hazelight's Unreal AngelScript integration, with a reconstructed language stack and Unreal-owned bindings.

## Current status

The current development target is **Unreal Engine 5.8**. The plugin descriptor reports version **1.0.0**; language and runtime reconstruction is in progress.

The retained legacy runtime is intentionally dormant. Normal plugin startup does not initialize the old automatic script runtime, hot reload, debugger, cache or JIT services. Retained implementations and examples remain useful references, but installing the plugin does not restore those services through configuration.

Replacement language and binding work is developed and tested independently. Existing integration notes must be checked against current source and proof before treating a described feature as available.

## Integration

Place the repository at `Plugins/Angelscript` inside a UE 5.8 host project:

```text
MyProject/
  MyProject.uproject
  Plugins/
    Angelscript/
      Angelscript.uplugin
      Source/
```

Use a C++ toolchain matching the selected engine, enable `Angelscript`, regenerate project files as needed, and build the host's Editor target. This integrates the source plugin for development; script execution remains subject to the reconstruction boundary above. Compatibility with other engine versions requires separate validation.

GameplayTags and GAS integrations live in separate optional plugins, `AngelscriptGameplayTags` and `AngelscriptGAS`.

## Source and validation

| Location | Role |
| --- | --- |
| [AngelscriptRuntime](Source/AngelscriptRuntime/) | Runtime ownership, Unreal bindings and the language stack; retained integration services |
| [AngelscriptEditor](Source/AngelscriptEditor/) | Editor integration and retained tooling |
| [AngelscriptTest](Source/AngelscriptTest/) | Replacement Automation tests and an isolated legacy corpus |
| [AngelscriptTestJIT](Source/AngelscriptTestJIT/) | Editor-only retained StaticJIT test provider and probes |
| [AngelscriptUHTTool](Source/AngelscriptUHTTool/) | Unreal Header Tool integration |
| [AngelscriptLSP](AngelscriptLSP/README.md) | Retained standalone compiler and offline-contract notes; reconstruction does not guarantee this build |

Legacy and replacement tests use separate gates. In Editor builds, `bCompileAngelscriptUnitTests` defaults to `false` and `bCompileAngelscriptTests` defaults to `true`; their compile definitions are `WITH_ANGELSCRIPT_UNITTESTS` and `WITH_ANGELSCRIPT_TESTS`. Do not re-enable the legacy corpus as a way to validate replacement work.

Host overrides live in `Config/DefaultAngelscriptCompileOptions.ini`, under `[/Script/AngelscriptRuntime.AngelscriptCompileOptions]`. Choose tests for the changed area and use the host project's supported verification tools.

## Tools and retained references

- [Binding inspection](Tools/BindingInspection/README.md): validate and compare exported binding manifests without starting Unreal.
- [Cache V2 inspector](Tools/CacheV2Dump/README.md): inspect retained cache formats without starting or activating the runtime.
- [Version validation](Tools/ValidateVersion.ps1): check the plugin descriptor against the [product version header](Source/AngelscriptRuntime/Core/UnrealAngelscriptVersion.h).
- [License and source lineage](LICENSE.md): Hazelight, TDGameStudio and AngelScript attribution.

The earlier README contains detailed cache, StaticJIT, Runtime JIT, class redirect, standalone export and script-test explanations. Those notes remain available as reference in this repository's Git history. From the plugin directory, read the complete fixed version with:

```powershell
git show 30f408092031a3a5a4578ad0d228538a40328e2b:README.md
```

The snapshot preserves earlier context and commands. Assess each topic against current implementation, supported tooling and verification evidence before reusing it.

## License

The plugin is distributed under the MIT license; the AngelScript-derived language source uses the zlib license. See [LICENSE.md](LICENSE.md) for the complete terms and attribution.
