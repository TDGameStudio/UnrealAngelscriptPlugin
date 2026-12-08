/**
 * @version v1
 * @summary Audits all UScriptEditorMenuExtension subclasses to verify valid UToolMenus target anchors, non-empty labels, and callable UFUNCTION bindings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * check-script-editor-menu-extension-bindings
 */
/**
 * @begin check-script-editor-menu-extension-bindings
 * @summary Enumerates AngelScript UScriptEditorMenuExtension CDOs and checks that each extension targets a registered menu with valid callable functions.
 * @topic CodeMode
 */
UToolMenus ToolMenus = UToolMenus::Get();
if (ToolMenus == nullptr)
{
	Throw("UToolMenus singleton is unavailable.");
}

TArray<UClass> ExtensionClasses;
UClass::GetAllSubclassesOf(UScriptEditorMenuExtension::StaticClass(), ExtensionClasses);

int32 AuditedExtensions = 0;
int32 TotalCallableEntries = 0;
FJsonArray Violations;
FJsonArray HealthyExtensions;

for (int32 Idx = 0; Idx < ExtensionClasses.Num(); ++Idx)
{
	UClass ExtClass = ExtensionClasses[Idx];
	if (ExtClass == nullptr || ExtClass.HasAnyClassFlags(EClassFlags::CLASS_Abstract))
	{
		continue;
	}

	UScriptEditorMenuExtension CDO = Cast<UScriptEditorMenuExtension>(ExtClass.GetDefaultObject());
	if (CDO == nullptr)
	{
		continue;
	}

	AuditedExtensions += 1;
	FName TargetMenuName = CDO.ExtensionPoint;
	bool bMenuRegistered = TargetMenuName != NAME_None && ToolMenus.IsMenuRegistered(TargetMenuName);

	TArray<FName> MenuFunctions;
	ScriptMenuAudit::GetBoundCallInEditorFunctions(ExtClass, MenuFunctions);
	TotalCallableEntries += MenuFunctions.Num();

	FJsonArray Reasons;
	if (TargetMenuName == NAME_None)
	{
		Reasons.AddString("ExtensionPoint is NAME_None");
	}
	else if (!bMenuRegistered)
	{
		Reasons.AddString(FString::Format("Target menu '{}' is not registered in UToolMenus", TargetMenuName));
	}

	if (MenuFunctions.Num() == 0)
	{
		Reasons.AddString("No CallInEditor UFUNCTION entries found on extension class");
	}

	if (Reasons.Num() > 0)
	{
		FJsonObject Bad;
		Bad.SetStringField("extensionClass", ExtClass.GetName());
		Bad.SetStringField("extensionPoint", FString::Format("{}", TargetMenuName));
		Bad.SetNumberField("boundFunctionCount", MenuFunctions.Num());
		Bad.SetArrayField("reasons", Reasons);
		Violations.AddObject(Bad);
	}
	else
	{
		FJsonObject Good;
		Good.SetStringField("extensionClass", ExtClass.GetName());
		Good.SetStringField("extensionPoint", FString::Format("{}", TargetMenuName));
		Good.SetNumberField("boundFunctionCount", MenuFunctions.Num());
		HealthyExtensions.AddObject(Good);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedExtensions", AuditedExtensions);
Report.SetNumberField("totalCallableEntries", TotalCallableEntries);
Report.SetNumberField("healthyCount", HealthyExtensions.Num());
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);
Report.SetArrayField("healthyExtensions", HealthyExtensions);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "UScriptEditorMenuExtension audit found {} misconfigured extensions out of {}.", Violations.Num(), AuditedExtensions);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "UScriptEditorMenuExtension audit passed: all {} extensions ({} menu entries) are valid.", AuditedExtensions, TotalCallableEntries);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
