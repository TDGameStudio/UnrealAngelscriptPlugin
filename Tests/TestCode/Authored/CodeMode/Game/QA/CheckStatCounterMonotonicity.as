/**
 * @version v1
 * @summary Audit live player achievement progress and monotonic lifetime stat counters to detect negative values, regressions, or >100% progress.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-stat-counter-monotonicity
 */
/**
 * @begin check-stat-counter-monotonicity
 * @summary Compares live monotonic stat counters and achievement percentages via StatsDebug against session watermarks to catch counter rollbacks or NaN progress.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for achievement and stat counter audit.");
}

TArray<APlayerState> PlayerStates;
GetAllActorsOfClass(PlayerStates);

FJsonArray Regressions;
int32 StatsAudited = 0;

for (int32 PIdx = 0; PIdx < PlayerStates.Num(); ++PIdx)
{
	APlayerState PS = PlayerStates[PIdx];
	if (PS == nullptr)
	{
		continue;
	}

	TArray<FName> StatIds;
	TArray<double> CurrentValues;
	TArray<double> MaxBounds;
	StatsDebug::GetMonotonicPlayerStats(PS, StatIds, CurrentValues, MaxBounds);

	for (int32 SIdx = 0; SIdx < StatIds.Num(); ++SIdx)
	{
		StatsAudited += 1;
		double Val = CurrentValues[SIdx];
		double MaxVal = MaxBounds[SIdx];
		FString WatermarkKey = FString::Format("QA.StatWatermark.{}.{}", PS.GetPlayerId(), StatIds[SIdx]);

		bool bNegativeOrNan = !FMath::IsFinite(Val) || Val < 0.0;
		bool bExceedsBound = MaxVal > 0.0 && Val > MaxVal + 0.001;
		bool bRegressed = false;
		double PrevVal = 0.0;

		if (CodeMode::SessionHas(WatermarkKey))
		{
			PrevVal = String::Conv_StringToDouble(CodeMode::SessionGet(WatermarkKey));
			if (Val < PrevVal - 0.001)
			{
				bRegressed = true;
			}
		}
		CodeMode::SessionSet(WatermarkKey, FString::Format("{}", Val));

		if (bNegativeOrNan || bExceedsBound || bRegressed)
		{
			FJsonObject Item;
			Item.SetStringField("player", PS.GetPlayerName());
			Item.SetStringField("statId", StatIds[SIdx].ToString());
			Item.SetNumberField("currentValue", Val);
			Item.SetNumberField("previousWatermark", PrevVal);
			Item.SetBoolField("regressed", bRegressed);
			Item.SetBoolField("outOfBounds", bNegativeOrNan || bExceedsBound);
			Regressions.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("statsAudited", StatsAudited);
Report.SetNumberField("regressionCount", Regressions.Num());
Report.SetBoolField("passed", Regressions.Num() == 0);
Report.SetArrayField("regressions", Regressions);

UE_LOGFMT(LogAngelscript, Log, "Monotonic stats audit checked {} counters ({} regressions or bound errors).", StatsAudited, Regressions.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
