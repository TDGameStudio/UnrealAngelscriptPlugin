/**
 * @version v1
 * @summary Automates migrating Blueprint variables and SwitchEnum nodes from a legacy UserDefinedEnum to a native AngelScript UEnum.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * migrate-user-defined-enum-to-native-as-enum
 */
/**
 * @begin migrate-user-defined-enum-to-native-as-enum
 * @summary Rebinds member variables and UK2Node_SwitchEnum nodes from a UserDefinedEnum to a native AngelScript UEnum and recompiles consumers.
 * @topic CodeMode
 */
FName LegacyEnumPkg = FName("/Game/Data/Enums/E_AIAlertState");
UEnum NativeASEnum = FindObject<UEnum>(nullptr, "/Script/AngelscriptCode.EAIAlertState");

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = false;

TArray<FName> ConsumerPkgs;
IAssetRegistry::GetReferencers(LegacyEnumPkg, RefOptions, ConsumerPkgs);

int32 ReboundVars = 0;
int32 ReboundSwitches = 0;
int32 MigratedBPs = 0;
FJsonArray MigrationEntries;

for (int32 CIdx = 0; CIdx < ConsumerPkgs.Num(); ++CIdx)
{
	TArray<FAssetData> PkgAssets;
	IAssetRegistry::GetAssetsByPackageName(ConsumerPkgs[CIdx], PkgAssets);
	for (int32 AIdx = 0; AIdx < PkgAssets.Num(); ++AIdx)
	{
		UBlueprint BP = Cast<UBlueprint>(PkgAssets[AIdx].GetAsset());
		if (BP == nullptr || NativeASEnum == nullptr)
		{
			continue;
		}

		bool bMutated = false;
		int32 VarsInBP = 0;
		int32 SwitchesInBP = 0;

		for (int32 VIdx = 0; VIdx < BP.NewVariables.Num(); ++VIdx)
		{
			UObject SubObj = BP.NewVariables[VIdx].VarType.PinSubCategoryObject;
			if (SubObj != nullptr && SubObj.GetOutermost().GetFName() == LegacyEnumPkg)
			{
				BP.Modify();
				BP.NewVariables[VIdx].VarType.PinSubCategoryObject = NativeASEnum;
				VarsInBP += 1;
				ReboundVars += 1;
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
				UK2Node_SwitchEnum SwitchNode = Cast<UK2Node_SwitchEnum>(Graph.Nodes[NIdx]);
				if (SwitchNode != nullptr && SwitchNode.Enum != nullptr && SwitchNode.Enum.GetOutermost().GetFName() == LegacyEnumPkg)
				{
					BP.Modify();
					Graph.Modify();
					SwitchNode.SetEnum(NativeASEnum);
					SwitchNode.ReconstructNode();
					SwitchesInBP += 1;
					ReboundSwitches += 1;
					bMutated = true;
				}
			}
		}

		if (bMutated)
		{
			FBlueprintEditorUtils::RefreshAllNodes(BP);
			FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
			FKismetEditorUtilities::CompileBlueprint(BP);
			MigratedBPs += 1;

			FJsonObject Item;
			Item.SetStringField("blueprint", ConsumerPkgs[CIdx].ToString());
			Item.SetNumberField("reboundVariables", VarsInBP);
			Item.SetNumberField("reboundSwitches", SwitchesInBP);
			Item.SetBoolField("compileSucceeded", BP.Status != BS_Error);
			MigrationEntries.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("legacyEnum", LegacyEnumPkg.ToString());
Report.SetNumberField("migratedBlueprints", MigratedBPs);
Report.SetNumberField("reboundVariables", ReboundVars);
Report.SetNumberField("reboundSwitches", ReboundSwitches);
Report.SetArrayField("entries", MigrationEntries);

UE_LOGFMT(LogAngelscript, Log, "Migrated {} Blueprints from {} to native EAIAlertState ({} variables, {} SwitchEnum nodes).", MigratedBPs, LegacyEnumPkg, ReboundVars, ReboundSwitches);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
