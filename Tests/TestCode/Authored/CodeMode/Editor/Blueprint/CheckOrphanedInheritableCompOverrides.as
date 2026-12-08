/**
 * @version v1
 * @summary Audits UInheritableComponentHandler records in child Blueprints for orphaned overrides referencing deleted parent SCS nodes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-orphaned-inheritable-comp-overrides
 */
/**
 * @begin check-orphaned-inheritable-comp-overrides
 * @summary Inspects child Blueprint UInheritableComponentHandler tables to detect orphaned component override records with invalid owner keys.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/"), BlueprintAssets, true);

FJsonArray OrphanedRecords;
int32 AuditedHandlers = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	UBlueprint BP = Cast<UBlueprint>(BlueprintAssets[Index].GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	TArray<FString> OrphanKeys;
	if (!BlueprintAudit::GetOrphanedInheritableComponentKeys(BP, OrphanKeys))
	{
		continue;
	}

	AuditedHandlers += 1;
	for (int32 KeyIndex = 0; KeyIndex < OrphanKeys.Num(); ++KeyIndex)
	{
		FJsonObject Entry;
		Entry.SetStringField("blueprintPath", BP.GetPathName());
		Entry.SetStringField("orphanedComponentKey", OrphanKeys[KeyIndex]);
		OrphanedRecords.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedInheritableHandlers", AuditedHandlers);
Report.SetNumberField("orphanedRecordCount", OrphanedRecords.Num());
Report.SetArrayField("orphanedRecords", OrphanedRecords);

if (OrphanedRecords.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} orphaned UInheritableComponentHandler override records across {} Blueprints.", OrphanedRecords.Num(), AuditedHandlers);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Blueprint inheritable component handlers are clean of orphaned records.", AuditedHandlers);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
