/**
 * @version v1
 * @summary Detect Iris subobjects whose filter or group membership diverges from their owning root actor.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-iris-subobject-owner-filter-mismatch
 */
/**
 * @begin detect-iris-subobject-owner-filter-mismatch
 * @summary Cross-check Iris subobject filter handles and group assignments against root actor filter states to uncover orphaned replication entries.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for Iris subobject filter mismatch check.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

UReplicationSystem RepSystem = NetDriver.GetReplicationSystem();
if (RepSystem == nullptr)
{
	Throw("Iris UReplicationSystem is not enabled.");
}

TArray<FIrisSubObjectFilterPair> Pairs = IrisDebug::GetSubObjectFilterPairs(RepSystem);

int32 MatchedCount = 0;
int32 OrphanedRootCount = 0;
FJsonArray MismatchedSubObjects;

for (int32 Idx = 0; Idx < Pairs.Num(); ++Idx)
{
	FIrisSubObjectFilterPair Pair = Pairs[Idx];
	if (!Pair.bRootObjectValid)
	{
		OrphanedRootCount += 1;
	}

	if (!Pair.bRootObjectValid || Pair.SubObjectFilterHandle != Pair.RootFilterHandle || Pair.bConditionMismatch)
	{
		FJsonObject Item;
		Item.SetStringField("subObject", Pair.SubObjectName);
		Item.SetStringField("rootActor", Pair.RootActorName);
		Item.SetBoolField("rootValid", Pair.bRootObjectValid);
		Item.SetNumberField("subObjectFilterHandle", Pair.SubObjectFilterHandle);
		Item.SetNumberField("rootFilterHandle", Pair.RootFilterHandle);
		Item.SetBoolField("conditionMismatch", Pair.bConditionMismatch);
		MismatchedSubObjects.AddObject(Item);
	}
	else
	{
		MatchedCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("evaluatedSubObjects", Pairs.Num());
Report.SetNumberField("matchedCount", MatchedCount);
Report.SetNumberField("orphanedRootCount", OrphanedRootCount);
Report.SetArrayField("mismatchedSubObjects", MismatchedSubObjects);

UE_LOGFMT(LogAngelscript, Log, "Iris subobject filter parity: {}/{} matched, {} orphaned roots, {} mismatches.", MatchedCount, Pairs.Num(), OrphanedRootCount, MismatchedSubObjects.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
