/**
 * @version v1
 * @summary Audits replicated Actor Blueprint CDOs for excessive NetUpdateFrequency or unconfigured MinNetUpdateFrequency budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BlueprintClass
 *
 * check-blueprint-cdo-net-update-frequency
 */
/**
 * @begin check-blueprint-cdo-net-update-frequency
 * @summary Checks replicated Actor Blueprint CDOs against a 60 Hz maximum NetUpdateFrequency budget and flags misconfigured classes.
 * @topic CodeMode
 */
const float32 MaxAllowedFrequency = 60.0f;

TArray<UObject> ActorCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), ActorCDOs);

FJsonArray Violations;
int32 ReplicatedCount = 0;

for (int32 Index = 0; Index < ActorCDOs.Num(); ++Index)
{
	AActor ActorCDO = Cast<AActor>(ActorCDOs[Index]);
	if (ActorCDO == nullptr || !ActorCDO.GetIsReplicated())
	{
		continue;
	}

	ReplicatedCount += 1;
	float32 UpdateFreq = ActorCDO.GetNetUpdateFrequency();
	float32 MinFreq = UpdateFreq * 0.1f;

	bool bExceedsBudget = UpdateFreq > MaxAllowedFrequency;
	bool bInvalidMinFreq = MinFreq > UpdateFreq || MinFreq <= 0.0f;

	if (bExceedsBudget || bInvalidMinFreq)
	{
		FJsonObject Item;
		Item.SetStringField("classPath", ActorCDO.GetClass().GetPathName());
		Item.SetNumberField("netUpdateFrequency", UpdateFreq);
		Item.SetNumberField("minNetUpdateFrequency", MinFreq);
		Item.SetBoolField("exceedsBudget", bExceedsBudget);
		Item.SetBoolField("invalidMinFrequency", bInvalidMinFreq);
		Violations.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("replicatedBlueprintCount", ReplicatedCount);
Report.SetNumberField("maxAllowedFrequency", MaxAllowedFrequency);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Audited {} replicated Blueprint CDOs; detected {} NetUpdateFrequency budget violations.", ReplicatedCount, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
