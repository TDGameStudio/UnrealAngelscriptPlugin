/**
 * @version v1
 * @summary Inspect client SavedMoves buffer depth, combined-move ratio, and MaxSavedMoveCount pressure under packet loss.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-saved-move-buffer-saturation
 */
/**
 * @begin check-saved-move-buffer-saturation
 * @summary Query FNetworkPredictionData_Client_Character SavedMoves queue utilization to catch client replay stalls and dropped moves.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for SavedMoves buffer saturation audit.");
}

TArray<AActor> Characters;
GetAllActorsOfClass(ACharacter::StaticClass(), Characters);

const float32 HighUtilizationRatio = 0.7f;
int32 InspectedAutonomousClients = 0;
int32 PeakSavedMoves = 0;
FJsonArray PressuredBuffers;

for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter Char = Cast<ACharacter>(Characters[Idx]);
	if (Char == nullptr || Char.CharacterMovement == nullptr)
	{
		continue;
	}

	if (Char.GetLocalRole() != ENetRole::ROLE_AutonomousProxy)
	{
		continue;
	}

	InspectedAutonomousClients += 1;
	FSavedMoveBufferStat Stat = NetDebug::GetClientSavedMoveBufferStat(Char.CharacterMovement);
	if (Stat.SavedMoveCount > PeakSavedMoves)
	{
		PeakSavedMoves = Stat.SavedMoveCount;
	}

	float32 FillRatio = Stat.MaxSavedMoveCount > 0
		? float32(Stat.SavedMoveCount) / float32(Stat.MaxSavedMoveCount)
		: 0.0f;

	if (FillRatio >= HighUtilizationRatio || Stat.OverflowDroppedMoves > 0)
	{
		FJsonObject Item;
		Item.SetStringField("character", Char.GetActorNameOrLabel());
		Item.SetNumberField("savedMoveCount", Stat.SavedMoveCount);
		Item.SetNumberField("maxSavedMoveCount", Stat.MaxSavedMoveCount);
		Item.SetNumberField("fillRatio", FillRatio);
		Item.SetNumberField("combinedMoveRatio", Stat.CombinedMoveRatio);
		Item.SetNumberField("overflowDroppedMoves", Stat.OverflowDroppedMoves);
		PressuredBuffers.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("autonomousClientsInspected", InspectedAutonomousClients);
Report.SetNumberField("peakSavedMoves", PeakSavedMoves);
Report.SetArrayField("pressuredBuffers", PressuredBuffers);

UE_LOGFMT(LogAngelscript, Log, "Client SavedMoves buffer: {} autonomous characters inspected, peak={} moves, {} under pressure.", InspectedAutonomousClients, PeakSavedMoves, PressuredBuffers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
