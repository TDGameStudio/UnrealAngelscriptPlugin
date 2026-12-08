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
	Warnings.AddString(FString::Format("DefaultPlayerInputClass is '{}' instead of EnhancedPlayerInput.", DefaultPlayerInputClass));
}
if (!bUsesEnhancedComponent)
{
	Warnings.AddString(FString::Format("DefaultInputComponentClass is '{}' instead of EnhancedInputComponent.", DefaultInputComponentClass));
}
if (LegacyActions.Num() > 0)
{
	Warnings.AddString(FString::Format("Found {} legacy ActionMappings still present in DefaultInput.ini.", LegacyActions.Num()));
}
if (LegacyAxes.Num() > 0)
{
	Warnings.AddString(FString::Format("Found {} legacy AxisMappings still present in DefaultInput.ini.", LegacyAxes.Num()));
}

FJsonObject Report;
Report.SetBoolField("migrationClean", Warnings.Num() == 0);
Report.SetStringField("defaultPlayerInputClass", DefaultPlayerInputClass);
Report.SetStringField("defaultInputComponentClass", DefaultInputComponentClass);
Report.SetNumberField("legacyActionCount", LegacyActions.Num());
Report.SetNumberField("legacyAxisCount", LegacyAxes.Num());
Report.SetArrayField("warnings", Warnings);

UE_LOGFMT(LogAngelscript, Log, "Audited DefaultInput.ini Enhanced Input migration: {} actions, {} axes remaining.", LegacyActions.Num(), LegacyAxes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
