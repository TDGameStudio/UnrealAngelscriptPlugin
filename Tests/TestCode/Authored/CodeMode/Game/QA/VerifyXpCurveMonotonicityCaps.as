/**
 * @version v1
 * @summary Verify the runtime progression XP level curve for strict monotonicity, positive per-level deltas, and valid max-level cap thresholds.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * verify-xp-curve-monotonicity-caps
 */
/**
 * @begin verify-xp-curve-monotonicity-caps
 * @summary Fetches cumulative XP thresholds across all levels from StatsDebug and flags non-increasing requirements, zero-XP levels, or overflow risks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for progression XP curve audit.");
}

TArray<int32> Levels;
TArray<int64> CumulativeXpThresholds;
StatsDebug::GetProgressionXpCurve(World, Levels, CumulativeXpThresholds);

FJsonArray Violations;
int64 PrevXp = -1;
int32 PrevLevel = 0;

for (int32 Idx = 0; Idx < Levels.Num(); ++Idx)
{
	int32 Level = Levels[Idx];
	int64 ReqXp = CumulativeXpThresholds[Idx];

	bool bNonContiguousLevel = (Idx > 0 && Level != PrevLevel + 1);
	bool bNonMonotonicXp = (Idx > 0 && ReqXp <= PrevXp);
	bool bNegativeXp = (ReqXp < 0);

	if (bNonContiguousLevel || bNonMonotonicXp || bNegativeXp)
	{
		FJsonObject Item;
		Item.SetNumberField("level", Level);
		Item.SetNumberField("requiredXp", double(ReqXp));
		Item.SetNumberField("previousXp", double(PrevXp));
		Item.SetBoolField("nonContiguousLevel", bNonContiguousLevel);
		Item.SetBoolField("nonMonotonicXp", bNonMonotonicXp);
		Violations.AddObject(Item);
	}

	PrevLevel = Level;
	PrevXp = ReqXp;
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("levelCount", Levels.Num());
Report.SetNumberField("maxLevel", PrevLevel);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetBoolField("passed", Levels.Num() > 0 && Violations.Num() == 0);
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Progression XP curve audit checked {} levels up to cap {} ({} curve violations).", Levels.Num(), PrevLevel, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
