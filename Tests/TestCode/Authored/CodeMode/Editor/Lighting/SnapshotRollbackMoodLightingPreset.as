/**
 * @version v1
 * @summary Snapshots current world lighting and post-process state into CodeMode session storage and supports verified rollback after mood preset trials.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:EditorWorkflow
 *
 * snapshot-rollback-mood-lighting-preset
 */
/**
 * @begin snapshot-rollback-mood-lighting-preset
 * @summary Saves or restores DirectionalLight, ExponentialHeightFog, and PostProcessVolume parameters via CodeMode session keys so AI lighting experiments can safely roll back.
 * @topic CodeMode
 */
FString SnapshotKey = "MoodLightingSnapshot_V1";
bool bHasExistingSnapshot = CodeMode::SessionHas(SnapshotKey);
FString ModeExecuted = bHasExistingSnapshot ? "Rollback" : "Snapshot";

TArray<ADirectionalLight> DirLights;
GetAllActorsOfClass(DirLights);
ADirectionalLight PrimarySun = DirLights.Num() > 0 ? DirLights[0] : nullptr;

TArray<AExponentialHeightFog> FogActors;
GetAllActorsOfClass(FogActors);
AExponentialHeightFog PrimaryFog = FogActors.Num() > 0 ? FogActors[0] : nullptr;

TArray<APostProcessVolume> PPVolumes;
GetAllActorsOfClass(PPVolumes);
APostProcessVolume PrimaryPPV = PPVolumes.Num() > 0 ? PPVolumes[0] : nullptr;

int32 RestoredFields = 0;
int32 CapturedFields = 0;

if (!bHasExistingSnapshot)
{
	// Capture baseline state before applying experimental mood presets
	if (PrimarySun != nullptr)
	{
		FRotator SunRot = PrimarySun.GetActorRotation();
		CodeMode::SessionSet("MoodSnap_SunPitch", FString::Format("{}", SunRot.Pitch));
		CodeMode::SessionSet("MoodSnap_SunYaw", FString::Format("{}", SunRot.Yaw));
		TArray<UDirectionalLightComponent> Comps;
		PrimarySun.GetComponentsByClass(Comps);
		if (Comps.Num() > 0 && Comps[0] != nullptr)
		{
			CodeMode::SessionSet("MoodSnap_SunIntensity", FString::Format("{}", Comps[0].Intensity));
			CapturedFields += 3;
		}
	}

	if (PrimaryFog != nullptr)
	{
		TArray<UExponentialHeightFogComponent> FogComps;
		PrimaryFog.GetComponentsByClass(FogComps);
		if (FogComps.Num() > 0 && FogComps[0] != nullptr)
		{
			CodeMode::SessionSet("MoodSnap_FogDensity", CodeMode::Reflection::GetPropertyText(FogComps[0], "FogDensity"));
			CodeMode::SessionSet("MoodSnap_FogColor", CodeMode::Reflection::GetPropertyText(FogComps[0], "FogInscatteringColor"));
			CapturedFields += 2;
		}
	}

	if (PrimaryPPV != nullptr)
	{
		CodeMode::SessionSet("MoodSnap_EvBias", CodeMode::Reflection::GetPropertyText(PrimaryPPV, "Settings.AutoExposureBias"));
		CodeMode::SessionSet("MoodSnap_Bloom", CodeMode::Reflection::GetPropertyText(PrimaryPPV, "Settings.BloomIntensity"));
		CapturedFields += 2;
	}

	CodeMode::SessionSet(SnapshotKey, "Ready");
}
else
{
	// Roll back world lighting actors to the saved session baseline
	if (PrimarySun != nullptr && CodeMode::SessionHas("MoodSnap_SunPitch"))
	{
		PrimarySun.Modify();
		float64 Pitch = String::Conv_StringToDouble(CodeMode::SessionGet("MoodSnap_SunPitch"));
		float64 Yaw = String::Conv_StringToDouble(CodeMode::SessionGet("MoodSnap_SunYaw"));
		PrimarySun.SetActorRotation(FRotator(Pitch, Yaw, 0.0));
		RestoredFields += 2;

		TArray<UDirectionalLightComponent> Comps;
		PrimarySun.GetComponentsByClass(Comps);
		if (Comps.Num() > 0 && Comps[0] != nullptr && CodeMode::SessionHas("MoodSnap_SunIntensity"))
		{
			Comps[0].SetIntensity(float32(String::Conv_StringToDouble(CodeMode::SessionGet("MoodSnap_SunIntensity"))));
			RestoredFields += 1;
		}
	}

	if (PrimaryFog != nullptr && CodeMode::SessionHas("MoodSnap_FogDensity"))
	{
		PrimaryFog.Modify();
		TArray<UExponentialHeightFogComponent> FogComps;
		PrimaryFog.GetComponentsByClass(FogComps);
		if (FogComps.Num() > 0 && FogComps[0] != nullptr)
		{
			CodeMode::Reflection::SetPropertyText(FogComps[0], "FogDensity", CodeMode::SessionGet("MoodSnap_FogDensity"));
			CodeMode::Reflection::SetPropertyText(FogComps[0], "FogInscatteringColor", CodeMode::SessionGet("MoodSnap_FogColor"));
			RestoredFields += 2;
		}
	}

	if (PrimaryPPV != nullptr && CodeMode::SessionHas("MoodSnap_EvBias"))
	{
		PrimaryPPV.Modify();
		CodeMode::Reflection::SetPropertyText(PrimaryPPV, "Settings.AutoExposureBias", CodeMode::SessionGet("MoodSnap_EvBias"));
		CodeMode::Reflection::SetPropertyText(PrimaryPPV, "Settings.BloomIntensity", CodeMode::SessionGet("MoodSnap_Bloom"));
		RestoredFields += 2;
	}

	CodeMode::SessionClear();
}

FJsonObject Report;
Report.SetStringField("mode", ModeExecuted);
Report.SetNumberField("capturedFields", CapturedFields);
Report.SetNumberField("restoredFields", RestoredFields);
Report.SetBoolField("snapshotActiveAfterRun", CodeMode::SessionHas(SnapshotKey));

UE_LOGFMT(LogAngelscript, Log, "Mood lighting session {} completed (captured={}, restored={}).", ModeExecuted, CapturedFields, RestoredFields);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
