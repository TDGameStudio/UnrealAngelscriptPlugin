/**
 * @version v1
 * @summary Queries UE::Zen::FZenServiceInstance connectivity, disk quota utilization, and active project store namespaces to catch misconfigured Zen caches.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DerivedDataCache
 *
 * check-zen-storage-server-connectivity
 */
/**
 * @begin check-zen-storage-server-connectivity
 * @summary Inspects local and remote Zen storage server health, cache utilization percentage, and project store namespaces to flag quota exhaustion or offline Zen services.
 * @topic CodeMode
 */
const float64 MaxQuotaWarnPct = 85.0;

FZenServerHealthSnapshot ZenHealth;
bool bQueried = ZenAudit::QueryServiceHealth(ZenHealth);

FJsonArray NamespaceArray;
TArray<FZenNamespaceInfo> Namespaces;
ZenAudit::ListCacheNamespaces(Namespaces);

for (int32 i = 0; i < Namespaces.Num(); ++i)
{
	FJsonObject NsObj;
	NsObj.SetStringField("namespaceId", Namespaces[i].NamespaceId);
	NsObj.SetNumberField("objectCount", float64(Namespaces[i].ObjectCount));
	NsObj.SetNumberField("sizeGB", float64(Namespaces[i].UsedBytes) / (1024.0 * 1024.0 * 1024.0));
	NamespaceArray.AddObject(NsObj);
}

float64 QuotaUsedPct = (ZenHealth.DiskQuotaBytes > 0)
	? (float64(ZenHealth.DiskUsedBytes) * 100.0 / float64(ZenHealth.DiskQuotaBytes))
	: 0.0;
bool bQuotaCritical = QuotaUsedPct >= MaxQuotaWarnPct;

FJsonObject Report;
Report.SetBoolField("querySucceeded", bQueried);
Report.SetBoolField("zenServerRunning", ZenHealth.bIsRunning);
Report.SetStringField("endpointUrl", ZenHealth.EndpointUrl);
Report.SetStringField("zenVersion", ZenHealth.ServerVersion);
Report.SetNumberField("diskUsedGB", float64(ZenHealth.DiskUsedBytes) / (1024.0 * 1024.0 * 1024.0));
Report.SetNumberField("diskQuotaGB", float64(ZenHealth.DiskQuotaBytes) / (1024.0 * 1024.0 * 1024.0));
Report.SetNumberField("quotaUsedPct", QuotaUsedPct);
Report.SetBoolField("quotaWarning", bQuotaCritical);
Report.SetNumberField("namespaceCount", Namespaces.Num());
Report.SetArrayField("namespaces", NamespaceArray);

if (!bQueried || !ZenHealth.bIsRunning)
{
	UE_LOGFMT(LogAngelscript, Warning, "Zen storage server is unreachable or not running; local DDC and cook-on-the-fly performance will degrade.");
}
else if (bQuotaCritical)
{
	UE_LOGFMT(LogAngelscript, Warning, "Zen storage server at {} is at {}% disk quota utilization.", ZenHealth.EndpointUrl, QuotaUsedPct);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Zen storage server ({}) is healthy at {}% quota across {} namespaces.", ZenHealth.ServerVersion, QuotaUsedPct, Namespaces.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
