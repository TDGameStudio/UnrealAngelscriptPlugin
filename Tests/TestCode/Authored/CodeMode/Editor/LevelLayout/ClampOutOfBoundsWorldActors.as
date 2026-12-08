/**
 * @version v1
 * @summary Audits all persistent level actors for extreme world coordinates outside safe playable bounds and clamps flagged actors back inside.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * clamp-out-of-bounds-world-actors
 */
/**
 * @begin clamp-out-of-bounds-world-actors
 * @summary Scans world actors exceeding 500000 cm from the origin, reports offenders, and clamps actors tagged AutoClamp into safe margins.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

float64 MaxSafeExtentCm = 500000.0;
int32 OutOfBoundsCount = 0;
int32 ClampedCount = 0;
FJsonArray Offenders;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	FVector Loc = Actor.GetActorLocation();
	bool bExceedsBounds = FMath::Abs(Loc.X) > MaxSafeExtentCm
		|| FMath::Abs(Loc.Y) > MaxSafeExtentCm
		|| FMath::Abs(Loc.Z) > MaxSafeExtentCm;

	if (!bExceedsBounds)
	{
		continue;
	}

	OutOfBoundsCount += 1;
	bool bWasClamped = false;

	if (Actor.ActorHasTag(FName("AutoClamp")))
	{
		FVector ClampedLoc(
			FMath::Clamp(Loc.X, -MaxSafeExtentCm, MaxSafeExtentCm),
			FMath::Clamp(Loc.Y, -MaxSafeExtentCm, MaxSafeExtentCm),
			FMath::Clamp(Loc.Z, -MaxSafeExtentCm, MaxSafeExtentCm)
		);
		Actor.Modify();
		{ USceneComponent _Root = Actor.GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldLocation(ClampedLoc, false, _Sweep, true); } }
		ClampedCount += 1;
		bWasClamped = true;
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
	Entry.SetNumberField("distanceFromOriginCm", Loc.Size());
	Entry.SetBoolField("clamped", bWasClamped);
	Offenders.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("maxSafeExtentCm", MaxSafeExtentCm);
Report.SetNumberField("outOfBoundsCount", OutOfBoundsCount);
Report.SetNumberField("clampedCount", ClampedCount);
Report.SetArrayField("offenders", Offenders);

if (OutOfBoundsCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} out-of-bounds actors beyond {} cm ({} auto-clamped).", OutOfBoundsCount, MaxSafeExtentCm, ClampedCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} scanned world actors are within safe playable bounds.", AllActors.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
