/**
 * @version v1
 * @summary Captures all Unreal scalability group CVars and exports a portable JSON baseline snapshot under the project saved directory.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ConsoleCVar
 *
 * export-active-scalability-group-cvar-snapshot
 */
/**
 * @begin export-active-scalability-group-cvar-snapshot
 * @summary Reads every sg.* scalability level via FConsoleVariable, computes aggregate tier stats, and writes a JSON baseline file.
 * @topic CodeMode
 */
TArray<FString> ScalabilityKeys;
ScalabilityKeys.Add("sg.ViewDistanceQuality");
ScalabilityKeys.Add("sg.AntiAliasingQuality");
ScalabilityKeys.Add("sg.ShadowQuality");
ScalabilityKeys.Add("sg.GlobalIlluminationQuality");
ScalabilityKeys.Add("sg.ReflectionQuality");
ScalabilityKeys.Add("sg.PostProcessQuality");
ScalabilityKeys.Add("sg.TextureQuality");
ScalabilityKeys.Add("sg.EffectsQuality");
ScalabilityKeys.Add("sg.FoliageQuality");
ScalabilityKeys.Add("sg.ShadingQuality");

FJsonObject LevelsJson;
int32 MinTier = 99;
int32 MaxTier = -1;
int32 ValidCount = 0;
int32 SumTier = 0;

for (int32 Index = 0; Index < ScalabilityKeys.Num(); ++Index)
{
	FString Key = ScalabilityKeys[Index];
	FConsoleVariable CVar(Key, 3);
	int32 Tier = CVar.GetInt();
	LevelsJson.SetNumberField(Key, Tier);
	MinTier = FMath::Min(MinTier, Tier);
	MaxTier = FMath::Max(MaxTier, Tier);
	SumTier += Tier;
	ValidCount += 1;
}

float32 AverageTier = ValidCount > 0 ? float32(SumTier) / float32(ValidCount) : 0.0f;
FString OutputPath = FPaths::ProjectSavedDir() + "AgentTemp/scalability_baseline.json";

FJsonObject Report;
Report.SetNumberField("validGroupCount", ValidCount);
Report.SetNumberField("minTier", ValidCount > 0 ? MinTier : -1);
Report.SetNumberField("maxTier", MaxTier);
Report.SetNumberField("averageTier", AverageTier);
Report.SetBoolField("isUniformTier", ValidCount > 0 && MinTier == MaxTier);
Report.SetObjectField("groups", LevelsJson);
Report.SetStringField("outputPath", OutputPath);

FString Payload = Report.SaveToString(false);
bool bSaved = CodeMode::WriteArtifact("scalability_baseline.json", Payload);
if (!bSaved)
{
	UE_LOGFMT(LogAngelscript, Warning, "Failed to persist scalability baseline to {}.", OutputPath);
}

UE_LOGFMT(LogAngelscript, Log, "Exported {} scalability groups (min={}, max={}, saved={}).", ValidCount, MinTier, MaxTier, bSaved);
CodeMode::SetResultJson(Payload);
/** @end */
