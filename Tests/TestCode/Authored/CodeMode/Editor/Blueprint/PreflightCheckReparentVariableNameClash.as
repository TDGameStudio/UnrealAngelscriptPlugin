/**
 * @version v1
 * @summary Performs pre-flight member name collision checks between Blueprint variables or SCS components and a target AngelScript UClass.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * preflight-check-reparent-variable-name-clash
 */
/**
 * @begin preflight-check-reparent-variable-name-clash
 * @summary Compares Blueprint variables and SCS component names against target AngelScript UClass properties and functions to generate a rename plan.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Enemies"), Assets, true);

UClass TargetASClass = FindObject<UClass>(nullptr, "/Script/AngelscriptCode.ASEnemyCharacterBase");
TSet<FName> TargetMemberNames;
if (TargetASClass != nullptr)
{
	TArray<FName> PropNames;
	Reflection::GetClassPropertyNames(TargetASClass, PropNames);
	for (int32 PIdx = 0; PIdx < PropNames.Num(); ++PIdx)
	{
		TargetMemberNames.Add(PropNames[PIdx]);
	}

	TArray<FName> FuncNames;
	Reflection::GetClassFunctionNames(TargetASClass, FuncNames);
	for (int32 FIdx = 0; FIdx < FuncNames.Num(); ++FIdx)
	{
		TargetMemberNames.Add(FuncNames[FIdx]);
	}
}

int32 SafeBlueprints = 0;
int32 CollidingBlueprints = 0;
FJsonArray RenamePlan;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	FJsonArray Collisions;
	for (int32 VIdx = 0; VIdx < BP.NewVariables.Num(); ++VIdx)
	{
		FName VarName = BP.NewVariables[VIdx].VarName;
		if (TargetMemberNames.Contains(VarName))
		{
			FJsonObject Col;
			Col.SetStringField("kind", "MemberVariable");
			Col.SetStringField("name", VarName.ToString());
			Col.SetStringField("suggestedRename", FString::Format("LegacyBP_{}", VarName));
			Collisions.AddObject(Col);
		}
	}

	if (BP.SimpleConstructionScript != nullptr)
	{
		TArray<USCS_Node> SCSNodes = BP.SimpleConstructionScript.GetAllNodes();
		for (int32 SIdx = 0; SIdx < SCSNodes.Num(); ++SIdx)
		{
			FName CompVarName = SCSNodes[SIdx].GetVariableName();
			if (TargetMemberNames.Contains(CompVarName))
			{
				FJsonObject Col;
				Col.SetStringField("kind", "SCSComponent");
				Col.SetStringField("name", CompVarName.ToString());
				Col.SetStringField("suggestedRename", FString::Format("LegacyComp_{}", CompVarName));
				Collisions.AddObject(Col);
			}
		}
	}

	if (Collisions.Num() > 0)
	{
		CollidingBlueprints += 1;
		FJsonObject PlanEntry;
		PlanEntry.SetStringField("blueprint", Asset.PackageName.ToString());
		PlanEntry.SetNumberField("collisionCount", Collisions.Num());
		PlanEntry.SetArrayField("collisions", Collisions);
		RenamePlan.AddObject(PlanEntry);
	}
	else
	{
		SafeBlueprints += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("safeBlueprints", SafeBlueprints);
Report.SetNumberField("collidingBlueprints", CollidingBlueprints);
Report.SetArrayField("renamePlan", RenamePlan);

if (CollidingBlueprints > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Reparent pre-flight found member collisions in {} Enemy Blueprints; {} are clear.", CollidingBlueprints, SafeBlueprints);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Enemy Blueprints passed member collision pre-flight checks.", SafeBlueprints);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
