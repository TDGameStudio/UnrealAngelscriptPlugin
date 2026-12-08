/**
 * @version v1
 * @summary Verifies mantleable ledge markers have both a solid vertical face and unobstructed top landing capsule clearance.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * verify-ledge-mantle-clearance-probes
 */
/**
 * @begin verify-ledge-mantle-clearance-probes
 * @summary Runs a two-stage wall trace and top-landing capsule sweep for LedgeMarker actors to validate traversal mantle geometry.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for ledge mantle clearance audit.");
}

TArray<AActor> Ledges;
GetAllActorsOfClassWithTag(FName("LedgeMarker"), Ledges);

const float64 MantleHeight = 140.0;
const float64 ForwardReach = 90.0;
FCollisionShape LandingCapsule = FCollisionShape::MakeCapsule(38.0f, 88.0f);

int32 ValidLedges = 0;
int32 FailedWallTrace = 0;
int32 BlockedLanding = 0;
FJsonArray Failures;

for (int32 Index = 0; Index < Ledges.Num(); ++Index)
{
	AActor Ledge = Ledges[Index];
	if (Ledge == nullptr)
	{
		continue;
	}

	FVector Base = Ledge.GetActorLocation();
	FVector Forward = Ledge.GetActorRotation().Vector().GetSafeNormal();
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Ledge);

	FHitResult WallHit;
	bool bFoundWall = World.LineTraceSingleByChannel(
		WallHit,
		Base + FVector(0.0, 0.0, 60.0) - Forward * 60.0,
		Base + FVector(0.0, 0.0, 60.0) + Forward * ForwardReach,
		ECollisionChannel::ECC_WorldStatic,
		Params
	);

	if (!bFoundWall)
	{
		FailedWallTrace += 1;
		FJsonObject Fail;
		Fail.SetStringField("ledge", Ledge.GetActorNameOrLabel());
		Fail.SetStringField("stage", "WallFaceMissing");
		Failures.AddObject(Fail);
		continue;
	}

	FVector TopStart = WallHit.ImpactPoint + FVector(0.0, 0.0, MantleHeight) + Forward * 45.0;
	FVector TopEnd = TopStart - FVector(0.0, 0.0, 60.0);

	FHitResult LandHit;
	bool bHitTop = World.SweepSingleByChannel(
		LandHit,
		TopStart,
		TopEnd,
		FQuat::Identity,
		ECollisionChannel::ECC_Pawn,
		LandingCapsule,
		Params
	);

	if (bHitTop && LandHit.GetbStartPenetrating())
	{
		BlockedLanding += 1;
		FJsonObject Fail;
		Fail.SetStringField("ledge", Ledge.GetActorNameOrLabel());
		Fail.SetStringField("stage", "TopLandingObstructed");
		Fail.SetStringField("blocker", LandHit.GetActor() != nullptr ? LandHit.GetActor().GetActorNameOrLabel() : "Unknown");
		Failures.AddObject(Fail);
	}
	else
	{
		ValidLedges += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("ledgesAudited", Ledges.Num());
Report.SetNumberField("validLedges", ValidLedges);
Report.SetNumberField("missingWallFace", FailedWallTrace);
Report.SetNumberField("blockedLandings", BlockedLanding);
Report.SetArrayField("failures", Failures);

UE_LOGFMT(LogAngelscript, Log, "Ledge mantle audit: {} valid, {} missing wall, {} blocked landings.", ValidLedges, FailedWallTrace, BlockedLanding);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
