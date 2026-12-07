/**
 * @version v1
 * @summary Audits SCS UPrimitiveComponent templates in /Game/Environment for ad-hoc Custom collision profiles or OverlapAllDynamic defaults.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * validate-scs-collision-profile-consistency
 */
/**
 * @begin validate-scs-collision-profile-consistency
 * @summary Inspects collision profile names on environment Blueprint SCS primitive templates to enforce standardized project collision presets.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(n"/Game/Environment", BlueprintAssets, true);

FJsonArray NonStandardProfiles;
int32 AuditedTemplates = 0;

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

		UPrimitiveComponent Prim = Cast<UPrimitiveComponent>(Node.ComponentTemplate);
		if (Prim == nullptr)
		{
			continue;
		}

		AuditedTemplates += 1;
		FName Profile = Prim.GetCollisionProfileName();
		bool bIsCustom = Profile == n"Custom";
		bool bIsOverlapAll = Profile == n"OverlapAllDynamic" || Profile == n"OverlapAll";

		if (bIsCustom || bIsOverlapAll)
		{
			FJsonObject Issue;
			Issue.SetStringField("blueprintPath", BP.GetPathName());
			Issue.SetStringField("componentName", Node.GetVariableName().ToString());
			Issue.SetStringField("collisionProfile", Profile.ToString());
			Issue.SetBoolField("customProfile", bIsCustom);
			NonStandardProfiles.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedEnvironmentTemplates", AuditedTemplates);
Report.SetNumberField("nonStandardProfileCount", NonStandardProfiles.Num());
Report.SetArrayField("nonStandardProfiles", NonStandardProfiles);

Log(f"Audited {AuditedTemplates} environment SCS primitive templates; found {NonStandardProfiles.Num()} non-standard collision profiles.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
