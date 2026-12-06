/**
 * @version v1
 * @summary Audits UInputMappingContext assets to verify keyboard-and-mouse versus gamepad binding parity across all mapped UInputAction assets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:EnhancedInput
 *
 * audit-input-mapping-gamepad-and-keyboard-parity
 */
/**
 * @begin audit-input-mapping-gamepad-and-keyboard-parity
 * @summary Inspects every UInputMappingContext to check whether each mapped UInputAction has both a Gamepad key and a Keyboard or Mouse key.
 * @topic CodeMode
 */
TArray<FAssetData> ContextAssets;
AssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/EnhancedInput", n"InputMappingContext"), ContextAssets);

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
		if (Mapping.Action == nullptr || !Mapping.Key.IsValid())
		{
			continue;
		}

		FString ActionPath = Mapping.Action.GetPathName();
		if (!ActionHasGamepad.Contains(ActionPath))
		{
			ActionHasGamepad.Add(ActionPath, false);
			ActionHasKBM.Add(ActionPath, false);
		}

		FString KeyName = Mapping.Key.GetKeyName().ToString();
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
for (auto ActionPath, auto bHasPad : ActionHasGamepad)
{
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

Log(f"EnhancedInput device parity audit: {ActionHasGamepad.Num()} actions; {MissingGamepad.Num()} lack Gamepad bindings, {MissingKBM.Num()} lack Keyboard/Mouse bindings.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
