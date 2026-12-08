/**
 * @version v1
 * @summary Resumes a paginated UClass reflection audit using a stored cursor in CodeMode::SessionGet and advances the page offset.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SessionScratchpad
 *
 * resume-paginated-scan-from-session-cursor
 */
/**
 * @begin resume-paginated-scan-from-session-cursor
 * @summary Reads the last processed class index from SessionGet, inspects the next fixed-size slice, and persists the updated cursor.
 * @topic CodeMode
 */
int32 StartCursor = 0;
if (CodeMode::SessionHas("audit_cursor"))
{
	FString RawCursor = CodeMode::SessionGet("audit_cursor");
	FJsonObject CursorObj;
	CursorObj.LoadFromString("{\"v\":" + RawCursor + "}");
	StartCursor = int32(CursorObj.GetNumberField("v"));
	if (StartCursor < 0)
	{
		StartCursor = 0;
	}
}

TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

int32 PageSize = 50;
int32 EndCursor = StartCursor + PageSize;
if (EndCursor > AllClasses.Num())
{
	EndCursor = AllClasses.Num();
}

FJsonArray PageItems;
for (int32 Index = StartCursor; Index < EndCursor; ++Index)
{
	UClass Cls = AllClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FJsonObject Entry;
	Entry.SetNumberField("index", Index);
	Entry.SetStringField("name", Cls.GetName().ToString());
	Entry.SetBoolField("isRooted", Cls.GetIsRooted());
	PageItems.AddObject(Entry);
}

bool bHasMore = EndCursor < AllClasses.Num();
CodeMode::SessionSet("audit_cursor", FString::Format("{}", EndCursor));
CodeMode::SessionSet("audit_has_more", bHasMore ? "true" : "false");

FJsonObject Report;
Report.SetNumberField("startCursor", StartCursor);
Report.SetNumberField("endCursor", EndCursor);
Report.SetNumberField("totalClasses", AllClasses.Num());
Report.SetBoolField("hasMore", bHasMore);
Report.SetArrayField("pageItems", PageItems);

UE_LOGFMT(LogAngelscript, Log, "Processed UClass audit page [{}..{}) of {} total classes.", StartCursor, EndCursor, AllClasses.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
