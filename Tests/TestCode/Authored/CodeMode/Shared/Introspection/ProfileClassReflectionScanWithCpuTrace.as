/**
 * @version v1
 * @summary Profiles a full UClass inheritance depth scan inside FCpuProfilerTraceScoped and reports depth histogram metrics.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Cap:DiagnosticsAndLogging
 *
 * profile-class-reflection-scan-with-cpu-trace
 */
/**
 * @begin profile-class-reflection-scan-with-cpu-trace
 * @summary Wraps UClass::GetAllClasses hierarchy depth calculation in a CPU profiler trace scope and summarizes deep inheritance chains.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
int32 MaxDepth = 0;
FString DeepestClassName = "";
TMap<int32, int32> DepthHistogram;

{
	FCpuProfilerTraceScoped ScopedTrace("CodeMode.ProfileClassReflectionScan");
	UClass::GetAllClasses(AllClasses);

	for (int32 Index = 0; Index < AllClasses.Num(); ++Index)
	{
		UClass Cls = AllClasses[Index];
		if (Cls == nullptr)
		{
			continue;
		}

		int32 Depth = 0;
		UClass Current = Cls.GetSuperClass();
		while (Current != nullptr && Depth < 64)
		{
			Depth += 1;
			Current = Current.GetSuperClass();
		}

		if (Depth > MaxDepth)
		{
			MaxDepth = Depth;
			DeepestClassName = Cls.GetName();
		}

		int32 Prior = 0;
		if (DepthHistogram.Contains(Depth))
		{
			Prior = DepthHistogram[Depth];
		}
		DepthHistogram.Add(Depth, Prior + 1);
	}
}

FJsonArray HistogramRows;
for (auto DepthVal, auto ClassCount : DepthHistogram)
{
	FJsonObject Row;
	Row.SetNumberField("depth", DepthVal);
	Row.SetNumberField("classCount", ClassCount);
	HistogramRows.AddObject(Row);
}

FJsonObject Report;
Report.SetNumberField("totalClasses", AllClasses.Num());
Report.SetNumberField("maxInheritanceDepth", MaxDepth);
Report.SetStringField("deepestClass", DeepestClassName);
Report.SetArrayField("depthHistogram", HistogramRows);

Log(f"Profiled {AllClasses.Num()} UClasses; max inheritance depth={MaxDepth} ({DeepestClassName}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
