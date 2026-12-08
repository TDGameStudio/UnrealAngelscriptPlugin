/**
 * @version v1
 * @summary Audits animation and Niagara FX console variables under a.* and fx.* for active overrides, URO settings, and GPU simulation flags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-animation-and-niagara-fxc-var-overrides
 */
/**
 * @begin check-animation-and-niagara-fxc-var-overrides
 * @summary Enumerates a.* and fx.* CVars to surface active animation evaluation and Niagara culling or budgeting overrides.
 * @topic CodeMode
 */
TArray<FConsoleVariableInfo> AnimVars;
Console::ListCVars("a.", AnimVars);
TArray<FConsoleVariableInfo> FxVars;
Console::ListCVars("fx.", FxVars);

FJsonArray AnimOverrides;
FJsonArray FxOverrides;

for (int32 Idx = 0; Idx < AnimVars.Num(); ++Idx)
{
	FConsoleVariableInfo Info = AnimVars[Idx];
	if (Info.PriorityName != "SetByConstructor" && Info.StringValue != Info.DefaultStringValue && AnimOverrides.Num() < 40)
	{
		FJsonObject Item;
		Item.SetStringField("name", Info.Name);
		Item.SetStringField("value", Info.StringValue);
		Item.SetStringField("defaultValue", Info.DefaultStringValue);
		Item.SetStringField("setBy", Info.PriorityName);
		Item.SetBoolField("isScalability", (Info.Flags & EConsoleVariableFlags::ECVF_Scalability) != 0);
		AnimOverrides.AddObject(Item);
	}
}

for (int32 Idx = 0; Idx < FxVars.Num(); ++Idx)
{
	FConsoleVariableInfo Info = FxVars[Idx];
	if (Info.PriorityName != "SetByConstructor" && Info.StringValue != Info.DefaultStringValue && FxOverrides.Num() < 40)
	{
		FJsonObject Item;
		Item.SetStringField("name", Info.Name);
		Item.SetStringField("value", Info.StringValue);
		Item.SetStringField("defaultValue", Info.DefaultStringValue);
		Item.SetStringField("setBy", Info.PriorityName);
		Item.SetBoolField("isScalability", (Info.Flags & EConsoleVariableFlags::ECVF_Scalability) != 0);
		FxOverrides.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("animTotalCVars", AnimVars.Num());
Report.SetNumberField("animOverrideCount", AnimOverrides.Num());
Report.SetNumberField("fxTotalCVars", FxVars.Num());
Report.SetNumberField("fxOverrideCount", FxOverrides.Num());
Report.SetArrayField("animOverrides", AnimOverrides);
Report.SetArrayField("fxOverrides", FxOverrides);

UE_LOGFMT(LogAngelscript, Log, "Audited {} a.* and {} fx.* CVars; found {} anim and {} fx overrides.", AnimVars.Num(), FxVars.Num(), AnimOverrides.Num(), FxOverrides.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
