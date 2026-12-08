/**
 * @version v1
 * @summary Audit actors using RegisteredSubObjectList versus legacy ReplicateSubobjects overrides and flag subobject list bloat.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * list-registered-subobject-list-bloat
 */
/**
 * @begin list-registered-subobject-list-bloat
 * @summary Inspect AActor FSubObjectRegistry entries and IsUsingRegisteredSubObjectList flags to find bloated lists and legacy overrides.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for registered subobject list audit.");
}

const int32 SubObjectBloatThreshold = 24;
TArray<FActorSubObjectListStat> ActorStats = NetDebug::GetRegisteredSubObjectListStats(World);

int32 UsingRegisteredListCount = 0;
int32 LegacyOverrideCount = 0;
int32 TotalRegisteredSubObjects = 0;
FJsonArray BloatedActors;

for (int32 Idx = 0; Idx < ActorStats.Num(); ++Idx)
{
	FActorSubObjectListStat Stat = ActorStats[Idx];
	TotalRegisteredSubObjects += Stat.RegisteredSubObjectCount;

	if (Stat.bUsesRegisteredSubObjectList)
	{
		UsingRegisteredListCount += 1;
	}
	else if (Stat.bOverridesLegacyReplicateSubobjects)
	{
		LegacyOverrideCount += 1;
	}

	if (Stat.RegisteredSubObjectCount >= SubObjectBloatThreshold || Stat.bOverridesLegacyReplicateSubobjects)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Stat.ActorName);
		Item.SetStringField("class", Stat.ActorClassName);
		Item.SetBoolField("usesRegisteredList", Stat.bUsesRegisteredSubObjectList);
		Item.SetBoolField("legacyOverride", Stat.bOverridesLegacyReplicateSubobjects);
		Item.SetNumberField("registeredSubObjects", Stat.RegisteredSubObjectCount);
		Item.SetNumberField("replicatedComponents", Stat.ReplicatedComponentCount);
		BloatedActors.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("replicatedActorsInspected", ActorStats.Num());
Report.SetNumberField("usingRegisteredSubObjectList", UsingRegisteredListCount);
Report.SetNumberField("legacyReplicateSubobjectsCount", LegacyOverrideCount);
Report.SetNumberField("totalRegisteredSubObjects", TotalRegisteredSubObjects);
Report.SetArrayField("flaggedActors", BloatedActors);

UE_LOGFMT(LogAngelscript, Log, "SubObject lists: {} modern, {} legacy overrides, {} total subobjects, {} flagged.", UsingRegisteredListCount, LegacyOverrideCount, TotalRegisteredSubObjects, BloatedActors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
