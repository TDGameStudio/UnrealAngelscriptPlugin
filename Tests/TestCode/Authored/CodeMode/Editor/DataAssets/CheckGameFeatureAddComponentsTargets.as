/**
 * @version v1
 * @summary Audits UGameFeatureAction_AddComponents entries across all UGameFeatureData assets for broken actor targets and component classes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GameFeaturesInspect
 *
 * check-game-feature-add-components-targets
 */
/**
 * @begin check-game-feature-add-components-targets
 * @summary Validates every FGameFeatureComponentEntry in UGameFeatureAction_AddComponents for resolvable ActorClass, ComponentClass, and net flags.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAllAssets(Assets);

FJsonArray InvalidEntries;
int32 ScannedActions = 0;
int32 ScannedComponentEntries = 0;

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
		UGameFeatureAction_AddComponents AddCompAction = Cast<UGameFeatureAction_AddComponents>(Actions[AIdx]);
		if (AddCompAction == nullptr)
		{
			continue;
		}

		ScannedActions += 1;
		TArray<FGameFeatureComponentEntry> ComponentList = AddCompAction.ComponentList;
		for (int32 EIdx = 0; EIdx < ComponentList.Num(); ++EIdx)
		{
			ScannedComponentEntries += 1;
			FGameFeatureComponentEntry CompEntry = ComponentList[EIdx];

			UClass ResolvedActorClass = CompEntry.ActorClass.LoadSynchronous();
			UClass ResolvedCompClass = CompEntry.ComponentClass.LoadSynchronous();
			bool bNeitherClientNorServer = !CompEntry.bClientComponent && !CompEntry.bServerComponent;

			if (ResolvedActorClass == nullptr || ResolvedCompClass == nullptr || bNeitherClientNorServer)
			{
				FJsonObject Violation;
				Violation.SetStringField("featureDataPath", FeatureData.GetPathName());
				Violation.SetNumberField("entryIndex", EIdx);
				Violation.SetStringField("actorClassPath", CompEntry.ActorClass.ToString());
				Violation.SetStringField("componentClassPath", CompEntry.ComponentClass.ToString());
				Violation.SetBoolField("actorClassMissing", ResolvedActorClass == nullptr);
				Violation.SetBoolField("componentClassMissing", ResolvedCompClass == nullptr);
				Violation.SetBoolField("disabledOnBothClientAndServer", bNeitherClientNorServer);
				InvalidEntries.AddObject(Violation);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedAddComponentActions", ScannedActions);
Report.SetNumberField("scannedComponentEntries", ScannedComponentEntries);
Report.SetNumberField("invalidEntryCount", InvalidEntries.Num());
Report.SetArrayField("invalidEntries", InvalidEntries);

if (InvalidEntries.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} invalid UGameFeatureAction_AddComponents entries across {} actions.", InvalidEntries.Num(), ScannedActions);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} component injection entries across {} GameFeature actions are valid.", ScannedComponentEntries, ScannedActions);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
