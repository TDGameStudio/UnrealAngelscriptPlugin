/**
 * @version v1
 * @summary Audits USubsystem subclasses to inventory AngelScript-implemented world, game instance, and editor subsystems.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-subsystem-angel-script-implementations
 */
/**
 * @begin check-subsystem-angel-script-implementations
 * @summary Enumerates USubsystem subclasses and reports which ones are implemented in AngelScript along with their source paths.
 * @topic CodeMode
 */
TArray<UClass> SubsystemClasses = UClass::GetAllSubclassesOf(USubsystem::StaticClass());

FJsonArray ASSubsystems;
int32 WorldSubsystems = 0;
int32 GameInstanceSubsystems = 0;
int32 OtherSubsystems = 0;

for (int32 Index = 0; Index < SubsystemClasses.Num(); ++Index)
{
	UClass Cls = SubsystemClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FString ModuleName = Cls.GetScriptModuleName();
	if (ModuleName.IsEmpty())
	{
		continue;
	}

	FString Category = "Other";
	if (Cls.IsChildOf(UWorldSubsystem::StaticClass()))
	{
		Category = "WorldSubsystem";
		WorldSubsystems += 1;
	}
	else if (Cls.IsChildOf(UGameInstanceSubsystem::StaticClass()))
	{
		Category = "GameInstanceSubsystem";
		GameInstanceSubsystems += 1;
	}
	else
	{
		OtherSubsystems += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("className", Cls.GetName().ToString());
	Entry.SetStringField("category", Category);
	Entry.SetStringField("moduleName", ModuleName);
	Entry.SetStringField("sourceFilePath", Cls.GetSourceFilePath());
	Entry.SetBoolField("isAbstract", Cls.IsAbstract());
	ASSubsystems.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("totalSubsystems", SubsystemClasses.Num());
Report.SetNumberField("angelScriptSubsystemCount", ASSubsystems.Num());
Report.SetNumberField("worldSubsystems", WorldSubsystems);
Report.SetNumberField("gameInstanceSubsystems", GameInstanceSubsystems);
Report.SetNumberField("otherSubsystems", OtherSubsystems);
Report.SetArrayField("angelScriptSubsystems", ASSubsystems);

UE_LOGFMT(LogAngelscript, Log, "Found {} AngelScript subsystems out of {} total USubsystem classes.", ASSubsystems.Num(), SubsystemClasses.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
