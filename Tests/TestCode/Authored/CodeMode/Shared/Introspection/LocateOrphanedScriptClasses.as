/**
 * @version v1
 * @summary Locates AngelScript-backed UClasses whose backing source file path is empty or missing on disk after hot reloads.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EngineIntrospection
 *
 * locate-orphaned-script-classes
 */
/**
 * @begin locate-orphaned-script-classes
 * @summary Checks every class with a non-empty AngelScript module name to ensure its recorded source file path exists on disk.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

int32 ScriptClassTotal = 0;
int32 EmptyPathCount = 0;
int32 MissingOnDiskCount = 0;
FJsonArray Orphans;

for (int32 Index = 0; Index < AllClasses.Num(); ++Index)
{
	UClass Cls = AllClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FString ModuleName = AngelscriptReflection::GetScriptModuleName(Cls);
	if (ModuleName.IsEmpty())
	{
		continue;
	}

	ScriptClassTotal += 1;
	FString SourcePath = AngelscriptReflection::GetClassSourceFilePath(Cls);
	FString Reason = "";

	if (SourcePath.IsEmpty())
	{
		EmptyPathCount += 1;
		Reason = "EmptySourcePath";
	}
	else if (!FPaths::FileExists(SourcePath))
	{
		MissingOnDiskCount += 1;
		Reason = "SourceFileMissingOnDisk";
	}

	if (!Reason.IsEmpty())
	{
		FJsonObject Item;
		Item.SetStringField("className", Cls.GetName());
		Item.SetStringField("moduleName", ModuleName);
		Item.SetStringField("sourcePath", SourcePath);
		Item.SetStringField("reason", Reason);
		Orphans.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "Orphaned script class {} ({}): {}.", Cls.GetName(), ModuleName, Reason);
	}
}

FJsonObject Report;
Report.SetNumberField("scriptClassesScanned", ScriptClassTotal);
Report.SetNumberField("emptyPathCount", EmptyPathCount);
Report.SetNumberField("missingOnDiskCount", MissingOnDiskCount);
Report.SetArrayField("orphanedClasses", Orphans);

UE_LOGFMT(LogAngelscript, Log, "Checked {} script classes and detected {} orphaned entries.", ScriptClassTotal, Orphans.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
