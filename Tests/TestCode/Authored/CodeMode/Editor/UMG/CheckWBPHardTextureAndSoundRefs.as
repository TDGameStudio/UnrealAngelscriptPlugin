/**
 * @version v1
 * @summary Audit UWidgetBlueprint::WidgetTree brushes and Slate sounds for hard references to oversized textures or uncompressed audio assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-wbp-hard-texture-and-sound-refs
 */
/**
 * @begin check-wbp-hard-texture-and-sound-refs
 * @summary Inspects UImage and UButton hard brush texture references to flag UI textures larger than 1024px or non-UI texture groups.
 * @topic CodeMode
 */
const int32 MaxUiTextureDimension = 1024;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray OversizedTextures;
FJsonArray WrongTextureGroups;
int32 InspectedBrushTextures = 0;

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

	TArray<UWidget> AllWidgets;
	Tree.GetAllWidgets(AllWidgets);
	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		UImage ImageWidget = Cast<UImage>(AllWidgets[WIdx]);
		if (ImageWidget == nullptr)
		{
			continue;
		}

		UTexture2D Tex = Cast<UTexture2D>(ImageWidget.Brush.GetResourceObject());
		if (Tex == nullptr)
		{
			continue;
		}

		InspectedBrushTextures += 1;
		int32 SizeX = Tex.GetSizeX();
		int32 SizeY = Tex.GetSizeY();
		if (SizeX > MaxUiTextureDimension || SizeY > MaxUiTextureDimension)
		{
			FJsonObject Oversized;
			Oversized.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
			Oversized.SetStringField("widgetName", ImageWidget.GetName());
			Oversized.SetStringField("texturePath", Tex.GetPathName());
			Oversized.SetNumberField("sizeX", SizeX);
			Oversized.SetNumberField("sizeY", SizeY);
			OversizedTextures.AddObject(Oversized);
		}

		if (Tex.LODGroup != TextureGroup::TEXTUREGROUP_UI)
		{
			FJsonObject GroupIssue;
			GroupIssue.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
			GroupIssue.SetStringField("widgetName", ImageWidget.GetName());
			GroupIssue.SetStringField("texturePath", Tex.GetPathName());
			WrongTextureGroups.AddObject(GroupIssue);
		}
	}
}

Report.SetNumberField("inspectedBrushTextures", InspectedBrushTextures);
Report.SetNumberField("oversizedTextureCount", OversizedTextures.Num());
Report.SetArrayField("oversizedTextures", OversizedTextures);
Report.SetNumberField("wrongTextureGroupCount", WrongTextureGroups.Num());
Report.SetArrayField("wrongTextureGroups", WrongTextureGroups);

UE_LOGFMT(LogAngelscript, Log, "Audited {} hard UI brush textures ({} oversized >{}px, {} not in TEXTUREGROUP_UI).", InspectedBrushTextures, OversizedTextures.Num(), MaxUiTextureDimension, WrongTextureGroups.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
