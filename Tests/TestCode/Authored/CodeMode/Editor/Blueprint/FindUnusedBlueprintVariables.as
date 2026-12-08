/**
 * @version v1
 * @summary Identifies unused Blueprint member variables while separating editor-exposed configuration properties from dead state.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * find-unused-blueprint-variables
 */
/**
 * @begin find-unused-blueprint-variables
 * @summary Calls BlueprintAudit::GetUnusedVariables on project Blueprints and classifies unused variables into removable dead state versus instance-editable properties.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Blueprints"), BlueprintAssets, true);

FJsonArray Results;
int32 AuditedBlueprints = 0;
int32 TotalDeadVariables = 0;
int32 TotalEditorExposedOnly = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	AuditedBlueprints += 1;
	FString PackagePath = FString::Format("{}", Asset.PackageName);
	TArray<FBlueprintVariableInfo> UnusedVars = BlueprintAudit::GetUnusedVariables(PackagePath);
	if (UnusedVars.Num() == 0)
	{
		continue;
	}

	FJsonArray DeadList;
	FJsonArray ExposedList;

	for (int32 VarIdx = 0; VarIdx < UnusedVars.Num(); ++VarIdx)
	{
		FBlueprintVariableInfo VarInfo = UnusedVars[VarIdx];
		FJsonObject VarObj;
		VarObj.SetStringField("name", VarInfo.VariableName);
		VarObj.SetStringField("type", VarInfo.PinCategory);
		VarObj.SetBoolField("replicated", VarInfo.bIsReplicated);

		if (VarInfo.bInstanceEditable || VarInfo.bExposeOnSpawn)
		{
			TotalEditorExposedOnly += 1;
			ExposedList.AddObject(VarObj);
		}
		else
		{
			TotalDeadVariables += 1;
			DeadList.AddObject(VarObj);
		}
	}

	if (DeadList.Num() > 0 || ExposedList.Num() > 0)
	{
		FJsonObject BpEntry;
		BpEntry.SetStringField("package", PackagePath);
		BpEntry.SetArrayField("deadVariables", DeadList);
		BpEntry.SetArrayField("editorExposedUnused", ExposedList);
		Results.AddObject(BpEntry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("totalDeadVariables", TotalDeadVariables);
Report.SetNumberField("totalEditorExposedUnused", TotalEditorExposedOnly);
Report.SetArrayField("blueprints", Results);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Blueprints: {} dead variables and {} editor-exposed unused properties.", AuditedBlueprints, TotalDeadVariables, TotalEditorExposedOnly);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
