/**
 * @version v1
 * @summary Audit CharacterMovementComponent network smoothing modes and interpolation budgets across active characters.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-character-network-smoothing-lag
 */
/**
 * @begin audit-character-network-smoothing-lag
 * @summary Inspect NetworkSmoothingMode, NetworkSimulatedSmoothLocationTime, and NetworkMaxSmoothUpdateDistance on live ACharacter actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for character network smoothing audit.");
}

TArray<AActor> CharacterActors;
GetAllActorsOfClass(ACharacter::StaticClass(), CharacterActors);

const float32 HighSmoothLagSeconds = 0.2f;
const float32 LowMaxSmoothDistCm = 60.0f;
int32 DisabledSmoothingCount = 0;
int32 HighLagCount = 0;
FJsonArray FlaggedCharacters;

for (int32 Idx = 0; Idx < CharacterActors.Num(); ++Idx)
{
	ACharacter Char = Cast<ACharacter>(CharacterActors[Idx]);
	if (Char == nullptr || Char.CharacterMovement == nullptr)
	{
		continue;
	}

	UCharacterMovementComponent MoveComp = Char.CharacterMovement;
	ENetworkSmoothingMode SmoothMode = MoveComp.NetworkSmoothingMode;
	float32 SmoothLocTime = MoveComp.NetworkSimulatedSmoothLocationTime;
	float32 MaxSmoothDist = MoveComp.NetworkMaxSmoothUpdateDistance;
	float32 NoSmoothDist = MoveComp.NetworkNoSmoothUpdateDistance;

	bool bDisabled = (SmoothMode == ENetworkSmoothingMode::Disabled);
	bool bHighLag = (SmoothLocTime > HighSmoothLagSeconds);
	bool bBadThresholds = (MaxSmoothDist < LowMaxSmoothDistCm || NoSmoothDist < MaxSmoothDist);

	if (bDisabled)
	{
		DisabledSmoothingCount += 1;
	}
	if (bHighLag)
	{
		HighLagCount += 1;
	}

	if (bDisabled || bHighLag || bBadThresholds)
	{
		FJsonObject Item;
		Item.SetStringField("character", Char.GetActorNameOrLabel());
		Item.SetStringField("class", Char.GetClass().GetName().ToString());
		Item.SetBoolField("smoothingDisabled", bDisabled);
		Item.SetNumberField("smoothLocationTimeSec", SmoothLocTime);
		Item.SetNumberField("maxSmoothUpdateDistanceCm", MaxSmoothDist);
		Item.SetNumberField("noSmoothUpdateDistanceCm", NoSmoothDist);
		FlaggedCharacters.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("charactersEvaluated", CharacterActors.Num());
Report.SetNumberField("disabledSmoothingCount", DisabledSmoothingCount);
Report.SetNumberField("highSmoothLagCount", HighLagCount);
Report.SetArrayField("flaggedCharacters", FlaggedCharacters);

Log(f"Character network smoothing: {CharacterActors.Num()} evaluated, {DisabledSmoothingCount} disabled, {HighLagCount} high lag, {FlaggedCharacters.Num()} flagged.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
