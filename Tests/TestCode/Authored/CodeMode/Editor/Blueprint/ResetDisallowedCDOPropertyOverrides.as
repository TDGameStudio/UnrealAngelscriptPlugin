/**
 * @version v1
 * @summary Resets unauthorized bAlwaysRelevant and InitialLifeSpan CDO overrides on prop Blueprints back to parent defaults.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * reset-disallowed-cdo-property-overrides
 */
/**
 * @begin reset-disallowed-cdo-property-overrides
 * @summary Detects disallowed bAlwaysRelevant or InitialLifeSpan overrides on /Game/Props Blueprint CDOs and restores parent values via Reflection::SetEditorPropertyText.
 * @topic CodeMode
 */
TArray<FName> RestrictedProps;
RestrictedProps.Add(FName("bAlwaysRelevant"));
RestrictedProps.Add(FName("InitialLifeSpan"));

TArray<UObject> ActorCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), ActorCDOs);

FJsonArray ResetLog;
int32 ModifiedBlueprints = 0;

for (int32 Index = 0; Index < ActorCDOs.Num(); ++Index)
{
	UObject CDO = ActorCDOs[Index];
	if (CDO == nullptr || CDO.GetClass().GetSuperClass() == nullptr)
	{
		continue;
	}

	FString ClassPath = CDO.GetClass().GetPathName();
	if (!ClassPath.StartsWith("/Game/Props/"))
	{
		continue;
	}

	UObject ParentCDO = CDO.GetClass().GetSuperClass().GetDefaultObject();
	if (ParentCDO == nullptr)
	{
		continue;
	}

	bool bModifiedThisCDO = false;
	for (int32 PropIndex = 0; PropIndex < RestrictedProps.Num(); ++PropIndex)
	{
		FName PropName = RestrictedProps[PropIndex];
		FString ChildVal;
		FString ParentVal;
		if (!CodeMode::Reflection::GetPropertyText(CDO, PropName, ChildVal) || !CodeMode::Reflection::GetPropertyText(ParentCDO, PropName, ParentVal))
		{
			continue;
		}

		if (ChildVal != ParentVal)
		{
			CDO.Modify();
			if (CodeMode::Reflection::SetPropertyText(CDO, PropName, ParentVal))
			{
				bModifiedThisCDO = true;
				FJsonObject Change;
				Change.SetStringField("classPath", ClassPath);
				Change.SetStringField("propertyName", PropName.ToString());
				Change.SetStringField("previousValue", ChildVal);
				Change.SetStringField("restoredValue", ParentVal);
				ResetLog.AddObject(Change);
			}
		}
	}

	if (bModifiedThisCDO)
	{
		ModifiedBlueprints += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("modifiedBlueprints", ModifiedBlueprints);
Report.SetNumberField("resetPropertyCount", ResetLog.Num());
Report.SetArrayField("resets", ResetLog);

UE_LOGFMT(LogAngelscript, Log, "Restored {} disallowed CDO property overrides across {} prop Blueprints.", ResetLog.Num(), ModifiedBlueprints);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
