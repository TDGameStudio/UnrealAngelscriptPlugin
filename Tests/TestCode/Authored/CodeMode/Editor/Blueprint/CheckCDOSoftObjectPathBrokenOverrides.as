/**
 * @version v1
 * @summary Audits Blueprint CDO soft object and soft class path overrides for references to deprecated or missing packages.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * check-cdo-soft-object-path-broken-overrides
 */
/**
 * @begin check-cdo-soft-object-path-broken-overrides
 * @summary Scans Blueprint CDO property text for soft references pointing to deprecated folders or nonexistent packages in AssetRegistry.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSub = UEditorAssetSubsystem::Get();
TArray<UObject> ActorCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), ActorCDOs);

FJsonArray BrokenPaths;

for (int32 Index = 0; Index < ActorCDOs.Num(); ++Index)
{
	UObject CDO = ActorCDOs[Index];
	if (CDO == nullptr || CDO.GetClass().GetSuperClass() == nullptr)
	{
		continue;
	}

	UObject ParentCDO = CDO.GetClass().GetSuperClass().GetDefaultObject();
	if (ParentCDO == nullptr)
	{
		continue;
	}

	TArray<FString> DiffProps;
	Reflection::DiffAgainstArchetype(CDO, ParentCDO, DiffProps);

	for (int32 PropIndex = 0; PropIndex < DiffProps.Num(); ++PropIndex)
	{
		FString ValueText;
		if (!CodeMode::Reflection::GetPropertyText(CDO, FName(DiffProps[PropIndex]), ValueText))
		{
			continue;
		}

		if (!ValueText.Contains("/Game/"))
		{
			continue;
		}

		bool bPointsToDeprecated = ValueText.Contains("/Game/Deprecated/") || ValueText.Contains("/Game/Old/");
		bool bMissingAsset = AssetSub != nullptr && !AssetSub.DoesAssetExist(ValueText);
		if (bPointsToDeprecated || bMissingAsset)
		{
			FJsonObject Issue;
			Issue.SetStringField("classPath", CDO.GetClass().GetPathName());
			Issue.SetStringField("propertyName", DiffProps[PropIndex]);
			Issue.SetStringField("softPathValue", ValueText);
			Issue.SetBoolField("deprecatedPath", bPointsToDeprecated);
			Issue.SetBoolField("missingAsset", bMissingAsset);
			BrokenPaths.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedCDOs", ActorCDOs.Num());
Report.SetNumberField("brokenSoftPathCount", BrokenPaths.Num());
Report.SetArrayField("brokenSoftPaths", BrokenPaths);

UE_LOGFMT(LogAngelscript, Log, "Audited Blueprint CDO soft path overrides across {} classes; found {} broken or deprecated references.", ActorCDOs.Num(), BrokenPaths.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
