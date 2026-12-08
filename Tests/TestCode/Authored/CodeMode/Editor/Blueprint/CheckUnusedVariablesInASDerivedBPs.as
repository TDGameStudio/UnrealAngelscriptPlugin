/**
 * @version v1
 * @summary Finds unused Blueprint variables left behind in Blueprints after migrating core logic to an AngelScript base class.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-unused-variables-in-as-derived-b-ps
 */
/**
 * @begin check-unused-variables-in-as-derived-b-ps
 * @summary Runs BlueprintAudit::GetUnusedVariables on Blueprints inheriting from AngelScript classes to identify stale legacy Blueprint variables.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray StaleBlueprints;
int32 AuditedASDerivedBPs = 0;
int32 TotalUnusedVars = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr || BP.GeneratedClass == nullptr)
	{
		continue;
	}

	UClass SuperCls = BP.GeneratedClass.GetSuperClass();
	if (SuperCls == nullptr || SuperCls.GetScriptModuleName().IsEmpty())
	{
		continue;
	}

	AuditedASDerivedBPs += 1;
	TArray<FString> UnusedVars;
	BlueprintAudit::GetUnusedVariables(BP, UnusedVars);

	if (UnusedVars.Num() > 0)
	{
		TotalUnusedVars += UnusedVars.Num();
		FJsonArray VarNames;
		for (int32 VIdx = 0; VIdx < UnusedVars.Num(); ++VIdx)
		{
			VarNames.AddString(UnusedVars[VIdx]);
		}

		FJsonObject Entry;
		Entry.SetStringField("blueprintPath", Asset.PackageName.ToString());
		Entry.SetStringField("asParentClass", SuperCls.GetName());
		Entry.SetNumberField("unusedVariableCount", UnusedVars.Num());
		Entry.SetArrayField("unusedVariables", VarNames);
		StaleBlueprints.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedASDerivedBlueprints", AuditedASDerivedBPs);
Report.SetNumberField("blueprintsWithUnusedVars", StaleBlueprints.Num());
Report.SetNumberField("totalUnusedVariables", TotalUnusedVars);
Report.SetArrayField("staleBlueprints", StaleBlueprints);

if (TotalUnusedVars > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} unused legacy Blueprint variables across {} AngelScript-derived Blueprints.", TotalUnusedVars, StaleBlueprints.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Zero unused Blueprint variables found across {} AngelScript-derived Blueprints.", AuditedASDerivedBPs);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
