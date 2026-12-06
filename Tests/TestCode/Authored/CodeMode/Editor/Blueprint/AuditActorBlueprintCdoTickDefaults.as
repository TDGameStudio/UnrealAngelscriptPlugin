/**
 * @version v1
 * @summary Audits Actor Blueprint CDOs that start with per-frame tick enabled at zero tick interval.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:AssetRegistry
 *
 * audit-actor-blueprint-cdo-tick-defaults
 */
/**
 * @begin audit-actor-blueprint-cdo-tick-defaults
 * @summary Enumerates Actor Blueprint CDOs via AssetRegistry::GetBlueprintCDOsByParentClass and flags actors with bStartWithTickEnabled and zero TickInterval.
 * @topic CodeMode
 */
TArray<UObject> BlueprintCDOs;
AssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), BlueprintCDOs);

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
	if (!ActorCDO.PrimaryActorTick.bCanEverTick || !ActorCDO.PrimaryActorTick.bStartWithTickEnabled)
	{
		continue;
	}

	float32 Interval = ActorCDO.PrimaryActorTick.TickInterval;
	if (Interval > 0.0f)
	{
		ThrottledTickActors += 1;
		continue;
	}

	FJsonObject Entry;
	Entry.SetStringField("classPath", ActorCDO.GetClass().GetPathName());
	Entry.SetStringField("className", f"{ActorCDO.GetClass().GetName()}");
	Entry.SetNumberField("tickInterval", Interval);
	Entry.SetBoolField("allowTickOnDedicatedServer", ActorCDO.PrimaryActorTick.bAllowTickOnDedicatedServer);
	UnthrottledTickActors.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("auditedActorBlueprintCDOs", AuditedCDOs);
Report.SetNumberField("unthrottledTickCount", UnthrottledTickActors.Num());
Report.SetNumberField("throttledTickCount", ThrottledTickActors);
Report.SetArrayField("unthrottledTickActors", UnthrottledTickActors);

Log(f"Audited {AuditedCDOs} Actor Blueprint CDOs: {UnthrottledTickActors.Num()} tick every frame (interval 0), {ThrottledTickActors} use throttled intervals.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
