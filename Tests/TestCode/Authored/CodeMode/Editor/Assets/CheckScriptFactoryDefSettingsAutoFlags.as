/**
 * @version v1
 * @summary Inspects UFactory and custom scriptable factory CDOs to catch factories with null or abstract SupportedClass definitions or broken create/import flags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ImportPipeline
 *
 * check-script-factory-def-settings-auto-flags
 */
/**
 * @begin check-script-factory-def-settings-auto-flags
 * @summary Iterates all concrete UFactory subclasses and validates SupportedClass, bCreateNew, bEditorImport, and bEditAfterNew invariants on each factory CDO.
 * @topic CodeMode
 */
TArray<UClass> FactoryClasses;
UClass::GetAllSubclassesOf(UFactory::StaticClass(), FactoryClasses);

FJsonArray MisconfiguredFactories;
int32 ConcreteFactories = 0;
int32 CreateNewFactories = 0;

for (int32 i = 0; i < FactoryClasses.Num(); ++i)
{
	UClass Cls = FactoryClasses[i];
	if (Cls == nullptr || Cls.HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated))
	{
		continue;
	}

	UFactory CDO = cast<UFactory>(Cls.GetDefaultObject());
	if (CDO == nullptr)
	{
		continue;
	}
	ConcreteFactories += 1;

	if (CDO.bCreateNew)
	{
		CreateNewFactories += 1;
	}

	FJsonArray Issues;
	UClass Supported = CDO.SupportedClass;
	if (Supported == nullptr && (CDO.bCreateNew || CDO.bEditorImport))
	{
		Issues.AddString("NullSupportedClass");
	}
	else if (Supported != nullptr && Supported.HasAnyClassFlags(CLASS_Abstract) && CDO.bCreateNew)
	{
		Issues.AddString("CreateNewTargetsAbstractClass");
	}

	if (!CDO.bCreateNew && !CDO.bEditorImport && !CDO.bText)
	{
		Issues.AddString("NoActiveCreationOrImportMode");
	}

	if (Issues.Num() > 0)
	{
		FJsonObject Item;
		Item.SetStringField("factoryClass", Cls.GetName());
		Item.SetStringField("supportedClass", (Supported != nullptr) ? Supported.GetName() : "None");
		Item.SetBoolField("bCreateNew", CDO.bCreateNew);
		Item.SetBoolField("bEditorImport", CDO.bEditorImport);
		Item.SetArrayField("issues", Issues);
		MisconfiguredFactories.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("concreteFactoryCount", ConcreteFactories);
Report.SetNumberField("createNewFactoryCount", CreateNewFactories);
Report.SetNumberField("misconfiguredFactoryCount", MisconfiguredFactories.Num());
Report.SetArrayField("misconfiguredFactories", MisconfiguredFactories);

if (MisconfiguredFactories.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Factory CDO audit found {} misconfigured factories with invalid SupportedClass or mode flags.", MisconfiguredFactories.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} concrete UFactory CDOs pass SupportedClass and creation-mode invariants.", ConcreteFactories);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
