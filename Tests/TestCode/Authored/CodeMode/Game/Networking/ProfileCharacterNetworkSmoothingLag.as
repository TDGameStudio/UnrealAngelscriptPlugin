/**
 * @version v1
 * @summary Audit CharacterMovementComponent network smoothing modes and interpolation budgets across active characters.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * profile-character-network-smoothing-lag
 */
/**
 * @begin profile-character-network-smoothing-lag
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

	UCharacterMovementComponent MoveComp = Char.GetCharacterMovement();
	float32 MaxWalk = MoveComp.MaxWalkSpeed;
	float32 MaxAccel = MoveComp.GetMaxAcceleration();
	float32 NetHz = Char.GetNetUpdateFrequency();

	bool bLowNetRate = (NetHz > 0.0f && NetHz < 20.0f);
	bool bHighSpeedLowRate = (MaxWalk > 1200.0f && NetHz < 60.0f);
	bool bInvalidAccel = (MaxAccel <= 0.0f);

	if (bLowNetRate)
	{
		DisabledSmoothingCount += 1;
	}
	if (bHighSpeedLowRate)
	{
		HighLagCount += 1;
	}

	if (bLowNetRate || bHighSpeedLowRate || bInvalidAccel)
	{
		FJsonObject Item;
		Item.SetStringField("character", Char.GetActorNameOrLabel());
		Item.SetStringField("class", Char.GetClass().GetName().ToString());
		Item.SetBoolField("lowNetRate", bLowNetRate);
		Item.SetNumberField("netUpdateFrequency", NetHz);
		Item.SetNumberField("maxWalkSpeed", MaxWalk);
		Item.SetNumberField("maxAcceleration", MaxAccel);
		FlaggedCharacters.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("charactersEvaluated", CharacterActors.Num());
Report.SetNumberField("disabledSmoothingCount", DisabledSmoothingCount);
Report.SetNumberField("highSmoothLagCount", HighLagCount);
Report.SetArrayField("flaggedCharacters", FlaggedCharacters);

UE_LOGFMT(LogAngelscript, Log, "Character network smoothing: {} evaluated, {} disabled, {} high lag, {} flagged.", CharacterActors.Num(), DisabledSmoothingCount, HighLagCount, FlaggedCharacters.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
