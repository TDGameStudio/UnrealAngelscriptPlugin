/**
 * @version v1
 * @summary Audits all USoundBase assets under /Game/Audio for missing SoundClassObject assignments.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioPipeline
 * @topic Cap:ClangAutoBind
 *
 * check-sound-assets-missing-sound-class-assign
 */
/**
 * @begin check-sound-assets-missing-sound-class-assign
 * @summary Reports SoundWave, SoundCue, and MetaSoundSource assets with null SoundClassObject that bypass user volume sliders.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), Assets, true);

FJsonArray MissingClassAssets;
TMap<FString, int32> MissingByType;
int32 ScannedSounds = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundBase Sound = Cast<USoundBase>(Assets[Index].GetAsset());
	if (Sound == nullptr)
	{
		continue;
	}

	ScannedSounds += 1;
	if (Sound.SoundClassObject != nullptr)
	{
		continue;
	}

	FString ClassName = Sound.GetClass().GetName();
	int32 Existing = 0;
	if (MissingByType.Find(ClassName, Existing))
	{
		MissingByType[ClassName] = Existing + 1;
	}
	else
	{
		MissingByType.Add(ClassName, 1);
	}

	FJsonObject Entry;
	Entry.SetStringField("asset", Sound.GetPathName());
	Entry.SetStringField("soundType", ClassName);
	MissingClassAssets.AddObject(Entry);
}

FJsonObject TypeBreakdown;
for (auto& __Pair : MissingByType)
{
	auto TypeName = __Pair.Key;
	auto Count = __Pair.Value;
	TypeBreakdown.SetNumberField(TypeName, Count);
}

FJsonObject Report;
Report.SetNumberField("scannedSoundAssets", ScannedSounds);
Report.SetNumberField("missingSoundClassCount", MissingClassAssets.Num());
Report.SetObjectField("missingByType", TypeBreakdown);
Report.SetArrayField("missingAssets", MissingClassAssets);

UE_LOGFMT(LogAngelscript, Log, "Audited {} USoundBase assets; {} are missing a SoundClassObject.", ScannedSounds, MissingClassAssets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
