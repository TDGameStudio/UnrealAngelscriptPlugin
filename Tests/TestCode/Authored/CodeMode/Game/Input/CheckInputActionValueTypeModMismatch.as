/**
 * @version v1
 * @summary Audits UInputAction value types against attached UInputModifier stacks to flag missing gamepad deadzones and mismatched swizzles.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EnhancedInput
 *
 * check-input-action-value-type-mod-mismatch
 */
/**
 * @begin check-input-action-value-type-mod-mismatch
 * @summary Inspects UInputMappingContext mappings and UInputAction::ValueType to flag boolean actions with swizzle modifiers and stick axes missing deadzones.
 * @topic CodeMode
 */
TArray<FAssetData> ContextAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/EnhancedInput"), FName("InputMappingContext")), ContextAssets);

FJsonArray Mismatches;
int32 CheckedMappings = 0;

for (int32 i = 0; i < ContextAssets.Num(); ++i)
{
	UInputMappingContext Context = Cast<UInputMappingContext>(ContextAssets[i].GetAsset());
	if (Context == nullptr)
	{
		continue;
	}

	FString ContextPath = Context.GetPathName();
	int32 Count = Context.GetMappingCount();
	for (int32 m = 0; m < Count; ++m)
	{
		FEnhancedActionKeyMapping Mapping = Context.GetMapping(m);
		if (Mapping.Action == nullptr || !Mapping.Key.IsValid())
		{
			continue;
		}

		CheckedMappings++;
		EInputActionValueType ValueType = Mapping.Action.ValueType;
		FString KeyName = Mapping.Key.GetKeyName().ToString();
		bool bIsAnalogStick = KeyName.Contains("Gamepad_Left2D") || KeyName.Contains("Gamepad_Right2D") || KeyName.Contains("Gamepad_LeftX") || KeyName.Contains("Gamepad_RightX");

		bool bHasDeadZone = false;
		bool bHasSwizzle = false;
		for (int32 modIdx = 0; modIdx < Mapping.Modifiers.Num(); ++modIdx)
		{
			UInputModifier Mod = Mapping.Modifiers[modIdx];
			if (Mod == nullptr)
			{
				continue;
			}
			FString ModClass = Mod.GetClass().GetName();
			if (ModClass.Contains("DeadZone"))
			{
				bHasDeadZone = true;
			}
			if (ModClass.Contains("Swizzle"))
			{
				bHasSwizzle = true;
			}
		}

		for (int32 actModIdx = 0; actModIdx < Mapping.Action.Modifiers.Num(); ++actModIdx)
		{
			UInputModifier ActMod = Mapping.Action.Modifiers[actModIdx];
			if (ActMod != nullptr && ActMod.GetClass().GetName().Contains("DeadZone"))
			{
				bHasDeadZone = true;
			}
		}

		if (ValueType == EInputActionValueType::Boolean && bHasSwizzle)
		{
			FJsonObject Issue;
			Issue.SetStringField("context", ContextPath);
			Issue.SetStringField("action", Mapping.Action.GetName());
			Issue.SetStringField("key", KeyName);
			Issue.SetStringField("issue", "SwizzleModifierOnBooleanAction");
			Mismatches.AddObject(Issue);
		}
		else if (bIsAnalogStick && !bHasDeadZone)
		{
			FJsonObject Issue;
			Issue.SetStringField("context", ContextPath);
			Issue.SetStringField("action", Mapping.Action.GetName());
			Issue.SetStringField("key", KeyName);
			Issue.SetStringField("issue", "AnalogStickMissingDeadZoneModifier");
			Mismatches.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("checkedMappings", CheckedMappings);
Report.SetNumberField("mismatchCount", Mismatches.Num());
Report.SetArrayField("mismatches", Mismatches);

UE_LOGFMT(LogAngelscript, Log, "EnhancedInput modifier audit: checked {} mappings, found {} value-type or deadzone mismatches.", CheckedMappings, Mismatches.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
