/**
 * @version v1
 * @summary Hunt leaked UUserWidget instances in GUObjectArray that are detached from the viewport yet remain alive in memory.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * hunt-leaked-user-widgets-in-gu-object-array
 */
/**
 * @begin hunt-leaked-user-widgets-in-gu-object-array
 * @summary Scans GUObjectArray for live UUserWidget objects not in any viewport, groups them by widget class, and reports suspected UI leaks.
 * @topic CodeMode
 */
int32 ArrayNum = GUObjectArray::GetObjectArrayNum();
TMap<FString, int32> DetachedByClass;
FJsonArray DetachedSamples;
int32 TotalWidgets = 0;
int32 InViewportCount = 0;
int32 DetachedWidgetCount = 0;

for (int32 Idx = 0; Idx < ArrayNum; ++Idx)
{
	UObject Obj = GUObjectArray::IndexToObject(Idx);
	if (Obj == nullptr || GUObjectArray::IsUnreachable(Idx))
	{
		continue;
	}

	UUserWidget Widget = Cast<UUserWidget>(Obj);
	if (Widget == nullptr || Widget.HasAnyFlags(EObjectFlags::RF_ClassDefaultObject))
	{
		continue;
	}

	TotalWidgets += 1;
	if (Widget.IsInViewport())
	{
		InViewportCount += 1;
		continue;
	}

	DetachedWidgetCount += 1;
	FString ClassName = Widget.GetClass().GetName();
	if (DetachedByClass.Contains(ClassName))
	{
		DetachedByClass[ClassName] = DetachedByClass[ClassName] + 1;
	}
	else
	{
		DetachedByClass.Add(ClassName, 1);
	}

	if (DetachedSamples.Num() < 30)
	{
		FJsonObject Sample;
		Sample.SetStringField("name", Widget.GetName());
		Sample.SetStringField("class", ClassName);
		Sample.SetBoolField("isRooted", Widget.GetIsRooted());
		Sample.SetStringField("outer", Widget.GetOuter() != nullptr ? Widget.GetOuter().GetPathName() : "None");
		DetachedSamples.AddObject(Sample);
	}
}

FJsonArray ClassSummary;
for (auto& __Pair : DetachedByClass)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	FJsonObject Row;
	Row.SetStringField("widgetClass", Key);
	Row.SetNumberField("detachedCount", Value);
	ClassSummary.AddObject(Row);
}

FJsonObject Report;
Report.SetNumberField("totalLiveWidgets", TotalWidgets);
Report.SetNumberField("inViewportWidgets", InViewportCount);
Report.SetNumberField("detachedWidgets", DetachedWidgetCount);
Report.SetArrayField("detachedByClass", ClassSummary);
Report.SetArrayField("samples", DetachedSamples);

if (DetachedWidgetCount > 20)
{
	UE_LOGFMT(LogAngelscript, Warning, "Widget leak hunt found {} detached UUserWidgets out of {} live widgets.", DetachedWidgetCount, TotalWidgets);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Widget leak hunt: {} in-viewport, {} detached across {} live UUserWidgets.", InViewportCount, DetachedWidgetCount, TotalWidgets);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
