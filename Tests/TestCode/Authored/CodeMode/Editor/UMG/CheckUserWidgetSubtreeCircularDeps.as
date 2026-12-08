/**
 * @version v1
 * @summary Audit nested UUserWidget composition inside UWidgetBlueprint::WidgetTree to detect heavy fan-out and circular dependencies.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-user-widget-subtree-circular-deps
 */
/**
 * @begin check-user-widget-subtree-circular-deps
 * @summary Inspects embedded UUserWidget instances inside WidgetTree and checks AssetRegistry dependencies for mutual UI cycles.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray MutualCycles;
FJsonArray HighCompositionWidgets;
int32 ScannedBlueprints = 0;

for (int32 Idx = 0; Idx < Assets.Num(); ++Idx)
{
	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Assets[Idx].GetAsset());
	if (WidgetBP == nullptr)
	{
		continue;
	}

	UWidgetTree Tree = UMGAudit::GetWidgetTree(WidgetBP);
	if (Tree == nullptr)
	{
		continue;
	}

	ScannedBlueprints += 1;
	FName PackageName = Assets[Idx].PackageName;
	FAssetRegistryDependencyOptions DepOptions;
	TArray<FName> DirectDeps;
	IAssetRegistry::GetDependencies(PackageName, DepOptions, DirectDeps);

	TArray<UWidget> AllWidgets;
	Tree.GetAllWidgets(AllWidgets);
	int32 NestedUserWidgets = 0;

	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		UUserWidget Nested = Cast<UUserWidget>(AllWidgets[WIdx]);
		if (Nested == nullptr)
		{
			continue;
		}

		NestedUserWidgets += 1;
		FName NestedPkg = Nested.GetClass().GetOutermost().GetFName();
		TArray<FName> NestedDeps;
		IAssetRegistry::GetDependencies(NestedPkg, DepOptions, NestedDeps);

		if (NestedDeps.Contains(PackageName))
		{
			FJsonObject Cycle;
			Cycle.SetStringField("ownerPackage", PackageName.ToString());
			Cycle.SetStringField("nestedPackage", NestedPkg.ToString());
			Cycle.SetStringField("instanceName", Nested.GetName());
			MutualCycles.AddObject(Cycle);
		}
	}

	if (NestedUserWidgets >= 10)
	{
		FJsonObject Heavy;
		Heavy.SetStringField("assetPath", PackageName.ToString());
		Heavy.SetNumberField("nestedUserWidgetCount", NestedUserWidgets);
		HighCompositionWidgets.AddObject(Heavy);
	}
}

Report.SetNumberField("scannedWidgetBlueprints", ScannedBlueprints);
Report.SetNumberField("mutualCycleCount", MutualCycles.Num());
Report.SetArrayField("mutualCycles", MutualCycles);
Report.SetNumberField("highCompositionCount", HighCompositionWidgets.Num());
Report.SetArrayField("highCompositionWidgets", HighCompositionWidgets);

UE_LOGFMT(LogAngelscript, Log, "Audited {} WidgetBlueprints for nested UUserWidget composition ({} mutual cycles, {} high fan-out assets).", ScannedBlueprints, MutualCycles.Num(), HighCompositionWidgets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
