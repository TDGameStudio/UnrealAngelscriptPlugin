/**
 * @summary Inspect UGameInstance local players, viewport bindings, and active UGameInstanceSubsystem registrations via Clang auto-bind.
 * @topic CodeMode, GameHost, Game, Character, CodeModeGame, Status:PendingBind, Fixture:RuntimeGameWorld, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:RuntimeDeepDebug
 */

/**
 * @begin list-game-instance-local-players
 * @summary Audits UGameInstance::GetLocalPlayers and subsystem collections to detect detached local players or missing subsystem bindings.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for GameInstance audit.");
}

UGameInstance GameInst = World.GetGameInstance();
if (GameInst == nullptr)
{
	Throw("Current UWorld has no associated UGameInstance.");
}

TArray<ULocalPlayer> LocalPlayers;
GameInstanceDebug::GetLocalPlayers(GameInst, LocalPlayers);

TArray<UGameInstanceSubsystem> Subsystems;
GameInstanceDebug::GetSubsystems(GameInst, Subsystems);

FJsonArray LocalPlayerList;
FJsonArray SubsystemNames;
FJsonArray Issues;

for (int32 Index = 0; Index < LocalPlayers.Num(); ++Index)
{
	ULocalPlayer LP = LocalPlayers[Index];
	if (LP == nullptr)
	{
		continue;
	}

	APlayerController PC = LP.GetPlayerController(World);
	FJsonObject Entry;
	Entry.SetStringField("name", LP.GetName());
	Entry.SetNumberField("controllerId", LP.GetControllerId());
	Entry.SetBoolField("hasPlayerController", PC != nullptr);
	Entry.SetBoolField("hasViewportClient", LP.ViewportClient != nullptr);
	LocalPlayerList.AddObject(Entry);

	if (PC == nullptr)
	{
		FJsonObject Issue;
		Issue.SetStringField("localPlayer", LP.GetName());
		Issue.SetStringField("issue", "LocalPlayerHasNoPlayerControllerInWorld");
		Issues.AddObject(Issue);
	}
}

for (int32 SubIdx = 0; SubIdx < Subsystems.Num(); ++SubIdx)
{
	UGameInstanceSubsystem Sub = Subsystems[SubIdx];
	if (Sub != nullptr)
	{
		SubsystemNames.AddString(Sub.GetClass().GetName());
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("gameInstanceClass", GameInst.GetClass().GetName());
Report.SetNumberField("localPlayerCount", LocalPlayers.Num());
Report.SetNumberField("subsystemCount", SubsystemNames.Num());
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("localPlayers", LocalPlayerList);
Report.SetArrayField("subsystems", SubsystemNames);
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "GameInstance audit inspected {} local players and {} subsystems ({} issues).", LocalPlayers.Num(), SubsystemNames.Num(), Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
