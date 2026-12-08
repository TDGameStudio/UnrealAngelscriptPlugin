/**
 * @version v1
 * @summary Audits UInputMappingContext assets to verify keyboard-and-mouse versus gamepad binding parity across all mapped UInputAction assets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EnhancedInput
 *
 * validate-input-mapping-gamepad-kb-parity
 */
/**
 * @begin validate-input-mapping-gamepad-kb-parity
 * @summary Inspects every UInputMappingContext to check whether each mapped UInputAction has both a Gamepad key and a Keyboard or Mouse key.
 * @topic CodeMode
 */
TArray<FAssetData> ContextAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/EnhancedInput"), FName("InputMappingContext")), ContextAssets);

TMap<FString, bool> ActionHasGamepad;
TMap<FString, bool> ActionHasKBM;

for (int32 i = 0; i < ContextAssets.Num(); ++i)
{
	UInputMappingContext Context = Cast<UInputMappingContext>(ContextAssets[i].GetAsset());
	if (Context == nullptr)
	{
		continue;
	}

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

		FString ActionPath = Action.GetPathName();
		if (!ActionHasGamepad.Contains(ActionPath))
		{
			ActionHasGamepad.Add(ActionPath, false);
			ActionHasKBM.Add(ActionPath, false);
		}

		FString KeyName = MappedKey.GetKeyName().ToString();
		if (KeyName.StartsWith("Gamepad_"))
		{
			ActionHasGamepad[ActionPath] = true;
		}
		else if (!KeyName.StartsWith("Touch"))
		{
			ActionHasKBM[ActionPath] = true;
		}
	}
}

FJsonArray MissingGamepad;
FJsonArray MissingKBM;
TArray<FString> ActionPaths;
ActionHasGamepad.GetKeys(ActionPaths);
for (int32 k = 0; k < ActionPaths.Num(); ++k)
{
	FString ActionPath = ActionPaths[k];
	bool bHasPad = ActionHasGamepad[ActionPath];
	bool bHasKb = ActionHasKBM[ActionPath];
	if (!bHasPad && bHasKb)
	{
		MissingGamepad.AddString(ActionPath);
	}
	else if (bHasPad && !bHasKb)
	{
		MissingKBM.AddString(ActionPath);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedContexts", ContextAssets.Num());
Report.SetNumberField("uniqueMappedActions", ActionHasGamepad.Num());
Report.SetNumberField("missingGamepadCount", MissingGamepad.Num());
Report.SetNumberField("missingKbmCount", MissingKBM.Num());
Report.SetArrayField("missingGamepadActions", MissingGamepad);
Report.SetArrayField("missingKbmActions", MissingKBM);

UE_LOGFMT(LogAngelscript, Log, "EnhancedInput device parity audit: {} actions; {} lack Gamepad bindings, {} lack Keyboard/Mouse bindings.", ActionHasGamepad.Num(), MissingGamepad.Num(), MissingKBM.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
