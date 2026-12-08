/**
 * @version v1
 * @summary Drops tagged actors onto the nearest collision surface below them using a downward visibility line trace.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * snap-actors-to-ground-via-line-trace
 */
/**
 * @begin snap-actors-to-ground-via-line-trace
 * @summary Traces downward from each SnapToGround actor and offsets its pivot so the actor's bounding box bottom rests flush on the floor.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available.");
}

TArray<AActor> GroundTargets;
GetAllActorsOfClassWithTag(FName("SnapToGround"), GroundTargets);

float64 TraceUpPadding = 200.0;
float64 TraceDownDistance = 5000.0;
int32 GroundedCount = 0;
int32 MissedCount = 0;
FJsonArray GroundedActors;

for (int32 Index = 0; Index < GroundTargets.Num(); ++Index)
{
	AActor Actor = GroundTargets[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	FVector CurrentLoc = Actor.GetActorLocation();
	FVector BoundsOrigin;
	FVector BoundsExtent;
	Actor.GetActorBounds(false, BoundsOrigin, BoundsExtent);
	float64 PivotToBottomOffset = CurrentLoc.Z - (BoundsOrigin.Z - BoundsExtent.Z);

	FVector TraceStart = CurrentLoc + FVector(0.0, 0.0, TraceUpPadding);
	FVector TraceEnd = CurrentLoc - FVector(0.0, 0.0, TraceDownDistance);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(Actor);
	QueryParams.bTraceComplex = true;

	FHitResult HitResult;
	bool bHit = World.LineTraceSingleByChannel(
		HitResult,
		TraceStart,
		TraceEnd,
		ECollisionChannel::ECC_Visibility,
		QueryParams
	);

	if (!bHit)
	{
		MissedCount += 1;
		UE_LOGFMT(LogAngelscript, Warning, "No ground surface found below {} within {} cm.", Actor.GetActorNameOrLabel(), TraceDownDistance);
		continue;
	}

	FVector NewLoc(CurrentLoc.X, CurrentLoc.Y, HitResult.ImpactPoint.Z + PivotToBottomOffset);
	Actor.Modify();
	{ USceneComponent _Root = Actor.GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldLocation(NewLoc, false, _Sweep, true); } }
	GroundedCount += 1;

	FJsonObject Item;
	Item.SetStringField("actor", Actor.GetActorNameOrLabel());
	Item.SetNumberField("groundZ", HitResult.ImpactPoint.Z);
	Item.SetNumberField("finalZ", NewLoc.Z);
	GroundedActors.AddObject(Item);
}

FJsonObject Report;
Report.SetNumberField("candidateCount", GroundTargets.Num());
Report.SetNumberField("groundedCount", GroundedCount);
Report.SetNumberField("missedCount", MissedCount);
Report.SetArrayField("groundedActors", GroundedActors);

UE_LOGFMT(LogAngelscript, Log, "Grounded {} actors via line trace ({} had no surface below).", GroundedCount, MissedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
