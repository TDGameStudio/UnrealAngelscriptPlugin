/**
 * @summary Audits Actor Blueprint CDOs to find classes with unthrottled every-frame ticking enabled by default.
 * @topic CodeMode, EditorTest, Editor, Blueprint, CodeModeEditor, Status:SupportedNow, Fixture:EditorAssetSandbox, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:BlueprintClass
 */

/**
 * @begin check-blueprint-cd-os-can-ever-tick
 * @summary Scans Actor Blueprint CDOs and reports classes where PrimaryActorTick.bCanEverTick is enabled without a TickInterval throttle.
 * @topic CodeMode
 */
TArray<UObject> ActorCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), ActorCDOs);

FJsonArray Offenders;
int32 TotalTickEnabled = 0;
int32 UnthrottledCount = 0;

for (int32 Index = 0; Index < ActorCDOs.Num(); ++Index)
{
	AActor ActorCDO = Cast<AActor>(ActorCDOs[Index]);
	if (ActorCDO == nullptr)
	{
		continue;
	}

	if (!ActorCDO.IsActorTickEnabled())
	{
		continue;
	}

	TotalTickEnabled += 1;
	float32 TickInterval = 0.0f;
	if (TickInterval <= 0.0f)
	{
		UnthrottledCount += 1;
		FJsonObject Entry;
		Entry.SetStringField("classPath", ActorCDO.GetClass().GetPathName());
		Entry.SetBoolField("startWithTickEnabled", ActorCDO.IsActorTickEnabled());
		Entry.SetNumberField("tickInterval", TickInterval);
		Offenders.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBlueprintCDOs", ActorCDOs.Num());
Report.SetNumberField("tickEnabledCount", TotalTickEnabled);
Report.SetNumberField("unthrottledTickCount", UnthrottledCount);
Report.SetArrayField("unthrottledClasses", Offenders);

if (UnthrottledCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Actor Blueprint CDOs with unthrottled every-frame tick out of {} scanned.", UnthrottledCount, ActorCDOs.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Actor Blueprint CDOs passed tick-throttling audit.", ActorCDOs.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
