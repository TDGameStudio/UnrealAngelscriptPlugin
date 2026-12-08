/**
 * @version v1
 * @summary Audits high-frequency combat and foley sound assets for missing SoundConcurrency group assignments.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioPipeline
 * @topic Cap:ClangAutoBind
 *
 * check-high-frequency-sfx-no-concurrency-groups
 */
/**
 * @begin check-high-frequency-sfx-no-concurrency-groups
 * @summary Flags USoundBase assets under Combat and Foley folders with empty ConcurrencySet arrays that risk voice starvation.
 * @topic CodeMode
 */
TArray<FAssetData> CombatAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio/SFX/Combat"), CombatAssets, true);

TArray<FAssetData> FoleyAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio/SFX/Foley"), FoleyAssets, true);

TArray<FAssetData> CombinedAssets;
for (int32 i = 0; i < CombatAssets.Num(); ++i)
{
	CombinedAssets.Add(CombatAssets[i]);
}
for (int32 i = 0; i < FoleyAssets.Num(); ++i)
{
	CombinedAssets.Add(FoleyAssets[i]);
}

FJsonArray UnboundedSounds;
int32 ScannedSounds = 0;

for (int32 Index = 0; Index < CombinedAssets.Num(); ++Index)
{
	USoundBase Sound = Cast<USoundBase>(CombinedAssets[Index].GetAsset());
	if (Sound == nullptr)
	{
		continue;
	}

	ScannedSounds += 1;
	bool bHasConcurrency = Sound.ConcurrencySet.Num() > 0 || Sound.bOverrideConcurrency;
	if (!bHasConcurrency)
	{
		FJsonObject Entry;
		Entry.SetStringField("asset", Sound.GetPathName());
		Entry.SetStringField("soundClass", Sound.SoundClassObject != nullptr ? Sound.SoundClassObject.GetName() : "None");
		Entry.SetStringField("type", Sound.GetClass().GetName());
		UnboundedSounds.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedHighFrequencySfx", ScannedSounds);
Report.SetNumberField("missingConcurrencyCount", UnboundedSounds.Num());
Report.SetArrayField("unboundedSounds", UnboundedSounds);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Combat/Foley sounds; {} lack a concurrency group.", ScannedSounds, UnboundedSounds.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
