/**
 * @version v1
 * @summary Audits nDisplay cluster viewports to ensure every LED wall node shares identical OpenColorIO color management profiles.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:OpenColorIO
 * @topic Cap:VirtualProduction
 *
 * check-n-display-viewport-ocio-per-node-parity
 */
/**
 * @begin check-n-display-viewport-ocio-per-node-parity
 * @summary Inspects ADisplayClusterRootActor cluster nodes and viewports in the active world to catch per-node OCIO profile drift across LED panels.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray DriftFindings;
int32 InspectedClusters = 0;
int32 InspectedViewports = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || !VpAudit::IsDisplayClusterRootActor(Actor))
	{
		continue;
	}

	InspectedClusters += 1;
	FString ClusterDefaultOcio = VpAudit::GetClusterRootOcioSignature(Actor);
	int32 ViewportCount = VpAudit::GetClusterViewportCount(Actor);

	for (int32 VpIdx = 0; VpIdx < ViewportCount; ++VpIdx)
	{
		InspectedViewports += 1;
		FString NodeName = VpAudit::GetClusterViewportNodeName(Actor, VpIdx);
		FString ViewportId = VpAudit::GetClusterViewportId(Actor, VpIdx);
		FString ViewportOcio = VpAudit::GetClusterViewportOcioSignature(Actor, VpIdx);
		bool bOcioEnabled = VpAudit::IsClusterViewportOcioEnabled(Actor, VpIdx);

		if (!bOcioEnabled || (!ClusterDefaultOcio.IsEmpty() && ViewportOcio != ClusterDefaultOcio))
		{
			FJsonObject Entry;
			Entry.SetStringField("clusterLabel", Actor.GetActorNameOrLabel());
			Entry.SetStringField("nodeName", NodeName);
			Entry.SetStringField("viewportId", ViewportId);
			Entry.SetBoolField("ocioEnabled", bOcioEnabled);
			Entry.SetStringField("viewportOcioSignature", ViewportOcio);
			Entry.SetStringField("expectedClusterOcio", ClusterDefaultOcio);
			DriftFindings.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedClusterRoots", InspectedClusters);
Report.SetNumberField("inspectedClusterViewports", InspectedViewports);
Report.SetNumberField("driftFindingCount", DriftFindings.Num());
Report.SetArrayField("driftFindings", DriftFindings);

if (DriftFindings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "nDisplay OCIO audit detected {} viewports with disabled or mismatched color profiles.", DriftFindings.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} nDisplay viewports across {} cluster roots with uniform OCIO profiles.", InspectedViewports, InspectedClusters);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
