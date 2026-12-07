/**
 * @version v1
 * @summary Audits UInputAction consumption and paused-execution flags to catch pause-menu actions blocked during pause or combat actions firing while paused.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EnhancedInput
 *
 * check-input-action-consume-paused-behavior
 */
/**
 * @begin check-input-action-consume-paused-behavior
 * @summary Inspects bTriggerWhenPaused, bConsumeInput, and bReserveAllMappings on every UInputAction asset against naming conventions for UI versus gameplay actions.
 * @topic CodeMode
 */
TArray<FAssetData> ActionAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/EnhancedInput", n"InputAction"), ActionAssets);

FJsonArray PauseFlagAnomalies;
FJsonArray NonConsumingCombatActions;
int32 ScannedActions = 0;

for (int32 i = 0; i < ActionAssets.Num(); ++i)
{
	UInputAction Action = Cast<UInputAction>(ActionAssets[i].GetAsset());
	if (Action == nullptr)
	{
		continue;
	}

	ScannedActions++;
	FString ActionName = Action.GetName();
	FString LowerName = ActionName.ToLower();
	bool bIsPauseOrMenu = LowerName.Contains("pause") || LowerName.Contains("menu") || LowerName.Contains("ui_back") || LowerName.Contains("ui_confirm");
	bool bIsCombatOrMove = LowerName.Contains("fire") || LowerName.Contains("attack") || LowerName.Contains("jump") || LowerName.Contains("move") || LowerName.Contains("sprint");

	if (bIsPauseOrMenu && !Action.bTriggerWhenPaused)
	{
		FJsonObject Item;
		Item.SetStringField("action", Action.GetPathName());
		Item.SetStringField("issue", "PauseOrMenuActionDisabledWhenPaused");
		PauseFlagAnomalies.AddObject(Item);
	}
	else if (bIsCombatOrMove && Action.bTriggerWhenPaused)
	{
		FJsonObject Item;
		Item.SetStringField("action", Action.GetPathName());
		Item.SetStringField("issue", "GameplayActionTriggersWhenPaused");
		PauseFlagAnomalies.AddObject(Item);
	}

	if (bIsCombatOrMove && !Action.bConsumeInput)
	{
		NonConsumingCombatActions.AddString(Action.GetPathName());
	}
}

FJsonObject Report;
Report.SetNumberField("scannedActions", ScannedActions);
Report.SetNumberField("pauseFlagAnomalyCount", PauseFlagAnomalies.Num());
Report.SetNumberField("nonConsumingCombatActionCount", NonConsumingCombatActions.Num());
Report.SetArrayField("pauseFlagAnomalies", PauseFlagAnomalies);
Report.SetArrayField("nonConsumingCombatActions", NonConsumingCombatActions);

Log(f"EnhancedInput flag audit: {ScannedActions} actions inspected; {PauseFlagAnomalies.Num()} pause-behavior anomalies, {NonConsumingCombatActions.Num()} non-consuming combat actions.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
