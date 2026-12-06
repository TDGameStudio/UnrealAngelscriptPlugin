/**
 * @version v1
 * @summary Audits active physics constraints for extreme swing or twist angles approaching gimbal singularities.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:PhysicsRuntime
 *
 * audit-physics-constraint-angular-and-linear-limits
 */
/**
 * @begin audit-physics-constraint-angular-and-linear-limits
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
		if (Joint == nullptr || Joint.IsBroken())
		{
			continue;
		}

		ActiveJoints++;
		float64 Swing1Deg = Math::Abs(Math::RadiansToDegrees(Joint.GetCurrentSwing1()));
		float64 Swing2Deg = Math::Abs(Math::RadiansToDegrees(Joint.GetCurrentSwing2()));
		float64 TwistDeg = Math::Abs(Math::RadiansToDegrees(Joint.GetCurrentTwist()));

		if (Swing1Deg >= NearSingularityDeg || Swing2Deg >= NearSingularityDeg || TwistDeg >= NearSingularityDeg)
		{
			StrainedJoints++;
			FJsonObject Item;
			Item.SetStringField("ownerActor", Actor.GetActorNameOrLabel());
			Item.SetStringField("constraint", f"{Joint.GetName()}");
			Item.SetNumberField("swing1Deg", Swing1Deg);
			Item.SetNumberField("swing2Deg", Swing2Deg);
			Item.SetNumberField("twistDeg", TwistDeg);
			StrainedList.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", f"{World.GetName()}");
Report.SetNumberField("activeJoints", ActiveJoints);
Report.SetNumberField("strainedJoints", StrainedJoints);
Report.SetArrayField("strained", StrainedList);

Log(f"Inspected {ActiveJoints} active joints and found {StrainedJoints} approaching angular singularity.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
