/**
 * @version v1
 * @summary Audits registered UEnum metadata for bitflag consistency, entry counts, and missing display names via reflection bridge APIs.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:ClangAutoBind
 *
 * check-u-enum-bitflag-display-name-coverage
 */
/**
 * @begin check-u-enum-bitflag-display-name-coverage
 * @summary Enumerates reflected UEnum descriptors to verify bitflag power-of-two values and flag enums missing editor display names.
 * @topic CodeMode
 */
TArray<FReflectedEnumInfo> AllEnums;
Reflection::GetAllReflectedEnums(AllEnums);

int32 BitflagEnumCount = 0;
int32 MissingDisplayNameEnums = 0;
int32 EmptyEnumCount = 0;
FJsonArray FlaggedEnums;

for (int32 Index = 0; Index < AllEnums.Num(); ++Index)
{
	FReflectedEnumInfo Info = AllEnums[Index];
	if (Info.bIsBitflags)
	{
		BitflagEnumCount += 1;
	}
	if (Info.NumEntries == 0)
	{
		EmptyEnumCount += 1;
	}
	if (Info.MissingDisplayNameCount > 0)
	{
		MissingDisplayNameEnums += 1;
	}

	bool bFlagged = Info.NumEntries == 0 || Info.InvalidBitflagValueCount > 0 || Info.MissingDisplayNameCount > 0;
	if (bFlagged && FlaggedEnums.Num() < 40)
	{
		FJsonObject Item;
		Item.SetStringField("enumName", Info.EnumName);
		Item.SetStringField("packageName", Info.PackageName);
		Item.SetNumberField("numEntries", Info.NumEntries);
		Item.SetBoolField("isBitflags", Info.bIsBitflags);
		Item.SetNumberField("invalidBitflags", Info.InvalidBitflagValueCount);
		Item.SetNumberField("missingDisplayNames", Info.MissingDisplayNameCount);
		FlaggedEnums.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalEnumsAudited", AllEnums.Num());
Report.SetNumberField("bitflagEnumCount", BitflagEnumCount);
Report.SetNumberField("emptyEnumCount", EmptyEnumCount);
Report.SetNumberField("missingDisplayNameEnums", MissingDisplayNameEnums);
Report.SetArrayField("flaggedEnums", FlaggedEnums);

UE_LOGFMT(LogAngelscript, Log, "Audited {} UEnums ({} bitflags, {} empty, {} missing display names).", AllEnums.Num(), BitflagEnumCount, EmptyEnumCount, MissingDisplayNameEnums);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
