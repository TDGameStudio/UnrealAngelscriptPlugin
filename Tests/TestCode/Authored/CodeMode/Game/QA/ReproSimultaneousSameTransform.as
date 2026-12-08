/**
 * @version v1
 * @summary Spawn multiple actors simultaneously at an identical world transform to verify valid transform initialization and absence of NaN corruption.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BugRepro
 *
 * repro-simultaneous-same-transform
 */
/**
 * @begin repro-simultaneous-same-transform
 * @summary Spawns a cluster of actors at an identical transform, measures resulting transforms for NaN or zero-scale corruption, and cleans up all spawned instances.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for simultaneous identical-transform spawn repro.");
}

const int32 ClusterSize = 10;
FVector SharedLocation(500.0, 500.0, 180.0);
FRotator SharedRotation(0.0, 90.0, 0.0);

TArray<AActor> SpawnedCluster;
int32 NanLocationCount = 0;
int32 ZeroScaleCount = 0;
double MaxDisplacement = 0.0;

for (int32 Idx = 0; Idx < ClusterSize; ++Idx)
{
	AActor Instance = SpawnActor(AStaticMeshActor::StaticClass(), SharedLocation, SharedRotation);
	if (Instance == nullptr)
	{
		continue;
	}

	SpawnedCluster.Add(Instance);
	FVector ActualLoc = Instance.GetActorLocation();
	FVector ActualScale = Instance.GetActorScale3D();

	if (ActualLoc.ContainsNaN())
	{
		NanLocationCount += 1;
	}
	else
	{
		double Dist = ActualLoc.Distance(SharedLocation);
		if (Dist > MaxDisplacement)
		{
			MaxDisplacement = Dist;
		}
	}

	if (ActualScale.IsNearlyZero(0.001))
	{
		ZeroScaleCount += 1;
	}
}

for (int32 Idx = 0; Idx < SpawnedCluster.Num(); ++Idx)
{
	SpawnedCluster[Idx].DestroyActor();
}

bool bPassed = (SpawnedCluster.Num() == ClusterSize) && (NanLocationCount == 0) && (ZeroScaleCount == 0);

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("requestedCount", ClusterSize);
Report.SetNumberField("spawnedCount", SpawnedCluster.Num());
Report.SetNumberField("nanLocationCount", NanLocationCount);
Report.SetNumberField("zeroScaleCount", ZeroScaleCount);
Report.SetNumberField("maxDisplacementCm", MaxDisplacement);
Report.SetBoolField("passed", bPassed);

UE_LOGFMT(LogAngelscript, Log, "Simultaneous identical-transform repro spawned {}/{} actors (NaN={}, zeroScale={}).", SpawnedCluster.Num(), ClusterSize, NanLocationCount, ZeroScaleCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
