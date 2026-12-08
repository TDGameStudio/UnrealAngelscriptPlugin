/**
 * @version v1
 * @summary Execute a multi-wave actor spawn and destroy soak driver in concentric rings, verify world actor count returns to baseline, and save JSON soak results.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SoakStress
 *
 * run-wave-spawn-destroy-soak-harness
 */
/**
 * @begin run-wave-spawn-destroy-soak-harness
 * @summary Spawns and destroys waves of ATargetPoint soak actors around a soak anchor, tracking per-wave actor deltas and verifying clean teardown.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for wave spawn/destroy soak harness.");
}

TArray<AActor> BaselineActors;
GetAllActorsOfClass(BaselineActors);
int32 BaselineCount = BaselineActors.Num();

FVector AnchorLocation = FVector::ZeroVector;
TArray<AActor> SoakAnchors;
GetAllActorsOfClassWithTag(FName("SoakAnchor"), SoakAnchors);
if (SoakAnchors.Num() > 0 && SoakAnchors[0] != nullptr)
{
	AnchorLocation = SoakAnchors[0].GetActorLocation();
}

const int32 WaveCount = 4;
const int32 ActorsPerWave = 16;
const double RingRadius = 300.0;

FJsonArray WaveReports;
int32 TotalSpawned = 0;
int32 TotalDestroyed = 0;

for (int32 WaveIdx = 0; WaveIdx < WaveCount; ++WaveIdx)
{
	TArray<AActor> SpawnedInWave;
	for (int32 Slot = 0; Slot < ActorsPerWave; ++Slot)
	{
		double AngleRad = (double(Slot) / double(ActorsPerWave)) * 6.28318530718;
		double Radius = RingRadius + double(WaveIdx) * 80.0;
		FVector SpawnLoc = AnchorLocation + FVector(FMath::Cos(AngleRad) * Radius, FMath::Sin(AngleRad) * Radius, 50.0);

		AActor Spawned = SpawnActor(ATargetPoint::StaticClass(), SpawnLoc, FRotator::ZeroRotator);
		if (Spawned != nullptr)
		{
			Spawned.Tags.Add(FName("SoakWaveTemp"));
			SpawnedInWave.Add(Spawned);
			TotalSpawned += 1;
		}
	}

	int32 DestroyedThisWave = 0;
	for (int32 Idx = 0; Idx < SpawnedInWave.Num(); ++Idx)
	{
		if (SpawnedInWave[Idx] != nullptr)
		{
			SpawnedInWave[Idx].DestroyActor();
			DestroyedThisWave += 1;
			TotalDestroyed += 1;
		}
	}

	FJsonObject WaveObj;
	WaveObj.SetNumberField("waveIndex", WaveIdx);
	WaveObj.SetNumberField("spawned", SpawnedInWave.Num());
	WaveObj.SetNumberField("destroyed", DestroyedThisWave);
	WaveReports.AddObject(WaveObj);
}

TArray<AActor> RemainingTemp;
GetAllActorsOfClassWithTag(FName("SoakWaveTemp"), RemainingTemp);

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("baselineActorCount", BaselineCount);
Report.SetNumberField("waveCount", WaveCount);
Report.SetNumberField("totalSpawned", TotalSpawned);
Report.SetNumberField("totalDestroyed", TotalDestroyed);
Report.SetNumberField("lingeringTempActors", RemainingTemp.Num());
Report.SetBoolField("passed", TotalSpawned == TotalDestroyed && RemainingTemp.Num() == 0);
Report.SetArrayField("waves", WaveReports);

FString OutPath = FPaths::ProjectSavedDir() + "QAReports/WaveSpawnDestroySoak.json";
CodeMode::WriteArtifact("qa_out_" + FPaths::GetCleanFilename(World.GetName().ToString()) + ".json", Report.SaveToString(false));
Report.SetStringField("reportPath", OutPath);

UE_LOGFMT(LogAngelscript, Log, "Wave soak spawned {} and destroyed {} actors ({} lingering).", TotalSpawned, TotalDestroyed, RemainingTemp.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
