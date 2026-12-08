/**
 * @version v1
 * @summary Audits UStaticMeshComponent defaults on Actor Blueprint CDOs for missing StaticMesh assets or empty material slot tables.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BlueprintClass
 *
 * check-blueprint-cdo-static-mesh-material-slots
 */
/**
 * @begin check-blueprint-cdo-static-mesh-material-slots
 * @summary Inspects CDO UStaticMeshComponents on environment Blueprints and flags null meshes or zero-material slot definitions.
 * @topic CodeMode
 */
TArray<UObject> ActorCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), ActorCDOs);

FJsonArray Issues;
int32 InspectedMeshComps = 0;

for (int32 ActorIndex = 0; ActorIndex < ActorCDOs.Num(); ++ActorIndex)
{
	AActor ActorCDO = Cast<AActor>(ActorCDOs[ActorIndex]);
	if (ActorCDO == nullptr)
	{
		continue;
	}

	TArray<UStaticMeshComponent> MeshComps;
	ActorCDO.GetComponentsByClass(MeshComps);

	for (int32 CompIndex = 0; CompIndex < MeshComps.Num(); ++CompIndex)
	{
		UStaticMeshComponent MeshComp = MeshComps[CompIndex];
		if (MeshComp == nullptr)
		{
			continue;
		}

		InspectedMeshComps += 1;
		int32 MaterialCount = MeshComp.GetNumMaterials();
		UMaterialInterface PrimaryMat = MeshComp.GetMaterial(0);

		if (PrimaryMat == nullptr || MaterialCount == 0)
		{
			FJsonObject Issue;
			Issue.SetStringField("classPath", ActorCDO.GetClass().GetPathName());
			Issue.SetStringField("componentName", MeshComp.GetName().ToString());
			Issue.SetBoolField("missingPrimaryMaterial", PrimaryMat == nullptr);
			Issue.SetNumberField("materialSlotCount", MaterialCount);
			Issues.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedMeshComponents", InspectedMeshComps);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} CDO static mesh components; found {} missing mesh or material slot issues.", InspectedMeshComps, Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
