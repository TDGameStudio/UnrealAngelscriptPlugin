/**
 * @version v1
 * @summary Validates capsule fit and floor support at every PlayerStart actor to prevent spawn encroachment or fall-through.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * validate-capsule-fit-at-player-starts
 */
/**
 * @begin validate-capsule-fit-at-player-starts
 * @summary Sweeps a player capsule downward onto each PlayerStart location to detect initial penetration, missing floor, or tight wall encroachment.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for PlayerStart capsule fit audit.");
}

TArray<APlayerStart> Starts;
GetAllActorsOfClass(Starts);

const float32 PlayerRadius = 42.0f;
const float32 PlayerHalfHeight = 96.0f;
FCollisionShape Capsule = FCollisionShape::MakeCapsule(PlayerRadius, PlayerHalfHeight);

int32 ValidStarts = 0;
int32 EncroachedStarts = 0;
int32 FloatingStarts = 0;
FJsonArray Issues;

for (int32 Index = 0; Index < Starts.Num(); ++Index)
{
	APlayerStart StartActor = Starts[Index];
	if (StartActor == nullptr)
	{
		continue;
	}

	FVector SpawnLoc = StartActor.GetActorLocation();
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(StartActor);

	FHitResult FitHit;
	bool bInitialHit = World.SweepSingleByChannel(
		FitHit,
		SpawnLoc,
		SpawnLoc + FVector(0.0, 0.0, 1.0),
		FQuat::Identity,
		ECollisionChannel::ECC_Pawn,
		Capsule,
		Params
	);

	if (bInitialHit && FitHit.GetbStartPenetrating())
	{
		EncroachedStarts += 1;
		FJsonObject Issue;
		Issue.SetStringField("playerStart", StartActor.GetActorNameOrLabel());
		Issue.SetStringField("reason", "StartPenetrating");
		Issue.SetNumberField("penetrationDepth", FitHit.PenetrationDepth);
		Issues.AddObject(Issue);
		continue;
	}

	FHitResult FloorHit;
	bool bFloorFound = World.SweepSingleByChannel(
		FloorHit,
		SpawnLoc,
		SpawnLoc - FVector(0.0, 0.0, 200.0),
		FQuat::Identity,
		ECollisionChannel::ECC_WorldStatic,
		Capsule,
		Params
	);

	if (!bFloorFound || FloorHit.Distance > 40.0)
	{
		FloatingStarts += 1;
		FJsonObject Issue;
		Issue.SetStringField("playerStart", StartActor.GetActorNameOrLabel());
		Issue.SetStringField("reason", bFloorFound ? "HighDropAboveFloor" : "NoFloorWithin200Cm");
		Issue.SetNumberField("dropDistance", bFloorFound ? FloorHit.Distance : -1.0);
		Issues.AddObject(Issue);
		continue;
	}

	ValidStarts += 1;
}

FJsonObject Report;
Report.SetNumberField("playerStartsAudited", Starts.Num());
Report.SetNumberField("validStarts", ValidStarts);
Report.SetNumberField("encroachedStarts", EncroachedStarts);
Report.SetNumberField("floatingStarts", FloatingStarts);
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "PlayerStart capsule fit audit: {} valid, {} encroached, {} floating.", ValidStarts, EncroachedStarts, FloatingStarts);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
