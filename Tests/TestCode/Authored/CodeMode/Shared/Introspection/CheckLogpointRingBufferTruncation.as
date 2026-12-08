/**
 * @version v1
 * @summary Audits active non-blocking logpoints in UAngelscriptDebugToolset for ring-buffer overflow, dropped hit counts, and payload truncation.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ToolsetDiagnostics
 *
 * check-logpoint-ring-buffer-truncation
 */
/**
 * @begin check-logpoint-ring-buffer-truncation
 * @summary Queries UAngelscriptDebugToolset::GetActiveLogpointStats to flag probes experiencing buffer saturation or excessive hit volume.
 * @topic CodeMode
 */
TArray<FAngelscriptLogpointStats> ActiveStats;
UAngelscriptDebugToolset::GetActiveLogpointStats(ActiveStats);

int32 OverflowedProbes = 0;
int32 TotalDroppedHits = 0;
int32 TotalCapturedHits = 0;
FJsonArray SaturatedProbes;

for (int32 Index = 0; Index < ActiveStats.Num(); ++Index)
{
	FAngelscriptLogpointStats Stat = ActiveStats[Index];
	TotalCapturedHits += Stat.CapturedHits;
	TotalDroppedHits += Stat.DroppedHits;

	bool bOverflowed = Stat.DroppedHits > 0 || Stat.bPayloadTruncated;
	if (bOverflowed)
	{
		OverflowedProbes += 1;
		UE_LOGFMT(LogAngelscript, Warning, "Logpoint #{} ({}:{}) dropped {} hits.", Stat.LogpointId, Stat.ScriptFile, Stat.LineNumber, Stat.DroppedHits);

		if (SaturatedProbes.Num() < 50)
		{
			FJsonObject Item;
			Item.SetNumberField("logpointId", Stat.LogpointId);
			Item.SetStringField("scriptFile", Stat.ScriptFile);
			Item.SetNumberField("lineNumber", Stat.LineNumber);
			Item.SetNumberField("capturedHits", Stat.CapturedHits);
			Item.SetNumberField("droppedHits", Stat.DroppedHits);
			Item.SetBoolField("payloadTruncated", Stat.bPayloadTruncated);
			SaturatedProbes.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("activeLogpointCount", ActiveStats.Num());
Report.SetNumberField("totalCapturedHits", TotalCapturedHits);
Report.SetNumberField("totalDroppedHits", TotalDroppedHits);
Report.SetNumberField("overflowedProbeCount", OverflowedProbes);
Report.SetArrayField("saturatedProbes", SaturatedProbes);

UE_LOGFMT(LogAngelscript, Log, "Audited {} active logpoints: {} captured, {} dropped, {} saturated.", ActiveStats.Num(), TotalCapturedHits, TotalDroppedHits, OverflowedProbes);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
