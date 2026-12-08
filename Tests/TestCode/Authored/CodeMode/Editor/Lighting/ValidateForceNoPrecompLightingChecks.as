/**
 * @version v1
 * @summary Verifies consistency between ForceNoPrecomputedLighting and placed static lights or lightmass volumes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:LightingBake
 *
 * validate-force-no-precomp-lighting-checks
 */
/**
 * @begin validate-force-no-precomp-lighting-checks
 * @summary Detects contradictory lighting setups where bForceNoPrecomputedLighting is enabled alongside static lights or LightmassImportanceVolumes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world for precomputed lighting consistency audit.");
}

AWorldSettings Settings = World.GetWorldSettings();
bool bForceNoPrecomputed = Reflection::GetEditorPropertyBool(Settings, "bForceNoPrecomputedLighting");

TArray<ALight> AllLights;
GetAllActorsOfClass(AllLights);

int32 StaticLightCount = 0;
int32 StationaryLightCount = 0;
int32 MovableLightCount = 0;

for (int32 Index = 0; Index < AllLights.Num(); ++Index)
{
	ALight LightActor = AllLights[Index];
	if (LightActor == nullptr || LightActor.LightComponent == nullptr)
	{
		continue;
	}

	EComponentMobility Mob = LightActor.LightComponent.Mobility;
	if (Mob == EComponentMobility::Static)
	{
		StaticLightCount += 1;
	}
	else if (Mob == EComponentMobility::Stationary)
	{
		StationaryLightCount += 1;
	}
	else
	{
		MovableLightCount += 1;
	}
}

TArray<ALightmassImportanceVolume> ImportanceVolumes;
GetAllActorsOfClass(ImportanceVolumes);

TArray<AReflectionCapture> ReflectionCaptures;
GetAllActorsOfClass(ReflectionCaptures);

FJsonArray Contradictions;
if (bForceNoPrecomputed)
{
	if (StaticLightCount > 0)
	{
		Contradictions.AddString(FString::Format("Found {} Static lights while bForceNoPrecomputedLighting is true.", StaticLightCount));
	}
	if (ImportanceVolumes.Num() > 0)
	{
		Contradictions.AddString(FString::Format("Found {} redundant LightmassImportanceVolumes in dynamic-only level.", ImportanceVolumes.Num()));
	}
}
else if (StaticLightCount == 0 && StationaryLightCount == 0 && MovableLightCount > 0)
{
	Contradictions.AddString("Level uses exclusively Movable lights yet bForceNoPrecomputedLighting is false.");
}

if (Contradictions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Precomputed lighting audit found {} contradictions.", Contradictions.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Precomputed lighting flag ({}) aligns with level light mobility distribution.", bForceNoPrecomputed);
}

FJsonObject Report;
Report.SetBoolField("forceNoPrecomputedLighting", bForceNoPrecomputed);
Report.SetNumberField("staticLightCount", StaticLightCount);
Report.SetNumberField("stationaryLightCount", StationaryLightCount);
Report.SetNumberField("movableLightCount", MovableLightCount);
Report.SetNumberField("importanceVolumeCount", ImportanceVolumes.Num());
Report.SetNumberField("reflectionCaptureCount", ReflectionCaptures.Num());
Report.SetArrayField("contradictions", Contradictions);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
