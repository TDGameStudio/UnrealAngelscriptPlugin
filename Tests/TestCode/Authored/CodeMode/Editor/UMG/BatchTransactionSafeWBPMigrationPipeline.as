/**
 * @version v1
 * @summary Runs a source-control-aware transactional UMG migration pipeline with MarkBlueprintAsStructurallyModified, compile verification, and rollback.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * batch-transaction-safe-widget-blueprint-migration-pipeline
 */
/**
 * @begin batch-transaction-safe-widget-blueprint-migration-pipeline
 * @summary Verifies source control checkout state, applies scoped UMG accessibility and hit-test migrations, compiles each WidgetBlueprint, and saves clean packages.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI/Screens"), Assets, true);

int32 CommittedAssets = 0;
int32 SkippedReadOnly = 0;
int32 RolledBackOnError = 0;
FJsonArray PipelineLog;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("WidgetBlueprint"))
	{
		continue;
	}

	FString PkgPath = Asset.PackageName.ToString();
	FSourceControlFileState SCState = SourceControl::GetFileState(PkgPath);
	if (!SCState.bCanEdit && !SCState.bIsCheckedOut)
	{
		SkippedReadOnly += 1;
		continue;
	}

	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Asset.GetAsset());
	if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
	{
		continue;
	}

	TArray<UWidget> AllWidgets;
	WidgetBP.WidgetTree.GetAllWidgets(AllWidgets);
	int32 EditsInAsset = 0;

	int32 TxId = EditorTransactions::BeginTransaction("BatchUMGMigration", FString::Format("Migrate {}", Asset.AssetName));
	WidgetBP.Modify();
	WidgetBP.WidgetTree.Modify();

	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		UWidget Widget = AllWidgets[WIdx];
		if ((Cast<UImage>(Widget) != nullptr || Cast<UTextBlock>(Widget) != nullptr) && Widget.GetVisibility() == ESlateVisibility::Visible)
		{
			Widget.Modify();
			Widget.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			EditsInAsset += 1;
		}
	}

	if (EditsInAsset == 0)
	{
		EditorTransactions::CancelTransaction(TxId);
		continue;
	}

	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
	FKismetEditorUtilities::CompileBlueprint(WidgetBP);

	if (WidgetBP.Status == BS_Error)
	{
		EditorTransactions::CancelTransaction(TxId);
		RolledBackOnError += 1;

		FJsonObject FailEntry;
		FailEntry.SetStringField("widgetBlueprint", PkgPath);
		FailEntry.SetStringField("status", "RolledBackCompileError");
		PipelineLog.AddObject(FailEntry);
		continue;
	}

	EditorTransactions::EndTransaction(TxId);
	CommittedAssets += 1;

	FJsonObject OkEntry;
	OkEntry.SetStringField("widgetBlueprint", PkgPath);
	OkEntry.SetStringField("status", "Committed");
	OkEntry.SetNumberField("widgetsUpdated", EditsInAsset);
	PipelineLog.AddObject(OkEntry);
}

bool bSavedClean = CommittedAssets > 0 ? EditorFileUtils::SaveDirtyPackages(true, true, false) : true;

FJsonObject Report;
Report.SetNumberField("committedAssets", CommittedAssets);
Report.SetNumberField("skippedReadOnly", SkippedReadOnly);
Report.SetNumberField("rolledBackOnError", RolledBackOnError);
Report.SetBoolField("savedDirtyPackages", bSavedClean);
Report.SetArrayField("pipelineLog", PipelineLog);

UE_LOGFMT(LogAngelscript, Log, "Transactional UMG pipeline complete: {} committed, {} read-only skipped, {} rolled back.", CommittedAssets, SkippedReadOnly, RolledBackOnError);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
