/**
 * @version v1
 * @summary Teleport the local player pawn across tagged PlaytestPOI waypoints, verify ground clearance and overlap safety, and export a JSON pass/fail report.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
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
APawn LocalPawn = nullptr;
for (int32 Idx = 0; Idx < Controllers.Num(); ++Idx)
{
	if (Controllers[Idx] != nullptr && Controllers[Idx].GetPawn() != nullptr)
	{
		LocalPawn = Controllers[Idx].GetPawn();
		break;
	}
}

if (LocalPawn == nullptr)
{
	Throw("No active player pawn found to execute PlaytestPOI teleport sweep.");
}

FVector SavedLocation = LocalPawn.GetActorLocation();
FRotator SavedRotation = LocalPawn.GetActorRotation();

TArray<AActor> Pois;
GetAllActorsOfClassWithTag(n"PlaytestPOI", Pois);
if (Pois.Num() == 0)
{
	TArray<ATargetPoint> FallbackPoints;
	GetAllActorsOfClass(FallbackPoints);
	for (int32 Idx = 0; Idx < FallbackPoints.Num(); ++Idx)
	{
		if (FallbackPoints[Idx] != nullptr)
		{
			Pois.Add(FallbackPoints[Idx]);
		}
	}
}

FJsonArray Results;
int32 PassedCount = 0;
int32 FailedCount = 0;

for (int32 Idx = 0; Idx < Pois.Num(); ++Idx)
{
	AActor Poi = Pois[Idx];
	if (Poi == nullptr)
	{
		continue;
	}

	FVector TargetLoc = Poi.GetActorLocation();
	FRotator TargetRot = Poi.GetActorRotation();
	bool bTeleported = LocalPawn.SetActorLocationAndRotation(TargetLoc, TargetRot, false, true);

	FHitResult FloorHit;
	FCollisionQueryParams TraceParams;
	TraceParams.AddIgnoredActor(LocalPawn);
	TraceParams.AddIgnoredActor(Poi);

	FVector TraceStart = TargetLoc + FVector(0.0, 0.0, 50.0);
	FVector TraceEnd = TargetLoc - FVector(0.0, 0.0, 400.0);
	bool bHasFloor = System::LineTraceSingleByChannel(FloorHit, TraceStart, TraceEnd, ECollisionChannel::ECC_Visibility, TraceParams);

	TArray<FOverlapResult> Overlaps;
	FCollisionShape ProbeShape = FCollisionShape::MakeSphere(35.0f);
	bool bBlocked = System::OverlapMultiByChannel(Overlaps, TargetLoc + FVector(0.0, 0.0, 60.0), FQuat::Identity, ECollisionChannel::ECC_WorldStatic, ProbeShape, TraceParams);

	bool bPassed = bTeleported && bHasFloor && !bBlocked;
	if (bPassed)
	{
		PassedCount += 1;
	}
	else
	{
		FailedCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("poi", Poi.GetActorNameOrLabel());
	Entry.SetBoolField("teleported", bTeleported);
	Entry.SetBoolField("hasFloor", bHasFloor);
	Entry.SetBoolField("staticOverlapBlocked", bBlocked);
	Entry.SetNumberField("floorDistance", bHasFloor ? FloorHit.Distance : -1.0);
	Entry.SetBoolField("passed", bPassed);
	Results.AddObject(Entry);
}

LocalPawn.SetActorLocationAndRotation(SavedLocation, SavedRotation, false, true);

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("pawn", LocalPawn.GetActorNameOrLabel());
Report.SetNumberField("poiCount", Pois.Num());
Report.SetNumberField("passedCount", PassedCount);
Report.SetNumberField("failedCount", FailedCount);
Report.SetBoolField("allPassed", FailedCount == 0);
Report.SetArrayField("waypoints", Results);

FString ReportPath = FPaths::ProjectSavedDir() + "QAReports/PlaytestPoiTeleportSweep.json";
FString ReportJson = Report.SaveToString(false);
bool bSaved = FFileHelper::SaveStringToFile(ReportJson, ReportPath);
Report.SetBoolField("reportSaved", bSaved);
Report.SetStringField("reportPath", ReportPath);

Log(f"PlaytestPOI teleport sweep checked {Pois.Num()} waypoints ({PassedCount} passed, {FailedCount} failed).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
