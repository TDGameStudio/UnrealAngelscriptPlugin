/**
 * @version v1
 * @summary Inserts a PBR Roughness Clamp [0.04, 0.98] guardrail before MP_Roughness on opaque materials to prevent specular aliasing.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * insert-roughness-min-max-clamp-guardrail
 */
/**
 * @begin insert-roughness-min-max-clamp-guardrail
 * @summary Scans opaque /Game/Materials assets and splices a UMaterialExpressionClamp [0.04, 0.98] before unclamped MP_Roughness inputs.
 * @topic CodeMode
 */
float32 MinRoughness = 0.04f;
float32 MaxRoughness = 0.98f;
TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Materials", Assets, true);

FJsonArray GuardedMaterials;
int32 InspectedOpaque = 0;
int32 SkippedAlreadySafe = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UMaterial Material = Cast<UMaterial>(Assets[Index].GetAsset());
	if (Material == nullptr || Material.BlendMode != EBlendMode::BLEND_Opaque)
	{
		continue;
	}

	InspectedOpaque += 1;
	UMaterialExpression RoughRoot = UMaterialEditingLibrary::GetMaterialPropertyInputNode(Material, EMaterialProperty::MP_Roughness);
	if (RoughRoot == nullptr)
	{
		continue;
	}

	UMaterialExpressionClamp ExistingClamp = Cast<UMaterialExpressionClamp>(RoughRoot);
	if (ExistingClamp != nullptr && ExistingClamp.MinDefault >= MinRoughness && ExistingClamp.MaxDefault <= MaxRoughness)
	{
		SkippedAlreadySafe += 1;
		continue;
	}

	FString OutputPin = UMaterialEditingLibrary::GetMaterialPropertyInputNodeOutputName(Material, EMaterialProperty::MP_Roughness);

	Material.Modify();
	UMaterialExpressionClamp GuardClamp = Cast<UMaterialExpressionClamp>(
		UMaterialEditingLibrary::CreateMaterialExpression(
			Material,
			UMaterialExpressionClamp::StaticClass(),
			RoughRoot.MaterialExpressionEditorX + 180,
			RoughRoot.MaterialExpressionEditorY));
	GuardClamp.MinDefault = MinRoughness;
	GuardClamp.MaxDefault = MaxRoughness;

	UMaterialEditingLibrary::ConnectMaterialExpressions(RoughRoot, OutputPin, GuardClamp, "");
	UMaterialEditingLibrary::ConnectMaterialProperty(GuardClamp, "", EMaterialProperty::MP_Roughness);
	UMaterialEditingLibrary::RecompileMaterial(Material);

	FJsonObject Entry;
	Entry.SetStringField("materialPath", Material.GetPathName());
	Entry.SetStringField("previousRootClass", RoughRoot.GetClass().GetName());
	Entry.SetStringField("outputPin", OutputPin);
	GuardedMaterials.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("inspectedOpaqueMaterials", InspectedOpaque);
Report.SetNumberField("alreadySafeCount", SkippedAlreadySafe);
Report.SetNumberField("guardedCount", GuardedMaterials.Num());
Report.SetNumberField("minRoughness", MinRoughness);
Report.SetNumberField("maxRoughness", MaxRoughness);
Report.SetArrayField("guarded", GuardedMaterials);

Log(f"Inserted PBR roughness clamp [{MinRoughness}, {MaxRoughness}] into {GuardedMaterials.Num()} opaque materials.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
