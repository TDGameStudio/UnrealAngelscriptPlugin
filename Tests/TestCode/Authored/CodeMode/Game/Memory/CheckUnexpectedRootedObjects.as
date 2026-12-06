/**
 * @version v1
 * @summary Scan GUObjectArray for unexpected RootSet objects outside core engine classes to expose accidental AddToRoot() memory leaks.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-unexpected-rooted-objects
 */
/**
 * @begin check-unexpected-rooted-objects
 * @summary Enumerates all RootSet objects in GUObjectArray, filters out expected UClass/UPackage/UEngine roots, and flags suspect gameplay roots.
 * @topic CodeMode
 */
int32 ArrayNum = GUObjectArray::GetObjectArrayNum();
TSet<FString> AllowedRootClasses;
AllowedRootClasses.Add("Package");
AllowedRootClasses.Add("Class");
AllowedRootClasses.Add("ScriptStruct");
AllowedRootClasses.Add("Enum");
AllowedRootClasses.Add("Function");
AllowedRootClasses.Add("GameEngine");
AllowedRootClasses.Add("EditorEngine");
AllowedRootClasses.Add("GameInstance");

int32 TotalRooted = 0;
int32 SuspectRooted = 0;
TMap<FString, int32> SuspectByClass;
FJsonArray SuspectSamples;

for (int32 Idx = 0; Idx < ArrayNum; ++Idx)
{
	UObject Obj = GUObjectArray::IndexToObject(Idx);
	if (Obj == nullptr || !GUObjectArray::IsRootSet(Idx))
	{
		continue;
	}

	TotalRooted += 1;
	if (Obj.HasAnyFlags(EObjectFlags::RF_ClassDefaultObject))
	{
		continue;
	}

	FString ClassName = Obj.GetClass().GetName();
	if (AllowedRootClasses.Contains(ClassName))
	{
		continue;
	}

	SuspectRooted += 1;
	if (SuspectByClass.Contains(ClassName))
	{
		SuspectByClass[ClassName] = SuspectByClass[ClassName] + 1;
	}
	else
	{
		SuspectByClass.Add(ClassName, 1);
	}

	if (SuspectSamples.Num() < 35)
	{
		FJsonObject Sample;
		Sample.SetStringField("name", Obj.GetName());
		Sample.SetStringField("class", ClassName);
		Sample.SetStringField("path", Obj.GetPathName());
		Sample.SetBoolField("isTransient", Obj.IsTransient());
		SuspectSamples.AddObject(Sample);
	}
}

FJsonArray ClassBreakdown;
for (auto Key, auto Value : SuspectByClass)
{
	FJsonObject Row;
	Row.SetStringField("className", Key);
	Row.SetNumberField("suspectRootedCount", Value);
	ClassBreakdown.AddObject(Row);
}

FJsonObject Report;
Report.SetNumberField("totalRootSetObjects", TotalRooted);
Report.SetNumberField("suspectRootedObjects", SuspectRooted);
Report.SetArrayField("suspectByClass", ClassBreakdown);
Report.SetArrayField("samples", SuspectSamples);

if (SuspectRooted > 0)
{
	Warning(f"AddToRoot audit flagged {SuspectRooted} non-core RootSet objects out of {TotalRooted} total RootSet entries.");
}
else
{
	Log(f"AddToRoot audit clean: all {TotalRooted} RootSet objects match allowed core engine classes.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
