/**
 * @version v1
 * @summary Detects duplicate key bindings assigned to different UInputAction assets within the same UInputMappingContext.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:EnhancedInput
 *
 * audit-input-mapping-context-duplicate-key-conflicts
 */
/**
 * @begin audit-input-mapping-context-duplicate-key-conflicts
 * @summary Scans each UInputMappingContext for physical keys bound to multiple distinct UInputAction assets and reports conflicting pairs.
 * @topic CodeMode
 */
TArray<FAssetData> ContextAssets;
AssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/EnhancedInput", n"InputMappingContext"), ContextAssets);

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
		if (Mapping.Action == nullptr || !Mapping.Key.IsValid())
		{
			continue;
		}

		FName KeyName = Mapping.Key.GetKeyName();
		FString ActionName = Mapping.Action.GetName();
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
	Warning(f"EnhancedInput key conflict audit found {KeyConflicts.Num()} intra-context key collisions across {ScannedContexts} contexts.");
}
else
{
	Log(f"EnhancedInput key conflict audit found zero intra-context key collisions across {ScannedContexts} contexts.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
