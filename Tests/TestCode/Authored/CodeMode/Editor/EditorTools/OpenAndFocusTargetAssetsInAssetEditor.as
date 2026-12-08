/**
 * @version v1
 * @summary Resolves target assets from AssetRegistry, opens them in UAssetEditorSubsystem, and focuses the primary asset editor window.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * open-and-focus-target-assets-in-asset-editor
 */
/**
 * @begin open-and-focus-target-assets-in-asset-editor
 * @summary Loads up to three Blueprint assets under /Game, opens their editors via UAssetEditorSubsystem, and focuses the first opened editor.
 * @topic CodeMode
 */
UAssetEditorSubsystem AssetEditorSub = UAssetEditorSubsystem::Get();
if (AssetEditorSub == nullptr)
{
	Throw("UAssetEditorSubsystem is unavailable.");
}

TArray<FAssetData> FoundAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), FoundAssets, true);

TArray<UObject> AssetsToOpen;
FJsonArray OpenedPaths;

for (int32 Idx = 0; Idx < FoundAssets.Num() && AssetsToOpen.Num() < 3; ++Idx)
{
	FAssetData Data = FoundAssets[Idx];
	if (Data.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UObject LoadedAsset = Data.GetAsset();
	if (LoadedAsset != nullptr)
	{
		AssetsToOpen.Add(LoadedAsset);
		OpenedPaths.AddString(LoadedAsset.GetPathName());
	}
}

bool bOpened = false;
bool bFocusedPrimary = false;
if (AssetsToOpen.Num() > 0)
{
	bOpened = AssetEditorSub.OpenEditorForAssets(AssetsToOpen);
	bFocusedPrimary = AssetEditorSub.FocusEditorForAsset(AssetsToOpen[0]);
}

FJsonObject Report;
Report.SetNumberField("candidateCount", AssetsToOpen.Num());
Report.SetBoolField("opened", bOpened);
Report.SetBoolField("focusedPrimary", bFocusedPrimary);
Report.SetArrayField("openedAssets", OpenedPaths);

UE_LOGFMT(LogAngelscript, Log, "Opened {} Blueprint asset editors (opened={}, focusedPrimary={}).", AssetsToOpen.Num(), bOpened, bFocusedPrimary);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
