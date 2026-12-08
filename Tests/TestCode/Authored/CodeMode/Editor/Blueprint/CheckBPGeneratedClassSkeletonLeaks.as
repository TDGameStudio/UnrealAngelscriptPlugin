/**
 * @version v1
 * @summary Detects lingering SKEL_ and REINST_ Blueprint generated classes in memory after compilation or hot reload.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-bp-generated-class-skeleton-leaks
 */
/**
 * @begin check-bp-generated-class-skeleton-leaks
 * @summary Scans UClass::GetAllClasses for transient REINST_ and SKEL_ classes and reports package-level leak hotspots.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

int32 SkelCount = 0;
int32 ReinstCount = 0;
FJsonArray ReinstEntries;
TMap<FString, int32> ReinstByOuter;

for (int32 Index = 0; Index < AllClasses.Num(); ++Index)
{
	UClass Cls = AllClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FString ClassName = Cls.GetName().ToString();
	if (ClassName.StartsWith("SKEL_"))
	{
		SkelCount += 1;
	}
	else if (ClassName.StartsWith("REINST_"))
	{
		ReinstCount += 1;
		UObject OuterObj = Cls.GetOuter();
		FString OuterName = "None";
		if (OuterObj != nullptr)
		{
			OuterName = OuterObj.GetPathName();
		}

		int32 Count = 0;
		ReinstByOuter.Find(OuterName, Count);
		ReinstByOuter.Add(OuterName, Count + 1);

		FJsonObject Entry;
		Entry.SetStringField("className", ClassName);
		Entry.SetStringField("outerPath", OuterName);
		Entry.SetBoolField("isTransient", Cls.IsTransient());
		Entry.SetBoolField("isRooted", Cls.GetIsRooted());
		ReinstEntries.AddObject(Entry);
	}
}

FJsonObject OuterBreakdown;
TArray<FString> ReinstByOuter_Keys;
ReinstByOuter.GetKeys(ReinstByOuter_Keys);
for (int32 ReinstByOuter_Idx = 0; ReinstByOuter_Idx < ReinstByOuter_Keys.Num(); ++ReinstByOuter_Idx)
{
	FString MapKey = ReinstByOuter_Keys[ReinstByOuter_Idx];
	int32 MapValue = 0;
	ReinstByOuter.Find(MapKey, MapValue);
	OuterBreakdown.SetNumberField(MapKey, MapValue);
}

FJsonObject Report;
Report.SetNumberField("totalLoadedClasses", AllClasses.Num());
Report.SetNumberField("skelClassCount", SkelCount);
Report.SetNumberField("reinstClassCount", ReinstCount);
Report.SetObjectField("reinstByOuterPackage", OuterBreakdown);
Report.SetArrayField("reinstClasses", ReinstEntries);

if (ReinstCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} lingering REINST_ classes and {} SKEL_ classes in memory.", ReinstCount, SkelCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No REINST_ class leaks found ({} active SKEL_ classes across {} loaded classes).", SkelCount, AllClasses.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
