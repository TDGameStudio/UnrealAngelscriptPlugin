/**
 * @version v1
 * @summary Inspect Iris dynamic filters such as UNetObjectGridFilter and UNetObjectConnectionFilter across replicated actors.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-iris-filtering-groups-dynamic-filters
 */
/**
 * @begin inspect-iris-filtering-groups-dynamic-filters
 * @summary Tally Iris filter assignments by filter name and flag spatial actors accidentally left unfiltered as AlwaysRelevant.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for Iris dynamic filter inspection.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr || NetDriver.GetReplicationSystem() == nullptr)
{
	Throw("Requires an active UNetDriver with Iris UReplicationSystem enabled.");
}

UReplicationSystem RepSystem = NetDriver.GetReplicationSystem();
TArray<FIrisObjectFilterAssignment> Assignments;
IrisDebug::CollectObjectFilterAssignments(RepSystem, Assignments);

TMap<FString, int32> CountByFilterName;
int32 UnfilteredCount = 0;
FJsonArray UnfilteredNonInfoActors;

for (int32 Index = 0; Index < Assignments.Num(); ++Index)
{
	FIrisObjectFilterAssignment Item = Assignments[Index];
	FString FilterName = Item.FilterName.IsEmpty() ? "None" : Item.FilterName;

	int32 Prev = 0;
	if (CountByFilterName.Find(FilterName, Prev))
	{
		CountByFilterName[FilterName] = Prev + 1;
	}
	else
	{
		CountByFilterName.Add(FilterName, 1);
	}

	if (FilterName == "None" && !Item.bIsInfoActor)
	{
		UnfilteredCount += 1;
		if (UnfilteredNonInfoActors.Num() < 32)
		{
			FJsonObject Obj;
			Obj.SetStringField("object", Item.ObjectName);
			Obj.SetStringField("class", Item.ClassName);
			Obj.SetNumberField("netRefHandleId", Item.NetRefHandleId);
			UnfilteredNonInfoActors.AddObject(Obj);
		}
	}
}

FJsonObject FilterHistogram;
for (auto& __Pair : CountByFilterName)
{
	auto FilterName = __Pair.Key;
	auto Count = __Pair.Value;
	FilterHistogram.SetNumberField(FilterName, Count);
}

FJsonObject Report;
Report.SetNumberField("totalTrackedObjects", Assignments.Num());
Report.SetNumberField("unfilteredNonInfoCount", UnfilteredCount);
Report.SetObjectField("countsByFilter", FilterHistogram);
Report.SetArrayField("unfilteredNonInfoSamples", UnfilteredNonInfoActors);

UE_LOGFMT(LogAngelscript, Log, "Iris filter audit: {} objects across {} filters ({} unfiltered non-Info actors).", Assignments.Num(), CountByFilterName.Num(), UnfilteredCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
