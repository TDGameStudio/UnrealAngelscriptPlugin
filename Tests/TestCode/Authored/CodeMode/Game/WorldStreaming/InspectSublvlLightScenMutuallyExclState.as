/**
 * @version v1
 * @summary Verifies that at most one lighting scenario sublevel is loaded and visible at runtime to prevent double-baked lightmap corruption.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:LevelStreaming
 *
 * inspect-sublvl-light-scen-mutually-excl-state
 */
/**
 * @begin inspect-sublvl-light-scen-mutually-excl-state
 * @summary Inspects ULevel::bIsLightingScenario on loaded runtime streaming levels via LevelStreamingDebug to enforce single-scenario exclusivity.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for lighting scenario exclusivity audit.");
}

TArray<ULevelStreaming> StreamingLevels = World.GetStreamingLevels();
int32 LightingScenarioTotal = 0;
int32 ActiveVisibleScenarios = 0;
FJsonArray ActiveScenarios;

for (int32 Idx = 0; Idx < StreamingLevels.Num(); ++Idx)
{
	ULevelStreaming Sublevel = StreamingLevels[Idx];
	if (Sublevel == nullptr || !Sublevel.IsLevelLoaded())
	{
		continue;
	}

	bool bIsLightingScenario = LevelStreamingDebug::IsLightingScenarioSublevel(Sublevel);
	if (!bIsLightingScenario)
	{
		continue;
	}

	LightingScenarioTotal += 1;
	bool bVisible = Sublevel.IsLevelVisible();
	if (bVisible)
	{
		ActiveVisibleScenarios += 1;
		FJsonObject Item;
		Item.SetStringField("packageName", f"{Sublevel.GetWorldAssetPackageFName()}");
		Item.SetBoolField("shouldBeVisible", Sublevel.ShouldBeVisible());
		ActiveScenarios.AddObject(Item);
	}
}

bool bMutuallyExclusiveValid = (ActiveVisibleScenarios <= 1);
if (!bMutuallyExclusiveValid)
{
	Warning(f"Multiple lighting scenario sublevels ({ActiveVisibleScenarios}) are visible simultaneously.");
}

FJsonObject Report;
Report.SetNumberField("loadedLightingScenarios", LightingScenarioTotal);
Report.SetNumberField("activeVisibleScenarios", ActiveVisibleScenarios);
Report.SetBoolField("mutuallyExclusiveValid", bMutuallyExclusiveValid);
Report.SetArrayField("activeScenarios", ActiveScenarios);

Log(f"Lighting scenario audit: {ActiveVisibleScenarios} visible out of {LightingScenarioTotal} loaded scenarios (valid={bMutuallyExclusiveValid}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
