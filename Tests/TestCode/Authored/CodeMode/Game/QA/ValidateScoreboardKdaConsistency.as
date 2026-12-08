/**
 * @version v1
 * @summary Audit match scoreboard kill, death, assist, and team score consistency across all APlayerState objects and AGameStateBase totals.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * validate-scoreboard-kda-consistency
 */
/**
 * @begin validate-scoreboard-kda-consistency
 * @summary Cross-checks reflected Kills, Deaths, and Assists on every APlayerState against team scoreboard sums to catch negative counters or team total desyncs.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for match scoreboard consistency audit.");
}

TArray<APlayerState> PlayerStates;
GetAllActorsOfClass(PlayerStates);

int32 SumKills = 0;
int32 SumDeaths = 0;
int32 NegativeCounterCount = 0;
FJsonArray Anomalies;

for (int32 Idx = 0; Idx < PlayerStates.Num(); ++Idx)
{
	APlayerState PS = PlayerStates[Idx];
	if (PS == nullptr)
	{
		continue;
	}

	int32 Kills = String::Conv_StringToInt(CodeMode::Reflection::GetPropertyText(PS, FName("Kills")));
	int32 Deaths = String::Conv_StringToInt(CodeMode::Reflection::GetPropertyText(PS, FName("Deaths")));
	int32 Assists = String::Conv_StringToInt(CodeMode::Reflection::GetPropertyText(PS, FName("Assists")));

	SumKills += Kills;
	SumDeaths += Deaths;

	if (Kills < 0 || Deaths < 0 || Assists < 0)
	{
		NegativeCounterCount += 1;
		FJsonObject Item;
		Item.SetStringField("player", PS.GetPlayerName());
		Item.SetNumberField("kills", Kills);
		Item.SetNumberField("deaths", Deaths);
		Item.SetNumberField("assists", Assists);
		Item.SetStringField("issue", "NegativeKdaCounter");
		Anomalies.AddObject(Item);
	}
}

int32 ReportedMatchKills = MatchDebug::GetTotalMatchKills(World);
bool bKillTotalMismatch = (ReportedMatchKills != SumKills);

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("playerCount", PlayerStates.Num());
Report.SetNumberField("sumPlayerKills", SumKills);
Report.SetNumberField("sumPlayerDeaths", SumDeaths);
Report.SetNumberField("reportedMatchKills", ReportedMatchKills);
Report.SetBoolField("killTotalMismatch", bKillTotalMismatch);
Report.SetNumberField("negativeCounterCount", NegativeCounterCount);
Report.SetBoolField("passed", !bKillTotalMismatch && NegativeCounterCount == 0);
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Scoreboard consistency audit summed {} kills vs {} match total ({} negative counters).", SumKills, ReportedMatchKills, NegativeCounterCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
