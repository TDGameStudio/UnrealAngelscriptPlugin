/**
 * @version v1
 * @summary Automates migrating Blueprint variables and struct operation nodes from a UserDefinedStruct to a native AngelScript UScriptStruct.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:FPropertyBridge
 * @topic Cap:ClangAutoBind
 *
 * migrate-user-defined-struct-to-native-as-struct
 */
/**
 * @begin migrate-user-defined-struct-to-native-as-struct
 * @summary Rebinds member variables, MakeStruct, and BreakStruct nodes from a legacy UserDefinedStruct to an AngelScript UScriptStruct across consumers.
 * @topic CodeMode
 */
FName LegacyStructPkg = FName("/Game/Data/Structs/S_WeaponStats");
UScriptStruct NativeASStruct = FindObject<UScriptStruct>(nullptr, "/Script/AngelscriptCode.FWeaponStatsData");

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = false;

TArray<FName> ConsumerPkgs;
IAssetRegistry::GetReferencers(LegacyStructPkg, RefOptions, ConsumerPkgs);

int32 ReboundVariables = 0;
int32 ReboundStructNodes = 0;
int32 MigratedBlueprints = 0;
FJsonArray MigrationLog;

for (int32 CIdx = 0; CIdx < ConsumerPkgs.Num(); ++CIdx)
{
	TArray<FAssetData> PkgAssets;
	IAssetRegistry::GetAssetsByPackageName(ConsumerPkgs[CIdx], PkgAssets);
	for (int32 AIdx = 0; AIdx < PkgAssets.Num(); ++AIdx)
	{
		UBlueprint BP = Cast<UBlueprint>(PkgAssets[AIdx].GetAsset());
		if (BP == nullptr || NativeASStruct == nullptr)
		{
			continue;
		}

		bool bMutated = false;
		int32 VarsInBP = 0;
		int32 NodesInBP = 0;

		for (int32 VIdx = 0; VIdx < BP.NewVariables.Num(); ++VIdx)
		{
			UObject SubObj = BP.NewVariables[VIdx].VarType.PinSubCategoryObject;
			if (SubObj != nullptr && SubObj.GetOutermost().GetFName() == LegacyStructPkg)
			{
				BP.Modify();
				BP.NewVariables[VIdx].VarType.PinSubCategoryObject = NativeASStruct;
				VarsInBP += 1;
				ReboundVariables += 1;
				bMutated = true;
			}
		}

		TArray<UEdGraph> Graphs;
		BP.GetAllGraphs(Graphs);
		for (int32 GIdx = 0; GIdx < Graphs.Num(); ++GIdx)
		{
			UEdGraph Graph = Graphs[GIdx];
			for (int32 NIdx = 0; NIdx < Graph.Nodes.Num(); ++NIdx)
			{
				UK2Node_StructOperation StructOp = Cast<UK2Node_StructOperation>(Graph.Nodes[NIdx]);
				if (StructOp != nullptr && StructOp.StructType != nullptr && StructOp.StructType.GetOutermost().GetFName() == LegacyStructPkg)
				{
					BP.Modify();
					Graph.Modify();
					StructOp.StructType = NativeASStruct;
					StructOp.ReconstructNode();
					NodesInBP += 1;
					ReboundStructNodes += 1;
					bMutated = true;
				}
			}
		}

		if (bMutated)
		{
			FBlueprintEditorUtils::RefreshAllNodes(BP);
			FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
			FKismetEditorUtilities::CompileBlueprint(BP);
			MigratedBlueprints += 1;

			FJsonObject Entry;
			Entry.SetStringField("blueprint", ConsumerPkgs[CIdx].ToString());
			Entry.SetNumberField("reboundVariables", VarsInBP);
			Entry.SetNumberField("reboundStructNodes", NodesInBP);
			Entry.SetBoolField("compiledClean", BP.Status != BS_Error);
			MigrationLog.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("legacyStruct", LegacyStructPkg.ToString());
Report.SetNumberField("migratedBlueprints", MigratedBlueprints);
Report.SetNumberField("reboundVariables", ReboundVariables);
Report.SetNumberField("reboundStructNodes", ReboundStructNodes);
Report.SetArrayField("migrationLog", MigrationLog);

UE_LOGFMT(LogAngelscript, Log, "Migrated {} Blueprints from {} to native FWeaponStatsData ({} vars, {} struct nodes).", MigratedBlueprints, LegacyStructPkg, ReboundVariables, ReboundStructNodes);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
