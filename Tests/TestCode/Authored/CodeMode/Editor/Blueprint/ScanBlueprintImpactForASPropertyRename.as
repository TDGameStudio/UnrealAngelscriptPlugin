/**
 * @version v1
 * @summary Scans Blueprint graphs and CDO property overrides for references to an AngelScript property before renaming or removing it.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:FPropertyBridge
 *
 * scan-blueprint-impact-for-as-property-rename
 */
/**
 * @begin scan-blueprint-impact-for-as-property-rename
 * @summary Searches BlueprintAudit::GetAllNodes and Reflection::DiffAgainstArchetype across /Game/ Blueprints for usages of a target property name.
 * @topic CodeMode
 */
FString TargetProperty = CodeMode::SessionHas("RenameTargetProperty")
	? CodeMode::SessionGet("RenameTargetProperty")
	: "MaxStamina";

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray GraphReferences;
FJsonArray CDOOverrideReferences;
int32 ScannedBlueprints = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	ScannedBlueprints += 1;
	FString PkgPath = Asset.PackageName.ToString();

	TArray<FBlueprintGraphNodeInfo> Nodes;
	BlueprintAudit::GetAllNodes(BP, Nodes);
	for (int32 NIdx = 0; NIdx < Nodes.Num(); ++NIdx)
	{
		if (Nodes[NIdx].MemberName == TargetProperty)
		{
			FJsonObject Ref;
			Ref.SetStringField("blueprintPath", PkgPath);
			Ref.SetStringField("graphName", Nodes[NIdx].GraphName);
			Ref.SetStringField("nodeClass", Nodes[NIdx].NodeClass);
			GraphReferences.AddObject(Ref);
		}
	}

	if (BP.GeneratedClass != nullptr)
	{
		UObject CDO = BP.GeneratedClass.GetDefaultObject(false);
		if (CDO != nullptr)
		{
			TArray<FPropertyDiffEntry> Diffs;
			Reflection::DiffAgainstArchetype(CDO, Diffs);
			for (int32 DIdx = 0; DIdx < Diffs.Num(); ++DIdx)
			{
				if (Diffs[DIdx].PropertyName == TargetProperty)
				{
					FJsonObject OverrideRef;
					OverrideRef.SetStringField("blueprintPath", PkgPath);
					OverrideRef.SetStringField("archetypeValue", Diffs[DIdx].ArchetypeValueText);
					OverrideRef.SetStringField("overrideValue", Diffs[DIdx].CurrentValueText);
					CDOOverrideReferences.AddObject(OverrideRef);
				}
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("targetProperty", TargetProperty);
Report.SetNumberField("scannedBlueprints", ScannedBlueprints);
Report.SetNumberField("graphReferenceCount", GraphReferences.Num());
Report.SetNumberField("cdoOverrideReferenceCount", CDOOverrideReferences.Num());
Report.SetArrayField("graphReferences", GraphReferences);
Report.SetArrayField("cdoOverrideReferences", CDOOverrideReferences);

UE_LOGFMT(LogAngelscript, Log, "Property rename scan for {}: {} graph refs and {} CDO overrides across {} Blueprints.", TargetProperty, GraphReferences.Num(), CDOOverrideReferences.Num(), ScannedBlueprints);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
