/**
 * @version v1
 * @summary Audits skeletal ragdoll constraints for angular swing and twist violations exceeding configured PhysicsAsset cone limits.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * check-ragdoll-angular-limit-violations
 */
/**
 * @begin check-ragdoll-angular-limit-violations
 * @summary Compares live GetCurrentSwing1, GetCurrentSwing2, and GetCurrentTwist angles against configured cone limits on USkeletalMeshComponent::Constraints.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for ragdoll angular limit violation audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 CheckedJoints = 0;
int32 ViolationCount = 0;
float64 ToleranceDeg = 12.0;
FJsonArray Violations;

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
			if (Joint == nullptr || Joint.IsBroken())
			{
				continue;
			}

			CheckedJoints++;
			float64 Swing1Deg = FMath::Abs(FMath::RadiansToDegrees(Joint.GetCurrentSwing1()));
			float64 Swing2Deg = FMath::Abs(FMath::RadiansToDegrees(Joint.GetCurrentSwing2()));
			float64 TwistDeg = FMath::Abs(FMath::RadiansToDegrees(Joint.GetCurrentTwist()));

			float64 Limit1 = Joint.GetAngularSwing1Limit();
			float64 Limit2 = Joint.GetAngularSwing2Limit();
			float64 LimitTwist = Joint.GetAngularTwistLimit();

			bool bViolated = (Swing1Deg > Limit1 + ToleranceDeg) || (Swing2Deg > Limit2 + ToleranceDeg) || (TwistDeg > LimitTwist + ToleranceDeg);
			if (bViolated)
			{
				ViolationCount++;
				FJsonObject Item;
				Item.SetStringField("actor", Actor.GetActorNameOrLabel());
				Item.SetStringField("jointName", FString::Format("{}", Joint.JointName));
				Item.SetNumberField("swing1Deg", Swing1Deg);
				Item.SetNumberField("swing1LimitDeg", Limit1);
				Item.SetNumberField("swing2Deg", Swing2Deg);
				Item.SetNumberField("swing2LimitDeg", Limit2);
				Item.SetNumberField("twistDeg", TwistDeg);
				Item.SetNumberField("twistLimitDeg", LimitTwist);
				Violations.AddObject(Item);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("checkedJoints", CheckedJoints);
Report.SetNumberField("violationCount", ViolationCount);
Report.SetArrayField("violations", Violations);

if (ViolationCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} ragdoll joints exceeding angular cone limits by more than {} degrees.", ViolationCount, ToleranceDeg);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Checked {} ragdoll joints; all angular orientations are within limits.", CheckedJoints);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
