/**
 * @version v1
 * @summary Audits Blueprint CDOs for object reference properties explicitly overridden to None when the parent CDO supplies a valid asset.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * check-cdo-null-object-reference-overrides
 */
/**
 * @begin check-cdo-null-object-reference-overrides
 * @summary Diffs Blueprint CDOs against parent archetypes and flags overridden object properties cleared to None.
 * @topic CodeMode
 */
TArray<UObject> ActorCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), ActorCDOs);

FJsonArray ClearedReferences;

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

	TArray<FString> DiffPropNames;
	Reflection::DiffAgainstArchetype(CDO, ParentCDO, DiffPropNames);

	for (int32 PropIndex = 0; PropIndex < DiffPropNames.Num(); ++PropIndex)
	{
		FName PropName = FName(DiffPropNames[PropIndex]);
		FString ChildText;
		FString ParentText;
		if (!CodeMode::Reflection::GetPropertyText(CDO, PropName, ChildText) || !CodeMode::Reflection::GetPropertyText(ParentCDO, PropName, ParentText))
		{
			continue;
		}

		bool bClearedToNone = (ChildText == "None" || ChildText == "nullptr") && ParentText != "None" && ParentText.Contains("/Game/");
		if (bClearedToNone)
		{
			FJsonObject Entry;
			Entry.SetStringField("classPath", CDO.GetClass().GetPathName());
			Entry.SetStringField("propertyName", DiffPropNames[PropIndex]);
			Entry.SetStringField("parentAssetReference", ParentText);
			ClearedReferences.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBlueprintCDOs", ActorCDOs.Num());
Report.SetNumberField("clearedReferenceCount", ClearedReferences.Num());
Report.SetArrayField("clearedReferences", ClearedReferences);

if (ClearedReferences.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} Blueprint CDO properties explicitly cleared to None over valid parent references.", ClearedReferences.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No Blueprint CDO properties were cleared to None across {} scanned classes.", ActorCDOs.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
