/**
 * @version v1
 * @summary Detects broken constraints and excessive joint stretch across USkeletalMeshComponent::Constraints on active ragdolls.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * detect-skeletal-ragdoll-broken-constraints
 */
/**
 * @begin detect-skeletal-ragdoll-broken-constraints
 * @summary Iterates USkeletalMeshComponent::Constraints FConstraintInstance entries to find broken ragdoll joints and stretched bone pairs exceeding 25 cm.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for skeletal ragdoll constraint audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedConstraints = 0;
int32 BrokenJoints = 0;
int32 StretchedJoints = 0;
float64 StretchThresholdCm = 25.0;
FJsonArray Findings;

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

		for (int32 CIdx = 0; CIdx < Skel.Constraints.Num(); ++CIdx)
		{
			FConstraintInstance Joint = Skel.Constraints[CIdx];
			if (Joint == nullptr)
			{
				continue;
			}

			AuditedConstraints++;
			bool bBroken = Joint.IsBroken();
			FVector Pos1 = Skel.GetBoneLocation(Joint.ConstraintBone1);
			FVector Pos2 = Skel.GetBoneLocation(Joint.ConstraintBone2);
			float64 DistCm = Pos1.Distance(Pos2);
			bool bStretched = !bBroken && DistCm > StretchThresholdCm;

			if (bBroken)
			{
				BrokenJoints++;
			}
			if (bStretched)
			{
				StretchedJoints++;
			}

			if (bBroken || bStretched)
			{
				FJsonObject Item;
				Item.SetStringField("actor", Actor.GetActorNameOrLabel());
				Item.SetStringField("jointName", FString::Format("{}", Joint.JointName));
				Item.SetStringField("bone1", FString::Format("{}", Joint.ConstraintBone1));
				Item.SetStringField("bone2", FString::Format("{}", Joint.ConstraintBone2));
				Item.SetBoolField("broken", bBroken);
				Item.SetNumberField("boneSeparationCm", DistCm);
				Findings.AddObject(Item);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedRagdollConstraints", AuditedConstraints);
Report.SetNumberField("brokenJoints", BrokenJoints);
Report.SetNumberField("stretchedJoints", StretchedJoints);
Report.SetArrayField("findings", Findings);

if (BrokenJoints > 0 || StretchedJoints > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Ragdoll constraint anomalies: {} broken, {} stretched beyond {} cm.", BrokenJoints, StretchedJoints, StretchThresholdCm);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} skeletal ragdoll constraints are intact and unstretched.", AuditedConstraints);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
