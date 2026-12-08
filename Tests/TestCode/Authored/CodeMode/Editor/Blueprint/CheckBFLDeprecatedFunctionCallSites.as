/**
 * @version v1
 * @summary Cross-references deprecated UBlueprintFunctionLibrary functions against UK2Node_CallFunction call sites across project Blueprints.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BPGraph
 *
 * check-bfl-deprecated-function-call-sites
 */
/**
 * @begin check-bfl-deprecated-function-call-sites
 * @summary Collects UFunction entries carrying DeprecatedFunction metadata on BlueprintFunctionLibrary subclasses and counts active Blueprint callers.
 * @topic CodeMode
 */
TArray<UClass> LibraryClasses;
UClass::GetAllSubclassesOf(UBlueprintFunctionLibrary::StaticClass(), LibraryClasses);

TMap<FString, FString> DeprecatedFunctions;
for (int32 CIdx = 0; CIdx < LibraryClasses.Num(); ++CIdx)
{
	UClass LibClass = LibraryClasses[CIdx];
	if (LibClass == nullptr)
	{
		continue;
	}

	TArray<FFunctionMetaInfo> Functions;
	Reflection::GetClassFunctionsMeta(LibClass, Functions);
	for (int32 FIdx = 0; FIdx < Functions.Num(); ++FIdx)
	{
		if (Functions[FIdx].bIsDeprecated)
		{
			FString Sig = LibClass.GetName() + "::" + Functions[FIdx].FunctionName;
			DeprecatedFunctions.Add(Sig, Functions[FIdx].DeprecationMessage);
		}
	}
}

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray CallSites;
int32 ScannedBlueprints = 0;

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

	ScannedBlueprints += 1;
	TArray<FBlueprintGraphNodeInfo> Nodes;
	BlueprintAudit::GetAllNodes(BP, Nodes);

	for (int32 NIdx = 0; NIdx < Nodes.Num(); ++NIdx)
	{
		FBlueprintGraphNodeInfo Node = Nodes[NIdx];
		if (Node.NodeClass != "K2Node_CallFunction")
		{
			continue;
		}

		FString Sig = Node.MemberParentName + "::" + Node.MemberName;
		FString DeprecationMsg;
		if (DeprecatedFunctions.Find(Sig, DeprecationMsg))
		{
			FJsonObject Site;
			Site.SetStringField("blueprintPath", BP.GetPathName());
			Site.SetStringField("graphName", Node.GraphName);
			Site.SetStringField("deprecatedFunction", Sig);
			Site.SetStringField("deprecationMessage", DeprecationMsg);
			CallSites.AddObject(Site);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedLibraries", LibraryClasses.Num());
Report.SetNumberField("deprecatedFunctionCount", DeprecatedFunctions.Num());
Report.SetNumberField("scannedBlueprints", ScannedBlueprints);
Report.SetNumberField("activeDeprecatedCallSites", CallSites.Num());
Report.SetArrayField("callSites", CallSites);

if (CallSites.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Blueprint call sites still invoking deprecated UBlueprintFunctionLibrary functions.", CallSites.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Zero deprecated BlueprintFunctionLibrary call sites found across {} Blueprints.", ScannedBlueprints);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
