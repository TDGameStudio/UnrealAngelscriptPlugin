/**
 * @version v1
 * @summary Audits legacy Subsurface, ClearCoat, and Cloth shading-model materials for UE5 Substrate Slab BSDF migration readiness.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MaterialEditing
 *
 * migrate-legacy-subsurface-to-substrate-slab
 */
/**
 * @begin migrate-legacy-subsurface-to-substrate-slab
 * @summary Inspects non-DefaultLit materials and checks connected legacy pins (SubsurfaceColor, CustomData0, Specular) to generate a Substrate conversion report.
 * @topic CodeMode
 */
TArray<FAssetData> Materials;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Material")), Materials);

FJsonArray MigrationPlan;
int32 AuditedCount = 0;
int32 LegacyShadingCount = 0;

for (int32 MatIdx = 0; MatIdx < Materials.Num(); ++MatIdx)
{
	FString PkgStr = FString::Format("{}", Materials[MatIdx].PackageName);
	if (!PkgStr.StartsWith("/Game/"))
	{
		continue;
	}

	UMaterial Material = Cast<UMaterial>(Materials[MatIdx].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	EMaterialShadingModel Model = Material.GetShadingModels().GetFirstShadingModel();
	bool bLegacySpecialModel =
		Model == EMaterialShadingModel::MSM_Subsurface ||
		Model == EMaterialShadingModel::MSM_SubsurfaceProfile ||
		Model == EMaterialShadingModel::MSM_ClearCoat ||
		Model == EMaterialShadingModel::MSM_Cloth;
	if (!bLegacySpecialModel)
	{
		continue;
	}

	LegacyShadingCount += 1;
	bool bHasSubsurfacePin = UMaterialEditingLibrary::GetMaterialPropertyInputNode(Material, EMaterialProperty::MP_SubsurfaceColor) != nullptr;
	bool bHasCustomData0 = UMaterialEditingLibrary::GetMaterialPropertyInputNode(Material, EMaterialProperty::MP_CustomData0) != nullptr;
	bool bHasCustomData1 = UMaterialEditingLibrary::GetMaterialPropertyInputNode(Material, EMaterialProperty::MP_CustomData1) != nullptr;
	bool bHasSpecularPin = UMaterialEditingLibrary::GetMaterialPropertyInputNode(Material, EMaterialProperty::MP_Specular) != nullptr;

	FString TargetSlabStrategy = "SubstrateSlabBSDF_Default";
	if (Model == EMaterialShadingModel::MSM_ClearCoat)
	{
		TargetSlabStrategy = "SubstrateVerticalLayering_CoatOverBaseSlab";
	}
	else if (Model == EMaterialShadingModel::MSM_Subsurface || Model == EMaterialShadingModel::MSM_SubsurfaceProfile)
	{
		TargetSlabStrategy = "SubstrateSlabBSDF_MeanFreePathSubsurface";
	}
	else if (Model == EMaterialShadingModel::MSM_Cloth)
	{
		TargetSlabStrategy = "SubstrateSlabBSDF_FuzzAmountAndRoughness";
	}

	FJsonObject Entry;
	Entry.SetStringField("materialPath", Material.GetPathName());
	Entry.SetStringField("legacyShadingModel", FString::Format("{}", Model));
	Entry.SetStringField("recommendedSubstrateNode", TargetSlabStrategy);
	Entry.SetBoolField("usesSubsurfaceColorPin", bHasSubsurfacePin);
	Entry.SetBoolField("usesCustomData0", bHasCustomData0);
	Entry.SetBoolField("usesCustomData1", bHasCustomData1);
	Entry.SetBoolField("usesSpecularPin", bHasSpecularPin);
	MigrationPlan.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("auditedMaterials", AuditedCount);
Report.SetNumberField("legacyShadingMaterials", LegacyShadingCount);
Report.SetArrayField("substrateMigrationPlan", MigrationPlan);

UE_LOGFMT(LogAngelscript, Log, "Generated Substrate Slab migration plan for {} legacy shading-model materials out of {} audited.", LegacyShadingCount, AuditedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
