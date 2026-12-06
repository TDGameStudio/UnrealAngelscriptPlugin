/**
 * @version v1
 * @summary Lists all currently open asset editors via UAssetEditorSubsystem, classifies them by asset type, and flags Blueprint or Material RAM bloat.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * list-all-open-asset-editors-and-memory-footprint
 */
/**
 * @begin list-all-open-asset-editors-and-memory-footprint
 * @summary Queries UAssetEditorSubsystem::GetAllEditedAssets to enumerate open editors, count dirty packages, and warn on heavy editor counts.
 * @topic CodeMode
 */
UAssetEditorSubsystem AssetEditorSub = UAssetEditorSubsystem::Get();
if (AssetEditorSub == nullptr)
{
	Throw("UAssetEditorSubsystem is unavailable outside Unreal Editor.");
}

TArray<UObject> EditedAssets = AssetEditorSub.GetAllEditedAssets();
TMap<FString, int32> ClassHistogram;
FJsonArray OpenEditors;
int32 HeavyEditorCount = 0;
int32 DirtyAssetCount = 0;

for (int32 Idx = 0; Idx < EditedAssets.Num(); ++Idx)
{
	UObject Asset = EditedAssets[Idx];
	if (Asset == nullptr)
	{
		continue;
	}

	FString ClassName = Asset.GetClass().GetName();
	int32 Prev = ClassHistogram.Contains(ClassName) ? ClassHistogram[ClassName] : 0;
	ClassHistogram.Add(ClassName, Prev + 1);

	bool bIsHeavy = (ClassName == "Blueprint" || ClassName == "WidgetBlueprint" || ClassName == "Material" || ClassName == "AnimBlueprint");
	if (bIsHeavy)
	{
		HeavyEditorCount += 1;
	}

	UPackage Pkg = Asset.GetOutermost();
	bool bIsDirty = Pkg != nullptr && Pkg.IsDirty();
	if (bIsDirty)
	{
		DirtyAssetCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("name", Asset.GetName());
	Entry.SetStringField("class", ClassName);
	Entry.SetStringField("path", Asset.GetPathName());
	Entry.SetBoolField("isDirty", bIsDirty);
	Entry.SetBoolField("isHeavyEditor", bIsHeavy);
	OpenEditors.AddObject(Entry);
}

bool bRamBloatWarning = HeavyEditorCount >= 12;
if (bRamBloatWarning)
{
	Warning(f"High open heavy asset editor count ({HeavyEditorCount} Blueprint/Material/Anim editors) may bloat Editor RAM.");
}

FJsonObject ClassCountsJson;
for (auto Key, auto Value : ClassHistogram)
{
	ClassCountsJson.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetNumberField("openEditorCount", OpenEditors.Num());
Report.SetNumberField("heavyEditorCount", HeavyEditorCount);
Report.SetNumberField("dirtyAssetCount", DirtyAssetCount);
Report.SetBoolField("ramBloatWarning", bRamBloatWarning);
Report.SetObjectField("byClass", ClassCountsJson);
Report.SetArrayField("openAssets", OpenEditors);

Log(f"Found {OpenEditors.Num()} open asset editors ({HeavyEditorCount} heavy, {DirtyAssetCount} dirty).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
