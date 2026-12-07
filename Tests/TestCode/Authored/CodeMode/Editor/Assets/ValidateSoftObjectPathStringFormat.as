/**
 * @version v1
 * @summary Validates syntax and formatting of SoftObjectPath and SoftClassPath metadata tags under /Game/Data/ to catch spaces, missing mount prefixes, or truncated object suffixes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * validate-soft-object-path-string-format
 */
/**
 * @begin validate-soft-object-path-string-format
 * @summary Inspects SoftObjectPaths tag strings across /Game/Data/ assets and flags paths containing whitespace, backslashes, or missing .ObjectName suffixes.
 * @topic CodeMode
 */
TArray<FAssetData> DataAssets;
IAssetRegistry::GetAssetsByPath(n"/Game/Data", DataAssets, true);

int32 PathsValidated = 0;
FJsonArray MalformedPaths;

for (int32 Index = 0; Index < DataAssets.Num(); ++Index)
{
	FAssetData Asset = DataAssets[Index];
	FString SoftPathsRaw;
	if (!IAssetRegistry::GetAssetTagValue(Asset, n"SoftObjectPaths", SoftPathsRaw) || SoftPathsRaw.IsEmpty())
	{
		continue;
	}

	TArray<FString> Entries;
	SoftPathsRaw.ParseIntoArray(Entries, ",", true);
	for (int32 EntryIdx = 0; EntryIdx < Entries.Num(); ++EntryIdx)
	{
		FString PathVal = Entries[EntryIdx].TrimStartAndEnd();
		if (PathVal.IsEmpty() || PathVal == "None")
		{
			continue;
		}

		PathsValidated += 1;
		FString Reason;
		if (!PathVal.StartsWith("/"))
		{
			Reason = "MissingLeadingSlashMount";
		}
		else if (PathVal.Contains(" ") || PathVal.Contains("\\"))
		{
			Reason = "ContainsWhitespaceOrBackslash";
		}
		else if (!PathVal.Contains("."))
		{
			Reason = "MissingObjectNameSuffix";
		}
		else if (PathVal.EndsWith("."))
		{
			Reason = "TrailingDotWithoutObjectName";
		}

		if (!Reason.IsEmpty())
		{
			FJsonObject Issue;
			Issue.SetStringField("sourcePackage", f"{Asset.PackageName}");
			Issue.SetStringField("malformedPath", PathVal);
			Issue.SetStringField("reason", Reason);
			MalformedPaths.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("dataAssetsScanned", DataAssets.Num());
Report.SetNumberField("softPathsValidated", PathsValidated);
Report.SetNumberField("malformedPathCount", MalformedPaths.Num());
Report.SetArrayField("malformedPaths", MalformedPaths);

if (MalformedPaths.Num() > 0)
{
	Warning(f"SoftObjectPath format validator found {MalformedPaths.Num()} malformed path entries.");
}
else
{
	Log(f"Validated {PathsValidated} SoftObjectPath tag entries with zero formatting errors.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
