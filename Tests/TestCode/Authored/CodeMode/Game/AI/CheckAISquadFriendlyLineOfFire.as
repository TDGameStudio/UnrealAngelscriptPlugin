/**
 * @version v1
 * @summary Performs runtime line traces from ranged AI squadmates toward enemy targets to detect friendly-fire line-of-fire obstructions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:CollisionTrace
 * @topic Cap:AI
 *
 * check-ai-squad-friendly-line-of-fire
 */
/**
 * @begin check-ai-squad-friendly-line-of-fire
 * @summary Traces from each RangedAI pawn's eye height toward the nearest player pawn to detect friendly squadmates blocking firing lanes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for AI squad line-of-fire audit.");
}

TArray<AActor> RangedShooters;
GetAllActorsOfClassWithTag(FName("RangedAI"), RangedShooters);

TArray<APlayerController> PlayerControllers;
GetAllActorsOfClass(PlayerControllers);

TArray<APawn> PlayerTargets;
for (int32 p = 0; p < PlayerControllers.Num(); ++p)
{
	if (PlayerControllers[p] != nullptr && PlayerControllers[p].GetPawn() != nullptr)
	{
		PlayerTargets.Add(PlayerControllers[p].GetPawn());
	}
}

FJsonArray Obstructions;
int32 TracesEvaluated = 0;

for (int32 i = 0; i < RangedShooters.Num(); ++i)
{
	AActor Shooter = RangedShooters[i];
	if (Shooter == nullptr || PlayerTargets.Num() == 0)
	{
		continue;
	}

	FVector ShooterEye = Shooter.GetActorLocation() + FVector(0.0, 0.0, 70.0);
	APawn NearestTarget = PlayerTargets[0];
	float32 BestDistSq = ShooterEye.DistSquared(NearestTarget.GetActorLocation());
	for (int32 t = 1; t < PlayerTargets.Num(); ++t)
	{
		float32 DistSq = ShooterEye.DistSquared(PlayerTargets[t].GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			NearestTarget = PlayerTargets[t];
		}
	}

	FVector TargetCenter = NearestTarget.GetActorLocation() + FVector(0.0, 0.0, 50.0);
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Shooter);

	TracesEvaluated += 1;
	bool bBlocked = World.LineTraceSingleByChannel(Hit, ShooterEye, TargetCenter, ECollisionChannel::ECC_Visibility, Params);
	if (bBlocked && Hit.GetActor() != nullptr && Hit.GetActor() != NearestTarget)
	{
		AActor HitActor = Hit.GetActor();
		bool bFriendlyBlocker = HitActor.ActorHasTag(FName("RangedAI")) || HitActor.ActorHasTag(FName("SquadAI"));
		if (bFriendlyBlocker)
		{
			FJsonObject Entry;
			Entry.SetStringField("shooter", Shooter.GetActorNameOrLabel());
			Entry.SetStringField("friendlyBlocker", HitActor.GetActorNameOrLabel());
			Entry.SetStringField("target", NearestTarget.GetActorNameOrLabel());
			Entry.SetNumberField("obstructionDistanceCm", Hit.Distance);
			Obstructions.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("rangedShootersFound", RangedShooters.Num());
Report.SetNumberField("tracesEvaluated", TracesEvaluated);
Report.SetNumberField("friendlyObstructionCount", Obstructions.Num());
Report.SetArrayField("obstructions", Obstructions);

if (Obstructions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "AI squad line-of-fire audit found {} friendly-fire obstructions across {} firing lanes.", Obstructions.Num(), TracesEvaluated);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "AI squad line-of-fire audit clear across {} evaluated ranged firing lanes.", TracesEvaluated);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
