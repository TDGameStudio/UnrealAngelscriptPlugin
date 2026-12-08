/**
 * @version v1
 * @summary Audits SCS UStaticMeshComponent templates for unassigned StaticMesh assets or placeholder WorldGridMaterial overrides.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-scs-missing-static-mesh-and-materials
 */
/**
 * @begin check-scs-missing-static-mesh-and-materials
 * @summary Walks SCS nodes on environment Blueprints to find UStaticMeshComponent templates missing meshes or referencing WorldGridMaterial.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), BlueprintAssets, true);

FJsonArray Violations;
int32 ScannedMeshTemplates = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	UBlueprint BP = Cast<UBlueprint>(BlueprintAssets[Index].GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	TArray<USCS_Node> Nodes;
	BlueprintAudit::GetSCSNodes(BP, Nodes);

	for (int32 NodeIndex = 0; NodeIndex < Nodes.Num(); ++NodeIndex)
	{
		USCS_Node Node = Nodes[NodeIndex];
		if (Node == nullptr)
		{
			continue;
		}

		UStaticMeshComponent MeshTemplate = Cast<UStaticMeshComponent>(Node.ComponentTemplate);
		if (MeshTemplate == nullptr)
		{
			continue;
		}

		ScannedMeshTemplates += 1;
		bool bMissingMesh = MeshTemplate.StaticMesh == nullptr;
		bool bUsesWorldGrid = false;

		int32 MatCount = MeshTemplate.GetNumMaterials();
		for (int32 SlotIndex = 0; SlotIndex < MatCount; ++SlotIndex)
		{
			UMaterialInterface Mat = MeshTemplate.GetMaterial(SlotIndex);
			if (Mat != nullptr && Mat.GetName().ToString().Contains("WorldGridMaterial"))
			{
				bUsesWorldGrid = true;
			}
		}

		if (bMissingMesh || bUsesWorldGrid)
		{
			FJsonObject Issue;
			Issue.SetStringField("blueprintPath", BP.GetPathName());
			Issue.SetStringField("componentName", Node.GetVariableName().ToString());
			Issue.SetBoolField("missingMesh", bMissingMesh);
			Issue.SetBoolField("usesWorldGridMaterial", bUsesWorldGrid);
			Violations.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedMeshTemplates", ScannedMeshTemplates);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} SCS static mesh templates; found {} missing mesh or placeholder material issues.", ScannedMeshTemplates, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
