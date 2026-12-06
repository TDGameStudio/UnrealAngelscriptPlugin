/**
 * @version v1
 * @summary Audits physics constraint components for excessive force or torque magnitudes on non-breakable joints.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:PhysicsRuntime
 *
 * audit-physics-constraint-projection-and-break-thresholds
 */
/**
 * @begin audit-physics-constraint-projection-and-break-thresholds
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
		if (Joint == nullptr || Joint.IsBroken())
		{
			continue;
		}

		AuditedJoints++;
		FVector LinearForce = FVector::ZeroVector;
		FVector AngularForce = FVector::ZeroVector;
		Joint.GetConstraintForce(LinearForce, AngularForce);

		float64 ForceMag = LinearForce.Size();
		float64 TorqueMag = AngularForce.Size();
		if (ForceMag >= HighForceThreshold || TorqueMag >= HighTorqueThreshold)
		{
			OverloadedCount++;
			FJsonObject Item;
			Item.SetStringField("ownerActor", Actor.GetActorNameOrLabel());
			Item.SetStringField("constraint", f"{Joint.GetName()}");
			Item.SetNumberField("linearForceMag", ForceMag);
			Item.SetNumberField("angularTorqueMag", TorqueMag);
			OverloadedJoints.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", f"{World.GetName()}");
Report.SetNumberField("auditedJoints", AuditedJoints);
Report.SetNumberField("overloadedCount", OverloadedCount);
Report.SetArrayField("overloadedJoints", OverloadedJoints);

if (OverloadedCount > 0)
{
	Warning(f"Found {OverloadedCount} physics constraints experiencing extreme reaction force or torque.");
}
else
{
	Log(f"Checked {AuditedJoints} active constraints; all reaction forces are within nominal limits.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
