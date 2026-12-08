/**
 * @version v1
 * @summary Audits Nanite enablement, position precision, and LOD fallback settings across all landscape proxies in the level.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * validate-landscape-nanite-fallback
 */
/**
 * @begin validate-landscape-nanite-fallback
 * @summary Inspects ALandscapeProxy Nanite flags, skirts, and build freshness to flag inconsistent Nanite terrain setups across streaming proxies.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape Nanite audit.");
}

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

int32 NaniteEnabledCount = 0;
int32 NaniteDisabledCount = 0;
FJsonArray ConfigurationIssues;

for (int32 Index = 0; Index < Proxies.Num(); ++Index)
{
	ALandscapeProxy Proxy = Proxies[Index];
	if (Proxy == nullptr)
	{
		continue;
	}

	bool bNaniteEnabled = Proxy.bEnableNanite;
	if (bNaniteEnabled)
	{
		NaniteEnabledCount += 1;
	}
	else
	{
		NaniteDisabledCount += 1;
	}

	if (bNaniteEnabled)
	{
		bool bHasStaleNanite = Proxy.IsNaniteMeshUpToDate() == false;
		bool bInvalidLOD = Proxy.NaniteLODIndex > 1;
		bool bMissingSkirt = Proxy.bNaniteSkirtEnabled == false;

		if (bHasStaleNanite || bInvalidLOD || bMissingSkirt)
		{
			FJsonObject Issue;
			Issue.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
			Issue.SetBoolField("isNaniteMeshStale", bHasStaleNanite);
			Issue.SetNumberField("naniteLODIndex", Proxy.NaniteLODIndex);
			Issue.SetBoolField("skirtEnabled", Proxy.bNaniteSkirtEnabled);
			Issue.SetNumberField("skirtDepth", Proxy.NaniteSkirtDepth);
			ConfigurationIssues.AddObject(Issue);
		}
	}
}

bool bMixedNaniteState = (NaniteEnabledCount > 0) && (NaniteDisabledCount > 0);

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalProxies", Proxies.Num());
Report.SetNumberField("naniteEnabledProxies", NaniteEnabledCount);
Report.SetNumberField("naniteDisabledProxies", NaniteDisabledCount);
Report.SetBoolField("hasMixedNaniteState", bMixedNaniteState);
Report.SetNumberField("issueCount", ConfigurationIssues.Num());
Report.SetArrayField("configurationIssues", ConfigurationIssues);

if (bMixedNaniteState || ConfigurationIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Landscape Nanite audit flagged {} proxy issues (mixedState={}).", ConfigurationIssues.Num(), bMixedNaniteState);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Validated Nanite settings across {} landscape proxies with consistent configuration.", Proxies.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
