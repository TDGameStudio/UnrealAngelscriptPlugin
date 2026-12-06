/**
 * @version v1
 * @summary Checks gameplay assets under /Game/Gameplay/ via UEditorAssetSubsystem to detect missing on-disk backing files or transient object states before packaging.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:AssetRegistry
 *
 * audit-transient-and-unsaved-package-references
 */
/**
 * @begin audit-transient-and-unsaved-package-references
 * @summary Verifies each registered asset in /Game/Gameplay/ exists via UEditorAssetSubsystem::DoesAssetExist and flags any transient or unresolved package entries.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSubsys = UEditorAssetSubsystem::Get();
if (AssetSubsys == nullptr)
{
	Throw("UEditorAssetSubsystem is unavailable for package existence validation.");
}

TArray<FAssetData> GameplayAssets;
AssetRegistry::GetAssetsByPath(n"/Game/Gameplay", GameplayAssets, true);

int32 VerifiedOnDisk = 0;
FJsonArray MissingOrTransient;

for (int32 Index = 0; Index < GameplayAssets.Num(); ++Index)
{
	FAssetData Asset = GameplayAssets[Index];
	FString PkgPath = f"{Asset.PackageName}";
	if (PkgPath.StartsWith("/Temp/") || PkgPath.Contains("/Transient"))
	{
		FJsonObject TransientEntry;
		TransientEntry.SetStringField("packageName", PkgPath);
		TransientEntry.SetStringField("reason", "TransientPackagePath");
		MissingOrTransient.AddObject(TransientEntry);
		continue;
	}

	if (!AssetSubsys.DoesAssetExist(PkgPath))
	{
		FJsonObject MissingEntry;
		MissingEntry.SetStringField("packageName", PkgPath);
		MissingEntry.SetStringField("assetClass", f"{Asset.AssetClassPath.AssetName}");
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
	Warning(f"Package integrity audit found {MissingOrTransient.Num()} transient or missing-on-disk assets under /Game/Gameplay/.");
}
else
{
	Log(f"Verified all {VerifiedOnDisk} assets under /Game/Gameplay/ exist cleanly on disk.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
