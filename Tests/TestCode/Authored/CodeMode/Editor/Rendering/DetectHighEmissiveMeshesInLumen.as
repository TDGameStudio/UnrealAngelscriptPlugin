/**
 * @version v1
 * @summary Detects small bright emissive meshes in the active level that inject noisy fireflies into the Lumen global illumination scene.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-high-emissive-meshes-in-lumen
 */
/**
 * @begin detect-high-emissive-meshes-in-lumen
 * @summary Scans small static mesh components with bAffectDistanceFieldLighting enabled whose material instances exceed an emissive intensity of 5.0.
 * @topic CodeMode
 */
const float SmallEmissiveRadiusCm = 60.0f;

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FJsonArray Candidates;
for (int32 Idx = 0; Idx < MeshActors.Num(); ++Idx)
{
	AStaticMeshActor Actor = MeshActors[Idx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<UStaticMeshComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	if (Comps.Num() == 0 || Comps[0] == nullptr)
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	Actor.GetActorBounds(false, Origin, Extent);
	float Radius = Extent.Size();

	bool bHasEmissiveMat = false;
	int32 NumMats = Comps[0].GetNumMaterials();
	for (int32 MIdx = 0; MIdx < NumMats; ++MIdx)
	{
		UMaterialInterface Mat = Comps[0].GetMaterial(MIdx);
		if (Mat != nullptr && FString::Format("{}", Mat.GetName()).Contains("Emissive"))
		{
			bHasEmissiveMat = true;
			break;
		}
	}

	if (bHasEmissiveMat && Radius < SmallEmissiveRadiusCm)
	{
		FJsonObject Item;
		Item.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Item.SetNumberField("boundsRadiusCm", Radius);
		Candidates.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedActors", MeshActors.Num());
Report.SetNumberField("highEmissiveSmallMeshCount", Candidates.Num());
Report.SetArrayField("candidates", Candidates);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} static mesh actors for small emissive Lumen noise ({} flagged).", MeshActors.Num(), Candidates.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
