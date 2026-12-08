/**
 * @version v1
 * @summary Audits Blueprint MacroLibraries for heavy cross-domain asset dependencies that bloat every consumer Blueprint cook graph.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-macro-library-cross-package-coupling
 */
/**
 * @begin check-macro-library-cross-package-coupling
 * @summary Inspects hard dependencies and referencers of Blueprint MacroLibraries to identify libraries pulling heavy UI or character assets into consumers.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = false;

int32 LibrariesAudited = 0;
int32 BloatedLibraries = 0;
FJsonArray CouplingReport;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (!Asset.AssetClassPath.ToString().EndsWith(".Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (!Asset.AssetName.ToString().Contains("Macro"))
	{
		continue;
	}

	LibrariesAudited += 1;

	TArray<FName> HardDeps;
	IAssetRegistry::GetDependencies(Asset.PackageName, DepOptions, HardDeps);

	TArray<FName> Consumers;
	IAssetRegistry::GetReferencers(Asset.PackageName, DepOptions, Consumers);

	FJsonArray HeavyDeps;
	for (int32 DIdx = 0; DIdx < HardDeps.Num(); ++DIdx)
	{
		FString DepStr = HardDeps[DIdx].ToString();
		if (DepStr.StartsWith("/Game/UI/") || DepStr.StartsWith("/Game/Characters/") || DepStr.StartsWith("/Game/VFX/"))
		{
			HeavyDeps.AddString(DepStr);
		}
	}

	if (HeavyDeps.Num() > 0)
	{
		BloatedLibraries += 1;
		FJsonObject Item;
		Item.SetStringField("macroLibrary", Asset.PackageName.ToString());
		Item.SetNumberField("consumerCount", Consumers.Num());
		Item.SetNumberField("heavyDependencyCount", HeavyDeps.Num());
		Item.SetArrayField("heavyDependencies", HeavyDeps);
		CouplingReport.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("librariesAudited", LibrariesAudited);
Report.SetNumberField("bloatedLibraries", BloatedLibraries);
Report.SetArrayField("couplingReport", CouplingReport);

if (BloatedLibraries > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} of {} MacroLibraries pulling heavy UI/Character/VFX dependencies into consumers.", BloatedLibraries, LibrariesAudited);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} MacroLibraries have clean, lightweight dependency graphs.", LibrariesAudited);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
