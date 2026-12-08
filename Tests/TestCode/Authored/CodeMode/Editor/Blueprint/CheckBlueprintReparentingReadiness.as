/**
 * @version v1
 * @summary Evaluates whether Character Blueprints are ready to reparent to an AngelScript base class without variable, SCS, or CDO conflicts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:FPropertyBridge
 *
 * check-blueprint-reparenting-readiness
 */
/**
 * @begin check-blueprint-reparenting-readiness
 * @summary Audits Character Blueprints for unused variables, SCS component collisions, and archetype diffs prior to reparenting onto an AngelScript base.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

TSet<FString> ReservedASMemberNames;
ReservedASMemberNames.Add("HealthComponent");
ReservedASMemberNames.Add("MovementConfig");
ReservedASMemberNames.Add("AbilitySystem");

FJsonArray ReadinessReports;
int32 ReadyCount = 0;
int32 BlockedCount = 0;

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

	TArray<FString> UnusedVars;
	BlueprintAudit::GetUnusedVariables(BP, UnusedVars);

	TArray<FBlueprintSCSNodeInfo> SCSNodes;
	BlueprintAudit::GetSCSNodes(BP, SCSNodes);

	FJsonArray CollidingComponents;
	for (int32 SIdx = 0; SIdx < SCSNodes.Num(); ++SIdx)
	{
		if (ReservedASMemberNames.Contains(SCSNodes[SIdx].VariableName))
		{
			CollidingComponents.AddString(SCSNodes[SIdx].VariableName);
		}
	}

	UObject CDO = BP.GeneratedClass.GetDefaultObject(false);
	TArray<FPropertyDiffEntry> ArchetypeDiffs;
	if (CDO != nullptr)
	{
		Reflection::DiffAgainstArchetype(CDO, ArchetypeDiffs);
	}

	bool bReady = CollidingComponents.Num() == 0;
	if (bReady)
	{
		ReadyCount += 1;
	}
	else
	{
		BlockedCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("blueprintPath", Asset.PackageName.ToString());
	Entry.SetBoolField("readyToReparent", bReady);
	Entry.SetNumberField("unusedVariableCount", UnusedVars.Num());
	Entry.SetNumberField("cdoOverrideCount", ArchetypeDiffs.Num());
	Entry.SetArrayField("collidingSCSComponents", CollidingComponents);
	ReadinessReports.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("readyCount", ReadyCount);
Report.SetNumberField("blockedCount", BlockedCount);
Report.SetArrayField("readinessReports", ReadinessReports);

if (BlockedCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Reparenting readiness check: {} Character Blueprints have SCS component collisions; {} are ready.", BlockedCount, ReadyCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Character Blueprints passed reparenting readiness checks.", ReadyCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
