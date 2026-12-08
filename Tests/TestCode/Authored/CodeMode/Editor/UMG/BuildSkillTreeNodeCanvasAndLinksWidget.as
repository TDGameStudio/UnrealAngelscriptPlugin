/**
 * @version v1
 * @summary Procedurally builds a multi-tier talent and skill tree WidgetBlueprint on a UCanvasPanel with tier node buttons and connector bar images.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * build-skill-tree-node-canvas-and-links-widget
 */
/**
 * @begin build-skill-tree-node-canvas-and-links-widget
 * @summary Creates WBP_Menu_SkillTree containing three progression tiers (1-2-3 branching nodes) with node buttons, rank text, and visual link connector strips.
 * @topic CodeMode
 */
FString TargetFolder = "/Game/UI/Generated/Menus";
FString AssetName = "WBP_Menu_SkillTree";

UWidgetBlueprintFactory Factory = NewObject<UWidgetBlueprintFactory>();
UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(
	UAssetToolsStatics::CreateAsset(AssetName, TargetFolder, UWidgetBlueprint::StaticClass(), Factory)
);
if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
{
	Throw(FString::Format("Failed to create skill tree WidgetBlueprint at {}/{}.", TargetFolder, AssetName));
}

UWidgetTree Tree = WidgetBP.WidgetTree;
UCanvasPanel TreeCanvas = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), FName("SkillTreeCanvas"));
Tree.RootWidget = TreeCanvas;

// Define 6 nodes across 3 tiers using flat parallel arrays
TArray<FString> NodeIds;
NodeIds.Add("CoreMastery");
NodeIds.Add("BladeFlurry");
NodeIds.Add("AegisStance");
NodeIds.Add("ExecutionStrike");
NodeIds.Add("WhirlwindArc");
NodeIds.Add("FortressGuard");

TArray<float> NodePosX;
NodePosX.Add(0.0f);
NodePosX.Add(-180.0f);
NodePosX.Add(180.0f);
NodePosX.Add(-280.0f);
NodePosX.Add(-80.0f);
NodePosX.Add(180.0f);

TArray<float> NodePosY;
NodePosY.Add(-180.0f);
NodePosY.Add(0.0f);
NodePosY.Add(0.0f);
NodePosY.Add(180.0f);
NodePosY.Add(180.0f);
NodePosY.Add(180.0f);

// Parent index per node (-1 for root)
TArray<int32> ParentIndices;
ParentIndices.Add(-1);
ParentIndices.Add(0);
ParentIndices.Add(0);
ParentIndices.Add(1);
ParentIndices.Add(1);
ParentIndices.Add(2);

int32 LinkCount = 0;
// Place connector strips behind nodes first
for (int32 Idx = 0; Idx < NodeIds.Num(); ++Idx)
{
	int32 ParentIdx = ParentIndices[Idx];
	if (ParentIdx < 0)
	{
		continue;
	}

	float DX = NodePosX[Idx] - NodePosX[ParentIdx];
	float DY = NodePosY[Idx] - NodePosY[ParentIdx];
	float MidX = (NodePosX[Idx] + NodePosX[ParentIdx]) * 0.5f;
	float MidY = (NodePosY[Idx] + NodePosY[ParentIdx]) * 0.5f;
	float Length = FMath::Sqrt(DX * DX + DY * DY);
	float AngleDeg = FMath::RadiansToDegrees(FMath::Atan2(DY, DX));

	UImage ConnectorBar = Tree.ConstructWidget<UImage>(UImage::StaticClass(), FName(FString::Format("Link_{}_To_{}", ParentIdx, Idx)));
	ConnectorBar.SetColorAndOpacity(FLinearColor(0.32f, 0.42f, 0.58f, 0.85f));
	ConnectorBar.SetRenderTransformAngle(AngleDeg);
	ConnectorBar.bIsVariable = true;

	UCanvasPanelSlot LinkSlot = TreeCanvas.AddChildToCanvas(ConnectorBar);
	LinkSlot.SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
	LinkSlot.SetAlignment(FVector2D(0.5f, 0.5f));
	LinkSlot.SetPosition(FVector2D(MidX, MidY));
	LinkSlot.SetSize(FVector2D(Length, 5.0f));
	LinkCount += 1;
}

FJsonArray BuiltNodes;
for (int32 Idx = 0; Idx < NodeIds.Num(); ++Idx)
{
	UButton NodeBtn = Tree.ConstructWidget<UButton>(UButton::StaticClass(), FName(FString::Format("Btn_Node_{}", NodeIds[Idx])));
	NodeBtn.bIsVariable = true;

	UTextBlock RankTxt = Tree.ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(FString::Format("Txt_Rank_{}", NodeIds[Idx])));
	RankTxt.SetText(FText::FromString("0/3"));
	RankTxt.bIsVariable = true;
	NodeBtn.SetContent(RankTxt);

	UCanvasPanelSlot NodeSlot = TreeCanvas.AddChildToCanvas(NodeBtn);
	NodeSlot.SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
	NodeSlot.SetAlignment(FVector2D(0.5f, 0.5f));
	NodeSlot.SetPosition(FVector2D(NodePosX[Idx], NodePosY[Idx]));
	NodeSlot.SetSize(FVector2D(84.0f, 84.0f));

	FJsonObject NodeJson;
	NodeJson.SetStringField("nodeId", NodeIds[Idx]);
	NodeJson.SetNumberField("x", NodePosX[Idx]);
	NodeJson.SetNumberField("y", NodePosY[Idx]);
	NodeJson.SetNumberField("parentIndex", ParentIndices[Idx]);
	BuiltNodes.AddObject(NodeJson);
}

FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
FKismetEditorUtilities::CompileBlueprint(WidgetBP);

FJsonObject Report;
Report.SetStringField("assetPath", WidgetBP.GetPathName());
Report.SetNumberField("nodeCount", BuiltNodes.Num());
Report.SetNumberField("connectorCount", LinkCount);
Report.SetArrayField("nodes", BuiltNodes);

UE_LOGFMT(LogAngelscript, Log, "Built skill tree canvas {} with {} talent nodes and {} links.", WidgetBP.GetPathName(), BuiltNodes.Num(), LinkCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
