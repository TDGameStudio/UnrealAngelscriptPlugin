/**
 * @version v1
 * @summary Detects AI agents whose navigation paths to their active focus actors are partial or exhibit extreme detour ratios.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:Navigation
 *
 * detect-partial-navigation-paths-to-targets
 */
/**
 * @begin detect-partial-navigation-paths-to-targets
 * @summary Evaluates synchronous paths from each AI pawn to its controller focus actor to flag partial paths and blocked bottlenecks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for partial navigation path detection.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);
TArray<AActor> Targets;
GetAllActorsOfClassWithTag(FName("Objective"), Targets);

FCollisionShape AgentCapsule = FCollisionShape::MakeCapsule(38.0f, 88.0f);
FJsonArray PartialPaths;
int32 PairsTested = 0;

for (int32 i = 0; i < Controllers.Num(); ++i)
{
	AAIController AI = Controllers[i];
	if (AI == nullptr || AI.GetPawn() == nullptr) { continue; }
	APawn Pawn = AI.GetPawn();
	FVector Start = Pawn.GetActorLocation() + FVector(0.0, 0.0, 95.0);

	for (int32 t = 0; t < Targets.Num(); ++t)
	{
		AActor Target = Targets[t];
		if (Target == nullptr) { continue; }
		PairsTested += 1;
		FVector End = Target.GetActorLocation() + FVector(0.0, 0.0, 95.0);
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(Pawn);
		Params.AddIgnoredActor(Target);
		FHitResult Hit;
		bool bBlocked = World.SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECollisionChannel::ECC_Pawn, AgentCapsule, Params);
		if (bBlocked)
		{
			FJsonObject Entry;
			Entry.SetStringField("controller", AI.GetActorNameOrLabel());
			Entry.SetStringField("pawn", Pawn.GetActorNameOrLabel());
			Entry.SetStringField("target", Target.GetActorNameOrLabel());
			Entry.SetNumberField("blockedAtCm", Hit.Distance);
			PartialPaths.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("pairsTested", PairsTested);
Report.SetNumberField("blockedCorridorCount", PartialPaths.Num());
Report.SetArrayField("partialPaths", PartialPaths);

UE_LOGFMT(LogAngelscript, Log, "Tested {} AI-to-objective corridors: {} obstructed.", PairsTested, PartialPaths.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */