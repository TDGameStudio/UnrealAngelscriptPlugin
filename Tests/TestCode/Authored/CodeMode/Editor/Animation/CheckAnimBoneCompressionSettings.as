/**
 * @version v1
 * @summary Audits animation sequences to verify that every clip assigns an approved project bone compression settings asset.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimAudioNiagara
 *
 * check-anim-bone-compression-settings
 */
/**
 * @begin check-anim-bone-compression-settings
 * @summary Scans UAnimSequence assets under /Game/Animations and flags sequences with null or Engine-default BoneCompressionSettings.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Animations"), Assets, true);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

int32 ScannedCount = 0;
TMap<FString, int32> SettingsUsage;
FJsonArray NonCompliant;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (!Assets[Index].AssetClassPath.ToString().EndsWith(".AnimSequence"))
	{
		continue;
	}

	ScannedCount += 1;
	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(Assets[Index].PackageName, DepOptions, Deps);

	FString SettingsPath = "None";
	for (int32 DepIdx = 0; DepIdx < Deps.Num(); ++DepIdx)
	{
		FString DepStr = Deps[DepIdx].ToString();
		if (DepStr.Contains("Compression"))
		{
			SettingsPath = DepStr;
			break;
		}
	}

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
	if (SettingsPath == "None" || !bIsProjectSettings)
	{
		FJsonObject Entry;
		Entry.SetStringField("sequence", Assets[Index].GetObjectPathString());
		Entry.SetStringField("boneCompressionSettings", SettingsPath);
		Entry.SetBoolField("isNull", SettingsPath == "None");
		NonCompliant.AddObject(Entry);
	}
}

FJsonObject UsageJson;
TArray<FString> UsageKeys;
SettingsUsage.GetKeys(UsageKeys);
for (int32 KeyIdx = 0; KeyIdx < UsageKeys.Num(); ++KeyIdx)
{
	FString Key = UsageKeys[KeyIdx];
	int32 Value = 0;
	if (SettingsUsage.Find(Key, Value))
	{
		UsageJson.SetNumberField(Key, Value);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSequences", ScannedCount);
Report.SetNumberField("nonCompliantCount", NonCompliant.Num());
Report.SetObjectField("settingsUsage", UsageJson);
Report.SetArrayField("nonCompliant", NonCompliant);

UE_LOGFMT(LogAngelscript, Log, "Audited bone compression settings on {} sequences; {} do not use project compression presets.", ScannedCount, NonCompliant.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
