/**
 * @version v1
 * @summary Audits DefaultInput.ini for Enhanced Input player input class configuration and flags leftover legacy ActionMappings or AxisMappings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-def-input-ini-axis-enhanced-input-migrati
 */
/**
 * @begin check-def-input-ini-axis-enhanced-input-migrati
 * @summary Inspects DefaultInput.ini InputSettings to verify EnhancedInput classes are active and detect legacy action or axis mappings.
 * @topic CodeMode
 */
FString InputSection = "/Script/Engine.InputSettings";

FString DefaultPlayerInputClass;
Config::GetString(InputSection, "DefaultPlayerInputClass", DefaultPlayerInputClass, "DefaultInput.ini");

FString DefaultInputComponentClass;
Config::GetString(InputSection, "DefaultInputComponentClass", DefaultInputComponentClass, "DefaultInput.ini");

TArray<FString> LegacyActions;
Config::GetArray(InputSection, "ActionMappings", LegacyActions, "DefaultInput.ini");

TArray<FString> LegacyAxes;
Config::GetArray(InputSection, "AxisMappings", LegacyAxes, "DefaultInput.ini");

bool bUsesEnhancedPlayerInput = DefaultPlayerInputClass.Contains("EnhancedPlayerInput");
bool bUsesEnhancedComponent = DefaultInputComponentClass.Contains("EnhancedInputComponent");

FJsonArray Warnings;
if (!bUsesEnhancedPlayerInput)
{
	Warnings.AddString(f"DefaultPlayerInputClass is '{DefaultPlayerInputClass}' instead of EnhancedPlayerInput.");
}
if (!bUsesEnhancedComponent)
{
	Warnings.AddString(f"DefaultInputComponentClass is '{DefaultInputComponentClass}' instead of EnhancedInputComponent.");
}
if (LegacyActions.Num() > 0)
{
	Warnings.AddString(f"Found {LegacyActions.Num()} legacy ActionMappings still present in DefaultInput.ini.");
}
if (LegacyAxes.Num() > 0)
{
	Warnings.AddString(f"Found {LegacyAxes.Num()} legacy AxisMappings still present in DefaultInput.ini.");
}

FJsonObject Report;
Report.SetBoolField("migrationClean", Warnings.Num() == 0);
Report.SetStringField("defaultPlayerInputClass", DefaultPlayerInputClass);
Report.SetStringField("defaultInputComponentClass", DefaultInputComponentClass);
Report.SetNumberField("legacyActionCount", LegacyActions.Num());
Report.SetNumberField("legacyAxisCount", LegacyAxes.Num());
Report.SetArrayField("warnings", Warnings);

Log(f"Audited DefaultInput.ini Enhanced Input migration: {LegacyActions.Num()} actions, {LegacyAxes.Num()} axes remaining.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
