/**
 * @version v1
 * @summary Inspect UCharacterMovementComponent server correction rates per player to pinpoint rubber-banding hotspots.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * profile-character-movement-server-corr-rate
 */
/**
 * @begin profile-character-movement-server-corr-rate
 * @summary Query FNetworkPredictionData_Server_Character correction counters and client ack ratios across active characters.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for character movement correction rate audit.");
}

TArray<AActor> CharacterActors;
GetAllActorsOfClass(ACharacter::StaticClass(), CharacterActors);

const float32 HighCorrectionRatePercent = 5.0f;
int32 TotalMovesProcessed = 0;
int32 TotalCorrectionsSent = 0;
FJsonArray RubberBandingPlayers;

for (int32 CIdx = 0; CIdx < CharacterActors.Num(); ++CIdx)
{
	ACharacter Char = Cast<ACharacter>(CharacterActors[CIdx]);
	if (Char == nullptr || Char.CharacterMovement == nullptr)
	{
		continue;
	}

	FMovementCorrectionStats Stats = NetDebug::GetCharacterMovementCorrectionStats(Char.CharacterMovement);
	TotalMovesProcessed += Stats.ServerMovesProcessed;
	TotalCorrectionsSent += Stats.ClientAdjustPositionCount;

	float32 CorrectionPercent = Stats.ServerMovesProcessed > 0
		? (float32(Stats.ClientAdjustPositionCount) * 100.0f) / float32(Stats.ServerMovesProcessed)
		: 0.0f;

	if (CorrectionPercent >= HighCorrectionRatePercent || Stats.ConsecutiveCorrectionPeak >= 4)
	{
		FJsonObject Item;
		Item.SetStringField("character", Char.GetActorNameOrLabel());
		Item.SetNumberField("movesProcessed", Stats.ServerMovesProcessed);
		Item.SetNumberField("correctionsSent", Stats.ClientAdjustPositionCount);
		Item.SetNumberField("correctionRatePercent", CorrectionPercent);
		Item.SetNumberField("consecutiveCorrectionPeak", Stats.ConsecutiveCorrectionPeak);
		Item.SetNumberField("avgErrorCm", Stats.AvgPositionErrorCm);
		RubberBandingPlayers.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("charactersAudited", CharacterActors.Num());
Report.SetNumberField("totalMovesProcessed", TotalMovesProcessed);
Report.SetNumberField("totalCorrectionsSent", TotalCorrectionsSent);
Report.SetArrayField("rubberBandingPlayers", RubberBandingPlayers);

UE_LOGFMT(LogAngelscript, Log, "Movement corrections: {}/{} moves corrected across {} characters; {} players flagged.", TotalCorrectionsSent, TotalMovesProcessed, CharacterActors.Num(), RubberBandingPlayers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
