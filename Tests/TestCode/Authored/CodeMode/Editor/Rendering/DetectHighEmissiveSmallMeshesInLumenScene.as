/**
 * @version v1
 * @summary Detects small bright emissive meshes in the active level that inject noisy fireflies into the Lumen global illumination scene.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * detect-high-emissive-small-meshes-in-lumen-scene
 */
/**
 * @begin detect-high-emissive-small-meshes-in-lumen-scene
 * @summary Scans small static mesh components with bAffectDistanceFieldLighting enabled whose material instances exceed an emissive intensity of 5.0.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

float32 SmallMeshMaxRadiusCm = 40.0f;
float32 EmissiveThreshold = 5.0f;

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FJsonArray FireflyOffenders;
int32 InspectedSmallMeshes = 0;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor Actor = MeshActors[Index];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	UStaticMeshComponent MeshComp = Actor.StaticMeshComponent;
	if (MeshComp == nullptr || !MeshComp.bAffectDistanceFieldLighting)
	{
		continue;
	}

	float32 BoundsRadius = MeshComp.Bounds.SphereRadius;
	if (BoundsRadius <= 0.0f || BoundsRadius > SmallMeshMaxRadiusCm)
	{
		continue;
	}

	InspectedSmallMeshes += 1;
	int32 NumMats = MeshComp.GetNumMaterials();
	for (int32 SlotIdx = 0; SlotIdx < NumMats; ++SlotIdx)
	{
		UMaterialInstanceConstant MatInst = Cast<UMaterialInstanceConstant>(MeshComp.GetMaterial(SlotIdx));
		if (MatInst == nullptr)
		{
			continue;
		}

		float32 EmissiveStrength = UMaterialEditingLibrary::GetMaterialInstanceScalarParameterValue(MatInst, n"EmissiveIntensity");
		if (EmissiveStrength <= 0.0f)
		{
			EmissiveStrength = UMaterialEditingLibrary::GetMaterialInstanceScalarParameterValue(MatInst, n"EmissivePower");
		}

		if (EmissiveStrength > EmissiveThreshold)
		{
			FJsonObject Entry;
			Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			Entry.SetStringField("materialInstance", MatInst.GetPathName());
			Entry.SetNumberField("slotIndex", SlotIdx);
			Entry.SetNumberField("boundsRadiusCm", BoundsRadius);
			Entry.SetNumberField("emissiveIntensity", EmissiveStrength);
			FireflyOffenders.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedSmallMeshes", InspectedSmallMeshes);
Report.SetNumberField("smallMeshMaxRadiusCm", SmallMeshMaxRadiusCm);
Report.SetNumberField("emissiveThreshold", EmissiveThreshold);
Report.SetNumberField("offenderCount", FireflyOffenders.Num());
Report.SetArrayField("offenders", FireflyOffenders);

if (FireflyOffenders.Num() > 0)
{
	Warning(f"Found {FireflyOffenders.Num()} small high-emissive meshes contributing to Lumen GI noise.");
}
else
{
	Log(f"No small high-emissive Lumen firefly offenders found among {InspectedSmallMeshes} inspected meshes.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
