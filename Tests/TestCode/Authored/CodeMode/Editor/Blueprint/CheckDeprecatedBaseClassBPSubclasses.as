/**
 * @version v1
 * @summary Inventories Blueprints whose parent class or naming indicates reliance on deprecated or legacy base classes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClassReflection
 *
 * check-deprecated-base-class-bp-subclasses
 */
/**
 * @begin check-deprecated-base-class-bp-subclasses
 * @summary Walks loaded UObject subclasses via UClass::GetAllClasses to detect Blueprint classes inheriting from Deprecated, Legacy, or Old base classes.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

FJsonArray LegacySubclasses;
int32 AuditedBlueprintClasses = 0;

for (int32 Index = 0; Index < AllClasses.Num(); ++Index)
{
	UClass Cls = AllClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FString ClassName = FString::Format("{}", Cls.GetName());
	if (!ClassName.EndsWith("_C") || ClassName.StartsWith("SKEL_") || ClassName.StartsWith("REINST_"))
	{
		continue;
	}

	AuditedBlueprintClasses += 1;
	UClass Cursor = Cls.GetSuperClass();
	FString MatchedLegacyAncestor;

	while (Cursor != nullptr)
	{
		FString SuperName = FString::Format("{}", Cursor.GetName());
		if (SuperName.Contains("Deprecated") || SuperName.Contains("Legacy") || SuperName.StartsWith("Old_") || SuperName.StartsWith("BP_Old"))
		{
			MatchedLegacyAncestor = SuperName;
			break;
		}
		Cursor = Cursor.GetSuperClass();
	}

	if (!MatchedLegacyAncestor.IsEmpty())
	{
		FJsonObject Entry;
		Entry.SetStringField("blueprintClassPath", Cls.GetPathName());
		Entry.SetStringField("legacyAncestor", MatchedLegacyAncestor);
		LegacySubclasses.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprintClasses", AuditedBlueprintClasses);
Report.SetNumberField("legacySubclassCount", LegacySubclasses.Num());
Report.SetArrayField("legacySubclasses", LegacySubclasses);

UE_LOGFMT(LogAngelscript, Log, "Audited {} loaded Blueprint classes and found {} inheriting from legacy/deprecated ancestors.", AuditedBlueprintClasses, LegacySubclasses.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
