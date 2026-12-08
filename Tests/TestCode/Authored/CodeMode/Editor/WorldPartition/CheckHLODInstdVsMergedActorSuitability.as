/**
 * @version v1
 * @summary Audits actors assigned to Instanced versus Merged HLOD layers to flag repeated props placed in MeshMerge or unique buildings in Instancing.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-hlod-instd-vs-merged-actor-suitability
 */
/**
 * @begin check-hlod-instd-vs-merged-actor-suitability
 * @summary Tallies static mesh reuse counts per HLOD layer type and flags high-repetition meshes assigned to MeshMerge or unique meshes assigned to Instancing.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for HLOD builder suitability audit.");
}

const int32 RepeatedPropThreshold = 20;

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

TMap<FString, int32> MeshUseCount;
for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor Actor = MeshActors[Index];
	if (Actor == nullptr || Actor.GetStaticMeshComponent() == nullptr || Actor.GetStaticMeshComponent().GetStaticMesh() == nullptr)
	{
		continue;
	}

	FString MeshPath = Actor.GetStaticMeshComponent().GetStaticMesh().GetPathName();
	int32 Count = 0;
	MeshUseCount.Find(MeshPath, Count);
	MeshUseCount.Add(MeshPath, Count + 1);
}

FJsonArray MismatchedAssignments;
int32 AuditedActors = 0;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor Actor = MeshActors[Index];
	if (Actor == nullptr || Actor.GetStaticMeshComponent() == nullptr || Actor.GetStaticMeshComponent().GetStaticMesh() == nullptr)
	{
		continue;
	}

	UHLODLayer Layer = Actor.GetHLODLayer();
	if (Layer == nullptr)
	{
		continue;
	}

	AuditedActors += 1;
	FString MeshPath = Actor.GetStaticMeshComponent().GetStaticMesh().GetPathName();
	int32 ReuseCount = 1;
	MeshUseCount.Find(MeshPath, ReuseCount);

	EHLODLayerType LayerType = Layer.GetLayerType();
	bool bRepeatedInMerge = (ReuseCount >= RepeatedPropThreshold) && (LayerType == EHLODLayerType::MeshMerge);
	bool bUniqueInInstancing = (ReuseCount == 1) && (LayerType == EHLODLayerType::Instancing);

	if (bRepeatedInMerge || bUniqueInInstancing)
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Entry.SetStringField("meshPath", MeshPath);
		Entry.SetNumberField("meshReuseCount", ReuseCount);
		Entry.SetStringField("hlodLayer", Layer.GetName());
		Entry.SetBoolField("repeatedMeshInMergeLayer", bRepeatedInMerge);
		Entry.SetBoolField("uniqueMeshInInstancingLayer", bUniqueInInstancing);
		MismatchedAssignments.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedActors", AuditedActors);
Report.SetNumberField("mismatchCount", MismatchedAssignments.Num());
Report.SetArrayField("mismatchedAssignments", MismatchedAssignments);

if (MismatchedAssignments.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} static mesh actors assigned to suboptimal Instanced vs Merged HLOD layers.", MismatchedAssignments.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified HLOD builder suitability across {} static mesh actors.", AuditedActors);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
