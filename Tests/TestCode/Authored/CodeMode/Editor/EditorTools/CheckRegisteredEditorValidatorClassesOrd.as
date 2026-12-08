/**
 * @version v1
 * @summary Introspects all registered UEditorValidatorBase subclasses in UEditorValidatorSubsystem to verify critical studio validators are enabled.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * check-registered-editor-validator-classes-ord
 */
/**
 * @begin check-registered-editor-validator-classes-ord
 * @summary Lists every registered UEditorValidatorBase instance, inspects IsEnabled status, and flags disabled or missing mandatory project validators.
 * @topic CodeMode
 */
UEditorValidatorSubsystem ValidatorSubsystem = UEditorValidatorSubsystem::Get();
if (ValidatorSubsystem == nullptr)
{
	Throw("UEditorValidatorSubsystem is unavailable.");
}

TSet<FString> RequiredValidators;
RequiredValidators.Add("EditorValidator_Load");
RequiredValidators.Add("EditorValidator_Empty");
RequiredValidators.Add("EditorValidator_Material");
RequiredValidators.Add("EditorValidator_Referencers");

TArray<UEditorValidatorBase> RegisteredValidators;
ValidatorSubsystem.GetRegisteredValidators(RegisteredValidators);

TSet<FString> EnabledNames;
int32 EnabledCount = 0;
int32 DisabledCount = 0;
FJsonArray ValidatorList;

for (int32 Idx = 0; Idx < RegisteredValidators.Num(); ++Idx)
{
	UEditorValidatorBase Val = RegisteredValidators[Idx];
	if (Val == nullptr)
	{
		continue;
	}

	FString ClassName = Val.GetClass().GetName();
	bool bEnabled = Val.IsEnabled();
	if (bEnabled)
	{
		EnabledCount += 1;
		EnabledNames.Add(ClassName);
	}
	else
	{
		DisabledCount += 1;
	}

	FJsonObject Item;
	Item.SetStringField("className", ClassName);
	Item.SetStringField("objectPath", Val.GetPathName());
	Item.SetBoolField("isEnabled", bEnabled);
	Item.SetBoolField("isRequiredByStudio", RequiredValidators.Contains(ClassName));
	ValidatorList.AddObject(Item);
}

FJsonArray MissingRequired;
for (FString ReqName : RequiredValidators)
{
	if (!EnabledNames.Contains(ReqName))
	{
		MissingRequired.AddString(ReqName);
	}
}

bool bCompliant = MissingRequired.Num() == 0;
FJsonObject Report;
Report.SetBoolField("validatorSuiteCompliant", bCompliant);
Report.SetNumberField("totalRegistered", RegisteredValidators.Num());
Report.SetNumberField("enabledCount", EnabledCount);
Report.SetNumberField("disabledCount", DisabledCount);
Report.SetNumberField("missingRequiredCount", MissingRequired.Num());
Report.SetArrayField("missingRequiredValidators", MissingRequired);
Report.SetArrayField("registeredValidators", ValidatorList);

if (!bCompliant)
{
	UE_LOGFMT(LogAngelscript, Warning, "Validator registry audit failed: {} required studio validators are disabled or unregistered.", MissingRequired.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Validator registry audit passed: {} enabled ({} disabled), all required studio validators active.", EnabledCount, DisabledCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
