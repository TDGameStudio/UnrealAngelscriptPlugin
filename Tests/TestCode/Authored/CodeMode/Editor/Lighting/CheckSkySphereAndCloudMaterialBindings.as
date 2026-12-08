/**
 * @version v1
 * @summary Verifies VolumetricCloud material domain usage flags and detects legacy SkySphere meshes occluding SkyAtmosphere.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-sky-sphere-and-cloud-material-bindings
 */
/**
 * @begin check-sky-sphere-and-cloud-material-bindings
 * @summary Checks VolumetricCloud materials for MD_Volume domain and flags legacy BP_Sky_Sphere actors coexisting with UE5 SkyAtmosphere.
 * @topic CodeMode
 */
TArray<AVolumetricCloud> Clouds;
GetAllActorsOfClass(Clouds);

TArray<ASkyAtmosphere> Atmospheres;
GetAllActorsOfClass(Atmospheres);

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 InvalidCloudMaterialCount = 0;
FJsonArray CloudMaterialIssues;

for (int32 Index = 0; Index < Clouds.Num(); ++Index)
{
	AVolumetricCloud CloudActor = Clouds[Index];
	if (CloudActor == nullptr)
	{
		continue;
	}

	TArray<UVolumetricCloudComponent> Comps;
	CloudActor.GetComponentsByClass(Comps);
	if (Comps.Num() == 0 || Comps[0] == nullptr)
	{
		continue;
	}

	UMaterialInterface CloudMat = Comps[0].Material;
	if (CloudMat == nullptr)
	{
		InvalidCloudMaterialCount += 1;
		CloudMaterialIssues.AddString(FString::Format("{}: Missing VolumetricCloud material.", CloudActor.GetActorNameOrLabel()));
		continue;
	}

	FString DomainName = MaterialAudit::GetMaterialDomainName(CloudMat);
	bool bUsedWithClouds = MaterialAudit::IsMaterialUsedWithVolumetricCloud(CloudMat);
	if (DomainName != "MD_Volume" || !bUsedWithClouds)
	{
		InvalidCloudMaterialCount += 1;
		CloudMaterialIssues.AddString(FString::Format("{}: Material {} has domain={}, UsedWithVolumetricCloud={}.", CloudActor.GetActorNameOrLabel(), CloudMat.GetName(), DomainName, bUsedWithClouds));
	}
}

FJsonArray LegacySkySpheres;
if (Atmospheres.Num() > 0)
{
	for (int32 Index = 0; Index < AllActors.Num(); ++Index)
	{
		AActor Actor = AllActors[Index];
		if (Actor == nullptr || Actor.IsHidden())
		{
			continue;
		}
		FString ClassName = Actor.GetClass().GetName();
		if (ClassName.Contains("Sky_Sphere") || ClassName.Contains("SkySphere"))
		{
			LegacySkySpheres.AddString(Actor.GetActorNameOrLabel());
		}
	}
}

if (InvalidCloudMaterialCount > 0 || LegacySkySpheres.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Sky/cloud binding audit found {} invalid cloud materials and {} legacy sky spheres.", InvalidCloudMaterialCount, LegacySkySpheres.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} VolumetricCloud materials valid and zero conflicting legacy SkySphere actors found.", Clouds.Num());
}

FJsonObject Report;
Report.SetNumberField("volumetricCloudCount", Clouds.Num());
Report.SetNumberField("invalidCloudMaterialCount", InvalidCloudMaterialCount);
Report.SetNumberField("legacySkySphereCount", LegacySkySpheres.Num());
Report.SetArrayField("cloudMaterialIssues", CloudMaterialIssues);
Report.SetArrayField("legacySkySpheres", LegacySkySpheres);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
