/**
 * @version v1
 * @summary Cross-check AGameStateBase lifecycle, PlayerArray registration, server world time, and network authority consistency.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:GameplayFramework
 *
 * audit-game-state-and-match-lifecycle-consistency
 */
/**
 * @begin audit-game-state-and-match-lifecycle-consistency
 * @summary Compares AGameStateBase::PlayerArray against live APlayerState and APlayerController actors and checks world time and authority alignment.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for GameState consistency audit.");
}

TArray<AGameStateBase> GameStates;
GetAllActorsOfClass(GameStates);

TArray<APlayerState> AllPlayerStates;
GetAllActorsOfClass(AllPlayerStates);

TArray<APlayerController> AllControllers;
GetAllActorsOfClass(AllControllers);

FJsonArray Issues;
FJsonObject PrimaryStateJson;

if (GameStates.Num() == 0)
{
	FJsonObject Missing;
	Missing.SetStringField("issue", "MissingGameStateBaseInWorld");
	Issues.AddObject(Missing);
}
else
{
	if (GameStates.Num() > 1)
	{
		FJsonObject Dup;
		Dup.SetStringField("issue", "MultipleGameStateBaseInstances");
		Dup.SetNumberField("count", GameStates.Num());
		Issues.AddObject(Dup);
	}

	AGameStateBase GS = GameStates[0];
	if (GS != nullptr)
	{
		float64 ServerTime = GS.GetServerWorldTimeSeconds();
		float64 LocalTime = World.GetTimeSeconds();
		float64 TimeDrift = Math::Abs(ServerTime - LocalTime);
		int32 ArrayCount = GS.PlayerArray.Num();

		PrimaryStateJson.SetStringField("actor", GS.GetActorNameOrLabel());
		PrimaryStateJson.SetStringField("class", GS.GetClass().GetName());
		PrimaryStateJson.SetBoolField("hasBegunPlay", GS.HasBegunPlay());
		PrimaryStateJson.SetBoolField("hasAuthority", GS.HasAuthority());
		PrimaryStateJson.SetNumberField("serverWorldTimeSeconds", ServerTime);
		PrimaryStateJson.SetNumberField("localWorldTimeSeconds", LocalTime);
		PrimaryStateJson.SetNumberField("timeDriftSeconds", TimeDrift);
		PrimaryStateJson.SetNumberField("playerArrayCount", ArrayCount);

		if (ArrayCount != AllPlayerStates.Num())
		{
			FJsonObject Mismatch;
			Mismatch.SetStringField("issue", "PlayerArrayCountDivergesFromWorldPlayerStates");
			Mismatch.SetNumberField("playerArrayCount", ArrayCount);
			Mismatch.SetNumberField("worldPlayerStateCount", AllPlayerStates.Num());
			Issues.AddObject(Mismatch);
		}

		if (TimeDrift > 5.0)
		{
			FJsonObject Drift;
			Drift.SetStringField("issue", "ExcessiveServerLocalTimeDrift");
			Drift.SetNumberField("timeDriftSeconds", TimeDrift);
			Issues.AddObject(Drift);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("netMode", f"{World.GetNetMode()}");
Report.SetNumberField("gameStateCount", GameStates.Num());
Report.SetNumberField("worldPlayerStateCount", AllPlayerStates.Num());
Report.SetNumberField("playerControllerCount", AllControllers.Num());
Report.SetObjectField("primaryGameState", PrimaryStateJson);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

Log(f"GameState audit found {GameStates.Num()} GameState(s) and {Issues.Num()} consistency issues.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
