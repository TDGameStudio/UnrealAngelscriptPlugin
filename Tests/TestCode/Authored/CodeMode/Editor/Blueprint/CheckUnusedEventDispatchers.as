/**
 * @version v1
 * @summary Audits Blueprint Event Dispatchers for orphan broadcasters with no listeners and listeners with no broadcast sites.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-unused-event-dispatchers
 */
/**
 * @begin check-unused-event-dispatchers
 * @summary Counts CallDelegate, AddDelegate, and AssignDelegate K2Nodes per Blueprint Event Dispatcher to detect dead or asymmetric bindings.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), BlueprintAssets, true);

FJsonArray DispatcherIssues;
int32 AuditedBlueprints = 0;
int32 NeverCalledCount = 0;
int32 NeverBoundCount = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	AuditedBlueprints += 1;
	FString PackagePath = FString::Format("{}", Asset.PackageName);
	TArray<FBlueprintDispatcherUsage> Dispatchers = BlueprintAudit::GetEventDispatcherUsage(PackagePath);

	for (int32 DispIdx = 0; DispIdx < Dispatchers.Num(); ++DispIdx)
	{
		FBlueprintDispatcherUsage Usage = Dispatchers[DispIdx];
		bool bNoCalls = Usage.CallNodeCount == 0;
		bool bNoBindings = Usage.BindNodeCount == 0 && Usage.ExternalBindCount == 0;

		if (!bNoCalls && !bNoBindings)
		{
			continue;
		}

		FString IssueKind = "UnusedDispatcher";
		if (bNoCalls && !bNoBindings)
		{
			IssueKind = "BoundButNeverBroadcast";
			NeverCalledCount += 1;
		}
		else if (!bNoCalls && bNoBindings)
		{
			IssueKind = "BroadcastWithNoListeners";
			NeverBoundCount += 1;
		}
		else
		{
			NeverCalledCount += 1;
			NeverBoundCount += 1;
		}

		FJsonObject Entry;
		Entry.SetStringField("package", PackagePath);
		Entry.SetStringField("dispatcherName", Usage.DispatcherName);
		Entry.SetStringField("issueKind", IssueKind);
		Entry.SetNumberField("callCount", Usage.CallNodeCount);
		Entry.SetNumberField("localBindCount", Usage.BindNodeCount);
		Entry.SetNumberField("externalBindCount", Usage.ExternalBindCount);
		DispatcherIssues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("issueCount", DispatcherIssues.Num());
Report.SetNumberField("neverCalledDispatchers", NeverCalledCount);
Report.SetNumberField("neverBoundDispatchers", NeverBoundCount);
Report.SetArrayField("issues", DispatcherIssues);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Blueprints: found {} Event Dispatcher anomalies.", AuditedBlueprints, DispatcherIssues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
