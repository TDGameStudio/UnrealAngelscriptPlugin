/**
 * @version v1
 * @summary Validate serialized USaveGame payload byte size against platform cloud-save budgets and break down largest serialized sections.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * validate-save-payload-size-budget
 */
/**
 * @begin validate-save-payload-size-budget
 * @summary Measures uncompressed and compressed USaveGame byte sizes via SaveGameDebug and flags any payload exceeding the 4 MB platform cloud-save budget.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for save-game payload size budget check.");
}

const int32 MaxBudgetBytes = 4194304;
int32 UncompressedBytes = 0;
int32 CompressedBytes = 0;
TArray<FName> SectionNames;
TArray<int32> SectionBytes;
SaveGameDebug::MeasureCurrentSavePayloadBreakdown(World, UncompressedBytes, CompressedBytes, SectionNames, SectionBytes);

FJsonArray Sections;
for (int32 Idx = 0; Idx < SectionNames.Num(); ++Idx)
{
	FJsonObject Item;
	Item.SetStringField("section", SectionNames[Idx].ToString());
	Item.SetNumberField("bytes", SectionBytes[Idx]);
	Sections.AddObject(Item);
}

bool bOverBudget = CompressedBytes > MaxBudgetBytes;
double UtilizationPct = (double(CompressedBytes) / double(MaxBudgetBytes)) * 100.0;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("uncompressedBytes", UncompressedBytes);
Report.SetNumberField("compressedBytes", CompressedBytes);
Report.SetNumberField("budgetBytes", MaxBudgetBytes);
Report.SetNumberField("budgetUtilizationPercent", UtilizationPct);
Report.SetBoolField("overBudget", bOverBudget);
Report.SetBoolField("passed", !bOverBudget);
Report.SetArrayField("sectionBreakdown", Sections);

UE_LOGFMT(LogAngelscript, Log, "SaveGame size audit measured {} compressed bytes ({}% of 4 MB budget).", CompressedBytes, UtilizationPct);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
