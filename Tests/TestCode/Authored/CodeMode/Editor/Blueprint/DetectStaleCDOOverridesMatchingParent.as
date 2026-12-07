/**
 * @version v1
 * @summary Detects redundant Blueprint CDO property overrides whose exported editor text matches the parent class CDO default.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * detect-stale-cdo-overrides-matching-parent
 */
/**
 * @begin detect-stale-cdo-overrides-matching-parent
 * @summary Compares Reflection::GetEditorPropertyText values between child and parent Blueprint CDOs to find zero-delta redundant overrides.
 * @topic CodeMode
 */
TArray<FName> TrackedProperties;
TrackedProperties.Add(n"NetUpdateFrequency");
TrackedProperties.Add(n"MinNetUpdateFrequency");
TrackedProperties.Add(n"InitialLifeSpan");
TrackedProperties.Add(n"NetCullDistanceSquared");

TArray<UObject> ActorCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), ActorCDOs);

FJsonArray MatchingOverrides;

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

	for (int32 PropIndex = 0; PropIndex < TrackedProperties.Num(); ++PropIndex)
	{
		FName PropName = TrackedProperties[PropIndex];
		FString ChildVal;
		FString ParentVal;
		bool bHasChild = CodeMode::Reflection::GetPropertyText(CDO, PropName, ChildVal);
		bool bHasParent = CodeMode::Reflection::GetPropertyText(ParentCDO, PropName, ParentVal);

		if (bHasChild && bHasParent && ChildVal == ParentVal && Reflection::HasLocalOverride(CDO, PropName))
		{
			FJsonObject Item;
			Item.SetStringField("classPath", CDO.GetClass().GetPathName());
			Item.SetStringField("propertyName", PropName.ToString());
			Item.SetStringField("redundantValue", ChildVal);
			MatchingOverrides.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedCDOs", ActorCDOs.Num());
Report.SetNumberField("redundantOverrideCount", MatchingOverrides.Num());
Report.SetArrayField("redundantOverrides", MatchingOverrides);

Log(f"Scanned {ActorCDOs.Num()} Blueprint CDOs and found {MatchingOverrides.Num()} stale overrides matching parent defaults.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
