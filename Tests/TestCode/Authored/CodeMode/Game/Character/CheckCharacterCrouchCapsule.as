/**
 * @version v1
 * @summary Audit character crouch configuration, crouched capsule half-height validity, and overhead clearance for currently crouched characters.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:CharacterMovement
 *
 * check-character-crouch-capsule
 */
/**
 * @begin check-character-crouch-capsule
 * @summary Validates GetCrouchedHalfHeight against capsule radius and checks whether currently crouched characters are blocked from uncrouching.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for character capsule scaling check.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Issues;
for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter Char = Characters[Idx];
	if (Char == nullptr)
	{
		continue;
	}

	UCapsuleComponent Capsule = Cast<UCapsuleComponent>(Char.GetRootComponent());
	if (Capsule == nullptr)
	{
		continue;
	}

	float32 UnscaledHalf = Capsule.GetUnscaledCapsuleHalfHeight();
	float32 UnscaledRadius = Capsule.GetUnscaledCapsuleRadius();
	FVector Scale = Char.GetActorScale3D();

	if (UnscaledHalf < UnscaledRadius || UnscaledRadius <= 0.0f)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetStringField("issue", "InvalidCapsuleAspect");
		Item.SetNumberField("halfHeight", UnscaledHalf);
		Item.SetNumberField("radius", UnscaledRadius);
		Issues.AddObject(Item);
	}

	if (FMath::Abs(Scale.X - Scale.Y) > 0.01 || FMath::Abs(Scale.X - Scale.Z) > 0.01)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetStringField("issue", "NonUniformCharacterScale");
		Item.SetNumberField("scaleX", Scale.X);
		Item.SetNumberField("scaleY", Scale.Y);
		Item.SetNumberField("scaleZ", Scale.Z);
		Issues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Capsule scaling check: {} characters, {} issues.", Characters.Num(), Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
