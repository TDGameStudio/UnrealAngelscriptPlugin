/**
 * @version v1
 * @summary Wraps active PixelDepthOffset branches in a FeatureLevelSwitch so ES3_1 mobile bypasses expensive parallax depth offsets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * wrap-parallax-occlusion-in-feature-level-switch
 */
/**
 * @begin wrap-parallax-occlusion-in-feature-level-switch
 * @summary Audits MP_PixelDepthOffset across /Game/Materials and inserts a FeatureLevelSwitch routing ES3_1 to zero while keeping SM5/SM6 active.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Materials", Assets, true);

FJsonArray PatchedMaterials;
int32 AuditedPdoCount = 0;
int32 AlreadySwitched = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UMaterial Material = Cast<UMaterial>(Assets[Index].GetAsset());
	if (Material == nullptr)
	{
		continue;
	}

	UMaterialExpression PdoRoot = UMaterialEditingLibrary::GetMaterialPropertyInputNode(Material, EMaterialProperty::MP_PixelDepthOffset);
	if (PdoRoot == nullptr)
	{
		continue;
	}

	AuditedPdoCount += 1;
	if (Cast<UMaterialExpressionFeatureLevelSwitch>(PdoRoot) != nullptr)
	{
		AlreadySwitched += 1;
		continue;
	}

	FString OutputPin = UMaterialEditingLibrary::GetMaterialPropertyInputNodeOutputName(Material, EMaterialProperty::MP_PixelDepthOffset);

	Material.Modify();
	UMaterialExpressionConstant ZeroDepth = Cast<UMaterialExpressionConstant>(
		UMaterialEditingLibrary::CreateMaterialExpression(
			Material,
			UMaterialExpressionConstant::StaticClass(),
			PdoRoot.MaterialExpressionEditorX,
			PdoRoot.MaterialExpressionEditorY + 120));
	ZeroDepth.R = 0.0f;

	UMaterialExpressionFeatureLevelSwitch FeatureSwitch = Cast<UMaterialExpressionFeatureLevelSwitch>(
		UMaterialEditingLibrary::CreateMaterialExpression(
			Material,
			UMaterialExpressionFeatureLevelSwitch::StaticClass(),
			PdoRoot.MaterialExpressionEditorX + 240,
			PdoRoot.MaterialExpressionEditorY));

	UMaterialEditingLibrary::ConnectMaterialExpressions(PdoRoot, OutputPin, FeatureSwitch, "Default");
	UMaterialEditingLibrary::ConnectMaterialExpressions(ZeroDepth, "", FeatureSwitch, "ES3_1");
	UMaterialEditingLibrary::ConnectMaterialExpressions(PdoRoot, OutputPin, FeatureSwitch, "SM5");
	UMaterialEditingLibrary::ConnectMaterialExpressions(PdoRoot, OutputPin, FeatureSwitch, "SM6");
	UMaterialEditingLibrary::ConnectMaterialProperty(FeatureSwitch, "", EMaterialProperty::MP_PixelDepthOffset);

	UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	FJsonObject Entry;
	Entry.SetStringField("materialPath", Material.GetPathName());
	Entry.SetStringField("originalPdoNode", PdoRoot.GetClass().GetName());
	Entry.SetStringField("mobileFallback", "ZeroConstant");
	PatchedMaterials.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("auditedPdoMaterials", AuditedPdoCount);
Report.SetNumberField("alreadyFeatureSwitched", AlreadySwitched);
Report.SetNumberField("patchedCount", PatchedMaterials.Num());
Report.SetArrayField("patchedMaterials", PatchedMaterials);

Log(f"Wrapped {PatchedMaterials.Num()} PixelDepthOffset materials in FeatureLevelSwitch (ES3_1 bypassed).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
