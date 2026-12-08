/**
 * @version v1
 * @summary Audits MetaHuman FaceRig UDNAAsset and URigLogic joint, blend shape, and animated map counts per LOD against budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MetaHumanRigLogic
 *
 * check-face-rig-logic-joint-blend-shape-budgets
 */
/**
 * @begin check-face-rig-logic-joint-blend-shape-budgets
 * @summary Inspects project UDNAAsset assets via RigLogic behavior queries to verify LOD0 and mid-LOD joint and blend shape channel counts stay within budgets.
 * @topic CodeMode
 */
int32 MaxLod0Joints = 900;
int32 MaxLod0BlendShapes = 750;
int32 MaxLod2Joints = 260;

TArray<FAssetData> DnaAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/RigLogicModule"), FName("DNAAsset")), DnaAssets);

FJsonArray OverBudgetRigs;
int32 InspectedDnas = 0;

for (int32 Index = 0; Index < DnaAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", DnaAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UDNAAsset Dna = Cast<UDNAAsset>(DnaAssets[Index].GetAsset());
	if (Dna == nullptr)
	{
		continue;
	}

	InspectedDnas += 1;
	int32 LodCount = MetaHumanAudit::GetDnaLodCount(Dna);
	int32 Lod0Joints = MetaHumanAudit::GetDnaActiveJointCount(Dna, 0);
	int32 Lod0BlendShapes = MetaHumanAudit::GetDnaBlendShapeChannelCount(Dna, 0);
	int32 Lod0AnimMaps = MetaHumanAudit::GetDnaAnimatedMapCount(Dna, 0);
	int32 Lod2Joints = (LodCount > 2) ? MetaHumanAudit::GetDnaActiveJointCount(Dna, 2) : Lod0Joints;

	if (Lod0Joints > MaxLod0Joints || Lod0BlendShapes > MaxLod0BlendShapes || Lod2Joints > MaxLod2Joints)
	{
		FJsonObject Entry;
		Entry.SetStringField("dnaPath", Dna.GetPathName());
		Entry.SetNumberField("lodCount", LodCount);
		Entry.SetNumberField("lod0Joints", Lod0Joints);
		Entry.SetNumberField("lod0BlendShapes", Lod0BlendShapes);
		Entry.SetNumberField("lod0AnimatedMaps", Lod0AnimMaps);
		Entry.SetNumberField("lod2Joints", Lod2Joints);
		OverBudgetRigs.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedDnaAssets", InspectedDnas);
Report.SetNumberField("maxLod0Joints", MaxLod0Joints);
Report.SetNumberField("maxLod0BlendShapes", MaxLod0BlendShapes);
Report.SetNumberField("maxLod2Joints", MaxLod2Joints);
Report.SetNumberField("overBudgetCount", OverBudgetRigs.Num());
Report.SetArrayField("overBudgetRigs", OverBudgetRigs);

if (OverBudgetRigs.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "FaceRig RigLogic audit found {} UDNAAsset rigs exceeding joint or blend shape budgets.", OverBudgetRigs.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} FaceRig UDNAAsset files within LOD0 and LOD2 RigLogic budgets.", InspectedDnas);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
