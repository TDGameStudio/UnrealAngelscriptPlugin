/**
 * @version v1
 * @summary Analyzes the AngelScript module import graph via UAngelscriptInspectionToolset to detect high-fanout hubs and mutual dependency pairs.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ToolsetDiagnostics
 *
 * inspect-module-dependency-graph-and-cycles
 */
/**
 * @begin inspect-module-dependency-graph-and-cycles
 * @summary Collects directed module dependency edges from UAngelscriptInspectionToolset, computes fan-in and fan-out degrees, and flags mutual cycles.
 * @topic CodeMode
 */
TArray<FAngelscriptModuleDependencyEdge> Edges;
UAngelscriptInspectionToolset::GetModuleDependencyEdges(Edges);

TMap<FString, int32> OutDegree;
TMap<FString, int32> InDegree;
TMap<FString, bool> EdgeLookup;

for (int32 Index = 0; Index < Edges.Num(); ++Index)
{
	FString FromMod = Edges[Index].ImporterModule;
	FString ToMod = Edges[Index].ImportedModule;

	int32 OutPrev = OutDegree.Contains(FromMod) ? OutDegree[FromMod] : 0;
	OutDegree.Add(FromMod, OutPrev + 1);

	int32 InPrev = InDegree.Contains(ToMod) ? InDegree[ToMod] : 0;
	InDegree.Add(ToMod, InPrev + 1);

	EdgeLookup.Add(FString::Format("{}=>{}", FromMod, ToMod), true);
}

FJsonArray MutualCycles;
for (int32 Index = 0; Index < Edges.Num(); ++Index)
{
	FString FromMod = Edges[Index].ImporterModule;
	FString ToMod = Edges[Index].ImportedModule;
	if (FromMod < ToMod && EdgeLookup.Contains(FString::Format("{}=>{}", ToMod, FromMod)))
	{
		FJsonObject Pair;
		Pair.SetStringField("moduleA", FromMod);
		Pair.SetStringField("moduleB", ToMod);
		MutualCycles.AddObject(Pair);
		UE_LOGFMT(LogAngelscript, Warning, "Mutual AngelScript module import cycle detected between {} and {}.", FromMod, ToMod);
	}
}

FJsonArray HighFanInHubs;
for (auto& __Pair : InDegree)
{
	auto ModName = __Pair.Key;
	auto DepCount = __Pair.Value;
	if (DepCount >= 10 && HighFanInHubs.Num() < 40)
	{
		FJsonObject Hub;
		Hub.SetStringField("moduleName", ModName);
		Hub.SetNumberField("inDegree", DepCount);
		Hub.SetNumberField("outDegree", OutDegree.Contains(ModName) ? OutDegree[ModName] : 0);
		HighFanInHubs.AddObject(Hub);
	}
}

FJsonObject Report;
Report.SetNumberField("totalEdges", Edges.Num());
Report.SetNumberField("uniqueImporters", OutDegree.Num());
Report.SetNumberField("uniqueImported", InDegree.Num());
Report.SetNumberField("mutualCycleCount", MutualCycles.Num());
Report.SetArrayField("mutualCycles", MutualCycles);
Report.SetArrayField("highFanInHubs", HighFanInHubs);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} module dependency edges ({} high-fanin hubs, {} mutual cycles).", Edges.Num(), HighFanInHubs.Num(), MutualCycles.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
