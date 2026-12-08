/**
 * @version v1
 * @summary Paginates UClass::GetAllClasses into bounded 100-class slices across turns using a CodeMode Session cursor and clears state at the end.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SessionScratchpad
 *
 * paginate-all-classes-scan-with-session-cursor
 */
/**
 * @begin paginate-all-classes-scan-with-session-cursor
 * @summary Reads class_scan_cursor from CodeMode Session, emits one page of UClass entries, advances the cursor, and calls SessionClear when done.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

FString CursorKey = "class_scan_cursor";
int32 PageSize = 100;
int32 StartIndex = 0;

if (CodeMode::SessionHas(CursorKey))
{
	FJsonObject CursorObj;
	CursorObj.LoadFromString("{\"v\":" + CodeMode::SessionGet(CursorKey) + "}");
	StartIndex = int32(CursorObj.GetNumberField("v"));
}

if (StartIndex < 0 || StartIndex >= AllClasses.Num())
{
	StartIndex = 0;
}

int32 EndIndex = StartIndex + PageSize;
if (EndIndex > AllClasses.Num())
{
	EndIndex = AllClasses.Num();
}

FJsonArray PageItems;
for (int32 Index = StartIndex; Index < EndIndex; ++Index)
{
	UClass Cls = AllClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FJsonObject Entry;
	Entry.SetNumberField("index", Index);
	Entry.SetStringField("name", Cls.GetName().ToString());
	Entry.SetStringField("path", Cls.GetPathName());
	PageItems.AddObject(Entry);
}

bool bReachedEnd = EndIndex >= AllClasses.Num();
if (bReachedEnd)
{
	CodeMode::SessionClear();
}
else
{
	CodeMode::SessionSet(CursorKey, FString::Format("{}", EndIndex));
}

FJsonObject Report;
Report.SetNumberField("totalClasses", AllClasses.Num());
Report.SetNumberField("pageStart", StartIndex);
Report.SetNumberField("pageEnd", EndIndex);
Report.SetNumberField("pageCount", PageItems.Num());
Report.SetBoolField("reachedEnd", bReachedEnd);
Report.SetArrayField("items", PageItems);

UE_LOGFMT(LogAngelscript, Log, "Class scan page [{}..{}) of {} (reachedEnd={}).", StartIndex, EndIndex, AllClasses.Num(), bReachedEnd);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
