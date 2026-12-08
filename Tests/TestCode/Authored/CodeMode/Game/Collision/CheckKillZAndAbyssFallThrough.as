/**
 * @version v1
 * @summary Casts deep downward probes off cliff edge markers to verify whether falling players hit a catch surface or reach KillZ.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-kill-z-and-abyss-fall-through
 */
/**
 * @begin check-kill-z-and-abyss-fall-through
 * @summary Fires long downward traces ahead of CliffEdgeProbe actors and flags unprotected drops reaching below the level KillZ threshold.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for KillZ abyss fall-through audit.");
}

TArray<AActor> CliffProbes;
GetAllActorsOfClassWithTag(FName("CliffEdgeProbe"), CliffProbes);

const float64 LevelKillZ = -10000.0;
const float64 ForwardStepOutCm = 120.0;
int32 SafeCatchCount = 0;
int32 AbyssFallCount = 0;
FJsonArray AbyssZones;

for (int32 Index = 0; Index < CliffProbes.Num(); ++Index)
{
	AActor Probe = CliffProbes[Index];
	if (Probe == nullptr)
	{
		continue;
	}

	FVector Forward = Probe.GetActorRotation().Vector().GetSafeNormal();
	FVector DropOrigin = Probe.GetActorLocation() + Forward * ForwardStepOutCm + FVector(0.0, 0.0, 50.0);
	FVector DropEnd = FVector(DropOrigin.X, DropOrigin.Y, LevelKillZ - 500.0);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Probe);

	FHitResult Hit;
	bool bHit = World.LineTraceSingleByChannel(
		Hit,
		DropOrigin,
		DropEnd,
		ECollisionChannel::ECC_WorldStatic,
		Params
	);

	if (!bHit || Hit.ImpactPoint.Z <= LevelKillZ)
	{
		AbyssFallCount += 1;
		FJsonObject Zone;
		Zone.SetStringField("cliffProbe", Probe.GetActorNameOrLabel());
		Zone.SetBoolField("hitAnything", bHit);
		Zone.SetNumberField("dropOriginZ", DropOrigin.Z);
		Zone.SetNumberField("hitZ", bHit ? Hit.ImpactPoint.Z : LevelKillZ - 500.0);
		AbyssZones.AddObject(Zone);
	}
	else
	{
		SafeCatchCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("cliffProbesAudited", CliffProbes.Num());
Report.SetNumberField("safeCatchFloors", SafeCatchCount);
Report.SetNumberField("abyssDropsDetected", AbyssFallCount);
Report.SetArrayField("abyssZones", AbyssZones);

if (AbyssFallCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} cliff edges with unprotected drops past KillZ ({}).", AbyssFallCount, LevelKillZ);
}
UE_LOGFMT(LogAngelscript, Log, "KillZ abyss probe audit: {} safe catch floors, {} abyss drops.", SafeCatchCount, AbyssFallCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
