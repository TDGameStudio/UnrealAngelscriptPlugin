/**
 * @version v1
 * @summary Audits CoreRedirects ClassRedirects and StructRedirects entries against loaded UClass and UScriptStruct registries to flag stale targets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-core-redirects-stale-target-classes
 */
/**
 * @begin check-core-redirects-stale-target-classes
 * @summary Enumerates FCoreRedirects class and struct entries and verifies each NewName target resolves to a valid loaded reflection type.
 * @topic CodeMode
 */
TArray<FCoreRedirectEntry> Entries;
CoreRedirects::GetAllRedirectEntries(Entries);

TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);
TMap<FString, bool> KnownClassPaths;
for (int32 i = 0; i < AllClasses.Num(); ++i)
{
	if (AllClasses[i] != nullptr)
	{
		KnownClassPaths.Add(AllClasses[i].GetPathName(), true);
		KnownClassPaths.Add(AllClasses[i].GetName(), true);
	}
}

FJsonArray StaleRedirects;
int32 CheckedClassRedirects = 0;
int32 CheckedStructRedirects = 0;

for (int32 i = 0; i < Entries.Num(); ++i)
{
	FCoreRedirectEntry Entry = Entries[i];
	if (Entry.RedirectType == "Class")
	{
		CheckedClassRedirects += 1;
		if (!KnownClassPaths.Contains(Entry.NewName))
		{
			FJsonObject Item;
			Item.SetStringField("type", "Class");
			Item.SetStringField("oldName", Entry.OldName);
			Item.SetStringField("newName", Entry.NewName);
			Item.SetStringField("sourceIni", Entry.SourceIni);
			StaleRedirects.AddObject(Item);
		}
	}
	else if (Entry.RedirectType == "Struct")
	{
		CheckedStructRedirects += 1;
		if (!Reflection::StructExists(Entry.NewName))
		{
			FJsonObject Item;
			Item.SetStringField("type", "Struct");
			Item.SetStringField("oldName", Entry.OldName);
			Item.SetStringField("newName", Entry.NewName);
			Item.SetStringField("sourceIni", Entry.SourceIni);
			StaleRedirects.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetBoolField("passed", StaleRedirects.Num() == 0);
Report.SetNumberField("totalRedirectEntries", Entries.Num());
Report.SetNumberField("checkedClassRedirects", CheckedClassRedirects);
Report.SetNumberField("checkedStructRedirects", CheckedStructRedirects);
Report.SetNumberField("staleCount", StaleRedirects.Num());
Report.SetArrayField("staleRedirects", StaleRedirects);

UE_LOGFMT(LogAngelscript, Log, "Audited {} ClassRedirects and {} StructRedirects: {} stale targets.", CheckedClassRedirects, CheckedStructRedirects, StaleRedirects.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
