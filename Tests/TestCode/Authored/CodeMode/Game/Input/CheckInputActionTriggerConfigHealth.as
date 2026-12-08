/**
 * @version v1
 * @summary Audits UInputTrigger stacks on UInputAction assets and mapping overrides for invalid thresholds, zero hold durations, and null chord targets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EnhancedInput
 *
 * check-input-action-trigger-config-health
 */
/**
 * @begin check-input-action-trigger-config-health
 * @summary Inspects UInputTrigger instances on UInputAction assets to detect out-of-range ActuationThreshold values, zero HoldTimeThreshold, and unbound ChordAction pointers.
 * @topic CodeMode
 */
TArray<FAssetData> ActionAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/EnhancedInput"), FName("InputAction")), ActionAssets);

FJsonArray TriggerIssues;
int32 InspectedActions = 0;
int32 InspectedTriggers = 0;

for (int32 i = 0; i < ActionAssets.Num(); ++i)
{
	UInputAction Action = Cast<UInputAction>(ActionAssets[i].GetAsset());
	if (Action == nullptr)
	{
		continue;
	}

	InspectedActions++;
	FString ActionPath = Action.GetPathName();

	for (int32 t = 0; t < Action.Triggers.Num(); ++t)
	{
		UInputTrigger Trigger = Action.Triggers[t];
		if (Trigger == nullptr)
		{
			FJsonObject NullTrig;
			NullTrig.SetStringField("action", ActionPath);
			NullTrig.SetNumberField("triggerIndex", t);
			NullTrig.SetStringField("issue", "NullTriggerEntry");
			TriggerIssues.AddObject(NullTrig);
			continue;
		}

		InspectedTriggers++;
		if (Trigger.ActuationThreshold <= 0.0f || Trigger.ActuationThreshold > 1.0f)
		{
			FJsonObject BadThreshold;
			BadThreshold.SetStringField("action", ActionPath);
			BadThreshold.SetStringField("triggerClass", Trigger.GetClass().GetName());
			BadThreshold.SetNumberField("actuationThreshold", Trigger.ActuationThreshold);
			BadThreshold.SetStringField("issue", "InvalidActuationThreshold");
			TriggerIssues.AddObject(BadThreshold);
		}

		UInputTriggerHold HoldTrig = Cast<UInputTriggerHold>(Trigger);
		if (HoldTrig != nullptr && HoldTrig.HoldTimeThreshold <= 0.01f)
		{
			FJsonObject BadHold;
			BadHold.SetStringField("action", ActionPath);
			BadHold.SetStringField("triggerClass", Trigger.GetClass().GetName());
			BadHold.SetNumberField("holdTimeThreshold", HoldTrig.HoldTimeThreshold);
			BadHold.SetStringField("issue", "NearZeroHoldDuration");
			TriggerIssues.AddObject(BadHold);
		}

		UInputTriggerChordAction ChordTrig = Cast<UInputTriggerChordAction>(Trigger);
		if (ChordTrig != nullptr && ChordTrig.ChordAction == nullptr)
		{
			FJsonObject NullChord;
			NullChord.SetStringField("action", ActionPath);
			NullChord.SetStringField("triggerClass", Trigger.GetClass().GetName());
			NullChord.SetStringField("issue", "MissingChordActionTarget");
			TriggerIssues.AddObject(NullChord);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedActions", InspectedActions);
Report.SetNumberField("inspectedTriggers", InspectedTriggers);
Report.SetNumberField("issueCount", TriggerIssues.Num());
Report.SetArrayField("triggerIssues", TriggerIssues);

UE_LOGFMT(LogAngelscript, Log, "EnhancedInput trigger audit: {} triggers across {} actions; {} configuration issues found.", InspectedTriggers, InspectedActions, TriggerIssues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
