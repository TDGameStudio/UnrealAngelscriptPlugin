/**
 * @version v1
 * @summary Identifies duplicate source strings across UStringTable entries that inflate localization translation costs.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:StringTables
 *
 * check-string-table-dup-source-text-consol
 */
/**
 * @begin check-string-table-dup-source-text-consol
 * @summary Aggregates identical non-trivial source strings across registered StringTables and reports consolidation candidates.
 * @topic CodeMode
 */
TArray<FName> TableIds;
StringTableDebug::GetRegisteredTableIds(TableIds);

TMap<FString, int32> SourceTextCounts;
TMap<FString, FString> FirstOccurrenceRef;
FJsonArray DuplicateGroups;
int32 TotalStrings = 0;
int32 MinLengthToTrack = 12;

for (int32 i = 0; i < TableIds.Num(); ++i)
{
	FName TableId = TableIds[i];
	TArray<FString> Keys;
	TArray<FString> Values;
	StringTableDebug::DumpTableEntries(TableId, Keys, Values);

	for (int32 e = 0; e < Keys.Num(); ++e)
	{
		TotalStrings++;
		FString Trimmed = Values[e].TrimStartAndEnd();
		if (Trimmed.Len() < MinLengthToTrack)
		{
			continue;
		}

		FString RefLabel = FString::Format("{}::{}", TableId.ToString(), Keys[e]);
		if (SourceTextCounts.Contains(Trimmed))
		{
			SourceTextCounts[Trimmed] = SourceTextCounts[Trimmed] + 1;
		}
		else
		{
			SourceTextCounts.Add(Trimmed, 1);
			FirstOccurrenceRef.Add(Trimmed, RefLabel);
		}
	}
}

int32 RedundantCopyCount = 0;
for (auto& __Pair : SourceTextCounts)
{
	auto SourceText = __Pair.Key;
	auto OccurrenceCount = __Pair.Value;
	if (OccurrenceCount > 1)
	{
		RedundantCopyCount += (OccurrenceCount - 1);
		FJsonObject Group;
		Group.SetNumberField("occurrences", OccurrenceCount);
		Group.SetStringField("firstRef", FirstOccurrenceRef[SourceText]);
		Group.SetStringField("sourceText", SourceText.Left(96));
		DuplicateGroups.AddObject(Group);
	}
}

FJsonObject Report;
Report.SetNumberField("totalStrings", TotalStrings);
Report.SetNumberField("duplicateGroupCount", DuplicateGroups.Num());
Report.SetNumberField("redundantCopyCount", RedundantCopyCount);
Report.SetArrayField("duplicateGroups", DuplicateGroups);

UE_LOGFMT(LogAngelscript, Log, "StringTable deduplication audit: {} duplicate source texts ({} redundant entries) across {} total strings.", DuplicateGroups.Num(), RedundantCopyCount, TotalStrings);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
