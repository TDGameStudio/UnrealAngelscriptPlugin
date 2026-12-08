/**
 * @version v1
 * @summary Inspects active StateTree state hierarchies and schema bindings across all runtime StateTreeComponents via StateTreeDebug.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-state-tree-active-state-chains
 */
/**
 * @begin inspect-state-tree-active-state-chains
 * @summary Calls StateTreeDebug::GetActiveStates on all actors hosting UStateTreeComponent to build a leaf-state histogram and trace dump.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for StateTree active chain inspection.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

TMap<FString, int32> LeafStateHistogram;
FJsonArray ActiveInstances;
int32 RunningCount = 0;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UStateTreeComponent> STComps;
	Actor.GetComponentsByClass(STComps);
	for (int32 CompIdx = 0; CompIdx < STComps.Num(); ++CompIdx)
	{
		UStateTreeComponent STComp = STComps[CompIdx];
		if (STComp == nullptr)
		{
			continue;
		}

		FStateTreeActiveStateReport Info = StateTreeDebug::GetActiveStates(STComp);
		if (!Info.bIsRunning)
		{
			continue;
		}

		RunningCount += 1;
		int32 Hits = 0;
		LeafStateHistogram.Find(Info.ActiveLeafStateName, Hits);
		LeafStateHistogram.Add(Info.ActiveLeafStateName, Hits + 1);

		FJsonObject Entry;
		Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
		Entry.SetStringField("stateTreeAsset", Info.AssetName);
		Entry.SetStringField("stateChain", Info.ActiveStateChainPath);
		Entry.SetStringField("leafState", Info.ActiveLeafStateName);
		Entry.SetNumberField("activeDepth", Info.ActiveStateDepth);
		ActiveInstances.AddObject(Entry);
	}
}

FJsonObject LeafDistJson;
for (auto& __Pair : LeafStateHistogram)
{
	auto LeafName = __Pair.Key;
	auto LeafCount = __Pair.Value;
	LeafDistJson.SetNumberField(LeafName, LeafCount);
}

FJsonObject Report;
Report.SetNumberField("runningStateTrees", RunningCount);
Report.SetObjectField("leafStateDistribution", LeafDistJson);
Report.SetArrayField("activeInstances", ActiveInstances);

UE_LOGFMT(LogAngelscript, Log, "StateTree active chain inspection: {} running instances across {} leaf states.", RunningCount, LeafStateHistogram.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
