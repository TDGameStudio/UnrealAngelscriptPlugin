/**
 * @version v1
 * @summary Verifies ULocalPlayerSubsystem parity across all active ULocalPlayer instances for split-screen and local co-op health.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:Subsystems
 *
 * validate-local-player-subsystem-parity
 */
/**
 * @begin validate-local-player-subsystem-parity
 * @summary Compares initialized ULocalPlayerSubsystem counts and class sets across every active ULocalPlayer in the GameInstance.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for LocalPlayerSubsystem parity audit.");
}

TArray<FLocalPlayerSubsystemSummary> PlayerSummaries;
SubsystemDebug::GetLocalPlayerSubsystemSummaries(World, PlayerSummaries);

int32 BaselineCount = PlayerSummaries.Num() > 0 ? PlayerSummaries[0].SubsystemCount : 0;
FJsonArray PlayerEntries;
FJsonArray ParityMismatches;

for (int32 Index = 0; Index < PlayerSummaries.Num(); ++Index)
{
	FLocalPlayerSubsystemSummary Player = PlayerSummaries[Index];

	FJsonObject Entry;
	Entry.SetNumberField("controllerId", Player.ControllerId);
	Entry.SetStringField("playerName", Player.LocalPlayerName);
	Entry.SetNumberField("subsystemCount", Player.SubsystemCount);
	Entry.SetBoolField("hasEnhancedInputSubsystem", Player.bHasEnhancedInputSubsystem);
	PlayerEntries.AddObject(Entry);

	if (Player.SubsystemCount != BaselineCount || !Player.bHasEnhancedInputSubsystem)
	{
		ParityMismatches.AddObject(Entry);
		Warning(f"LocalPlayer #{Player.ControllerId} subsystem parity mismatch: count={Player.SubsystemCount} vs baseline={BaselineCount}.");
	}
}

FJsonObject Report;
Report.SetNumberField("localPlayerCount", PlayerSummaries.Num());
Report.SetNumberField("baselineSubsystemCount", BaselineCount);
Report.SetNumberField("parityMismatchCount", ParityMismatches.Num());
Report.SetArrayField("players", PlayerEntries);
Report.SetArrayField("parityMismatches", ParityMismatches);

Log(f"LocalPlayerSubsystem parity audit: {PlayerSummaries.Num()} players, baseline={BaselineCount}, mismatches={ParityMismatches.Num()}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
