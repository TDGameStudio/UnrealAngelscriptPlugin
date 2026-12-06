/**
 * @version v1
 * @summary Audit character movement base attachments and dynamic platform velocities to detect stale bases or physics-platform drift.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:CharacterMovement
 *
 * audit-character-base-and-dynamic-platform-attachment
 */
/**
 * @begin audit-character-base-and-dynamic-platform-attachment
 * @summary Inspects GetMovementBase and base actor mobility/velocity for every character standing on dynamic or simulating platforms.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for movement base attachment audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray DynamicBases;
FJsonArray Issues;

for (int32 Index = 0; Index < Characters.Num(); ++Index)
{
	ACharacter Char = Characters[Index];
	if (Char == nullptr || Char.CharacterMovement == nullptr)
	{
		continue;
	}

	UCharacterMovementComponent MoveComp = Char.CharacterMovement;
	UPrimitiveComponent BaseComp = Char.GetMovementBase();
	if (BaseComp == nullptr)
	{
		if (MoveComp.IsMovingOnGround())
		{
			FJsonObject Issue;
			Issue.SetStringField("actor", Char.GetActorNameOrLabel());
			Issue.SetStringField("issue", "MovingOnGroundWithNullMovementBase");
			Issues.AddObject(Issue);
		}
		continue;
	}

	AActor BaseActor = BaseComp.GetOwner();
	if (BaseActor == nullptr || BaseComp.GetCollisionEnabled() == ECollisionEnabled::NoCollision)
	{
		FJsonObject Issue;
		Issue.SetStringField("actor", Char.GetActorNameOrLabel());
		Issue.SetStringField("baseComponent", BaseComp.GetName());
		Issue.SetStringField("issue", "MovementBaseMissingOwnerOrCollision");
		Issues.AddObject(Issue);
		continue;
	}

	if (BaseComp.Mobility == EComponentMobility::Movable)
	{
		FVector BaseVel = BaseComp.GetComponentVelocity();
		FJsonObject DynEntry;
		DynEntry.SetStringField("actor", Char.GetActorNameOrLabel());
		DynEntry.SetStringField("baseActor", BaseActor.GetActorNameOrLabel());
		DynEntry.SetStringField("baseComponent", BaseComp.GetName());
		DynEntry.SetBoolField("simulatingPhysics", BaseComp.IsSimulatingPhysics());
		DynEntry.SetNumberField("baseSpeedCmPerSec", BaseVel.Size());
		DynamicBases.AddObject(DynEntry);

		if (BaseComp.IsSimulatingPhysics() && !MoveComp.bIgnoreBaseRotation)
		{
			FJsonObject Issue;
			Issue.SetStringField("actor", Char.GetActorNameOrLabel());
			Issue.SetStringField("baseActor", BaseActor.GetActorNameOrLabel());
			Issue.SetStringField("issue", "StandingOnSimulatingPhysicsBaseWithoutIgnoreBaseRotation");
			Issues.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("dynamicBaseCount", DynamicBases.Num());
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("dynamicBases", DynamicBases);
Report.SetArrayField("issues", Issues);

Log(f"Movement base audit checked {Characters.Num()} characters ({DynamicBases.Num()} on movable bases, {Issues.Num()} issues).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
