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
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/CoreUObject"), FName("ObjectRedirector")), RedirectorAssets);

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
			FString TargetPath = FString::Format("{}", Imports[ImpIdx].ObjectName);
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

for (auto& __Pair : RedirectorNextPkg)
{
	auto StartPkg = __Pair.Key;
	auto FirstTarget = __Pair.Value;
	TSet<FName> PathVisited;
	PathVisited.Add(StartPkg);

	FJsonArray ChainSteps;
	ChainSteps.AddString(FString::Format("{}", StartPkg));

	FName Current = FirstTarget;
	int32 Depth = 1;
	bool bIsCycle = false;

	while (Depth < 32)
	{
		ChainSteps.AddString(FString::Format("{}", Current));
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
		CycleEntry.SetStringField("startPackage", FString::Format("{}", StartPkg));
		CycleEntry.SetNumberField("cycleLength", Depth);
		CycleEntry.SetArrayField("chain", ChainSteps);
		CyclicChains.AddObject(CycleEntry);
	}
	else if (Depth >= 2)
	{
		FJsonObject ChainEntry;
		ChainEntry.SetStringField("startPackage", FString::Format("{}", StartPkg));
		ChainEntry.SetStringField("resolvedPackage", FString::Format("{}", Current));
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
	UE_LOGFMT(LogAngelscript, Warning, "Redirector chain audit found {} multi-hop chains (max depth {}) and {} cyclic redirectors.", MultiHopChains.Num(), MaxChainDepth, CyclicChains.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} redirectors resolve in a single hop with no cycles.", RedirectorAssets.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
