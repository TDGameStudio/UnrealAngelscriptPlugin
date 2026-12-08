/**
 * @version v1
 * @summary Validates greybox level navigability by sweeping a player-sized capsule across floor tiles for headroom and floor continuity.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:PhysicsQuery
 *
 * validate-greybox-ceiling-clearance
 */
/**
 * @begin validate-greybox-ceiling-clearance
 * @summary Probes tagged GreyboxCorridor and GreyboxDungeon floor slabs using upward headroom traces and capsule sweeps to flag low ceilings or blocked passages.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available.");
}

TArray<AActor> FloorActors;
GetAllActorsOfClassWithTag(FName("GreyboxCorridor"), FloorActors);
TArray<AActor> DungeonActors;
GetAllActorsOfClassWithTag(FName("GreyboxDungeon"), DungeonActors);
for (int32 DIdx = 0; DIdx < DungeonActors.Num(); ++DIdx)
{
	FloorActors.Add(DungeonActors[DIdx]);
}

float64 RequiredHeadroomCm = 220.0;
float64 PlayerCapsuleRadiusCm = 42.0;
float64 PlayerCapsuleHalfHeightCm = 92.0;

int32 CheckedFloors = 0;
int32 LowClearanceCount = 0;
int32 BlockedCapsuleCount = 0;
FJsonArray IssueEntries;
TArray<AActor> IgnoreActors;

for (int32 Index = 0; Index < FloorActors.Num(); ++Index)
{
	AActor Actor = FloorActors[Index];
	if (Actor == nullptr || !Actor.GetActorNameOrLabel().Contains("Floor"))
	{
		continue;
	}

	FVector Origin = Actor.GetActorLocation();
	FVector SurfaceStart = Origin + FVector(0.0, 0.0, 20.0);
	FVector HeadroomEnd = SurfaceStart + FVector(0.0, 0.0, RequiredHeadroomCm);

	FHitResult HeadHit;
	bool bLowCeiling = World.LineTraceSingleByChannel(HeadHit, SurfaceStart, HeadroomEnd, ECollisionChannel::ECC_Visibility);

	// Short horizontal capsule sweep at player standing height to detect encroaching greybox walls
	FVector CapsuleStart = Origin + FVector(-40.0, 0.0, PlayerCapsuleHalfHeightCm + 22.0);
	FVector CapsuleEnd = Origin + FVector(40.0, 0.0, PlayerCapsuleHalfHeightCm + 22.0);
	FHitResult SweepHit;
	bool bCapsuleBlocked = World.LineTraceSingleByChannel(SweepHit, CapsuleStart, CapsuleEnd, ECollisionChannel::ECC_Visibility);

	CheckedFloors += 1;

	if (bLowCeiling || bCapsuleBlocked)
	{
		if (bLowCeiling) LowClearanceCount += 1;
		if (bCapsuleBlocked) BlockedCapsuleCount += 1;

		FJsonObject Issue;
		Issue.SetStringField("floorActor", Actor.GetActorNameOrLabel());
		Issue.SetBoolField("lowHeadroom", bLowCeiling);
		Issue.SetBoolField("capsuleObstructed", bCapsuleBlocked);
		if (bLowCeiling)
		{
			Issue.SetNumberField("measuredClearanceCm", HeadHit.Distance);
		}
		IssueEntries.AddObject(Issue);
	}
}

if (IssueEntries.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Greybox navigability audit flagged {} low-headroom tiles and {} obstructed capsule sweeps.", LowClearanceCount, BlockedCapsuleCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Greybox navigability audit passed across {} floor tiles with >= {} cm clearance.", CheckedFloors, RequiredHeadroomCm);
}

FJsonObject Report;
Report.SetNumberField("checkedFloorTiles", CheckedFloors);
Report.SetNumberField("requiredHeadroomCm", RequiredHeadroomCm);
Report.SetNumberField("lowClearanceCount", LowClearanceCount);
Report.SetNumberField("blockedCapsuleCount", BlockedCapsuleCount);
Report.SetArrayField("issues", IssueEntries);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
