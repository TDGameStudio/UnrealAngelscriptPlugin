/**
 * @version v1
 * @summary Audits active physics constraints for extreme swing or twist angles approaching gimbal singularities.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PhysicsRuntime
 *
 * check-physics-constraint-motion-limits
 */
/**
 * @begin check-physics-constraint-motion-limits
 * @summary Samples current swing and twist angles on all unbroken UPhysicsConstraintComponent instances to flag joints near 175-degree inversion.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for constraint angular limit audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

float64 NearSingularityDeg = 170.0;
int32 ActiveJoints = 0;
int32 StrainedJoints = 0;
FJsonArray StrainedList;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UPhysicsConstraintComponent> Constraints;
	Actor.GetComponentsByClass(Constraints);
	for (int32 CompIdx = 0; CompIdx < Constraints.Num(); ++CompIdx)
	{
		UPhysicsConstraintComponent Joint = Constraints[CompIdx];
		if (Joint == nullptr)
		{
			continue;
		}

		ActiveJoints++;
		UPrimitiveComponent Comp1 = nullptr;
		UPrimitiveComponent Comp2 = nullptr;
		FName Bone1 = NAME_None;
		FName Bone2 = NAME_None;
		Joint.GetConstrainedComponents(Comp1, Bone1, Comp2, Bone2);
		float64 Swing1Deg = 0.0;
		float64 Swing2Deg = 0.0;
		float64 TwistDeg = 0.0;
		if (Comp1 != nullptr && Comp2 != nullptr)
		{
			FRotator Delta = (Comp1.GetWorldRotation() - Comp2.GetWorldRotation()).GetNormalized();
			Swing1Deg = FMath::Abs(Delta.Pitch);
			Swing2Deg = FMath::Abs(Delta.Yaw);
			TwistDeg = FMath::Abs(Delta.Roll);
		}

		if (Swing1Deg >= NearSingularityDeg || Swing2Deg >= NearSingularityDeg || TwistDeg >= NearSingularityDeg)
		{
			StrainedJoints++;
			FJsonObject Item;
			Item.SetStringField("ownerActor", Actor.GetActorNameOrLabel());
			Item.SetStringField("constraint", FString::Format("{}", Joint.GetName()));
			Item.SetNumberField("swing1Deg", Swing1Deg);
			Item.SetNumberField("swing2Deg", Swing2Deg);
			Item.SetNumberField("twistDeg", TwistDeg);
			StrainedList.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("activeJoints", ActiveJoints);
Report.SetNumberField("strainedJoints", StrainedJoints);
Report.SetArrayField("strained", StrainedList);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} active joints and found {} approaching angular singularity.", ActiveJoints, StrainedJoints);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
