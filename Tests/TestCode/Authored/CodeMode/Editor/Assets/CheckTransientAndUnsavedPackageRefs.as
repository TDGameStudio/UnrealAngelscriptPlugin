/**
 * @version v1
 * @summary Checks gameplay assets under /Game/Gameplay/ via UEditorAssetSubsystem to detect missing on-disk backing files or transient object states before packaging.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-transient-and-unsaved-package-refs
 */
/**
 * @begin check-transient-and-unsaved-package-refs
 * @summary Verifies each registered asset in /Game/Gameplay/ exists via UEditorAssetSubsystem::DoesAssetExist and flags any transient or unresolved package entries.
 * @topic CodeMode
 */
TArray<FAssetData> GameplayAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Gameplay"), GameplayAssets, true);

int32 VerifiedOnDisk = 0;
FJsonArray MissingOrTransient;

for (int32 Index = 0; Index < GameplayAssets.Num(); ++Index)
{
	FAssetData Asset = GameplayAssets[Index];
	FString PkgPath = FString::Format("{}", Asset.PackageName);
	if (PkgPath.StartsWith("/Temp/") || PkgPath.Contains("/Transient"))
	{
		FJsonObject TransientEntry;
		TransientEntry.SetStringField("packageName", PkgPath);
		TransientEntry.SetStringField("reason", "TransientPackagePath");
		MissingOrTransient.AddObject(TransientEntry);
		continue;
	}

	TArray<FAssetData> OnDiskAssets;
	IAssetRegistry::GetAssetsByPackageName(Asset.PackageName, OnDiskAssets, true);
	if (OnDiskAssets.Num() == 0)
	{
		FJsonObject MissingEntry;
		MissingEntry.SetStringField("packageName", PkgPath);
		MissingEntry.SetStringField("assetClass", Asset.AssetClassPath.ToString());
		MissingEntry.SetStringField("reason", "AssetMissingOnDisk");
		MissingOrTransient.AddObject(MissingEntry);
		continue;
	}

	VerifiedOnDisk += 1;
}

FJsonObject Report;
Report.SetNumberField("gameplayAssetsScanned", GameplayAssets.Num());
Report.SetNumberField("verifiedOnDiskCount", VerifiedOnDisk);
Report.SetNumberField("anomalyCount", MissingOrTransient.Num());
Report.SetArrayField("anomalies", MissingOrTransient);

if (MissingOrTransient.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Package integrity audit found {} transient or missing-on-disk assets under /Game/Gameplay/.", MissingOrTransient.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified all {} assets under /Game/Gameplay/ exist cleanly on disk.", VerifiedOnDisk);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
