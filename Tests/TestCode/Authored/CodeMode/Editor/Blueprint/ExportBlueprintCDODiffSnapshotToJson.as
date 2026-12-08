/**
 * @version v1
 * @summary Exports a deterministic JSON snapshot of Blueprint CDO property diffs under /Game/Gameplay for CI regression tracking.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * export-blueprint-cdo-diff-snapshot-to-json
 */
/**
 * @begin export-blueprint-cdo-diff-snapshot-to-json
 * @summary Collects parent-relative CDO diffs across /Game/Gameplay Blueprints and saves a JSON baseline file under Saved/Reports.
 * @topic CodeMode
 */
TArray<UObject> ActorCDOs;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), ActorCDOs);

FJsonArray SnapshotEntries;

for (int32 Index = 0; Index < ActorCDOs.Num(); ++Index)
{
	UObject CDO = ActorCDOs[Index];
	if (CDO == nullptr || CDO.GetClass().GetSuperClass() == nullptr)
	{
		continue;
	}

	FString ClassPath = CDO.GetClass().GetPathName();
	if (!ClassPath.StartsWith("/Game/Gameplay/"))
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

	FJsonObject PropsObj;
	for (int32 PropIndex = 0; PropIndex < DiffProps.Num(); ++PropIndex)
	{
		FString PropText;
		if (CodeMode::Reflection::GetPropertyText(CDO, FName(DiffProps[PropIndex]), PropText))
		{
			PropsObj.SetStringField(DiffProps[PropIndex], PropText);
		}
	}

	FJsonObject Entry;
	Entry.SetStringField("classPath", ClassPath);
	Entry.SetStringField("parentClass", CDO.GetClass().GetSuperClass().GetPathName());
	Entry.SetObjectField("overrides", PropsObj);
	SnapshotEntries.AddObject(Entry);
}

FJsonObject Snapshot;
Snapshot.SetNumberField("blueprintCount", SnapshotEntries.Num());
Snapshot.SetArrayField("entries", SnapshotEntries);

FString OutputPath = FPaths::ProjectSavedDir() + "Reports/BlueprintCDODiffSnapshot.json";
bool bSaved = FFileHelper::SaveStringToFile(Snapshot.SaveToString(true), OutputPath);

FJsonObject Report;
Report.SetStringField("outputPath", OutputPath);
Report.SetBoolField("saved", bSaved);
Report.SetNumberField("exportedBlueprintCount", SnapshotEntries.Num());

UE_LOGFMT(LogAngelscript, Log, "Exported CDO diff snapshot for {} Blueprints to {} (saved={}).", SnapshotEntries.Num(), OutputPath, bSaved);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
