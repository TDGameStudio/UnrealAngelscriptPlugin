/**
 * @version v1
 * @summary Computes the full transitive hard and soft package closure for a migration root folder before running MigratePackages.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * compute-transitive-migration-closure-graph
 */
/**
 * @begin compute-transitive-migration-closure-graph
 * @summary Performs iterative breadth-first traversal over 3-arg IAssetRegistry::GetDependencies to enumerate every package required by a migration root.
 * @topic CodeMode
 */
FName MigrationRoot = FName("/Game/Weapons/RiflePack");
TArray<FAssetData> RootAssets;
IAssetRegistry::GetAssetsByPath(MigrationRoot, RootAssets, true);

FAssetRegistryDependencyOptions ClosureOptions;
ClosureOptions.bIncludeHardPackageReferences = true;
ClosureOptions.bIncludeSoftPackageReferences = true;
ClosureOptions.bIncludeSearchableNames = false;
ClosureOptions.bIncludeSoftManagementReferences = false;
ClosureOptions.bIncludeHardManagementReferences = false;

TArray<FName> Queue;
TArray<int32> QueueDepths;
TSet<FName> Visited;
TMap<FString, int32> CountByMountRoot;

for (int32 Idx = 0; Idx < RootAssets.Num(); ++Idx)
{
	FName Pkg = RootAssets[Idx].PackageName;
	if (!Visited.Contains(Pkg))
	{
		Visited.Add(Pkg);
		Queue.Add(Pkg);
		QueueDepths.Add(0);
	}
}

int32 MaxDepth = 0;
int32 TotalEdges = 0;
int32 Cursor = 0;

while (Cursor < Queue.Num())
{
	FName CurrentPkg = Queue[Cursor];
	int32 Depth = QueueDepths[Cursor];
	Cursor += 1;

	if (Depth > MaxDepth)
	{
		MaxDepth = Depth;
	}

	FString PkgStr = FString::Format("{}", CurrentPkg);
	FString MountRoot = "/Other";
	if (PkgStr.StartsWith("/Game/"))
	{
		MountRoot = "/Game";
	}
	else if (PkgStr.StartsWith("/Engine/"))
	{
		MountRoot = "/Engine";
	}
	else if (PkgStr.StartsWith("/"))
	{
		TArray<FString> Segments;
		PkgStr.ParseIntoArray(Segments, "/", true);
		if (Segments.Num() > 0)
		{
			MountRoot = FString::Format("/{}", Segments[0]);
		}
	}

	int32 PrevMountCount = 0;
	CountByMountRoot.Find(MountRoot, PrevMountCount);
	CountByMountRoot.Add(MountRoot, PrevMountCount + 1);

	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(CurrentPkg, ClosureOptions, Deps);
	for (int32 DepIdx = 0; DepIdx < Deps.Num(); ++DepIdx)
	{
		FString DepStr = FString::Format("{}", Deps[DepIdx]);
		if (DepStr.StartsWith("/Script/") || DepStr.StartsWith("/Memory/"))
		{
			continue;
		}
		TotalEdges += 1;
		if (!Visited.Contains(Deps[DepIdx]))
		{
			Visited.Add(Deps[DepIdx]);
			Queue.Add(Deps[DepIdx]);
			QueueDepths.Add(Depth + 1);
		}
	}
}

FJsonObject MountBreakdown;
TArray<FString> MountKeys;
CountByMountRoot.GetKeys(MountKeys);
for (int32 KIdx = 0; KIdx < MountKeys.Num(); ++KIdx)
{
	FString MountName = MountKeys[KIdx];
	int32 PkgCount = 0;
	CountByMountRoot.Find(MountName, PkgCount);
	MountBreakdown.SetNumberField(MountName, PkgCount);
}

FJsonArray SampleClosure;
int32 SampleCap = Queue.Num() < 50 ? Queue.Num() : 50;
for (int32 SampleIdx = 0; SampleIdx < SampleCap; ++SampleIdx)
{
	SampleClosure.AddString(FString::Format("{}", Queue[SampleIdx]));
}

FJsonObject Report;
Report.SetStringField("migrationRoot", FString::Format("{}", MigrationRoot));
Report.SetNumberField("rootAssetCount", RootAssets.Num());
Report.SetNumberField("totalClosurePackages", Queue.Num());
Report.SetNumberField("totalDependencyEdges", TotalEdges);
Report.SetNumberField("maxDependencyDepth", MaxDepth);
Report.SetObjectField("packagesByMountRoot", MountBreakdown);
Report.SetArrayField("sampleClosurePackages", SampleClosure);

UE_LOGFMT(LogAngelscript, Log, "Computed transitive migration closure for {}: {} packages across {} edges (max depth {}).", MigrationRoot, Queue.Num(), TotalEdges, MaxDepth);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
