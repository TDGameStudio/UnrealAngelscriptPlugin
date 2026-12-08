/**
 * @version v1
 * @summary Detects bUseMaterialAttributes materials driven by a single trivial MakeMaterialAttributes node and rewires channels back to standard outputs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MaterialEditing
 *
 * rewire-mat-attrs-to-standard-out
 */
/**
 * @begin rewire-mat-attrs-to-standard-out
 * @summary Audits bUseMaterialAttributes graphs where MP_MaterialAttributes terminates directly in a single MakeMaterialAttributes node and flattens them to standard pins.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Materials"), Assets, true);

FJsonArray SimplifiedMaterials;
int32 AuditedAttrMaterials = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UMaterial Material = Cast<UMaterial>(Assets[Index].GetAsset());
	if (Material == nullptr || !Material.bUseMaterialAttributes)
	{
		continue;
	}

	AuditedAttrMaterials += 1;
	UMaterialExpression AttrRoot = UMaterialEditingLibrary::GetMaterialPropertyInputNode(Material, EMaterialProperty::MP_MaterialAttributes);
	UMaterialExpressionMakeMaterialAttributes MakeNode = Cast<UMaterialExpressionMakeMaterialAttributes>(AttrRoot);
	if (MakeNode == nullptr)
	{
		continue;
	}

	Material.Modify();
	int32 RewiredPins = 0;

	if (MakeNode.BaseColor.Expression != nullptr)
	{
		UMaterialEditingLibrary::ConnectMaterialProperty(MakeNode.BaseColor.Expression, FString::Format("{}", MakeNode.BaseColor.OutputIndex), EMaterialProperty::MP_BaseColor);
		RewiredPins += 1;
	}
	if (MakeNode.Roughness.Expression != nullptr)
	{
		UMaterialEditingLibrary::ConnectMaterialProperty(MakeNode.Roughness.Expression, FString::Format("{}", MakeNode.Roughness.OutputIndex), EMaterialProperty::MP_Roughness);
		RewiredPins += 1;
	}
	if (MakeNode.Metallic.Expression != nullptr)
	{
		UMaterialEditingLibrary::ConnectMaterialProperty(MakeNode.Metallic.Expression, FString::Format("{}", MakeNode.Metallic.OutputIndex), EMaterialProperty::MP_Metallic);
		RewiredPins += 1;
	}
	if (MakeNode.Normal.Expression != nullptr)
	{
		UMaterialEditingLibrary::ConnectMaterialProperty(MakeNode.Normal.Expression, FString::Format("{}", MakeNode.Normal.OutputIndex), EMaterialProperty::MP_Normal);
		RewiredPins += 1;
	}
	if (MakeNode.EmissiveColor.Expression != nullptr)
	{
		UMaterialEditingLibrary::ConnectMaterialProperty(MakeNode.EmissiveColor.Expression, FString::Format("{}", MakeNode.EmissiveColor.OutputIndex), EMaterialProperty::MP_EmissiveColor);
		RewiredPins += 1;
	}

	if (RewiredPins > 0)
	{
		Material.bUseMaterialAttributes = false;
		UMaterialEditingLibrary::DeleteMaterialExpression(Material, MakeNode);
		UMaterialEditingLibrary::LayoutMaterialExpressions(Material);
		UMaterialEditingLibrary::RecompileMaterial(Material);

		FJsonObject Entry;
		Entry.SetStringField("materialPath", Material.GetPathName());
		Entry.SetNumberField("rewiredStandardPins", RewiredPins);
		SimplifiedMaterials.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMaterialAttributesGraphs", AuditedAttrMaterials);
Report.SetNumberField("simplifiedMaterialCount", SimplifiedMaterials.Num());
Report.SetArrayField("simplifiedMaterials", SimplifiedMaterials);

UE_LOGFMT(LogAngelscript, Log, "Simplified {} trivial MakeMaterialAttributes materials back to standard material outputs.", SimplifiedMaterials.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
