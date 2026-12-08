/**
 * @version v1
 * @summary Audits small prop Blueprint SCS mesh templates that leave dynamic shadow casting enabled despite tiny bounding radii.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-scs-shadow-casting-on-small-props
 */
/**
 * @begin check-scs-shadow-casting-on-small-props
 * @summary Inspects SCS UStaticMeshComponent templates under /Game/Props and flags meshes under 25 cm bounds radius casting dynamic shadows.
 * @topic CodeMode
 */
const float32 SmallPropRadiusThreshold = 25.0f;

TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Props"), BlueprintAssets, true);

FJsonArray ShadowOffenders;
int32 AuditedSmallMeshes = 0;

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

		UStaticMeshComponent MeshComp = Cast<UStaticMeshComponent>(Node.ComponentTemplate);
		if (MeshComp == nullptr || MeshComp.StaticMesh == nullptr)
		{
			continue;
		}

		float32 BoundsRadius = MeshComp.StaticMesh.GetBounds().SphereRadius;
		if (BoundsRadius >= SmallPropRadiusThreshold)
		{
			continue;
		}

		AuditedSmallMeshes += 1;
		if (MeshComp.CastShadow && MeshComp.bCastDynamicShadow)
		{
			FJsonObject Item;
			Item.SetStringField("blueprintPath", BP.GetPathName());
			Item.SetStringField("componentName", Node.GetVariableName().ToString());
			Item.SetNumberField("boundsRadiusCm", BoundsRadius);
			ShadowOffenders.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("radiusThresholdCm", SmallPropRadiusThreshold);
Report.SetNumberField("auditedSmallMeshes", AuditedSmallMeshes);
Report.SetNumberField("shadowOffenderCount", ShadowOffenders.Num());
Report.SetArrayField("shadowOffenders", ShadowOffenders);

UE_LOGFMT(LogAngelscript, Log, "Audited {} small SCS prop mesh templates; {} cast dynamic shadows below {} cm.", AuditedSmallMeshes, ShadowOffenders.Num(), SmallPropRadiusThreshold);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
