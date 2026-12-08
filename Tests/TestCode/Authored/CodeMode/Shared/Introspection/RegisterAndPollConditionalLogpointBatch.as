/**
 * @version v1
 * @summary Registers a batch of conditional non-blocking logpoints via UAngelscriptDebugToolset, polls their buffers, and cleans up every probe.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ToolsetDiagnostics
 *
 * register-and-poll-conditional-logpoint-batch
 */
/**
 * @begin register-and-poll-conditional-logpoint-batch
 * @summary Adds multiple conditional logpoints with UAngelscriptDebugToolset, collects buffered hit records per probe, and unregisters all IDs.
 * @topic CodeMode
 */
TArray<FString> ScriptFiles;
TArray<int32> LineNumbers;
TArray<FString> Conditions;

ScriptFiles.Add("Script/Gameplay/Abilities/AbilityCooldown.as");
LineNumbers.Add(58);
Conditions.Add("RemainingSeconds > 0.0");

ScriptFiles.Add("Script/Gameplay/Inventory/ItemGrantService.as");
LineNumbers.Add(112);
Conditions.Add("Quantity > 1");

ScriptFiles.Add("Script/Gameplay/AI/TargetSelector.as");
LineNumbers.Add(74);
Conditions.Add("CandidateScore >= 0.75");

TArray<int32> RegisteredIds;
FJsonArray ProbeSummaries;
int32 TotalPolledHits = 0;

for (int32 Index = 0; Index < ScriptFiles.Num(); ++Index)
{
	int32 ProbeId = UAngelscriptDebugToolset::RegisterConditionalLogpoint(
		ScriptFiles[Index],
		LineNumbers[Index],
		Conditions[Index],
		"Conditional probe hit",
		32);

	RegisteredIds.Add(ProbeId);

	TArray<FAngelscriptLogpointRecord> Records;
	if (ProbeId > 0)
	{
		UAngelscriptDebugToolset::PollLogpointRecords(ProbeId, Records);
	}
	TotalPolledHits += Records.Num();

	FJsonObject Summary;
	Summary.SetStringField("file", ScriptFiles[Index]);
	Summary.SetNumberField("line", LineNumbers[Index]);
	Summary.SetStringField("condition", Conditions[Index]);
	Summary.SetNumberField("probeId", ProbeId);
	Summary.SetNumberField("polledRecords", Records.Num());
	ProbeSummaries.AddObject(Summary);
}

int32 RemovedCount = 0;
for (int32 Index = 0; Index < RegisteredIds.Num(); ++Index)
{
	if (RegisteredIds[Index] > 0 && UAngelscriptDebugToolset::UnregisterLogpoint(RegisteredIds[Index]))
	{
		RemovedCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("requestedProbes", ScriptFiles.Num());
Report.SetNumberField("removedProbes", RemovedCount);
Report.SetNumberField("totalPolledHits", TotalPolledHits);
Report.SetArrayField("probes", ProbeSummaries);

UE_LOGFMT(LogAngelscript, Log, "Conditional logpoint batch complete: {} probes, {} hits polled, {} removed.", ScriptFiles.Num(), TotalPolledHits, RemovedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
