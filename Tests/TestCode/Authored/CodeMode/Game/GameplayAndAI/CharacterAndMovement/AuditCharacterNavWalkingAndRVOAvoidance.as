/**
 * @version v1
 * @summary Audit RVO avoidance radii, weights, and navmesh walking projection flags on live characters to prevent crowd deadlocks.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:CharacterMovement
 *
 * audit-character-nav-walking-and-rvo-avoidance
 */
/**
 * @begin audit-character-nav-walking-and-rvo-avoidance
 * @summary Evaluates bUseRVOAvoidance, AvoidanceConsiderationRadius, AvoidanceWeight, and NavWalking mode across all characters.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for RVO avoidance audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Issues;
int32 RvoEnabledCount = 0;
int32 NavWalkingCount = 0;

for (int32 Index = 0; Index < Characters.Num(); ++Index)
{
	ACharacter Char = Characters[Index];
	if (Char == nullptr || Char.CharacterMovement == nullptr)
	{
		continue;
	}

	UCharacterMovementComponent MoveComp = Char.CharacterMovement;
	if (MoveComp.MovementMode == EMovementMode::MOVE_NavWalking)
	{
		NavWalkingCount += 1;
	}

	if (MoveComp.bUseRVOAvoidance)
	{
		RvoEnabledCount += 1;
		float64 Radius = MoveComp.AvoidanceConsiderationRadius;
		float64 Weight = MoveComp.AvoidanceWeight;

		if (Radius < 50.0 || Radius > 2000.0)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Char.GetActorNameOrLabel());
			Item.SetStringField("issue", "AvoidanceConsiderationRadiusOutOfRange");
			Item.SetNumberField("avoidanceRadius", Radius);
			Issues.AddObject(Item);
		}

		if (Weight < 0.0 || Weight > 1.0)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Char.GetActorNameOrLabel());
			Item.SetStringField("issue", "AvoidanceWeightOutOfUnitRange");
			Item.SetNumberField("avoidanceWeight", Weight);
			Issues.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("rvoEnabledCount", RvoEnabledCount);
Report.SetNumberField("navWalkingCount", NavWalkingCount);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

Log(f"RVO and NavWalking audit: {RvoEnabledCount} RVO-enabled, {NavWalkingCount} NavWalking, {Issues.Num()} issues.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
