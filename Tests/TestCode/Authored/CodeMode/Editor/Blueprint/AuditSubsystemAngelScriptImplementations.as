/**
 * @version v1
 * @summary Audits USubsystem subclasses to inventory AngelScript-implemented world, game instance, and editor subsystems.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:BPGraph
 *
 * audit-subsystem-angelscript-implementations
 */
/**
 * @begin audit-subsystem-angelscript-implementations
 * @summary Enumerates USubsystem subclasses and reports which ones are implemented in AngelScript along with their source paths.
 * @topic CodeMode
 */
TArray<UClass> SubsystemClasses;
UClass::GetAllSubclassesOf(USubsystem::StaticClass(), SubsystemClasses);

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
	Entry.SetStringField("className", Cls.GetName());
	Entry.SetStringField("category", Category);
	Entry.SetStringField("moduleName", ModuleName);
	Entry.SetStringField("sourceFilePath", Cls.GetClassSourceFilePath());
	Entry.SetBoolField("isAbstract", Cls.HasAnyClassFlags(CLASS_Abstract));
	ASSubsystems.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("totalSubsystems", SubsystemClasses.Num());
Report.SetNumberField("angelScriptSubsystemCount", ASSubsystems.Num());
Report.SetNumberField("worldSubsystems", WorldSubsystems);
Report.SetNumberField("gameInstanceSubsystems", GameInstanceSubsystems);
Report.SetNumberField("otherSubsystems", OtherSubsystems);
Report.SetArrayField("angelScriptSubsystems", ASSubsystems);

Log(f"Found {ASSubsystems.Num()} AngelScript subsystems out of {SubsystemClasses.Num()} total USubsystem classes.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
