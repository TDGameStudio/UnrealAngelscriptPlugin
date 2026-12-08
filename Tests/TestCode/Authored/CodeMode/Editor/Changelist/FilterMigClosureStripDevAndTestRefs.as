/**
 * @version v1
 * @summary Partitions a migration dependency closure into clean exportable packages versus Developer, Test, and Temp references to strip before export.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * filter-mig-closure-strip-dev-and-test-refs
 */
/**
 * @begin filter-mig-closure-strip-dev-and-test-refs
 * @summary Separates clean production packages from /Game/Developers/, /Game/Tests/, and /Game/Temp/ contamination in a migration closure.
 * @topic CodeMode
 */
FName MigrationRoot = FName("/Game/Props/SciFiCratePack");
TArray<FAssetData> RootAssets;
IAssetRegistry::GetAssetsByPath(MigrationRoot, RootAssets, true);

FAssetRegistryDependencyOptions AllOpts;
AllOpts.bIncludeHardPackageReferences = true;
AllOpts.bIncludeSoftPackageReferences = true;
AllOpts.bIncludeSearchableNames = false;
AllOpts.bIncludeSoftManagementReferences = false;
AllOpts.bIncludeHardManagementReferences = false;

TArray<FName> Queue;
TSet<FName> Visited;
for (int32 Idx = 0; Idx < RootAssets.Num(); ++Idx)
{
	if (!Visited.Contains(RootAssets[Idx].PackageName))
	{
		Visited.Add(RootAssets[Idx].PackageName);
		Queue.Add(RootAssets[Idx].PackageName);
	}
}

FJsonArray StrippedPackages;
FJsonArray ExportablePackages;
TArray<FString> ContaminationEdgesSrc;
TArray<FString> ContaminationEdgesDst;

int32 Cursor = 0;
while (Cursor < Queue.Num())
{
	FName Current = Queue[Cursor];
	Cursor += 1;
	FString CurrentStr = FString::Format("{}", Current);

	bool bIsExcluded = CurrentStr.StartsWith("/Game/Developers/")
		|| CurrentStr.StartsWith("/Game/Tests/")
		|| CurrentStr.StartsWith("/Game/Temp/")
		|| CurrentStr.StartsWith("/Game/QA/");

	if (bIsExcluded)
	{
		StrippedPackages.AddString(CurrentStr);
		continue;
	}

	ExportablePackages.AddString(CurrentStr);

	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(Current, AllOpts, Deps);
	for (int32 DepIdx = 0; DepIdx < Deps.Num(); ++DepIdx)
	{
		FString DepStr = FString::Format("{}", Deps[DepIdx]);
		if (!DepStr.StartsWith("/Game/"))
		{
			continue;
		}

		bool bDepExcluded = DepStr.StartsWith("/Game/Developers/")
			|| DepStr.StartsWith("/Game/Tests/")
			|| DepStr.StartsWith("/Game/Temp/")
			|| DepStr.StartsWith("/Game/QA/");

		if (bDepExcluded)
		{
			ContaminationEdgesSrc.Add(CurrentStr);
			ContaminationEdgesDst.Add(DepStr);
		}

		if (!Visited.Contains(Deps[DepIdx]))
		{
			Visited.Add(Deps[DepIdx]);
			Queue.Add(Deps[DepIdx]);
		}
	}
}

FJsonArray ContaminationLinks;
for (int32 EdgeIdx = 0; EdgeIdx < ContaminationEdgesSrc.Num(); ++EdgeIdx)
{
	FJsonObject Edge;
	Edge.SetStringField("cleanSource", ContaminationEdgesSrc[EdgeIdx]);
	Edge.SetStringField("excludedTarget", ContaminationEdgesDst[EdgeIdx]);
	ContaminationLinks.AddObject(Edge);
}

FJsonObject Report;
Report.SetStringField("migrationRoot", FString::Format("{}", MigrationRoot));
Report.SetNumberField("exportablePackageCount", ExportablePackages.Num());
Report.SetNumberField("strippedPackageCount", StrippedPackages.Num());
Report.SetNumberField("contaminationEdgeCount", ContaminationLinks.Num());
Report.SetArrayField("strippedPackages", StrippedPackages);
Report.SetArrayField("contaminationLinks", ContaminationLinks);

if (StrippedPackages.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Stripped {} Developer/Test/Temp packages across {} contamination links prior to migration.", StrippedPackages.Num(), ContaminationLinks.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Migration closure is clean: {} exportable packages with zero Dev/Test references.", ExportablePackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
