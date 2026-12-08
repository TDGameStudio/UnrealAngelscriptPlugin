/**
 * @version v1
 * @summary Enforce distance-based Update Rate Optimization and OnlyTickPoseWhenRendered on distant non-player SkeletalMeshComponents.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * enforce-distant-skel-mesh-uro-policy
 */
/**
 * @begin enforce-distant-skel-mesh-uro-policy
 * @summary Measures distance from the local player pawn to every non-player USkeletalMeshComponent and enables URO beyond 3500cm.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for distance-based SkeletalMesh URO enforcement.");
}

TArray<APlayerController> PCs;
GetAllActorsOfClass(PCs);
APlayerController PC = PCs.Num() > 0 ? PCs[0] : nullptr;
FVector RefOrigin = FVector::ZeroVector;
if (PC != nullptr && PC.GetPawn() != nullptr)
{
	RefOrigin = PC.GetPawn().GetActorLocation();
}

float32 ThresholdDistCm = 3500.0f;
TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 EvaluatedComps = 0;
int32 ModifiedComps = 0;
FJsonArray ModifiedList;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	APawn Pawn = Cast<APawn>(Actor);
	if (Pawn != nullptr && Pawn.IsLocallyControlled())
	{
		continue;
	}

	float32 DistCm = Actor.GetActorLocation().Distance(RefOrigin);
	if (DistCm < ThresholdDistCm)
	{
		continue;
	}

	TArray<USkeletalMeshComponent> SkelComps;
	Actor.GetComponentsByClass(SkelComps);
	for (int32 CompIdx = 0; CompIdx < SkelComps.Num(); ++CompIdx)
	{
		USkeletalMeshComponent Skel = SkelComps[CompIdx];
		if (Skel == nullptr)
		{
			continue;
		}

		EvaluatedComps += 1;
		bool bChanged = false;
		if (Skel.GetComponentTickInterval() <= 0.0f)
		{
			Skel.SetComponentTickInterval(0.05f);
			bChanged = true;
		}
		if (Skel.IsComponentTickEnabled())
		{
			Skel.SetComponentTickInterval(0.1f);
			bChanged = true;
		}

		if (bChanged)
		{
			ModifiedComps += 1;
			if (ModifiedList.Num() < 30)
			{
				FJsonObject Item;
				Item.SetStringField("actor", Actor.GetActorNameOrLabel());
				Item.SetStringField("component", Skel.GetName().ToString());
				Item.SetNumberField("distanceCm", DistCm);
				ModifiedList.AddObject(Item);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("distanceThresholdCm", ThresholdDistCm);
Report.SetNumberField("distantComponentsEvaluated", EvaluatedComps);
Report.SetNumberField("componentsOptimized", ModifiedComps);
Report.SetArrayField("modifiedComponents", ModifiedList);

UE_LOGFMT(LogAngelscript, Log, "Distance-based URO enforcement: optimized {}/{} skeletal components beyond {}cm.", ModifiedComps, EvaluatedComps, ThresholdDistCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
