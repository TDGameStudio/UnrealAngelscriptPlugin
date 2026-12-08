/**
 * @version v1
 * @summary Inspects ASmartObjectPersistentCollection actors and USmartObjectSubsystem registration parity across streaming levels.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:SmartObjects
 *
 * inspect-smart-object-collection-registration
 */
/**
 * @begin inspect-smart-object-collection-registration
 * @summary Audits persistent SmartObject collections for unbuilt spatial data, empty entry lists, or unregistered runtime state.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for SmartObject collection audit.");
}

USmartObjectSubsystem SOSubsystem = SmartObjectDebug::GetSubsystem(World);
if (SOSubsystem == nullptr)
{
	Throw("USmartObjectSubsystem is not active in the current world.");
}

TArray<FSmartObjectCollectionAuditInfo> Collections;
SmartObjectDebug::GetRegisteredCollections(SOSubsystem, Collections);

int32 TotalCollectionEntries = 0;
FJsonArray ProblemCollections;

for (int32 Index = 0; Index < Collections.Num(); ++Index)
{
	FSmartObjectCollectionAuditInfo Coll = Collections[Index];
	TotalCollectionEntries += Coll.EntryCount;

	if (!Coll.bIsRegistered || !Coll.bHasValidSpacePartition || Coll.EntryCount == 0)
	{
		FJsonObject Item;
		Item.SetStringField("collectionName", Coll.CollectionName);
		Item.SetStringField("levelName", Coll.OwningLevelName);
		Item.SetNumberField("entryCount", Coll.EntryCount);
		Item.SetBoolField("isRegistered", Coll.bIsRegistered);
		Item.SetBoolField("hasValidSpacePartition", Coll.bHasValidSpacePartition);
		ProblemCollections.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "SmartObject collection {} has issue: entries={}, partitionValid={}.", Coll.CollectionName, Coll.EntryCount, Coll.bHasValidSpacePartition);
	}
}

FJsonObject Report;
Report.SetNumberField("collectionCount", Collections.Num());
Report.SetNumberField("totalEntries", TotalCollectionEntries);
Report.SetNumberField("problemCollectionCount", ProblemCollections.Num());
Report.SetArrayField("problemCollections", ProblemCollections);

UE_LOGFMT(LogAngelscript, Log, "SmartObject collection audit: {} collections, {} entries, {} flagged.", Collections.Num(), TotalCollectionEntries, ProblemCollections.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
