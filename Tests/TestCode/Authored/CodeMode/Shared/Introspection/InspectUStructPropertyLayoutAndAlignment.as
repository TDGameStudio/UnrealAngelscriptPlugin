/**
 * @version v1
 * @summary Inspects reflected UStruct sizes, alignment requirements, and property counts to surface oversized gameplay structs and padding waste.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:ClangAutoBind
 *
 * inspect-ustruct-property-layout-and-alignment
 */
/**
 * @begin inspect-ustruct-property-layout-and-alignment
 * @summary Queries registered UStruct layout metadata via Reflection::GetAllScriptStructs to measure structure size, alignment, and padding ratios.
 * @topic CodeMode
 */
TArray<FReflectedStructLayout> StructLayouts;
Reflection::GetAllScriptStructLayouts(StructLayouts);

int32 OversizedCount = 0;
int32 HighPaddingCount = 0;
int32 MaxStructBytes = 0;
FString LargestStructName = "";
FJsonArray FlaggedStructs;

for (int32 Index = 0; Index < StructLayouts.Num(); ++Index)
{
	FReflectedStructLayout Layout = StructLayouts[Index];
	if (Layout.StructureSize > MaxStructBytes)
	{
		MaxStructBytes = Layout.StructureSize;
		LargestStructName = Layout.StructName;
	}

	int32 PaddingBytes = Layout.StructureSize - Layout.SummedPropertyBytes;
	bool bOversized = Layout.StructureSize >= 512;
	bool bHighPadding = Layout.StructureSize >= 64 && PaddingBytes > (Layout.StructureSize / 4);

	if (bOversized)
	{
		OversizedCount += 1;
	}
	if (bHighPadding)
	{
		HighPaddingCount += 1;
	}

	if ((bOversized || bHighPadding) && FlaggedStructs.Num() < 40)
	{
		FJsonObject Item;
		Item.SetStringField("structName", Layout.StructName);
		Item.SetNumberField("structureSize", Layout.StructureSize);
		Item.SetNumberField("minAlignment", Layout.MinAlignment);
		Item.SetNumberField("propertyCount", Layout.PropertyCount);
		Item.SetNumberField("paddingBytes", PaddingBytes);
		FlaggedStructs.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalStructsAudited", StructLayouts.Num());
Report.SetNumberField("oversizedStructCount", OversizedCount);
Report.SetNumberField("highPaddingStructCount", HighPaddingCount);
Report.SetNumberField("maxStructBytes", MaxStructBytes);
Report.SetStringField("largestStruct", LargestStructName);
Report.SetArrayField("flaggedStructs", FlaggedStructs);

UE_LOGFMT(LogAngelscript, Log, "Audited {} UStruct layouts (oversized={}, highPadding={}, largest={} at {} bytes).", StructLayouts.Num(), OversizedCount, HighPaddingCount, LargestStructName, MaxStructBytes);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
