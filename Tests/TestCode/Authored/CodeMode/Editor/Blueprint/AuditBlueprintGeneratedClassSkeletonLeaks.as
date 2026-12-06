/**
 * @version v1
 * @summary Detects lingering SKEL_ and REINST_ Blueprint generated classes in memory after compilation or hot reload.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:BPGraph
 *
 * audit-blueprint-generated-class-skeleton-leaks
 */
/**
 * @begin audit-blueprint-generated-class-skeleton-leaks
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

	FString ClassName = Cls.GetName();
	if (ClassName.StartsWith("SKEL_"))
	{
		SkelCount += 1;
	}
	else if (ClassName.StartsWith("REINST_"))
	{
		ReinstCount += 1;
		UObject OuterObj = Cls.GetOuter();
		FString OuterName = OuterObj != nullptr ? OuterObj.GetPathName() : "None";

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
for (auto MapKey, auto MapValue : ReinstByOuter)
{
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
	Warning(f"Detected {ReinstCount} lingering REINST_ classes and {SkelCount} SKEL_ classes in memory.");
}
else
{
	Log(f"No REINST_ class leaks found ({SkelCount} active SKEL_ classes across {AllClasses.Num()} loaded classes).");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
