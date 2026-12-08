/**
 * @version v1
 * @summary Computes transitive dependency closures for two level packages and reports shared resident packages versus map-exclusive dependencies.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * find-shared-dependencies-between-maps
 */
/**
 * @begin find-shared-dependencies-between-maps
 * @summary Compares transitive /Game/ dependency sets of MainMenu and GameplayArena maps using IAssetRegistry::GetDependencies to measure shared memory residency.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

const FName FirstMap = FName("/Game/Maps/MainMenu");
const FName SecondMap = FName("/Game/Maps/GameplayArena");

TSet<FName> FirstClosure;
TArray<FName> QueueA;
QueueA.Add(FirstMap);
FirstClosure.Add(FirstMap);
for (int32 Head = 0; Head < QueueA.Num(); ++Head)
{
	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(QueueA[Head], DepOptions, Deps);
	for (int32 Idx = 0; Idx < Deps.Num(); ++Idx)
	{
		FString DepPath = FString::Format("{}", Deps[Idx]);
		if (DepPath.StartsWith("/Game/") && !FirstClosure.Contains(Deps[Idx]))
		{
			FirstClosure.Add(Deps[Idx]);
			QueueA.Add(Deps[Idx]);
		}
	}
}

TSet<FName> SecondClosure;
TArray<FName> QueueB;
QueueB.Add(SecondMap);
SecondClosure.Add(SecondMap);
for (int32 Head = 0; Head < QueueB.Num(); ++Head)
{
	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(QueueB[Head], DepOptions, Deps);
	for (int32 Idx = 0; Idx < Deps.Num(); ++Idx)
	{
		FString DepPath = FString::Format("{}", Deps[Idx]);
		if (DepPath.StartsWith("/Game/") && !SecondClosure.Contains(Deps[Idx]))
		{
			SecondClosure.Add(Deps[Idx]);
			QueueB.Add(Deps[Idx]);
		}
	}
}

FJsonArray SharedPackages;
int32 ExclusiveFirst = 0;
for (FName Pkg : FirstClosure)
{
	if (SecondClosure.Contains(Pkg))
	{
		SharedPackages.AddString(FString::Format("{}", Pkg));
	}
	else
	{
		ExclusiveFirst += 1;
	}
}

int32 ExclusiveSecond = SecondClosure.Num() - SharedPackages.Num();
int32 UnionCount = ExclusiveFirst + ExclusiveSecond + SharedPackages.Num();
float64 JaccardRatio = UnionCount > 0 ? float64(SharedPackages.Num()) / float64(UnionCount) : 0.0;

FJsonObject Report;
Report.SetStringField("firstMap", FString::Format("{}", FirstMap));
Report.SetStringField("secondMap", FString::Format("{}", SecondMap));
Report.SetNumberField("firstClosureCount", FirstClosure.Num());
Report.SetNumberField("secondClosureCount", SecondClosure.Num());
Report.SetNumberField("sharedCount", SharedPackages.Num());
Report.SetNumberField("exclusiveFirstCount", ExclusiveFirst);
Report.SetNumberField("exclusiveSecondCount", ExclusiveSecond);
Report.SetNumberField("jaccardOverlapRatio", JaccardRatio);
Report.SetArrayField("sharedPackages", SharedPackages);

UE_LOGFMT(LogAngelscript, Log, "Map overlap between {} and {}: {} shared packages (Jaccard {}).", FirstMap, SecondMap, SharedPackages.Num(), JaccardRatio);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
