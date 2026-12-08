/**
 * @version v1
 * @summary Track FNetGUIDCache entry growth against a CodeMode session baseline to detect unbounded GUID leaks over long matches.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-net-guid-cache-memory-growth-over
 */
/**
 * @begin inspect-net-guid-cache-memory-growth-over
 * @summary Compare current FNetGUIDCache lookup size and dynamic GUID count against the stored session baseline and update the snapshot.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for FNetGUIDCache growth tracking.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

FNetGuidCacheSummary Current = NetDebug::InspectNetGuidCache(NetDriver);
bool bHasBaseline = CodeMode::SessionHas("NetGuidBaselineTotal");
int32 BaselineTotal = Current.TotalObjectLookupEntries;
int32 BaselineDynamic = Current.DynamicGuidCount;

if (bHasBaseline)
{
	BaselineTotal = String::Conv_StringToInt(CodeMode::SessionGet("NetGuidBaselineTotal"));
	BaselineDynamic = String::Conv_StringToInt(CodeMode::SessionGet("NetGuidBaselineDynamic"));
}
else
{
	CodeMode::SessionSet("NetGuidBaselineTotal", FString::Format("{}", Current.TotalObjectLookupEntries));
	CodeMode::SessionSet("NetGuidBaselineDynamic", FString::Format("{}", Current.DynamicGuidCount));
}

int32 TotalDelta = Current.TotalObjectLookupEntries - BaselineTotal;
int32 DynamicDelta = Current.DynamicGuidCount - BaselineDynamic;

FJsonObject Report;
Report.SetBoolField("comparedAgainstExistingBaseline", bHasBaseline);
Report.SetNumberField("baselineTotalEntries", BaselineTotal);
Report.SetNumberField("currentTotalEntries", Current.TotalObjectLookupEntries);
Report.SetNumberField("totalEntriesDelta", TotalDelta);
Report.SetNumberField("baselineDynamicGuids", BaselineDynamic);
Report.SetNumberField("currentDynamicGuids", Current.DynamicGuidCount);
Report.SetNumberField("dynamicGuidsDelta", DynamicDelta);

UE_LOGFMT(LogAngelscript, Log, "FNetGUIDCache growth check: total={} (delta={}), dynamic={} (delta={}).", Current.TotalObjectLookupEntries, TotalDelta, Current.DynamicGuidCount, DynamicDelta);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
