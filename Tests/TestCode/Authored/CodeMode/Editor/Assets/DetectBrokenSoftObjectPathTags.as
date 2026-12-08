/**
 * @version v1
 * @summary Detects broken soft object path references stored in AssetRegistry metadata tags by verifying target existence through UEditorAssetSubsystem.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * detect-broken-soft-object-path-tags
 */
/**
 * @begin detect-broken-soft-object-path-tags
 * @summary Inspects soft package dependencies and SoftObjectPath metadata tags under /Game/Data/ and reports targets where DoesAssetExist returns false.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSubsys = UEditorAssetSubsystem::Get();
if (AssetSubsys == nullptr)
{
	Throw("UEditorAssetSubsystem is unavailable for soft object path validation.");
}

TArray<FAssetData> DataAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Data"), DataAssets, true);

FJsonArray BrokenPaths;
int32 SoftRefsChecked = 0;

for (int32 Index = 0; Index < DataAssets.Num(); ++Index)
{
	FAssetData Asset = DataAssets[Index];
	TArray<FName> SoftDeps;
	IAssetRegistry::GetSoftDependencies(Asset.PackageName, SoftDeps);

	for (int32 DepIdx = 0; DepIdx < SoftDeps.Num(); ++DepIdx)
	{
		FString TargetPath = FString::Format("{}", SoftDeps[DepIdx]);
		if (!TargetPath.StartsWith("/Game/"))
		{
			continue;
		}

		SoftRefsChecked += 1;
		if (!AssetSubsys.DoesAssetExist(TargetPath))
		{
			FJsonObject Broken;
			Broken.SetStringField("sourcePackage", FString::Format("{}", Asset.PackageName));
			Broken.SetStringField("missingSoftTarget", TargetPath);
			BrokenPaths.AddObject(Broken);
		}
	}

	FString IconSoftPath;
	if (IAssetRegistry::GetAssetTagValue(Asset, FName("IconSoftObjectPath"), IconSoftPath) && IconSoftPath.StartsWith("/Game/"))
	{
		SoftRefsChecked += 1;
		if (!AssetSubsys.DoesAssetExist(IconSoftPath))
		{
			FJsonObject BrokenTag;
			BrokenTag.SetStringField("sourcePackage", FString::Format("{}", Asset.PackageName));
			BrokenTag.SetStringField("missingSoftTarget", IconSoftPath);
			BrokenTag.SetStringField("tagSource", "IconSoftObjectPath");
			BrokenPaths.AddObject(BrokenTag);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("dataAssetsScanned", DataAssets.Num());
Report.SetNumberField("softReferencesChecked", SoftRefsChecked);
Report.SetNumberField("brokenSoftPathCount", BrokenPaths.Num());
Report.SetArrayField("brokenPaths", BrokenPaths);

if (BrokenPaths.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} broken soft object path references across {} data assets.", BrokenPaths.Num(), DataAssets.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} soft object paths across {} data assets resolve cleanly.", SoftRefsChecked, DataAssets.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
