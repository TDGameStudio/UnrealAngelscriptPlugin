/**
 * @version v1
 * @summary Detects cross-table StringTable key collisions with divergent source strings and flags entries missing localization context metadata.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:StringTables
 *
 * check-string-table-cross-table-key-collisions
 */
/**
 * @begin check-string-table-cross-table-key-collisions
 * @summary Compares keys across registered StringTables to spot conflicting definitions for identical keys and audits Context metadata coverage.
 * @topic CodeMode
 */
TArray<FName> TableIds;
StringTableDebug::GetRegisteredTableIds(TableIds);

TMap<FString, FString> KeyToFirstTable;
TMap<FString, FString> KeyToFirstValue;
FJsonArray DivergentKeyCollisions;
int32 MissingContextMetadataCount = 0;
int32 TotalChecked = 0;

for (int32 i = 0; i < TableIds.Num(); ++i)
{
	FName TableId = TableIds[i];
	FString TableStr = TableId.ToString();
	TArray<FString> Keys;
	TArray<FString> Values;
	StringTableDebug::DumpTableEntries(TableId, Keys, Values);

	for (int32 e = 0; e < Keys.Num(); ++e)
	{
		TotalChecked++;
		FString Key = Keys[e];
		FString Val = Values[e];

		FString ContextMeta = StringTableDebug::GetEntryMetaData(TableId, Key, FName("Context"));
		if (ContextMeta.TrimStartAndEnd().IsEmpty())
		{
			MissingContextMetadataCount++;
		}

		if (KeyToFirstTable.Contains(Key))
		{
			if (KeyToFirstValue[Key] != Val)
			{
				FJsonObject Collision;
				Collision.SetStringField("key", Key);
				Collision.SetStringField("firstTable", KeyToFirstTable[Key]);
				Collision.SetStringField("firstText", KeyToFirstValue[Key]);
				Collision.SetStringField("secondTable", TableStr);
				Collision.SetStringField("secondText", Val);
				DivergentKeyCollisions.AddObject(Collision);
			}
		}
		else
		{
			KeyToFirstTable.Add(Key, TableStr);
			KeyToFirstValue.Add(Key, Val);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("tableCount", TableIds.Num());
Report.SetNumberField("totalEntriesChecked", TotalChecked);
Report.SetNumberField("divergentKeyCollisionCount", DivergentKeyCollisions.Num());
Report.SetNumberField("missingContextMetadataCount", MissingContextMetadataCount);
Report.SetArrayField("divergentKeyCollisions", DivergentKeyCollisions);

UE_LOGFMT(LogAngelscript, Log, "StringTable key parity audit: {} divergent cross-table key collisions and {} entries lacking Context metadata.", DivergentKeyCollisions.Num(), MissingContextMetadataCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
