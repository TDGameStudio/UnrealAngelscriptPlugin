/**
 * @version v1
 * @summary Ensures a named feature DataLayer instance exists in the world and configures its initial editor visibility and loaded state.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * create-and-configure-feature-data-layer
 */
/**
 * @begin create-and-configure-feature-data-layer
 * @summary Checks UDataLayerEditorSubsystem for a target DataLayer short name, creates the instance when absent, enables editor visibility, and reports the resulting state.
 * @topic CodeMode
 */
UDataLayerEditorSubsystem DataLayerSub = UDataLayerEditorSubsystem::Get();
if (DataLayerSub == nullptr)
{
	Throw("UDataLayerEditorSubsystem is unavailable.");
}

const FString TargetLayerName = "Environment_SetDressing";
UDataLayerInstance TargetLayer = nullptr;
bool bCreatedNew = false;

TArray<UDataLayerInstance> ExistingLayers = DataLayerSub.GetAllDataLayers();
for (int32 Index = 0; Index < ExistingLayers.Num(); ++Index)
{
	UDataLayerInstance Candidate = ExistingLayers[Index];
	if (Candidate != nullptr && Candidate.GetDataLayerShortName() == TargetLayerName)
	{
		TargetLayer = Candidate;
		break;
	}
}

if (TargetLayer == nullptr)
{
	FDataLayerCreationParameters Params;
	TargetLayer = DataLayerSub.CreateDataLayerInstance(Params);
	if (TargetLayer != nullptr)
	{
		bCreatedNew = true;
		DataLayerSub.RenameDataLayer(TargetLayer, FName(TargetLayerName));
	}
}

bool bVisibilityUpdated = false;
bool bLoadedUpdated = false;
if (TargetLayer != nullptr)
{
	DataLayerSub.SetDataLayerVisibility(TargetLayer, true);
	bVisibilityUpdated = TargetLayer.IsVisible();
	DataLayerSub.SetDataLayerIsLoadedInEditor(TargetLayer, true, false);
	bLoadedUpdated = TargetLayer.IsLoadedInEditor();
}

FJsonObject Report;
Report.SetStringField("targetLayerName", TargetLayerName);
Report.SetBoolField("foundOrCreated", TargetLayer != nullptr);
Report.SetBoolField("createdNew", bCreatedNew);
Report.SetBoolField("isVisible", bVisibilityUpdated);
Report.SetBoolField("isLoadedInEditor", bLoadedUpdated);

Log(f"DataLayer '{TargetLayerName}' ready (createdNew={bCreatedNew}, visible={bVisibilityUpdated}, loaded={bLoadedUpdated}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
