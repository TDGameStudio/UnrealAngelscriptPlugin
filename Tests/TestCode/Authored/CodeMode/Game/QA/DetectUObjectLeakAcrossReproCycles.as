/**
 * @version v1
 * @summary Capture MemoryDebug::GetUObjectHistogram before and after a repro spawn/destroy cycle plus GC pass to detect per-class UObject retention leaks.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-u-object-leak-across-repro-cycles
 */
/**
 * @begin detect-u-object-leak-across-repro-cycles
 * @summary Diffs UObject class histograms before and after spawning and destroying temporary repro actors and forcing garbage collection to catch leaks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for UObject leak detection across repro cycles.");
}

TMap<FString, int32> BeforeHistogram;
MemoryDebug::GetUObjectHistogram(BeforeHistogram);

const int32 SpawnCount = 15;
TArray<AActor> TempActors;
for (int32 Idx = 0; Idx < SpawnCount; ++Idx)
{
	AActor Temp = Actor::SpawnActor(AStaticMeshActor::StaticClass(), FVector(double(Idx) * 50.0, 0.0, 300.0), FRotator::ZeroRotator);
	if (Temp != nullptr)
	{
		TempActors.Add(Temp);
	}
}

for (int32 Idx = 0; Idx < TempActors.Num(); ++Idx)
{
	TempActors[Idx].DestroyActor();
}
TempActors.Empty();

GCDebug::ForceCollectGarbage(true);

TMap<FString, int32> AfterHistogram;
MemoryDebug::GetUObjectHistogram(AfterHistogram);

FJsonArray SuspectedLeaks;
int32 LeakClassCount = 0;

for (auto& __Pair : AfterHistogram)
{
	auto ClassName = __Pair.Key;
	auto AfterCount = __Pair.Value;
	int32 BeforeCount = 0;
	BeforeHistogram.Find(ClassName, BeforeCount);
	int32 Delta = AfterCount - BeforeCount;
	if (Delta > 0)
	{
		LeakClassCount += 1;
		FJsonObject LeakObj;
		LeakObj.SetStringField("className", ClassName);
		LeakObj.SetNumberField("beforeCount", BeforeCount);
		LeakObj.SetNumberField("afterCount", AfterCount);
		LeakObj.SetNumberField("delta", Delta);
		SuspectedLeaks.AddObject(LeakObj);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("cycledActors", SpawnCount);
Report.SetNumberField("leakClassCount", LeakClassCount);
Report.SetBoolField("passed", LeakClassCount == 0);
Report.SetArrayField("suspectedLeaks", SuspectedLeaks);

UE_LOGFMT(LogAngelscript, Log, "UObject leak check across {} cycled actors found {} classes with positive retention delta.", SpawnCount, LeakClassCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
