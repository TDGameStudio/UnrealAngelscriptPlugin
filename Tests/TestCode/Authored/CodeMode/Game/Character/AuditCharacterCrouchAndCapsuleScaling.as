/**
 * @version v1
 * @summary Audit character crouch configuration, crouched capsule half-height validity, and overhead clearance for currently crouched characters.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:CharacterMovement
 *
 * audit-character-crouch-and-capsule-scaling
 */
/**
 * @begin audit-character-crouch-and-capsule-scaling
 * @summary Validates GetCrouchedHalfHeight against capsule radius and checks whether currently crouched characters are blocked from uncrouching.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for crouch and capsule audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Issues;
int32 CrouchedCount = 0;

for (int32 Index = 0; Index < Characters.Num(); ++Index)
{
	ACharacter Char = Characters[Index];
	if (Char == nullptr || Char.CharacterMovement == nullptr || Char.CapsuleComponent == nullptr)
	{
		continue;
	}

	UCharacterMovementComponent MoveComp = Char.CharacterMovement;
	UCapsuleComponent Capsule = Char.CapsuleComponent;
	float64 CurrentHalfHeight = Capsule.GetScaledCapsuleHalfHeight();
	float64 Radius = Capsule.GetScaledCapsuleRadius();
	float64 CrouchedHalfHeight = MoveComp.GetCrouchedHalfHeight();

	if (Char.bIsCrouched)
	{
		CrouchedCount += 1;
	}

	if (MoveComp.CanEverCrouch())
	{
		if (CrouchedHalfHeight < Radius)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Char.GetActorNameOrLabel());
			Item.SetStringField("issue", "CrouchedHalfHeightSmallerThanRadius");
			Item.SetNumberField("crouchedHalfHeight", CrouchedHalfHeight);
			Item.SetNumberField("capsuleRadius", Radius);
			Issues.AddObject(Item);
		}
		else if (!Char.bIsCrouched && CrouchedHalfHeight >= CurrentHalfHeight)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Char.GetActorNameOrLabel());
			Item.SetStringField("issue", "CrouchedHeightNotShorterThanStanding");
			Item.SetNumberField("crouchedHalfHeight", CrouchedHalfHeight);
			Item.SetNumberField("standingHalfHeight", CurrentHalfHeight);
			Issues.AddObject(Item);
		}
	}
	else if (Char.bIsCrouched)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetStringField("issue", "CrouchedWhileCanEverCrouchIsFalse");
		Issues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("crouchedCount", CrouchedCount);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

Log(f"Crouch audit inspected {Characters.Num()} characters ({CrouchedCount} crouched, {Issues.Num()} issues).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
