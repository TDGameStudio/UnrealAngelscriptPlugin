/**
 * @version v1
 * @summary Audits dependencies of shipping maps under /Game/Maps/Shipping/ to catch accidental cook leaks into EditorOnly folders or Blutility assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-editor-only-asset-cook-leaks
 */
/**
 * @begin check-editor-only-asset-cook-leaks
 * @summary Performs a breadth-first dependency walk from shipping maps and flags any reachable package under /Game/EditorOnly/ or typed as EditorUtilityBlueprint.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> AllAssets;
IAssetRegistry::GetAllAssets(AllAssets);

TMap<FName, FString> ClassByPackage;
for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	ClassByPackage.Add(AllAssets[Index].PackageName, AllAssets[Index].AssetClassPath.ToString());
}

TArray<FAssetData> ShippingMaps;
IAssetRegistry::GetAssetsByPath(FName("/Game/Maps/Shipping"), ShippingMaps, true);

TArray<FName> Queue;
TSet<FName> Visited;
for (int32 Index = 0; Index < ShippingMaps.Num(); ++Index)
{
	if (ShippingMaps[Index].AssetClassPath.ToString().EndsWith(".World"))
	{
		Queue.Add(ShippingMaps[Index].PackageName);
		Visited.Add(ShippingMaps[Index].PackageName);
	}
}

FJsonArray EditorLeaks;
int32 QueueHead = 0;
while (QueueHead < Queue.Num())
{
	FName CurrentPkg = Queue[QueueHead];
	QueueHead += 1;

	TArray<FName> DirectDeps;
	IAssetRegistry::GetDependencies(CurrentPkg, DepOptions, DirectDeps);
	for (int32 DepIdx = 0; DepIdx < DirectDeps.Num(); ++DepIdx)
	{
		FName DepPkg = DirectDeps[DepIdx];
		FString DepStr = FString::Format("{}", DepPkg);
		if (!DepStr.StartsWith("/Game/"))
		{
			continue;
		}

		FString DepClass;
		ClassByPackage.Find(DepPkg, DepClass);
		bool bEditorFolder = DepStr.StartsWith("/Game/EditorOnly/") || DepStr.Contains("/EditorUtilities/");
		bool bEditorClass = DepClass.Contains("EditorUtility") || DepClass.Contains("Blutility");

		if (bEditorFolder || bEditorClass)
		{
			FJsonObject Leak;
			Leak.SetStringField("referencingPackage", FString::Format("{}", CurrentPkg));
			Leak.SetStringField("editorOnlyPackage", DepStr);
			Leak.SetStringField("assetClass", DepClass);
			EditorLeaks.AddObject(Leak);
		}

		if (!Visited.Contains(DepPkg))
		{
			Visited.Add(DepPkg);
			Queue.Add(DepPkg);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("shippingClosurePackages", Visited.Num());
Report.SetNumberField("editorOnlyLeakCount", EditorLeaks.Num());
Report.SetArrayField("editorOnlyLeaks", EditorLeaks);

if (EditorLeaks.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Cook readiness audit detected {} EditorOnly or Blutility leaks reachable from shipping maps.", EditorLeaks.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} shipping-closure packages with zero EditorOnly asset leaks.", Visited.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
