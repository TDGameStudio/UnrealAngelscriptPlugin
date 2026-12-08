/**
 * @version v1
 * @summary Searches registered console variables by prefix safely without triggering auto-registration of misspelled CVar names.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * search-cvars-by-prefix-without-auto-register
 */
/**
 * @begin search-cvars-by-prefix-without-auto-register
 * @summary Queries IConsoleManager via Console::ListCVars and Console::FindCVar to match prefixes and reject unregistered typos cleanly.
 * @topic CodeMode
 */
TArray<FString> TargetPrefixes;
TargetPrefixes.Add("r.Lumen.");
TargetPrefixes.Add("r.Nanite.");
TargetPrefixes.Add("r.Shadow.Virtual.");

TArray<FString> CandidateTypoProbes;
CandidateTypoProbes.Add("r.Lumen.DifuseIndirect.Allow");
CandidateTypoProbes.Add("r.Nanite.MaxPixelPerEdge");
CandidateTypoProbes.Add("r.ScreenPercentage");

TMap<FString, int32> PrefixCounts;
FJsonArray MatchedSamples;
int32 TotalMatched = 0;

for (int32 PrefixIdx = 0; PrefixIdx < TargetPrefixes.Num(); ++PrefixIdx)
{
	FString Prefix = TargetPrefixes[PrefixIdx];
	TArray<FConsoleVariableInfo> FoundCVars;
	Console::ListCVars(Prefix, FoundCVars);
	PrefixCounts.Add(Prefix, FoundCVars.Num());
	TotalMatched += FoundCVars.Num();

	int32 SampleCap = FoundCVars.Num() < 8 ? FoundCVars.Num() : 8;
	for (int32 Idx = 0; Idx < SampleCap; ++Idx)
	{
		FConsoleVariableInfo Info = FoundCVars[Idx];
		FJsonObject Entry;
		Entry.SetStringField("prefix", Prefix);
		Entry.SetStringField("name", Info.Name);
		Entry.SetStringField("value", Info.StringValue);
		Entry.SetStringField("setBy", Info.PriorityName);
		MatchedSamples.AddObject(Entry);
	}
}

FJsonArray ProbeResults;
int32 MissingCount = 0;
for (int32 ProbeIdx = 0; ProbeIdx < CandidateTypoProbes.Num(); ++ProbeIdx)
{
	FString ProbeName = CandidateTypoProbes[ProbeIdx];
	FConsoleVariableInfo ProbeInfo;
	bool bExists = Console::FindCVar(ProbeName, ProbeInfo);

	FJsonObject ProbeEntry;
	ProbeEntry.SetStringField("name", ProbeName);
	ProbeEntry.SetBoolField("exists", bExists);
	if (bExists)
	{
		ProbeEntry.SetStringField("value", ProbeInfo.StringValue);
	}
	else
	{
		MissingCount += 1;
		UE_LOGFMT(LogAngelscript, Warning, "Skipped unregistered CVar candidate without auto-registering: {}", ProbeName);
	}
	ProbeResults.AddObject(ProbeEntry);
}

FJsonObject PrefixSummary;
for (auto& __Pair : PrefixCounts)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	PrefixSummary.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetNumberField("totalMatched", TotalMatched);
Report.SetNumberField("missingProbeCount", MissingCount);
Report.SetObjectField("prefixCounts", PrefixSummary);
Report.SetArrayField("samples", MatchedSamples);
Report.SetArrayField("typoProbes", ProbeResults);

UE_LOGFMT(LogAngelscript, Log, "Prefix query matched {} CVars across {} prefixes; {} typo probes safely rejected.", TotalMatched, TargetPrefixes.Num(), MissingCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
