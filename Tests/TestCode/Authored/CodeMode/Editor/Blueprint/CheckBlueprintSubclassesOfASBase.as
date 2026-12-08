/**
 * @version v1
 * @summary Maps Blueprint classes inheriting from AngelScript base classes back to their owning AngelScript modules.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-blueprint-subclasses-of-as-base
 */
/**
 * @begin check-blueprint-subclasses-of-as-base
 * @summary Walks Blueprint generated classes to identify direct and transitive AngelScript ancestor classes and summarize module dependency counts.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

TMap<FString, int32> ModuleToBlueprintCount;
FJsonArray Bindings;

for (int32 Index = 0; Index < AllClasses.Num(); ++Index)
{
	UClass Cls = AllClasses[Index];
	if (Cls == nullptr || !Cls.GetName().ToString().EndsWith("_C"))
	{
		continue;
	}

	if (!Cls.GetPathName().StartsWith("/Game/"))
	{
		continue;
	}

	UClass Cursor = Cls.GetSuperClass();
	int32 Hops = 1;
	while (Cursor != nullptr)
	{
		FString ASModule = Cursor.GetScriptModuleName();
		if (!ASModule.IsEmpty())
		{
			int32 Existing = 0;
			ModuleToBlueprintCount.Find(ASModule, Existing);
			ModuleToBlueprintCount.Add(ASModule, Existing + 1);

			FJsonObject Entry;
			Entry.SetStringField("blueprintClass", Cls.GetName().ToString());
			Entry.SetStringField("blueprintPath", Cls.GetPathName());
			Entry.SetStringField("asAncestorClass", Cursor.GetName().ToString());
			Entry.SetStringField("asModule", ASModule);
			Entry.SetNumberField("inheritanceHops", Hops);
			Bindings.AddObject(Entry);
			break;
		}
		Cursor = Cursor.GetSuperClass();
		Hops += 1;
	}
}

FJsonObject ModuleSummary;
TArray<FString> ModuleToBlueprintCount_Keys;
ModuleToBlueprintCount.GetKeys(ModuleToBlueprintCount_Keys);
for (int32 ModuleToBlueprintCount_Idx = 0; ModuleToBlueprintCount_Idx < ModuleToBlueprintCount_Keys.Num(); ++ModuleToBlueprintCount_Idx)
{
	FString MapKey = ModuleToBlueprintCount_Keys[ModuleToBlueprintCount_Idx];
	int32 MapValue = 0;
	ModuleToBlueprintCount.Find(MapKey, MapValue);
	ModuleSummary.SetNumberField(MapKey, MapValue);
}

FJsonObject Report;
Report.SetNumberField("blueprintsDerivedFromAS", Bindings.Num());
Report.SetObjectField("moduleDependencyCounts", ModuleSummary);
Report.SetArrayField("blueprintBindings", Bindings);

UE_LOGFMT(LogAngelscript, Log, "Mapped {} Blueprint classes inheriting from AngelScript bases across {} modules.", Bindings.Num(), ModuleToBlueprintCount.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
