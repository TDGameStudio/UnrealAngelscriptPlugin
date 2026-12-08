/**
 * @version v1
 * @summary Audits level actors for NaN, infinite, or extreme world-space coordinates outside playable bounds and below kill-Z.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-extreme-world-coordinates
 */
/**
 * @begin check-extreme-world-coordinates
 * @summary Validates every actor world position for non-finite values, distance-from-origin precision drift, and deep negative Z coordinates.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for coordinate outlier audit.");
}

const float64 MaxPlayableRadius = 500000.0;
const float64 KillZFloor = -50000.0;

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 NonFiniteCount = 0;
int32 FarOriginCount = 0;
int32 BelowKillZCount = 0;
float64 MaxObservedDistance = 0.0;
FJsonArray Outliers;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Actor = Actors[Idx];
	if (Actor == nullptr || Actor.GetRootComponent() == nullptr)
	{
		continue;
	}

	FVector Loc = Actor.GetActorLocation();
	bool bHasNonFinite = !FMath::IsFinite(Loc.X) || !FMath::IsFinite(Loc.Y) || !FMath::IsFinite(Loc.Z);
	if (bHasNonFinite)
	{
		NonFiniteCount += 1;
		FJsonObject BadItem;
		BadItem.SetStringField("actor", Actor.GetActorNameOrLabel());
		BadItem.SetStringField("reason", "non-finite-coordinate");
		Outliers.AddObject(BadItem);
		continue;
	}

	float64 DistFromOrigin = Loc.Size();
	if (DistFromOrigin > MaxObservedDistance)
	{
		MaxObservedDistance = DistFromOrigin;
	}

	bool bTooFar = DistFromOrigin > MaxPlayableRadius;
	bool bBelowKillZ = Loc.Z < KillZFloor;
	if (!bTooFar && !bBelowKillZ)
	{
		continue;
	}

	if (bTooFar)
	{
		FarOriginCount += 1;
	}
	if (bBelowKillZ)
	{
		BelowKillZCount += 1;
	}

	FJsonObject Outlier;
	Outlier.SetStringField("actor", Actor.GetActorNameOrLabel());
	Outlier.SetStringField("reason", bTooFar ? "far-from-origin" : "below-kill-z");
	Outlier.SetNumberField("x", Loc.X);
	Outlier.SetNumberField("y", Loc.Y);
	Outlier.SetNumberField("z", Loc.Z);
	Outlier.SetNumberField("distanceFromOrigin", DistFromOrigin);
	Outliers.AddObject(Outlier);
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("scannedActors", Actors.Num());
Report.SetNumberField("nonFiniteCount", NonFiniteCount);
Report.SetNumberField("farFromOriginCount", FarOriginCount);
Report.SetNumberField("belowKillZCount", BelowKillZCount);
Report.SetNumberField("maxObservedDistance", MaxObservedDistance);
Report.SetArrayField("outliers", Outliers);

if (NonFiniteCount > 0)
{
	UE_LOGFMT(LogAngelscript, Error, "Detected {} actors with NaN or infinite coordinates.", NonFiniteCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Coordinate audit finished: {} far-origin, {} below kill-Z.", FarOriginCount, BelowKillZCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
