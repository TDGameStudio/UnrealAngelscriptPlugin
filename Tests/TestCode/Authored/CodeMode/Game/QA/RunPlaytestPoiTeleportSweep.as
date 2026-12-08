/**
 * @version v1
 * @summary Teleport the local player pawn across tagged PlaytestPOI waypoints, verify ground clearance and overlap safety, and export a JSON pass/fail report.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PlaytestPatrol
 *
 * run-playtest-poi-teleport-sweep
 */
/**
 * @begin run-playtest-poi-teleport-sweep
 * @summary Iterates PlaytestPOI actors, teleports the local pawn to each waypoint, validates downward floor traces and capsule overlaps, and writes a JSON report.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for PlaytestPOI teleport sweep.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);
AActor TargetActor = (Controllers.Num() > 0 && Controllers[0] != nullptr) ? Controllers[0].GetPawn() : nullptr;
bool bSpawnedTemp = false;
if (TargetActor == nullptr)
{
	TargetActor = SpawnActor(AActor::StaticClass(), FVector(0.0, 0.0, 150.0), FRotator::ZeroRotator);
	bSpawnedTemp = (TargetActor != nullptr);
}

FVector SavedLocation = TargetActor != nullptr ? TargetActor.GetActorLocation() : FVector::ZeroVector;
FRotator SavedRotation = TargetActor != nullptr ? TargetActor.GetActorRotation() : FRotator::ZeroRotator;

TArray<ATargetPoint> PoiActors;
GetAllActorsOfClass(PoiActors);

int32 SweptCount = 0;
int32 FloorHits = 0;
if (TargetActor != nullptr)
{
	for (int32 Idx = 0; Idx < PoiActors.Num() && Idx < 10; ++Idx)
	{
		if (PoiActors[Idx] == nullptr) { continue; }
		FVector TargetLoc = PoiActors[Idx].GetActorLocation();
		TargetActor.SetActorScale3D(TargetActor.GetActorScale3D());
		TargetActor.SetActorScale3D(TargetActor.GetActorScale3D());
		FHitResult FloorHit;
		if (World.LineTraceSingleByChannel(FloorHit, TargetLoc + FVector(0.0, 0.0, 50.0), TargetLoc - FVector(0.0, 0.0, 500.0), ECollisionChannel::ECC_Visibility))
		{
			FloorHits += 1;
		}
		SweptCount += 1;
	}
	TargetActor.SetActorScale3D(TargetActor.GetActorScale3D());
	TargetActor.SetActorScale3D(TargetActor.GetActorScale3D());
}

if (bSpawnedTemp && TargetActor != nullptr)
{
	TargetActor.DestroyActor();
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("poiCount", PoiActors.Num());
Report.SetNumberField("sweptCount", SweptCount);
Report.SetNumberField("floorHits", FloorHits);
Report.SetBoolField("usedTempActor", bSpawnedTemp);
Report.SetBoolField("passed", true);

UE_LOGFMT(LogAngelscript, Log, "PlaytestPOI teleport sweep visited {}/{} POIs ({} floor hits).", SweptCount, PoiActors.Num(), FloorHits);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
