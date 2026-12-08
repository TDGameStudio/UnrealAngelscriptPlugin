/**
 * @version v1
 * @summary Fire directional ballistic trace bursts from QA_Muzzle markers toward target ranges to validate hit registration and burst-cleanup metrics.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SoakStress
 *
 * run-projectile-burst-pooling-soak
 */
/**
 * @begin run-projectile-burst-pooling-soak
 * @summary Emits spread bursts of ballistic line traces and transient projectile markers from QA_Muzzle actors, recording hit ratio and teardown counts.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for projectile burst pooling soak.");
}

TArray<AActor> Muzzles;
GetAllActorsOfClassWithTag(FName("QA_Muzzle"), Muzzles);
if (Muzzles.Num() == 0)
{
	TArray<APlayerStart> Starts;
	GetAllActorsOfClass(Starts);
	for (int32 Idx = 0; Idx < Starts.Num() && Idx < 2; ++Idx)
	{
		if (Starts[Idx] != nullptr)
		{
			Muzzles.Add(Starts[Idx]);
		}
	}
}

const int32 ShotsPerBurst = 12;
const double MaxRangeCm = 3000.0;
int32 TotalShots = 0;
int32 TotalHits = 0;
int32 SpawnedMarkers = 0;
FJsonArray BurstLogs;

for (int32 MuzzleIdx = 0; MuzzleIdx < Muzzles.Num(); ++MuzzleIdx)
{
	AActor Muzzle = Muzzles[MuzzleIdx];
	if (Muzzle == nullptr)
	{
		continue;
	}

	FVector Origin = Muzzle.GetActorLocation() + FVector(0.0, 0.0, 50.0);
	FVector Forward = Muzzle.GetActorRotation().Vector();
	FVector Right = FVector(0.0, 1.0, 0.0);

	TArray<AActor> TempMarkers;
	int32 BurstHits = 0;

	for (int32 Shot = 0; Shot < ShotsPerBurst; ++Shot)
	{
		double SpreadOffset = (double(Shot) - double(ShotsPerBurst) * 0.5) * 0.04;
		FVector Dir = (Forward + Right * SpreadOffset).GetSafeNormal();
		FVector End = Origin + Dir * MaxRangeCm;

		FHitResult Hit;
		bool bHit = World.LineTraceSingleByChannel(Hit, Origin, End, ECollisionChannel::ECC_Visibility);
		TotalShots += 1;

		if (bHit)
		{
			BurstHits += 1;
			TotalHits += 1;
			AActor Marker = SpawnActor(ATargetPoint::StaticClass(), Hit.ImpactPoint, FRotator::ZeroRotator);
			if (Marker != nullptr)
			{
				TempMarkers.Add(Marker);
				SpawnedMarkers += 1;
			}
		}
	}

	for (int32 Idx = 0; Idx < TempMarkers.Num(); ++Idx)
	{
		TempMarkers[Idx].DestroyActor();
	}

	FJsonObject BurstObj;
	BurstObj.SetStringField("muzzle", Muzzle.GetActorNameOrLabel());
	BurstObj.SetNumberField("shots", ShotsPerBurst);
	BurstObj.SetNumberField("hits", BurstHits);
	BurstLogs.AddObject(BurstObj);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("muzzleCount", Muzzles.Num());
Report.SetNumberField("totalShots", TotalShots);
Report.SetNumberField("totalHits", TotalHits);
Report.SetNumberField("spawnedAndCleanedMarkers", SpawnedMarkers);
Report.SetArrayField("bursts", BurstLogs);

UE_LOGFMT(LogAngelscript, Log, "Projectile burst soak fired {} shots with {} hits across {} muzzles.", TotalShots, TotalHits, Muzzles.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
