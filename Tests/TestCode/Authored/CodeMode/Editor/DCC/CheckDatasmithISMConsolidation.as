/**
 * @version v1
 * @summary Audits Datasmith-imported StaticMeshActors for repeated identical mesh and material signatures that should be consolidated into InstancedStaticMeshComponents.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-datasmith-ism-consolidation
 */
/**
 * @begin check-datasmith-ism-consolidation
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
	if (!MeshActor.ActorHasTag(FName("Datasmith")) && !Label.StartsWith("DSM_"))
	{
		continue;
	}

	TArray<UStaticMeshComponent> MeshComps;
	MeshActor.GetComponentsByClass(UStaticMeshComponent::StaticClass(), MeshComps);
	if (MeshComps.Num() == 0)
	{
		continue;
	}
	UStaticMeshComponent MeshComp = MeshComps[0];
	if (MeshComp == nullptr)
	{
		continue;
	}

	DatasmithMeshesScanned += 1;
	int32 NumMats = MeshComp.GetNumMaterials();
	UMaterialInterface Mat0 = MeshComp.GetMaterial(0);
	FString MatPath = "DefaultMaterial";
	if (Mat0 != nullptr)
	{
		MatPath = Mat0.GetPathName();
	}
	FString Signature = FString::Format("{}|slots:{}|{}", MeshActor.GetClass().GetPathName(), NumMats, MatPath);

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

TArray<FString> SigKeys;
SignatureCounts.GetKeys(SigKeys);
for (int32 KIdx = 0; KIdx < SigKeys.Num(); ++KIdx)
{
	FString SigKey = SigKeys[KIdx];
	int32 InstanceCount = 0;
	SignatureCounts.Find(SigKey, InstanceCount);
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
	UE_LOGFMT(LogAngelscript, Warning, "Datasmith ISM audit identified {} repeated mesh groups; instancing saves ~{} draw calls.", ConsolidationCandidates.Num(), EstimatedDrawCallsSaved);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Datasmith ISM audit checked {} actors with no high-duplication groups above {}.", DatasmithMeshesScanned, MinInstancesToConsolidate);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
