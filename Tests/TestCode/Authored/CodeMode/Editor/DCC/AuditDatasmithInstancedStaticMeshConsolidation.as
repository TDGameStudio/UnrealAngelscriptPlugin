/**
 * @version v1
 * @summary Audits Datasmith-imported StaticMeshActors for repeated identical mesh and material signatures that should be consolidated into InstancedStaticMeshComponents.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-datasmith-instanced-static-mesh-consolidation
 */
/**
 * @begin audit-datasmith-instanced-static-mesh-consolidation
 * @summary Groups Datasmith StaticMeshActors by StaticMesh path and primary material to quantify draw-call savings from ISM consolidation.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for Datasmith ISM consolidation audit.");
}

TArray<AActor> MeshActors;
GetAllActorsOfClass(AStaticMeshActor::StaticClass(), MeshActors);

const int32 MinInstancesToConsolidate = 12;
TMap<FString, int32> SignatureCounts;
int32 DatasmithMeshesScanned = 0;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor MeshActor = Cast<AStaticMeshActor>(MeshActors[Index]);
	if (MeshActor == nullptr)
	{
		continue;
	}

	FString Label = MeshActor.GetActorNameOrLabel();
	if (!MeshActor.ActorHasTag(n"Datasmith") && !Label.StartsWith("DSM_"))
	{
		continue;
	}

	UStaticMeshComponent MeshComp = MeshActor.StaticMeshComponent;
	if (MeshComp == nullptr || MeshComp.StaticMesh == nullptr)
	{
		continue;
	}

	DatasmithMeshesScanned += 1;
	FString MeshPath = MeshComp.StaticMesh.GetPathName();
	UMaterialInterface Mat0 = MeshComp.GetMaterial(0);
	FString MatPath = Mat0 != nullptr ? Mat0.GetPathName() : "DefaultMaterial";
	FString Signature = f"{MeshPath}|{MatPath}";

	int32 PrevCount = 0;
	if (SignatureCounts.Find(Signature, PrevCount))
	{
		SignatureCounts[Signature] = PrevCount + 1;
	}
	else
	{
		SignatureCounts.Add(Signature, 1);
	}
}

int32 EstimatedDrawCallsSaved = 0;
FJsonArray ConsolidationCandidates;

for (auto SigKey, auto InstanceCount : SignatureCounts)
{
	if (InstanceCount >= MinInstancesToConsolidate)
	{
		int32 Saved = InstanceCount - 1;
		EstimatedDrawCallsSaved += Saved;

		FJsonObject Candidate;
		Candidate.SetStringField("meshMaterialSignature", SigKey);
		Candidate.SetNumberField("actorInstances", InstanceCount);
		Candidate.SetNumberField("estimatedDrawCallsSaved", Saved);
		ConsolidationCandidates.AddObject(Candidate);
	}
}

FJsonObject Report;
Report.SetNumberField("datasmithMeshesScanned", DatasmithMeshesScanned);
Report.SetNumberField("uniqueMeshMaterialSignatures", SignatureCounts.Num());
Report.SetNumberField("candidateGroupCount", ConsolidationCandidates.Num());
Report.SetNumberField("estimatedDrawCallsSaved", EstimatedDrawCallsSaved);
Report.SetArrayField("candidates", ConsolidationCandidates);

if (ConsolidationCandidates.Num() > 0)
{
	Warning(f"Datasmith ISM audit identified {ConsolidationCandidates.Num()} repeated mesh groups; instancing saves ~{EstimatedDrawCallsSaved} draw calls.");
}
else
{
	Log(f"Datasmith ISM audit checked {DatasmithMeshesScanned} actors with no high-duplication groups above {MinInstancesToConsolidate}.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
