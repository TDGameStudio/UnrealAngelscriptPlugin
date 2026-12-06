/**
 * @version v1
 * @summary Audits animation sequences to verify that every clip assigns an approved project bone compression settings asset.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:AnimAudioNiagara
 *
 * audit-anim-bone-compression-settings
 */
/**
 * @begin audit-anim-bone-compression-settings
 * @summary Scans UAnimSequence assets under /Game/Animations and flags sequences with null or Engine-default BoneCompressionSettings.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Animations", Assets, true);

int32 ScannedCount = 0;
TMap<FString, int32> SettingsUsage;
FJsonArray NonCompliant;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UAnimSequence Seq = Cast<UAnimSequence>(Assets[Index].GetAsset());
	if (Seq == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	UAnimBoneCompressionSettings Settings = Seq.BoneCompressionSettings;
	FString SettingsPath = (Settings != nullptr) ? Settings.GetPathName() : "None";

	int32 Count = 0;
	if (SettingsUsage.Find(SettingsPath, Count))
	{
		SettingsUsage.Add(SettingsPath, Count + 1);
	}
	else
	{
		SettingsUsage.Add(SettingsPath, 1);
	}

	bool bIsProjectSettings = SettingsPath.StartsWith("/Game/Animations/Compression/");
	if (Settings == nullptr || !bIsProjectSettings)
	{
		FJsonObject Entry;
		Entry.SetStringField("sequence", Seq.GetPathName());
		Entry.SetStringField("boneCompressionSettings", SettingsPath);
		Entry.SetBoolField("isNull", Settings == nullptr);
		NonCompliant.AddObject(Entry);
	}
}

FJsonObject UsageJson;
for (auto Key, auto Value : SettingsUsage)
{
	UsageJson.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetNumberField("scannedSequences", ScannedCount);
Report.SetNumberField("nonCompliantCount", NonCompliant.Num());
Report.SetObjectField("settingsUsage", UsageJson);
Report.SetArrayField("nonCompliant", NonCompliant);

Log(f"Audited bone compression settings on {ScannedCount} sequences; {NonCompliant.Num()} do not use project compression presets.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
