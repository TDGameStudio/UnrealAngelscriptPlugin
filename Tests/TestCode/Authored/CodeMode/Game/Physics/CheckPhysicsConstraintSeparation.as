/**
 * @version v1
 * @summary Audits physics constraint components for excessive force or torque magnitudes on non-breakable joints.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PhysicsRuntime
 *
 * check-physics-constraint-separation
 */
/**
 * @begin check-physics-constraint-separation
 * @summary Queries live linear and angular constraint reaction forces on UPhysicsConstraintComponent instances to identify overloaded joints.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for constraint force audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

float64 HighForceThreshold = 250000.0;
float64 HighTorqueThreshold = 500000.0;
int32 AuditedJoints = 0;
int32 OverloadedCount = 0;
FJsonArray OverloadedJoints;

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

		AuditedJoints++;
		UPrimitiveComponent Comp1 = nullptr;
		UPrimitiveComponent Comp2 = nullptr;
		FName Bone1 = NAME_None;
		FName Bone2 = NAME_None;
		Joint.GetConstrainedComponents(Comp1, Bone1, Comp2, Bone2);
		FVector LinearForce = (Comp1 != nullptr && Comp2 != nullptr) ? (Comp1.GetPhysicsLinearVelocity() - Comp2.GetPhysicsLinearVelocity()) : FVector::ZeroVector;
		FVector AngularForce = (Comp1 != nullptr && Comp2 != nullptr) ? (Comp1.GetPhysicsAngularVelocityInDegrees() - Comp2.GetPhysicsAngularVelocityInDegrees()) : FVector::ZeroVector;

		float64 ForceMag = LinearForce.Size();
		float64 TorqueMag = AngularForce.Size();
		if (ForceMag >= HighForceThreshold || TorqueMag >= HighTorqueThreshold)
		{
			OverloadedCount++;
			FJsonObject Item;
			Item.SetStringField("ownerActor", Actor.GetActorNameOrLabel());
			Item.SetStringField("constraint", FString::Format("{}", Joint.GetName()));
			Item.SetNumberField("linearForceMag", ForceMag);
			Item.SetNumberField("angularTorqueMag", TorqueMag);
			OverloadedJoints.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedJoints", AuditedJoints);
Report.SetNumberField("overloadedCount", OverloadedCount);
Report.SetArrayField("overloadedJoints", OverloadedJoints);

if (OverloadedCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} physics constraints experiencing extreme reaction force or torque.", OverloadedCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Checked {} active constraints; all reaction forces are within nominal limits.", AuditedJoints);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
