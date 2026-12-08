/**
 * @version v1
 * @summary Inspect client-side character movement prediction buffers and network smoothing parameters via Clang-bound engine internals.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-movement-net-smoothing
 */
/**
 * @begin inspect-movement-net-smoothing
 * @summary Audits FNetworkPredictionData_Client_Character saved-move backlog, pending moves, and smoothing lag times on networked characters.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for movement network smoothing audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Alerts;
int32 MaxSavedMoves = 0;

for (int32 Index = 0; Index < Characters.Num(); ++Index)
{
	ACharacter Char = Characters[Index];
	if (Char == nullptr || Char.CharacterMovement == nullptr)
	{
		continue;
	}

	UCharacterMovementComponent MoveComp = Char.CharacterMovement;
	FNetworkPredictionStats Stats = MovementDebug::GetClientPredictionStats(MoveComp);
	if (Stats.SavedMoveCount > MaxSavedMoves)
	{
		MaxSavedMoves = Stats.SavedMoveCount;
	}

	if (Stats.SavedMoveCount > 48 || Stats.ClientErrorMagnitude > 50.0)
	{
		FJsonObject Alert;
		Alert.SetStringField("actor", Char.GetActorNameOrLabel());
		Alert.SetNumberField("savedMoveCount", Stats.SavedMoveCount);
		Alert.SetBoolField("hasPendingMove", Stats.bHasPendingMove);
		Alert.SetNumberField("clientErrorMagnitudeCm", Stats.ClientErrorMagnitude);
		Alert.SetNumberField("smoothLocationTime", MoveComp.NetworkSimulatedSmoothLocationTime);
		Alert.SetStringField("localRole", FString::Format("{}", Char.GetLocalRole()));
		Alerts.AddObject(Alert);
		UE_LOGFMT(LogAngelscript, Warning, "Movement prediction pressure on {}: savedMoves={}, err={}cm.", Char.GetActorNameOrLabel(), Stats.SavedMoveCount, Stats.ClientErrorMagnitude);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("netMode", FString::Format("{}", World.GetNetMode()));
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("maxSavedMoves", MaxSavedMoves);
Report.SetNumberField("alertCount", Alerts.Num());
Report.SetArrayField("alerts", Alerts);

UE_LOGFMT(LogAngelscript, Log, "Network movement smoothing audit checked {} characters (maxSavedMoves={}, alerts={}).", Characters.Num(), MaxSavedMoves, Alerts.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
