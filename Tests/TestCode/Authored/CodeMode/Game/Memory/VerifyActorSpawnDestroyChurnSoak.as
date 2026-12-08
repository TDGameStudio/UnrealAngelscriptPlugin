/**
 * @version v1
 * @summary Execute a runtime spawn and destroy soak cycle to verify actors cleanly detach and leave zero lingering actor count delta.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * verify-actor-spawn-destroy-churn-soak
 */
/**
 * @begin verify-actor-spawn-destroy-churn-soak
 * @summary Spawns and immediately destroys multiple waves of AActor instances, tracking baseline, peak, and post-teardown actor counts for leaks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for actor spawn/destroy soak verification.");
}

TArray<AActor> BaselineActors;
GetAllActorsOfClass(BaselineActors);
int32 BaselineCount = BaselineActors.Num();

int32 WaveCount = 4;
int32 BatchSize = 12;
int32 TotalSpawned = 0;
int32 TotalDestroyed = 0;
int32 PeakActorCount = BaselineCount;

for (int32 Wave = 0; Wave < WaveCount; ++Wave)
{
	TArray<AActor> WaveActors;
	for (int32 Slot = 0; Slot < BatchSize; ++Slot)
	{
		FVector SpawnLoc(float(Wave * 200), float(Slot * 100), 100.0f);
		AActor Spawned = SpawnActor(AActor::StaticClass(), SpawnLoc, FRotator::ZeroRotator);
		if (Spawned != nullptr)
		{
			WaveActors.Add(Spawned);
			TotalSpawned += 1;
		}
	}

	TArray<AActor> MidActors;
	GetAllActorsOfClass(MidActors);
	if (MidActors.Num() > PeakActorCount)
	{
		PeakActorCount = MidActors.Num();
	}

	for (int32 Idx = 0; Idx < WaveActors.Num(); ++Idx)
	{
		AActor ToDestroy = WaveActors[Idx];
		if (ToDestroy != nullptr)
		{
			ToDestroy.DestroyActor();
			TotalDestroyed += 1;
		}
	}
}

TArray<AActor> FinalActors;
GetAllActorsOfClass(FinalActors);
int32 FinalCount = FinalActors.Num();
int32 ResidualDelta = FinalCount - BaselineCount;

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("waves", WaveCount);
Report.SetNumberField("batchSize", BatchSize);
Report.SetNumberField("totalSpawned", TotalSpawned);
Report.SetNumberField("totalDestroyed", TotalDestroyed);
Report.SetNumberField("baselineActorCount", BaselineCount);
Report.SetNumberField("peakActorCount", PeakActorCount);
Report.SetNumberField("finalActorCount", FinalCount);
Report.SetNumberField("residualDelta", ResidualDelta);
Report.SetBoolField("cleanTeardown", ResidualDelta <= 0);

if (ResidualDelta > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Actor churn soak ended with {} residual actors (baseline {}, final {}).", ResidualDelta, BaselineCount, FinalCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Actor churn soak passed: spawned/destroyed {} actors across {} waves with delta {}.", TotalSpawned, WaveCount, ResidualDelta);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
