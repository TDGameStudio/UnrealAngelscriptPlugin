/**
 * @version v1
 * @summary Enforces spatial attenuation assignment, falloff distance ceilings, and occlusion flags on SFX sound assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioPipeline
 * @topic Cap:ClangAutoBind
 *
 * enforce-spatial-sfx-attenuation-policy
 */
/**
 * @begin enforce-spatial-sfx-attenuation-policy
 * @summary Audits SoundBase assets under /Game/Audio/SFX for missing attenuation presets or falloff distances exceeding 15000 cm.
 * @topic CodeMode
 */
float MaxFalloffDistanceCm = 15000.0;
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio/SFX"), Assets, true);

FJsonArray Violations;
int32 ScannedSounds = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundBase Sound = Cast<USoundBase>(Assets[Index].GetAsset());
	if (Sound == nullptr)
	{
		continue;
	}

	ScannedSounds += 1;
	if (Sound.AttenuationSettings == nullptr)
	{
		FJsonObject Entry;
		Entry.SetStringField("asset", Sound.GetPathName());
		Entry.SetStringField("issue", "MissingAttenuationPreset");
		Violations.AddObject(Entry);
		continue;
	}

	FSoundAttenuationSettings Settings = Sound.AttenuationSettings.Attenuation;
	float Falloff = Settings.FalloffDistance;
	bool bTooFar = Falloff > MaxFalloffDistanceCm;
	bool bNotSpatialized = !Settings.bSpatialize;

	if (bTooFar || bNotSpatialized)
	{
		FJsonObject Entry;
		Entry.SetStringField("asset", Sound.GetPathName());
		Entry.SetStringField("attenuationPreset", Sound.AttenuationSettings.GetPathName());
		Entry.SetNumberField("falloffDistanceCm", Falloff);
		Entry.SetBoolField("exceedsMaxFalloff", bTooFar);
		Entry.SetBoolField("spatializeDisabled", bNotSpatialized);
		Violations.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSfxSounds", ScannedSounds);
Report.SetNumberField("maxFalloffDistanceCm", MaxFalloffDistanceCm);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Audited spatial attenuation policy on {} SFX sounds; found {} violations.", ScannedSounds, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
