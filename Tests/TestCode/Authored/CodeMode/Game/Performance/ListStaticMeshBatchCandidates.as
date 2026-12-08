/**
 * @version v1
 * @summary Detect duplicated non-instanced StaticMeshComponents sharing identical mesh and material signatures for HISM/ISM batching.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * list-static-mesh-batch-candidates
 */
/**
 * @begin list-static-mesh-batch-candidates
 * @summary Groups visible non-instanced UStaticMeshComponents by mesh path and primary material to surface high-draw-call instancing candidates.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for draw-call batching candidate detection.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

TMap<FString, int32> SignatureCounts;
int32 TotalStaticMeshComps = 0;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<UStaticMeshComponent> MeshComps;
	Actor.GetComponentsByClass(MeshComps);
	for (int32 CompIdx = 0; CompIdx < MeshComps.Num(); ++CompIdx)
	{
		UStaticMeshComponent Comp = MeshComps[CompIdx];
		if (Comp == nullptr || !Comp.IsVisible())
		{
			continue;
		}
		if (Cast<UInstancedStaticMeshComponent>(Comp) != nullptr)
		{
			continue;
		}

		FString MeshKey = Comp.GetClass().GetName().ToString();

		TotalStaticMeshComps += 1;
		UMaterialInterface Mat0 = Comp.GetMaterial(0);
		FString MatPath = Mat0 != nullptr ? Mat0.GetPathName() : "None";
		FString Signature = FString::Format("{}|{}", MeshKey, MatPath);

		int32 Prev = SignatureCounts.Contains(Signature) ? SignatureCounts[Signature] : 0;
		SignatureCounts.Add(Signature, Prev + 1);
	}
}

FJsonArray Candidates;
int32 CandidateGroupCount = 0;
int32 PotentialDrawCallsSaved = 0;

TArray<FString> SignatureCountsKeys;
SignatureCounts.GetKeys(SignatureCountsKeys);
for (int32 SignatureCountsIdx = 0; SignatureCountsIdx < SignatureCountsKeys.Num(); ++SignatureCountsIdx)
{
	FString Sig = SignatureCountsKeys[SignatureCountsIdx];
	int32 Count = SignatureCounts[Sig];
	if (Count >= 25)
	{
		CandidateGroupCount += 1;
		PotentialDrawCallsSaved += (Count - 1);
		if (Candidates.Num() < 25)
		{
			FJsonObject Item;
			Item.SetStringField("meshAndMaterialSignature", Sig);
			Item.SetNumberField("duplicateComponentCount", Count);
			Item.SetNumberField("estimatedDrawCallsSaved", Count - 1);
			Candidates.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("scannedNonInstancedMeshComps", TotalStaticMeshComps);
Report.SetNumberField("uniqueMeshMaterialSignatures", SignatureCounts.Num());
Report.SetNumberField("batchingCandidateGroups", CandidateGroupCount);
Report.SetNumberField("potentialDrawCallsSaved", PotentialDrawCallsSaved);
Report.SetArrayField("batchingCandidates", Candidates);

UE_LOGFMT(LogAngelscript, Log, "Draw-call batching audit: {} mesh/material groups (>=25 copies) could save ~{} draw calls via HISM/ISM.", CandidateGroupCount, PotentialDrawCallsSaved);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
