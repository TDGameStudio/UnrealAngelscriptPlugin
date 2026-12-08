/**
 * @version v1
 * @summary Detect production assets outside /Game/Developers that reference packages inside /Game/Developers, preventing sandbox leakage into builds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-developers-folder-leakage-references
 */
/**
 * @begin check-developers-folder-leakage-references
 * @summary Inspect referencers of all packages under /Game/Developers and flag any non-developer package depending on them.
 * @topic CodeMode
 */
TArray<FAssetData> DevAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Developers"), DevAssets, true, true);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;

FJsonArray LeakageLinks;
int32 CleanDevAssets = 0;

for (int32 Index = 0; Index < DevAssets.Num(); ++Index)
{
	FAssetData DevAsset = DevAssets[Index];
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(DevAsset.PackageName, RefOptions, Referencers);

	bool bHasLeak = false;
	for (int32 RefIdx = 0; RefIdx < Referencers.Num(); ++RefIdx)
	{
		FString RefStr = FString::Format("{}", Referencers[RefIdx]);
		if (RefStr.StartsWith("/Game/") && !RefStr.StartsWith("/Game/Developers"))
		{
			bHasLeak = true;
			FJsonObject Leak;
			Leak.SetStringField("productionPackage", RefStr);
			Leak.SetStringField("developerAsset", FString::Format("{}", DevAsset.PackageName));
			LeakageLinks.AddObject(Leak);
			UE_LOGFMT(LogAngelscript, Warning, "Production package {} references developer asset {}.", RefStr, DevAsset.PackageName);
		}
	}

	if (!bHasLeak)
	{
		CleanDevAssets += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("scannedDeveloperAssets", DevAssets.Num());
Report.SetNumberField("cleanDeveloperAssets", CleanDevAssets);
Report.SetNumberField("leakageLinkCount", LeakageLinks.Num());
Report.SetArrayField("leakageLinks", LeakageLinks);

UE_LOGFMT(LogAngelscript, Log, "Developer leakage audit scanned {} sandbox assets and found {} production leaks.", DevAssets.Num(), LeakageLinks.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
