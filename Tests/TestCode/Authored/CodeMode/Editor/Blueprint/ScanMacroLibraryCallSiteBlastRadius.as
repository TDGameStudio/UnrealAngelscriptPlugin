/**
 * @version v1
 * @summary Computes direct and transitive Blueprint consumer blast radius for every Blueprint MacroLibrary using AssetRegistry referencers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * scan-macro-library-call-site-blast-radius
 */
/**
 * @begin scan-macro-library-call-site-blast-radius
 * @summary Uses AssetRegistry GetReferencers recursively to rank Blueprint MacroLibraries by how many downstream Blueprints depend on them.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = false;

int32 MacroLibraryCount = 0;
int32 HighImpactLibraries = 0;
FJsonArray ImpactTable;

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

	MacroLibraryCount += 1;

	TArray<FName> DirectRefs;
	IAssetRegistry::GetReferencers(Asset.PackageName, RefOptions, DirectRefs);

	TSet<FName> TransitiveRefs;
	TArray<FName> Queue;
	for (int32 DIdx = 0; DIdx < DirectRefs.Num(); ++DIdx)
	{
		if (!TransitiveRefs.Contains(DirectRefs[DIdx]))
		{
			TransitiveRefs.Add(DirectRefs[DIdx]);
			Queue.Add(DirectRefs[DIdx]);
		}
	}

	int32 Cursor = 0;
	while (Cursor < Queue.Num() && TransitiveRefs.Num() < 500)
	{
		FName CurrentPkg = Queue[Cursor];
		Cursor += 1;

		TArray<FName> NextRefs;
		IAssetRegistry::GetReferencers(CurrentPkg, RefOptions, NextRefs);
		for (int32 NIdx = 0; NIdx < NextRefs.Num(); ++NIdx)
		{
			if (!TransitiveRefs.Contains(NextRefs[NIdx]))
			{
				TransitiveRefs.Add(NextRefs[NIdx]);
				Queue.Add(NextRefs[NIdx]);
			}
		}
	}

	if (DirectRefs.Num() >= 10)
	{
		HighImpactLibraries += 1;
	}

	FJsonObject Row;
	Row.SetStringField("macroLibrary", Asset.PackageName.ToString());
	Row.SetNumberField("directConsumers", DirectRefs.Num());
	Row.SetNumberField("transitiveConsumers", TransitiveRefs.Num());
	Row.SetBoolField("highPriorityForBFLMigration", DirectRefs.Num() >= 10);
	ImpactTable.AddObject(Row);
}

FJsonObject Report;
Report.SetNumberField("macroLibraryCount", MacroLibraryCount);
Report.SetNumberField("highImpactLibraries", HighImpactLibraries);
Report.SetArrayField("impactTable", ImpactTable);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} Blueprint MacroLibraries; {} have 10+ direct consumers and are top candidates for BFL migration.", MacroLibraryCount, HighImpactLibraries);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
