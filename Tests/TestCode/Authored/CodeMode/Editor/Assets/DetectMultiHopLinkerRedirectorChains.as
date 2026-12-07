/**
 * @version v1
 * @summary Detects multi-hop and circular UObjectRedirector chains via FPackageReader and FLinkerLoad metadata to eliminate cascading package load stalls.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PackageReader
 *
 * detect-multi-hop-linker-redirector-chains
 */
/**
 * @begin detect-multi-hop-linker-redirector-chains
 * @summary Walks UObjectRedirector destination imports across /Game/ packages without full asset loads to identify redirector chains of depth 2 or greater and cycles.
 * @topic CodeMode
 */
TArray<FAssetData> RedirectorAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/CoreUObject", n"ObjectRedirector"), RedirectorAssets);

TMap<FName, FName> RedirectorNextPkg;
for (int32 Index = 0; Index < RedirectorAssets.Num(); ++Index)
{
	FName SourcePkg = RedirectorAssets[Index].PackageName;
	FPackageReader Reader;
	if (!Reader.OpenPackageFile(SourcePkg))
	{
		continue;
	}

	TArray<FObjectImport> Imports;
	Reader.GetImportMap(Imports);
	for (int32 ImpIdx = 0; ImpIdx < Imports.Num(); ++ImpIdx)
	{
		if (Imports[ImpIdx].OuterIndex.IsNull())
		{
			FString TargetPath = f"{Imports[ImpIdx].ObjectName}";
			if (TargetPath.StartsWith("/Game/") && Imports[ImpIdx].ObjectName != SourcePkg)
			{
				RedirectorNextPkg.Add(SourcePkg, Imports[ImpIdx].ObjectName);
				break;
			}
		}
	}
}

FJsonArray MultiHopChains;
FJsonArray CyclicChains;
int32 MaxChainDepth = 0;

for (auto StartPkg, auto FirstTarget : RedirectorNextPkg)
{
	TSet<FName> PathVisited;
	PathVisited.Add(StartPkg);

	FJsonArray ChainSteps;
	ChainSteps.AddString(f"{StartPkg}");

	FName Current = FirstTarget;
	int32 Depth = 1;
	bool bIsCycle = false;

	while (Depth < 32)
	{
		ChainSteps.AddString(f"{Current}");
		if (PathVisited.Contains(Current))
		{
			bIsCycle = true;
			break;
		}
		PathVisited.Add(Current);

		FName NextTarget;
		if (!RedirectorNextPkg.Find(Current, NextTarget))
		{
			break;
		}
		Current = NextTarget;
		Depth += 1;
	}

	if (Depth > MaxChainDepth)
	{
		MaxChainDepth = Depth;
	}

	if (bIsCycle)
	{
		FJsonObject CycleEntry;
		CycleEntry.SetStringField("startPackage", f"{StartPkg}");
		CycleEntry.SetNumberField("cycleLength", Depth);
		CycleEntry.SetArrayField("chain", ChainSteps);
		CyclicChains.AddObject(CycleEntry);
	}
	else if (Depth >= 2)
	{
		FJsonObject ChainEntry;
		ChainEntry.SetStringField("startPackage", f"{StartPkg}");
		ChainEntry.SetStringField("resolvedPackage", f"{Current}");
		ChainEntry.SetNumberField("hopCount", Depth);
		ChainEntry.SetArrayField("chain", ChainSteps);
		MultiHopChains.AddObject(ChainEntry);
	}
}

FJsonObject Report;
Report.SetNumberField("totalRedirectors", RedirectorAssets.Num());
Report.SetNumberField("mappedRedirectors", RedirectorNextPkg.Num());
Report.SetNumberField("maxChainDepth", MaxChainDepth);
Report.SetNumberField("multiHopChainCount", MultiHopChains.Num());
Report.SetNumberField("cyclicChainCount", CyclicChains.Num());
Report.SetArrayField("multiHopChains", MultiHopChains);
Report.SetArrayField("cyclicChains", CyclicChains);

if (CyclicChains.Num() > 0 || MultiHopChains.Num() > 0)
{
	Warning(f"Redirector chain audit found {MultiHopChains.Num()} multi-hop chains (max depth {MaxChainDepth}) and {CyclicChains.Num()} cyclic redirectors.");
}
else
{
	Log(f"All {RedirectorAssets.Num()} redirectors resolve in a single hop with no cycles.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
