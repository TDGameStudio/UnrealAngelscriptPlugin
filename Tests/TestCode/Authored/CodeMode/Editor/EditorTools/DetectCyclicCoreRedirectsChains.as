/**
 * @version v1
 * @summary Builds a flat redirect graph from FCoreRedirects entries to detect cyclic redirector loops and multi-hop redirect chains.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * detect-cyclic-core-redirects-chains
 */
/**
 * @begin detect-cyclic-core-redirects-chains
 * @summary Traverses OldName-to-NewName CoreRedirects mappings to flag cycles and multi-hop chains that degrade package load performance.
 * @topic CodeMode
 */
TArray<FCoreRedirectEntry> Entries;
CoreRedirects::GetAllRedirectEntries(Entries);

TMap<FString, FString> NextTarget;
for (int32 i = 0; i < Entries.Num(); ++i)
{
	FString Key = FString::Format("{}:{}", Entries[i].RedirectType, Entries[i].OldName);
	FString Val = FString::Format("{}:{}", Entries[i].RedirectType, Entries[i].NewName);
	NextTarget.Add(Key, Val);
}

FJsonArray Cycles;
FJsonArray MultiHopChains;
int32 MaxChainDepth = 0;

for (auto& __Pair : NextTarget)
{
	auto StartKey = __Pair.Key;
	auto FirstHop = __Pair.Value;
	TMap<FString, bool> Visited;
	Visited.Add(StartKey, true);
	FString Current = FirstHop;
	int32 Depth = 1;
	bool bIsCycle = false;

	while (NextTarget.Contains(Current))
	{
		if (Visited.Contains(Current))
		{
			bIsCycle = true;
			break;
		}
		Visited.Add(Current, true);
		Current = NextTarget[Current];
		Depth += 1;
		if (Depth > 16)
		{
			bIsCycle = true;
			break;
		}
	}

	if (Depth > MaxChainDepth)
	{
		MaxChainDepth = Depth;
	}

	if (bIsCycle)
	{
		FJsonObject CycleObj;
		CycleObj.SetStringField("start", StartKey);
		CycleObj.SetStringField("loopNode", Current);
		CycleObj.SetNumberField("steps", Depth);
		Cycles.AddObject(CycleObj);
	}
	else if (Depth > 1)
	{
		FJsonObject ChainObj;
		ChainObj.SetStringField("start", StartKey);
		ChainObj.SetStringField("finalTarget", Current);
		ChainObj.SetNumberField("hops", Depth);
		MultiHopChains.AddObject(ChainObj);
	}
}

FJsonObject Report;
Report.SetBoolField("passed", Cycles.Num() == 0);
Report.SetNumberField("totalMappings", NextTarget.Num());
Report.SetNumberField("maxChainDepth", MaxChainDepth);
Report.SetNumberField("cycleCount", Cycles.Num());
Report.SetNumberField("multiHopCount", MultiHopChains.Num());
Report.SetArrayField("cycles", Cycles);
Report.SetArrayField("multiHopChains", MultiHopChains);

if (Cycles.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} cyclic CoreRedirects chains that can cause infinite lookup loops.", Cycles.Num());
}
UE_LOGFMT(LogAngelscript, Log, "Analyzed {} CoreRedirects mappings: {} cycles, {} multi-hop chains.", NextTarget.Num(), Cycles.Num(), MultiHopChains.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
