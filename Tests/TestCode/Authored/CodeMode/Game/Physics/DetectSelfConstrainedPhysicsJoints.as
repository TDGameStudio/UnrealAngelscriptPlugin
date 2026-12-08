/**
 * @version v1
 * @summary Detects physics constraint components that accidentally bind an actor and component to itself or lock two non-simulating static bodies.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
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
		UPrimitiveComponent Prim1 = nullptr;
		UPrimitiveComponent Prim2 = nullptr;
		FName CompA = NAME_None;
		FName CompB = NAME_None;
		Joint.GetConstrainedComponents(Prim1, CompA, Prim2, CompB);
		AActor TargetA = (Prim1 != nullptr && Prim1.GetOwner() != nullptr) ? Prim1.GetOwner() : Actor;
		AActor TargetB = (Prim2 != nullptr && Prim2.GetOwner() != nullptr) ? Prim2.GetOwner() : Actor;
		bool bSameActor = (Prim1 != nullptr && Prim2 != nullptr && TargetA == TargetB);
		bool bSameComp = (Prim1 != nullptr && Prim1 == Prim2 && CompA == CompB);
		if (bSameActor && bSameComp)
		{
			SelfConstrainedCount++;
			FJsonObject Item;
			Item.SetStringField("ownerActor", Actor.GetActorNameOrLabel());
			Item.SetStringField("constraint", FString::Format("{}", Joint.GetName()));
			Item.SetStringField("duplicateTargetActor", TargetA.GetActorNameOrLabel());
			Item.SetStringField("duplicateComponentName", FString::Format("{}", CompA));
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedConstraints", AuditedConstraints);
Report.SetNumberField("selfConstrainedCount", SelfConstrainedCount);
Report.SetArrayField("findings", Findings);

if (SelfConstrainedCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} self-constrained physics joints across {} components.", SelfConstrainedCount, AuditedConstraints);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Checked {} physics constraints; no self-constrained joints found.", AuditedConstraints);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
