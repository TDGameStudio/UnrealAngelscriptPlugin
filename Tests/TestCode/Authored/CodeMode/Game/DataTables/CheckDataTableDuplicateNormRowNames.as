/**
 * @version v1
 * @summary Audits UDataTable row names for whitespace padding, invalid characters, and normalized case-insensitive key collisions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:DataTables
 *
 * check-data-table-duplicate-norm-row-names
 */
/**
 * @begin check-data-table-duplicate-norm-row-names
 * @summary Scans all UDataTable row keys to detect trimmed-whitespace anomalies, spaces in identifiers, and case-folded collisions.
 * @topic CodeMode
 */
TArray<FAssetData> TableAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("DataTable")), TableAssets);

FJsonArray MalformedKeys;
FJsonArray NormalizedCollisions;
int32 ScannedTables = 0;
int32 ScannedRows = 0;

for (int32 i = 0; i < TableAssets.Num(); ++i)
{
	UDataTable Table = Cast<UDataTable>(TableAssets[i].GetAsset());
	if (Table == nullptr)
	{
		continue;
	}

	ScannedTables++;
	FString TablePath = Table.GetPathName();
	TArray<FName> RowNames = Table.GetRowNames();
	TMap<FString, FString> NormalizedToOriginal;

	for (int32 r = 0; r < RowNames.Num(); ++r)
	{
		ScannedRows++;
		FString RawKey = RowNames[r].ToString();
		FString TrimmedKey = RawKey.TrimStartAndEnd();
		FString Normalized = TrimmedKey.ToLower();

		bool bHasPadding = (RawKey != TrimmedKey);
		bool bHasSpace = TrimmedKey.Contains(" ");
		bool bIsNone = (Normalized == "none" || Normalized.IsEmpty());

		if (bHasPadding || bHasSpace || bIsNone)
		{
			FJsonObject Issue;
			Issue.SetStringField("table", TablePath);
			Issue.SetStringField("rowName", RawKey);
			Issue.SetBoolField("hasWhitespacePadding", bHasPadding);
			Issue.SetBoolField("containsSpace", bHasSpace);
			Issue.SetBoolField("isEmptyOrNone", bIsNone);
			MalformedKeys.AddObject(Issue);
		}

		if (NormalizedToOriginal.Contains(Normalized))
		{
			FJsonObject Collision;
			Collision.SetStringField("table", TablePath);
			Collision.SetStringField("normalizedKey", Normalized);
			Collision.SetStringField("firstRowName", NormalizedToOriginal[Normalized]);
			Collision.SetStringField("conflictingRowName", RawKey);
			NormalizedCollisions.AddObject(Collision);
		}
		else
		{
			NormalizedToOriginal.Add(Normalized, RawKey);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedTables", ScannedTables);
Report.SetNumberField("scannedRows", ScannedRows);
Report.SetNumberField("malformedKeyCount", MalformedKeys.Num());
Report.SetNumberField("collisionCount", NormalizedCollisions.Num());
Report.SetArrayField("malformedKeys", MalformedKeys);
Report.SetArrayField("normalizedCollisions", NormalizedCollisions);

if (MalformedKeys.Num() > 0 || NormalizedCollisions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "DataTable row key audit found {} malformed keys and {} normalized collisions across {} tables.", MalformedKeys.Num(), NormalizedCollisions.Num(), ScannedTables);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "DataTable row key audit passed cleanly across {} tables ({} rows).", ScannedTables, ScannedRows);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
