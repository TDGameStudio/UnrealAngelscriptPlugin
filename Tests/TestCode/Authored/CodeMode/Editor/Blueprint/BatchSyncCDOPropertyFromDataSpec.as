/**
 * @version v1
 * @summary Synchronizes NetDormancy and NetUpdateFrequency CDO properties on environment Blueprints to match networking policy targets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * batch-sync-cdo-property-from-data-spec
 */
/**
 * @begin batch-sync-cdo-property-from-data-spec
 * @summary Applies standardized NetDormancy and NetUpdateFrequency values to drifted replicated environment Blueprint CDOs via Reflection::SetEditorPropertyText.
 * @topic CodeMode
 */
const FString TargetDormancy = "DORM_DormantAll";
const FString TargetUpdateFreq = "10.0";

TArray<UObject> ActorCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), ActorCDOs);

FJsonArray UpdatedAssets;

for (int32 Index = 0; Index < ActorCDOs.Num(); ++Index)
{
	AActor ActorCDO = Cast<AActor>(ActorCDOs[Index]);
	if (ActorCDO == nullptr || !ActorCDO.bReplicates)
	{
		continue;
	}

	FString ClassPath = ActorCDO.GetClass().GetPathName();
	if (!ClassPath.StartsWith("/Game/Environment/Interactive/"))
	{
		continue;
	}

	FString CurrentDormancy;
	FString CurrentFreq;
	CodeMode::Reflection::GetPropertyText(ActorCDO, FName("NetDormancy"), CurrentDormancy);
	CodeMode::Reflection::GetPropertyText(ActorCDO, FName("NetUpdateFrequency"), CurrentFreq);

	if (CurrentDormancy != TargetDormancy || CurrentFreq != TargetUpdateFreq)
	{
		ActorCDO.Modify();
		bool bDormancySet = CodeMode::Reflection::SetPropertyText(ActorCDO, FName("NetDormancy"), TargetDormancy);
		bool bFreqSet = CodeMode::Reflection::SetPropertyText(ActorCDO, FName("NetUpdateFrequency"), TargetUpdateFreq);

		FJsonObject Entry;
		Entry.SetStringField("classPath", ClassPath);
		Entry.SetStringField("oldDormancy", CurrentDormancy);
		Entry.SetStringField("oldFrequency", CurrentFreq);
		Entry.SetBoolField("dormancySynced", bDormancySet);
		Entry.SetBoolField("frequencySynced", bFreqSet);
		UpdatedAssets.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("targetDormancy", TargetDormancy);
Report.SetStringField("targetUpdateFrequency", TargetUpdateFreq);
Report.SetNumberField("updatedBlueprintCount", UpdatedAssets.Num());
Report.SetArrayField("updatedBlueprints", UpdatedAssets);

UE_LOGFMT(LogAngelscript, Log, "Synchronized networking CDO defaults on {} interactive environment Blueprints.", UpdatedAssets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
