/**
 * @version v1
 * @summary Detects duplicate key bindings assigned to different UInputAction assets within the same UInputMappingContext.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EnhancedInput
 *
 * check-input-mapping-context-dup-key-conflicts
 */
/**
 * @begin check-input-mapping-context-dup-key-conflicts
 * @summary Scans each UInputMappingContext for physical keys bound to multiple distinct UInputAction assets and reports conflicting pairs.
 * @topic CodeMode
 */
TArray<FAssetData> ContextAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/EnhancedInput"), FName("InputMappingContext")), ContextAssets);

FJsonArray KeyConflicts;
int32 ScannedContexts = 0;

for (int32 i = 0; i < ContextAssets.Num(); ++i)
{
	UInputMappingContext Context = Cast<UInputMappingContext>(ContextAssets[i].GetAsset());
	if (Context == nullptr)
	{
		continue;
	}

	ScannedContexts++;
	FString ContextPath = Context.GetPathName();
	TMap<FName, FString> KeyToFirstAction;
	int32 Count = Context.GetMappingCount();

	for (int32 m = 0; m < Count; ++m)
	{
		FEnhancedActionKeyMapping Mapping = Context.GetMapping(m);
		const UInputAction Action = Mapping.GetAction();
		FKey MappedKey = Mapping.GetKey();
		if (Action == nullptr || !MappedKey.IsValid())
		{
			continue;
		}

		FName KeyName = MappedKey.GetKeyName();
		FString ActionName = Action.GetName().ToString();
		if (KeyToFirstAction.Contains(KeyName))
		{
			FString ExistingAction = KeyToFirstAction[KeyName];
			if (ExistingAction != ActionName)
			{
				FJsonObject Conflict;
				Conflict.SetStringField("context", ContextPath);
				Conflict.SetStringField("key", KeyName.ToString());
				Conflict.SetStringField("firstAction", ExistingAction);
				Conflict.SetStringField("conflictingAction", ActionName);
				KeyConflicts.AddObject(Conflict);
			}
		}
		else
		{
			KeyToFirstAction.Add(KeyName, ActionName);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedContexts", ScannedContexts);
Report.SetNumberField("conflictCount", KeyConflicts.Num());
Report.SetArrayField("keyConflicts", KeyConflicts);

if (KeyConflicts.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "EnhancedInput key conflict audit found {} intra-context key collisions across {} contexts.", KeyConflicts.Num(), ScannedContexts);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "EnhancedInput key conflict audit found zero intra-context key collisions across {} contexts.", ScannedContexts);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
