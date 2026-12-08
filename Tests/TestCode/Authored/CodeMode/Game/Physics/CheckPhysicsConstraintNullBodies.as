/**
 * @version v1
 * @summary Audits all runtime physics constraint components for broken joints, missing actor targets, or null component references.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PhysicsRuntime
 *
 * check-physics-constraint-null-bodies
 */
/**
 * @begin check-physics-constraint-null-bodies
 * @summary Scans UPhysicsConstraintComponent instances across the world to report broken constraints and unresolved constrained actors or component names.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for physics constraint audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 TotalConstraints = 0;
int32 BrokenCount = 0;
int32 NullTargetCount = 0;
FJsonArray Issues;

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

		TotalConstraints++;
		UPrimitiveComponent Comp1 = nullptr;
		UPrimitiveComponent Comp2 = nullptr;
		FName Bone1 = NAME_None;
		FName Bone2 = NAME_None;
		Joint.GetConstrainedComponents(Comp1, Bone1, Comp2, Bone2);
		bool bNoActors = (Comp1 == nullptr && Comp2 == nullptr);
		bool bNoNames = (Bone1 == NAME_None && Bone2 == NAME_None);
		bool bIsBroken = (Comp1 == nullptr || Comp2 == nullptr);

		if (bIsBroken)
		{
			BrokenCount++;
		}
		if (bNoActors && bNoNames)
		{
			NullTargetCount++;
		}

		if (bIsBroken || (bNoActors && bNoNames))
		{
			FJsonObject Item;
			Item.SetStringField("ownerActor", Actor.GetActorNameOrLabel());
			Item.SetStringField("constraintComponent", FString::Format("{}", Joint.GetName()));
			Item.SetBoolField("isBroken", bIsBroken);
			Item.SetBoolField("missingBothTargets", bNoActors && bNoNames);
			Issues.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalConstraints", TotalConstraints);
Report.SetNumberField("brokenCount", BrokenCount);
Report.SetNumberField("nullTargetCount", NullTargetCount);
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Audited {} physics constraints: {} broken, {} missing both targets.", TotalConstraints, BrokenCount, NullTargetCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
