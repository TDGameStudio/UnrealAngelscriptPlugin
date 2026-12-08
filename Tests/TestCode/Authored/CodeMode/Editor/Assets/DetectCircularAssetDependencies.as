/**
 * @version v1
 * @summary Detects circular dependency cycles among project packages under /Game/ using iterative three-color depth-first search.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * detect-circular-asset-dependencies
 */
/**
 * @begin detect-circular-asset-dependencies
 * @summary Walks /Game/ package dependencies via IAssetRegistry::GetDependencies and records back-edges representing circular dependency cycles.
 * @topic CodeMode
 */
TArray<FAssetData> ProjectAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), ProjectAssets, true);

TSet<FName> UniquePackages;
for (int32 Index = 0; Index < ProjectAssets.Num(); ++Index)
{
	UniquePackages.Add(ProjectAssets[Index].PackageName);
}

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

// Color state: 0 = unvisited, 1 = on active recursion stack, 2 = fully explored.
TMap<FName, int32> VisitState;
FJsonArray CycleEdges;
int32 CycleCount = 0;
const int32 MaxReportedCycles = 50;

for (FName StartPkg : UniquePackages)
{
	int32 ExistingState = 0;
	if (VisitState.Find(StartPkg, ExistingState) && ExistingState != 0)
	{
		continue;
	}

	TArray<FName> StackPkg;
	TArray<int32> StackDepCursor;
	TArray<int32> StackDepStart;
	TArray<int32> StackDepEnd;
	TArray<FName> FlatDeps;

	TArray<FName> StartDeps;
	IAssetRegistry::GetDependencies(StartPkg, DepOptions, StartDeps);

	int32 StartOffset = FlatDeps.Num();
	for (int32 DepIdx = 0; DepIdx < StartDeps.Num(); ++DepIdx)
	{
		FlatDeps.Add(StartDeps[DepIdx]);
	}

	StackPkg.Add(StartPkg);
	StackDepStart.Add(StartOffset);
	StackDepCursor.Add(StartOffset);
	StackDepEnd.Add(FlatDeps.Num());
	VisitState.Add(StartPkg, 1);

	while (StackPkg.Num() > 0)
	{
		int32 TopIdx = StackPkg.Num() - 1;
		FName CurrentPkg = StackPkg[TopIdx];
		int32 ChildCursor = StackDepCursor[TopIdx];
		int32 ChildEnd = StackDepEnd[TopIdx];

		if (ChildCursor >= ChildEnd)
		{
			VisitState[CurrentPkg] = 2;
			int32 PopStart = StackDepStart[TopIdx];
			while (FlatDeps.Num() > PopStart)
			{
				FlatDeps.RemoveAt(FlatDeps.Num() - 1);
			}
			StackPkg.RemoveAt(TopIdx);
			StackDepStart.RemoveAt(TopIdx);
			StackDepCursor.RemoveAt(TopIdx);
			StackDepEnd.RemoveAt(TopIdx);
			continue;
		}

		FName NextPkg = FlatDeps[ChildCursor];
		StackDepCursor[TopIdx] = ChildCursor + 1;

		if (NextPkg == CurrentPkg || !UniquePackages.Contains(NextPkg))
		{
			continue;
		}

		int32 NextState = 0;
		VisitState.Find(NextPkg, NextState);

		if (NextState == 1)
		{
			CycleCount += 1;
			if (CycleEdges.Num() < MaxReportedCycles)
			{
				FJsonObject EdgeObj;
				EdgeObj.SetStringField("fromPackage", FString::Format("{}", CurrentPkg));
				EdgeObj.SetStringField("toPackage", FString::Format("{}", NextPkg));
				EdgeObj.SetNumberField("stackDepth", StackPkg.Num());
				CycleEdges.AddObject(EdgeObj);
			}
		}
		else if (NextState == 0)
		{
			TArray<FName> NextDeps;
			IAssetRegistry::GetDependencies(NextPkg, DepOptions, NextDeps);
			int32 NextOffset = FlatDeps.Num();
			for (int32 DepIdx = 0; DepIdx < NextDeps.Num(); ++DepIdx)
			{
				FlatDeps.Add(NextDeps[DepIdx]);
			}
			VisitState.Add(NextPkg, 1);
			StackPkg.Add(NextPkg);
			StackDepStart.Add(NextOffset);
			StackDepCursor.Add(NextOffset);
			StackDepEnd.Add(FlatDeps.Num());
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPackages", UniquePackages.Num());
Report.SetNumberField("cycleEdgeCount", CycleCount);
Report.SetArrayField("cycleEdges", CycleEdges);

if (CycleCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} circular dependency back-edges across {} packages.", CycleCount, UniquePackages.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No circular asset dependencies detected across {} packages.", UniquePackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
