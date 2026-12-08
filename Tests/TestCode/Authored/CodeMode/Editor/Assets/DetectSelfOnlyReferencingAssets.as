/**
 * @version v1
 * @summary Detect gameplay packages whose only referencers are themselves or developer sandbox packages, exposing dead content islands.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * detect-self-only-referencing-assets
 */
/**
 * @begin detect-self-only-referencing-assets
 * @summary Inspect referencers of /Game/Gameplay packages and flag assets referenced only by themselves or /Game/Developers.
 * @topic CodeMode
 */
TArray<FAssetData> GameplayAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Gameplay"), GameplayAssets, true, true);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;

FJsonArray SelfOnlyPackages;
FJsonArray DevOnlyPackages;

for (int32 Index = 0; Index < GameplayAssets.Num(); ++Index)
{
	FAssetData Asset = GameplayAssets[Index];
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(Asset.PackageName, RefOptions, Referencers);

	int32 ProdExternalRefs = 0;
	int32 DevRefs = 0;
	int32 SelfRefs = 0;

	for (int32 RefIdx = 0; RefIdx < Referencers.Num(); ++RefIdx)
	{
		FName RefPkg = Referencers[RefIdx];
		if (RefPkg == Asset.PackageName)
		{
			SelfRefs += 1;
			continue;
		}

		FString RefStr = FString::Format("{}", RefPkg);
		if (RefStr.StartsWith("/Game/Developers"))
		{
			DevRefs += 1;
		}
		else
		{
			ProdExternalRefs += 1;
		}
	}

	if (ProdExternalRefs == 0 && DevRefs > 0)
	{
		DevOnlyPackages.AddString(FString::Format("{}", Asset.PackageName));
	}
	else if (ProdExternalRefs == 0 && SelfRefs > 0)
	{
		SelfOnlyPackages.AddString(FString::Format("{}", Asset.PackageName));
	}
}

FJsonObject Report;
Report.SetNumberField("scannedGameplayAssets", GameplayAssets.Num());
Report.SetNumberField("selfOnlyCount", SelfOnlyPackages.Num());
Report.SetNumberField("devOnlyReferencedCount", DevOnlyPackages.Num());
Report.SetArrayField("selfOnlyPackages", SelfOnlyPackages);
Report.SetArrayField("devOnlyPackages", DevOnlyPackages);

UE_LOGFMT(LogAngelscript, Log, "Dead-island audit found {} self-only and {} dev-only referenced packages.", SelfOnlyPackages.Num(), DevOnlyPackages.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
