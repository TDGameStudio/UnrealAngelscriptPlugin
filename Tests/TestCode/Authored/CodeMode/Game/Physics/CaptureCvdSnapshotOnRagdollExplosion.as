/**
 * @version v1
 * @summary Detects severe skeletal ragdoll limb separation and triggers a focused FChaosVisualDebuggerTrace capture with joint channels enabled.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 * @topic Cap:RuntimeDeepDebug
 *
 * capture-cvd-snapshot-on-ragdoll-explosion
 */
/**
 * @begin capture-cvd-snapshot-on-ragdoll-explosion
 * @summary Scans active ragdoll constraints for bone separations exceeding 120 cm and enables CVD joint and collision channels to record the explosion.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for ragdoll explosion CVD capture.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

float64 ExplosionSeparationCm = 120.0;
int32 ExplodedRagdolls = 0;
float64 WorstSeparationCm = 0.0;
FString WorstActorName = "";

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USkeletalMeshComponent> SkelMeshes;
	Actor.GetComponentsByClass(SkelMeshes);
	for (int32 CompIdx = 0; CompIdx < SkelMeshes.Num(); ++CompIdx)
	{
		USkeletalMeshComponent Skel = SkelMeshes[CompIdx];
		if (Skel == nullptr || !Skel.IsSimulatingPhysics())
		{
			continue;
		}

		bool bRagdollExploded = false;
		for (int32 CIdx = 0; CIdx < Skel.Constraints.Num(); ++CIdx)
		{
			FConstraintInstance Joint = Skel.Constraints[CIdx];
			if (Joint == nullptr || Joint.IsBroken())
			{
				continue;
			}

			float64 Dist = Skel.GetBoneLocation(Joint.ConstraintBone1).Distance(Skel.GetBoneLocation(Joint.ConstraintBone2));
			if (Dist > WorstSeparationCm)
			{
				WorstSeparationCm = Dist;
				WorstActorName = Actor.GetActorNameOrLabel();
			}
			if (Dist >= ExplosionSeparationCm)
			{
				bRagdollExploded = true;
			}
		}

		if (bRagdollExploded)
		{
			ExplodedRagdolls++;
		}
	}
}

bool bTriggeredCvd = false;
if (ExplodedRagdolls > 0 && !FChaosVisualDebuggerTrace::IsTracing())
{
	FChaosVisualDebuggerTrace::SetChannelEnabled("ChaosVDChannel_JointConstraints", true);
	FChaosVisualDebuggerTrace::SetChannelEnabled("ChaosVDChannel_Evolution", true);
	TArray<FString> Args;
	Args.Add("ToFile");
	FChaosVisualDebuggerTrace::StartRecording(Args, f"CVD_RagdollExplosion_{WorstActorName}");
	bTriggeredCvd = true;
}

FJsonObject Report;
Report.SetStringField("world", f"{World.GetName()}");
Report.SetNumberField("explodedRagdolls", ExplodedRagdolls);
Report.SetNumberField("worstBoneSeparationCm", WorstSeparationCm);
Report.SetStringField("worstActor", WorstActorName);
Report.SetBoolField("triggeredCvdRecording", bTriggeredCvd);

if (ExplodedRagdolls > 0)
{
	Warning(f"Detected {ExplodedRagdolls} exploded ragdolls (max separation {WorstSeparationCm} cm on {WorstActorName}); CVD triggered={bTriggeredCvd}.");
}
else
{
	Log(f"No ragdoll explosions detected; max constrained bone separation is {WorstSeparationCm} cm.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
