/**
 * @version v1
 * @summary Maps Blueprint classes inheriting from AngelScript base classes back to their owning AngelScript modules.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:BPGraph
 *
 * audit-blueprint-subclasses-of-as-base
 */
/**
 * @begin audit-blueprint-subclasses-of-as-base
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
	if (Cls == nullptr || !Cls.HasAnyClassFlags(CLASS_CompiledFromBlueprint))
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
			Entry.SetStringField("blueprintClass", Cls.GetName());
			Entry.SetStringField("blueprintPath", Cls.GetPathName());
			Entry.SetStringField("asAncestorClass", Cursor.GetName());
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
for (auto MapKey, auto MapValue : ModuleToBlueprintCount)
{
	ModuleSummary.SetNumberField(MapKey, MapValue);
}

FJsonObject Report;
Report.SetNumberField("blueprintsDerivedFromAS", Bindings.Num());
Report.SetObjectField("moduleDependencyCounts", ModuleSummary);
Report.SetArrayField("blueprintBindings", Bindings);

Log(f"Mapped {Bindings.Num()} Blueprint classes inheriting from AngelScript bases across {ModuleToBlueprintCount.Num()} modules.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
