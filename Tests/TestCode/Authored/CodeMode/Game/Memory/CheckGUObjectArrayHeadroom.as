/**
 * @version v1
 * @summary Audit GUObjectArray live slot consumption against MaxUObjects capacity to warn before fatal UObject exhaustion crashes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-gu-object-array-headroom
 */
/**
 * @begin check-gu-object-array-headroom
 * @summary Queries GUObjectArray capacity, active count, permanent objects, and free indices, computing utilization ratio and headroom warnings.
 * @topic CodeMode
 */
int32 MaxObjects = GUObjectArray::GetMaxObjects();
int32 AllocatedSlots = GUObjectArray::GetObjectArrayNum();
int32 FreeSlots = GUObjectArray::GetObjectArrayNumMinusAvailable();
int32 PermanentObjects = GUObjectArray::GetObjectArrayNumPermanent();
int32 AvailableHeadroom = MaxObjects - AllocatedSlots;
float UtilizationPct = MaxObjects > 0 ? (float(AllocatedSlots) / float(MaxObjects)) * 100.0f : 0.0f;

FString Severity = "OK";
if (UtilizationPct >= 85.0f)
{
	Severity = "CRITICAL";
}
else if (UtilizationPct >= 70.0f)
{
	Severity = "WARNING";
}

FJsonObject Report;
Report.SetNumberField("maxUObjects", MaxObjects);
Report.SetNumberField("allocatedSlots", AllocatedSlots);
Report.SetNumberField("activeMinusAvailable", FreeSlots);
Report.SetNumberField("permanentObjects", PermanentObjects);
Report.SetNumberField("remainingHeadroom", AvailableHeadroom);
Report.SetNumberField("utilizationPercent", UtilizationPct);
Report.SetStringField("severity", Severity);

if (Severity != "OK")
{
	Warning(f"GUObjectArray headroom {Severity}: {AllocatedSlots}/{MaxObjects} ({UtilizationPct}%) used, only {AvailableHeadroom} slots left.");
}
else
{
	Log(f"GUObjectArray headroom healthy: {AllocatedSlots}/{MaxObjects} ({UtilizationPct}%), {AvailableHeadroom} slots remaining.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
