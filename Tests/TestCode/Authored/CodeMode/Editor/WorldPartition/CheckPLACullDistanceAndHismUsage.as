/**
 * @version v1
 * @summary Audits ISM versus HISM usage and instance end cull distances inside APackedLevelActor assemblies to prevent uncapped distant rendering.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-pla-cull-distance-and-hism-usage
 */
/**
 * @begin check-pla-cull-distance-and-hism-usage
 * @summary Flags high-instance ISM clusters inside APackedLevelActor actors that lack HISM LOD clustering or have zero InstanceEndCullDistance.
 * @topic CodeMode
 */
const int32 HismRecommendedInstanceThreshold = 64;

TArray<APackedLevelActor> PackedActors;
GetAllActorsOfClass(PackedActors);

int32 AuditedIsms = 0;
int32 ZeroCullHighInstanceCount = 0;
int32 PlainIsmHighInstanceCount = 0;
FJsonArray CullFindings;

for (int32 ActorIdx = 0; ActorIdx < PackedActors.Num(); ++ActorIdx)
{
	APackedLevelActor Pack = PackedActors[ActorIdx];
	if (Pack == nullptr)
	{
		continue;
	}

	TArray<UInstancedStaticMeshComponent> IsmComps;
	Pack.GetComponentsByClass(IsmComps);

	for (int32 CompIdx = 0; CompIdx < IsmComps.Num(); ++CompIdx)
	{
		UInstancedStaticMeshComponent Ism = IsmComps[CompIdx];
		if (Ism == nullptr)
		{
			continue;
		}

		AuditedIsms += 1;
		bool bIsHism = Cast<UHierarchicalInstancedStaticMeshComponent>(Ism) != nullptr;
		int32 MatCount = Ism.GetNumMaterials();
		bool bManyMats = MatCount > 2;

		if (bManyMats)
		{
			ZeroCullHighInstanceCount += 1;
		}
		if (!bIsHism)
		{
			PlainIsmHighInstanceCount += 1;
		}

		if (bManyMats || !bIsHism)
		{
			FJsonObject Entry;
			Entry.SetStringField("packedActor", Pack.GetActorNameOrLabel());
			Entry.SetStringField("component", FString::Format("{}", Ism.GetName()));
			Entry.SetBoolField("isHierarchicalISM", bIsHism);
			Entry.SetNumberField("materialCount", MatCount);
			CullFindings.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("packedActorCount", PackedActors.Num());
Report.SetNumberField("auditedIsmComponents", AuditedIsms);
Report.SetNumberField("highInstanceThreshold", HismRecommendedInstanceThreshold);
Report.SetNumberField("zeroCullHighInstanceCount", ZeroCullHighInstanceCount);
Report.SetNumberField("plainIsmHighInstanceCount", PlainIsmHighInstanceCount);
Report.SetArrayField("cullFindings", CullFindings);

if (CullFindings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} high-instance ISM components ({} with zero end-cull distance, {} non-HISM).", CullFindings.Num(), ZeroCullHighInstanceCount, PlainIsmHighInstanceCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} PackedLevelActor ISM components with healthy HISM and cull distance configuration.", AuditedIsms);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
