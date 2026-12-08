/**
 * @version v1
 * @summary Inspects UPCGSurfaceSamplerSettings nodes across PCG graphs for excessive PointsPerSquaredMeter or unbounded sampling that can exhaust memory.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PCGGraph
 *
 * check-pcg-surface-sampler-high-point-density
 */
/**
 * @begin check-pcg-surface-sampler-high-point-density
 * @summary Audits surface sampler nodes in /Game/PCG for point density above 2.5 points per square meter or unbounded execution flags.
 * @topic CodeMode
 */
float32 MaxPointsPerSqMeter = 2.5f;

TArray<FAssetData> PcgAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/PCG"), PcgAssets, true);

FJsonArray DenseSamplers;
int32 AuditedSamplers = 0;

for (int32 Index = 0; Index < PcgAssets.Num(); ++Index)
{
	UPCGGraph Graph = Cast<UPCGGraph>(PcgAssets[Index].GetAsset());
	if (Graph == nullptr)
	{
		continue;
	}

	TArray<UPCGNode> Nodes = Graph.GetNodes();
	for (int32 NodeIdx = 0; NodeIdx < Nodes.Num(); ++NodeIdx)
	{
		UPCGNode Node = Nodes[NodeIdx];
		if (Node == nullptr)
		{
			continue;
		}

		UPCGSurfaceSamplerSettings Sampler = Cast<UPCGSurfaceSamplerSettings>(Node.GetSettings());
		if (Sampler == nullptr || !Sampler.bEnabled)
		{
			continue;
		}

		AuditedSamplers += 1;
		if (Sampler.PointsPerSquaredMeter > MaxPointsPerSqMeter || Sampler.bUnbounded)
		{
			FJsonObject Entry;
			Entry.SetStringField("graphPath", Graph.GetPathName());
			Entry.SetStringField("nodeTitle", Node.GetNodeTitle().ToString());
			Entry.SetNumberField("pointsPerSquaredMeter", Sampler.PointsPerSquaredMeter);
			Entry.SetNumberField("looseness", Sampler.Looseness);
			Entry.SetBoolField("unbounded", Sampler.bUnbounded);
			DenseSamplers.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedSurfaceSamplers", AuditedSamplers);
Report.SetNumberField("maxPointsPerSqMeter", MaxPointsPerSqMeter);
Report.SetNumberField("flaggedSamplerCount", DenseSamplers.Num());
Report.SetArrayField("flaggedSamplers", DenseSamplers);

UE_LOGFMT(LogAngelscript, Log, "Audited {} PCG surface samplers; {} exceed density limits or enable unbounded sampling.", AuditedSamplers, DenseSamplers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
