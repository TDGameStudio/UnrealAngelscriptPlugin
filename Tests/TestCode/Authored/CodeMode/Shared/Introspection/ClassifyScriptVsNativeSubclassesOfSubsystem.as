/**
 * @version v1
 * @summary Classifies all registered USubsystem subclasses into engine native, AngelScript, and game asset packages by outer path inspection.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Cap:EngineIntrospection
 *
 * classify-script-vs-native-subclasses-of-subsystem
 */
/**
 * @begin classify-script-vs-native-subclasses-of-subsystem
 * @summary Enumerates USubsystem subclasses via UClass::GetAllSubclassesOf and groups them by outer package origin and subsystem family.
 * @topic CodeMode
 */
TArray<UClass> SubsystemClasses;
UClass::GetAllSubclassesOf(USubsystem::StaticClass(), SubsystemClasses);

int32 NativeEngineCount = 0;
int32 AngelscriptCount = 0;
int32 GameContentCount = 0;
int32 OtherCount = 0;
FJsonArray ScriptSubsystems;

for (int32 Index = 0; Index < SubsystemClasses.Num(); ++Index)
{
	UClass Cls = SubsystemClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	UObject OuterObj = Cls.GetOuter();
	FString OuterPath = OuterObj != nullptr ? OuterObj.GetPathName() : "";

	if (OuterPath.StartsWith("/Script/Angelscript"))
	{
		AngelscriptCount += 1;
		if (ScriptSubsystems.Num() < 40)
		{
			FJsonObject Item;
			Item.SetStringField("className", Cls.GetName());
			Item.SetStringField("outerPath", OuterPath);
			ScriptSubsystems.AddObject(Item);
		}
	}
	else if (OuterPath.StartsWith("/Script/"))
	{
		NativeEngineCount += 1;
	}
	else if (OuterPath.StartsWith("/Game/"))
	{
		GameContentCount += 1;
	}
	else
	{
		OtherCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("totalSubsystems", SubsystemClasses.Num());
Report.SetNumberField("nativeEngineSubsystems", NativeEngineCount);
Report.SetNumberField("angelscriptSubsystems", AngelscriptCount);
Report.SetNumberField("gameContentSubsystems", GameContentCount);
Report.SetNumberField("otherSubsystems", OtherCount);
Report.SetArrayField("scriptSubsystems", ScriptSubsystems);

Log(f"Classified {SubsystemClasses.Num()} USubsystem subclasses ({NativeEngineCount} native, {AngelscriptCount} AngelScript, {GameContentCount} game).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
