/**
 * @version v1
 * @summary Audits WorldSettings Lightmass bake parameters against production quality and bounce budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:ClangAutoBind
 *
 * validate-world-settings-lightmass-bake-config
 */
/**
 * @begin validate-world-settings-lightmass-bake-config
 * @summary Reads LightmassSettings fields on AWorldSettings and flags extreme scale, bounce, quality, or uncompressed lightmap configurations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for Lightmass WorldSettings audit.");
}

AWorldSettings Settings = World.GetWorldSettings();
if (Settings == nullptr)
{
	Throw("Active world has no AWorldSettings actor.");
}

float StaticLightingLevelScale = Reflection::GetEditorPropertyFloat(Settings, "LightmassSettings.StaticLightingLevelScale");
int32 NumIndirectBounces = Reflection::GetEditorPropertyInt(Settings, "LightmassSettings.NumIndirectLightingBounces");
int32 NumSkyBounces = Reflection::GetEditorPropertyInt(Settings, "LightmassSettings.NumSkyLightingBounces");
float IndirectLightingQuality = Reflection::GetEditorPropertyFloat(Settings, "LightmassSettings.IndirectLightingQuality");
float IndirectLightingSmoothness = Reflection::GetEditorPropertyFloat(Settings, "LightmassSettings.IndirectLightingSmoothness");
float EnvironmentIntensity = Reflection::GetEditorPropertyFloat(Settings, "LightmassSettings.EnvironmentIntensity");
bool bCompressLightmaps = Reflection::GetEditorPropertyBool(Settings, "LightmassSettings.bCompressLightmaps");
bool bUseAmbientOcclusion = Reflection::GetEditorPropertyBool(Settings, "LightmassSettings.bUseAmbientOcclusion");

FJsonArray Violations;
if (StaticLightingLevelScale < 0.25f || StaticLightingLevelScale > 2.0f)
{
	Violations.AddString(FString::Format("StaticLightingLevelScale out of recommended [0.25, 2.0] range: {}", StaticLightingLevelScale));
}
if (NumIndirectBounces < 2 || NumIndirectBounces > 10)
{
	Violations.AddString(FString::Format("NumIndirectLightingBounces out of [2, 10] budget: {}", NumIndirectBounces));
}
if (NumSkyBounces < 1 || NumSkyBounces > 5)
{
	Violations.AddString(FString::Format("NumSkyLightingBounces out of [1, 5] budget: {}", NumSkyBounces));
}
if (IndirectLightingQuality > 4.0f)
{
	Violations.AddString(FString::Format("IndirectLightingQuality exceeds 4.0x build-time cap: {}", IndirectLightingQuality));
}
if (!bCompressLightmaps)
{
	Violations.AddString("bCompressLightmaps is disabled, quadrupling lightmap VRAM footprint.");
}

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Lightmass WorldSettings audit on {} found {} bake configuration issues.", World.GetName(), Violations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Lightmass WorldSettings on {} passed production bake thresholds.", World.GetName());
}

FJsonObject Report;
Report.SetStringField("worldName", World.GetName());
Report.SetNumberField("staticLightingLevelScale", StaticLightingLevelScale);
Report.SetNumberField("numIndirectLightingBounces", NumIndirectBounces);
Report.SetNumberField("numSkyLightingBounces", NumSkyBounces);
Report.SetNumberField("indirectLightingQuality", IndirectLightingQuality);
Report.SetNumberField("indirectLightingSmoothness", IndirectLightingSmoothness);
Report.SetNumberField("environmentIntensity", EnvironmentIntensity);
Report.SetBoolField("compressLightmaps", bCompressLightmaps);
Report.SetBoolField("useAmbientOcclusion", bUseAmbientOcclusion);
Report.SetArrayField("violations", Violations);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
