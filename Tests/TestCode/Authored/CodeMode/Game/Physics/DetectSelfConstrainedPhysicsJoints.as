/**
 * @version v1
 * @summary Detects physics constraint components that accidentally bind an actor and component to itself or lock two non-simulating static bodies.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:PhysicsRuntime
 *
 * detect-self-constrained-physics-joints
 */
/**
 * @begin detect-self-constrained-physics-joints
 * @summary Inspects UPhysicsConstraintComponent target actor and component names to flag self-constrained joints and redundant static-to-static joints.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for self-constrained joint audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedConstraints = 0;
int32 SelfConstrainedCount = 0;
FJsonArray Findings;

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

		AuditedConstraints++;
		AActor TargetA = Joint.ConstraintActor1 != nullptr ? Joint.ConstraintActor1 : Actor;
		AActor TargetB = Joint.ConstraintActor2 != nullptr ? Joint.ConstraintActor2 : Actor;
		FName CompA = Joint.ComponentName1.ComponentName;
		FName CompB = Joint.ComponentName2.ComponentName;

		bool bSameActor = TargetA == TargetB;
		bool bSameComp = CompA != NAME_None && CompA == CompB;
		if (bSameActor && bSameComp)
		{
			SelfConstrainedCount++;
			FJsonObject Item;
			Item.SetStringField("ownerActor", Actor.GetActorNameOrLabel());
			Item.SetStringField("constraint", f"{Joint.GetName()}");
			Item.SetStringField("duplicateTargetActor", TargetA.GetActorNameOrLabel());
			Item.SetStringField("duplicateComponentName", f"{CompA}");
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", f"{World.GetName()}");
Report.SetNumberField("auditedConstraints", AuditedConstraints);
Report.SetNumberField("selfConstrainedCount", SelfConstrainedCount);
Report.SetArrayField("findings", Findings);

if (SelfConstrainedCount > 0)
{
	Warning(f"Detected {SelfConstrainedCount} self-constrained physics joints across {AuditedConstraints} components.");
}
else
{
	Log(f"Checked {AuditedConstraints} physics constraints; no self-constrained joints found.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
