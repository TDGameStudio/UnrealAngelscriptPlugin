/**
 * @version v1
 * @summary Audits UGameFeatureAction_WorldActionBase subclasses for broken target world soft references and duplicate world bindings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GameFeaturesInspect
 *
 * check-game-feature-world-action-target-worlds
 */
/**
 * @begin check-game-feature-world-action-target-worlds
 * @summary Inspects TargetWorld soft object references on GameFeature world actions to flag missing maps or duplicate world entries.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAllAssets(Assets);

FJsonArray WorldIssues;
int32 ScannedWorldActions = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("GameFeatureData"))
	{
		continue;
	}

	UGameFeatureData FeatureData = Cast<UGameFeatureData>(Assets[Index].GetAsset());
	if (FeatureData == nullptr)
	{
		continue;
	}

	TArray<UGameFeatureAction> Actions = FeatureData.GetActions();
	for (int32 AIdx = 0; AIdx < Actions.Num(); ++AIdx)
	{
		UGameFeatureAction_WorldActionBase WorldAction = Cast<UGameFeatureAction_WorldActionBase>(Actions[AIdx]);
		if (WorldAction == nullptr)
		{
			continue;
		}

		ScannedWorldActions += 1;
		TArray<FString> TargetWorldPaths;
		GameFeaturesAudit::GetWorldActionTargetWorlds(WorldAction, TargetWorldPaths);

		TSet<FString> SeenWorlds;
		for (int32 WIdx = 0; WIdx < TargetWorldPaths.Num(); ++WIdx)
		{
			FString WorldPath = TargetWorldPaths[WIdx];
			FAssetData MapAsset = IAssetRegistry::GetAssetByObjectPath(WorldPath);
			bool bDuplicate = SeenWorlds.Contains(WorldPath);
			SeenWorlds.Add(WorldPath);

			if (!MapAsset.IsValid() || bDuplicate)
			{
				FJsonObject Entry;
				Entry.SetStringField("featureDataPath", FeatureData.GetPathName());
				Entry.SetStringField("actionClass", WorldAction.GetClass().GetName());
				Entry.SetStringField("targetWorldPath", WorldPath);
				Entry.SetBoolField("mapMissing", !MapAsset.IsValid());
				Entry.SetBoolField("duplicateTarget", bDuplicate);
				WorldIssues.AddObject(Entry);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedWorldActions", ScannedWorldActions);
Report.SetNumberField("worldIssueCount", WorldIssues.Num());
Report.SetArrayField("worldIssues", WorldIssues);

if (WorldIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} invalid or duplicate target world bindings across {} GameFeature world actions.", WorldIssues.Num(), ScannedWorldActions);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} GameFeature world actions reference valid, non-duplicate target worlds.", ScannedWorldActions);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
