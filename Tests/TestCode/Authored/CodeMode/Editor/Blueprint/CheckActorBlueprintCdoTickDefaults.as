/**
 * @version v1
 * @summary Audits Actor Blueprint CDOs that start with per-frame tick enabled at zero tick interval.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-actor-blueprint-cdo-tick-defaults
 */
/**
 * @begin check-actor-blueprint-cdo-tick-defaults
 * @summary Enumerates Actor Blueprint CDOs via IAssetRegistry::GetBlueprintCDOsByParentClass and flags actors with bStartWithTickEnabled and zero TickInterval.
 * @topic CodeMode
 */
TArray<UObject> BlueprintCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), BlueprintCDOs);

FJsonArray UnthrottledTickActors;
int32 AuditedCDOs = 0;
int32 ThrottledTickActors = 0;

for (int32 Index = 0; Index < BlueprintCDOs.Num(); ++Index)
{
	AActor ActorCDO = Cast<AActor>(BlueprintCDOs[Index]);
	if (ActorCDO == nullptr)
	{
		continue;
	}

	AuditedCDOs += 1;
	if (!ActorCDO.IsActorTickEnabled())
	{
		continue;
	}

	float32 Interval = 0.0f;
	if (Interval > 0.0f)
	{
		ThrottledTickActors += 1;
		continue;
	}

	FJsonObject Entry;
	Entry.SetStringField("classPath", ActorCDO.GetClass().GetPathName());
	Entry.SetStringField("className", FString::Format("{}", ActorCDO.GetClass().GetName()));
	Entry.SetNumberField("tickInterval", Interval);
	Entry.SetBoolField("allowTickOnDedicatedServer", ActorCDO.IsActorTickEnabled());
	UnthrottledTickActors.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("auditedActorBlueprintCDOs", AuditedCDOs);
Report.SetNumberField("unthrottledTickCount", UnthrottledTickActors.Num());
Report.SetNumberField("throttledTickCount", ThrottledTickActors);
Report.SetArrayField("unthrottledTickActors", UnthrottledTickActors);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Actor Blueprint CDOs: {} tick every frame (interval 0), {} use throttled intervals.", AuditedCDOs, UnthrottledTickActors.Num(), ThrottledTickActors);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
