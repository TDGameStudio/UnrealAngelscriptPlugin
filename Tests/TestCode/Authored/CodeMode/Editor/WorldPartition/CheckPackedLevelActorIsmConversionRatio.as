/**
 * @version v1
 * @summary Audits APackedLevelActor instances to measure InstancedStaticMesh batching ratio and flag poorly instanced assemblies.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-packed-level-actor-ism-conversion-ratio
 */
/**
 * @begin check-packed-level-actor-ism-conversion-ratio
 * @summary Computes average instances per ISM component across all APackedLevelActor actors and flags packs whose ISM batching ratio falls below 2.0.
 * @topic CodeMode
 */
const float64 MinEfficientBatchRatio = 2.0;

TArray<APackedLevelActor> PackedActors;
GetAllActorsOfClass(PackedActors);

int32 TotalIsmComponents = 0;
int32 TotalInstances = 0;
int32 LowEfficiencyPacks = 0;
FJsonArray PackMetrics;

for (int32 Index = 0; Index < PackedActors.Num(); ++Index)
{
	APackedLevelActor Pack = PackedActors[Index];
	if (Pack == nullptr)
	{
		continue;
	}

	TArray<UInstancedStaticMeshComponent> IsmComps;
	Pack.GetComponentsByClass(IsmComps);

	int32 PackInstances = 0;
	int32 SingletonIsmCount = 0;

	for (int32 CompIdx = 0; CompIdx < IsmComps.Num(); ++CompIdx)
	{
		UInstancedStaticMeshComponent Ism = IsmComps[CompIdx];
		if (Ism == nullptr)
		{
			continue;
		}

		int32 MatCount = FMath::Max(Ism.GetNumMaterials(), 1);
		PackInstances += MatCount;
		if (MatCount <= 1)
		{
			SingletonIsmCount += 1;
		}
	}

	TotalIsmComponents += IsmComps.Num();
	TotalInstances += PackInstances;

	float64 BatchRatio = IsmComps.Num() > 0 ? float64(PackInstances) / float64(IsmComps.Num()) : 0.0;
	bool bLowEfficiency = IsmComps.Num() > 0 && BatchRatio < MinEfficientBatchRatio;
	if (bLowEfficiency)
	{
		LowEfficiencyPacks += 1;
		UE_LOGFMT(LogAngelscript, Warning, "{} has low ISM batching ratio {} ({} instances across {} ISM components).", Pack.GetActorNameOrLabel(), BatchRatio, PackInstances, IsmComps.Num());
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", Pack.GetActorNameOrLabel());
	Entry.SetNumberField("ismComponentCount", IsmComps.Num());
	Entry.SetNumberField("totalInstanceCount", PackInstances);
	Entry.SetNumberField("singletonIsmCount", SingletonIsmCount);
	Entry.SetNumberField("batchRatio", BatchRatio);
	Entry.SetBoolField("belowEfficiencyTarget", bLowEfficiency);
	PackMetrics.AddObject(Entry);
}

float64 GlobalRatio = TotalIsmComponents > 0 ? float64(TotalInstances) / float64(TotalIsmComponents) : 0.0;

FJsonObject Report;
Report.SetNumberField("packedLevelActorCount", PackedActors.Num());
Report.SetNumberField("totalIsmComponents", TotalIsmComponents);
Report.SetNumberField("totalInstances", TotalInstances);
Report.SetNumberField("globalBatchRatio", GlobalRatio);
Report.SetNumberField("lowEfficiencyPackCount", LowEfficiencyPacks);
Report.SetArrayField("packedActors", PackMetrics);

UE_LOGFMT(LogAngelscript, Log, "Audited {} PackedLevelActors: {} instances in {} ISMs (avg {}x, {} low-efficiency).", PackedActors.Num(), TotalInstances, TotalIsmComponents, GlobalRatio, LowEfficiencyPacks);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
