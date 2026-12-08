/**
 * @version v1
 * @summary Audit FFastArraySerializer IDCounter growth, ItemMap slack, and replication key drift over long server sessions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-fast-array-tombstone-and-id-bloat
 */
/**
 * @begin check-fast-array-tombstone-and-id-bloat
 * @summary Inspect internal FastArraySerializer ItemMap capacity versus active Items count and IDCounter magnitude on long-lived actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for FastArray IDCounter and ItemMap slack audit.");
}

TArray<FFastArrayInternalHealth> HealthList = NetDebug::InspectFastArrayInternals(World);

const int32 HighIdCounterWarning = 100000;
const float32 ExcessiveMapSlackRatio = 4.0f;
int32 HighIdCount = 0;
int32 BloatedMapCount = 0;
FJsonArray FlaggedInstances;

for (int32 Idx = 0; Idx < HealthList.Num(); ++Idx)
{
	FFastArrayInternalHealth H = HealthList[Idx];
	float32 SlackRatio = H.ActiveItemCount > 0
		? float32(H.ItemMapAllocatedSlack) / float32(H.ActiveItemCount)
		: float32(H.ItemMapAllocatedSlack);

	bool bIdHigh = H.IdCounter >= HighIdCounterWarning;
	bool bMapBloated = H.ItemMapAllocatedSlack >= 64 && SlackRatio >= ExcessiveMapSlackRatio;

	if (bIdHigh)
	{
		HighIdCount += 1;
	}
	if (bMapBloated)
	{
		BloatedMapCount += 1;
	}

	if (bIdHigh || bMapBloated || H.PendingDeletedCount > 32)
	{
		FJsonObject Item;
		Item.SetStringField("actor", H.OwnerActorName);
		Item.SetStringField("property", H.PropertyName);
		Item.SetNumberField("activeItems", H.ActiveItemCount);
		Item.SetNumberField("itemMapCapacity", H.ItemMapAllocatedSlack);
		Item.SetNumberField("idCounter", H.IdCounter);
		Item.SetNumberField("pendingTombstones", H.PendingDeletedCount);
		FlaggedInstances.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedFastArrays", HealthList.Num());
Report.SetNumberField("highIdCounterCount", HighIdCount);
Report.SetNumberField("bloatedItemMapCount", BloatedMapCount);
Report.SetArrayField("flaggedInstances", FlaggedInstances);

UE_LOGFMT(LogAngelscript, Log, "FastArray internals: {} checked, {} high IDCounter, {} bloated ItemMaps.", HealthList.Num(), HighIdCount, BloatedMapCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
