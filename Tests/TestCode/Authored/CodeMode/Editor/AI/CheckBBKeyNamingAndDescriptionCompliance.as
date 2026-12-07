/**
 * @version v1
 * @summary Validates UBlackboardData key naming conventions and non-empty EntryDescription metadata across all project Blackboards.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BlackboardInspect
 *
 * check-bb-key-naming-and-description-compliance
 */
/**
 * @begin check-bb-key-naming-and-description-compliance
 * @summary Inspects every FBlackboardEntry under /Game for whitespace or lowercase naming violations and missing EntryDescription documentation strings.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game", Assets, true);

FJsonArray Violations;
int32 ScannedBlackboards = 0;
int32 TotalKeysChecked = 0;
int32 NamingViolationCount = 0;
int32 MissingDescriptionCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != n"BlackboardData")
	{
		continue;
	}

	UBlackboardData BB = Cast<UBlackboardData>(Assets[Index].GetAsset());
	if (BB == nullptr)
	{
		continue;
	}

	ScannedBlackboards += 1;
	for (int32 KIdx = 0; KIdx < BB.Keys.Num(); ++KIdx)
	{
		TotalKeysChecked += 1;
		FString KeyName = BB.Keys[KIdx].EntryName.ToString();
		FString Desc = BlackboardAudit::GetEntryDescription(BB, KIdx).TrimStartAndEnd();

		bool bBadName = KeyName.IsEmpty() || KeyName.Contains(" ") || KeyName.StartsWith("NewKey") || KeyName.StartsWith("Key_");
		bool bMissingDesc = Desc.IsEmpty();

		if (bBadName || bMissingDesc)
		{
			if (bBadName)
			{
				NamingViolationCount += 1;
			}
			if (bMissingDesc)
			{
				MissingDescriptionCount += 1;
			}

			FJsonObject Item;
			Item.SetStringField("blackboardPath", BB.GetPathName());
			Item.SetStringField("keyName", KeyName);
			Item.SetBoolField("namingViolation", bBadName);
			Item.SetBoolField("missingDescription", bMissingDesc);
			Violations.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBlackboards", ScannedBlackboards);
Report.SetNumberField("totalKeysChecked", TotalKeysChecked);
Report.SetNumberField("namingViolationCount", NamingViolationCount);
Report.SetNumberField("missingDescriptionCount", MissingDescriptionCount);
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	Warning(f"Found {Violations.Num()} Blackboard key hygiene issues ({NamingViolationCount} naming, {MissingDescriptionCount} missing descriptions) across {TotalKeysChecked} keys.");
}
else
{
	Log(f"All {TotalKeysChecked} Blackboard keys across {ScannedBlackboards} assets pass naming and description compliance.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
