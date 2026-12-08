/**
 * @version v1
 * @summary Validates UBlackboardKeyType_Enum entries across UBlackboardData assets for null EnumType pointers or stale EnumName drift.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BlackboardInspect
 *
 * check-bb-enum-key-type-validity-and-drift
 */
/**
 * @begin check-bb-enum-key-type-validity-and-drift
 * @summary Checks every UBlackboardKeyType_Enum entry in /Game Blackboards for unresolved EnumType, bIsEnumNameValid == false, or mismatched EnumName strings.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray BrokenEnums;
int32 ScannedBlackboards = 0;
int32 EnumKeysChecked = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("BlackboardData"))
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
		UBlackboardKeyType_Enum EnumKey = Cast<UBlackboardKeyType_Enum>(BB.Keys[KIdx].KeyType);
		if (EnumKey == nullptr)
		{
			continue;
		}

		EnumKeysChecked += 1;
		bool bNullEnum = EnumKey.EnumType == nullptr;
		bool bInvalidFlag = !EnumKey.bIsEnumNameValid;
		FString ResolvedName = EnumKey.EnumType != nullptr ? EnumKey.EnumType.GetName() : "";
		bool bNameDrift = !bNullEnum && !EnumKey.EnumName.IsEmpty() && (EnumKey.EnumName != ResolvedName);

		if (bNullEnum || bInvalidFlag || bNameDrift)
		{
			FJsonObject Item;
			Item.SetStringField("blackboardPath", BB.GetPathName());
			Item.SetStringField("keyName", BB.Keys[KIdx].EntryName.ToString());
			Item.SetStringField("storedEnumName", EnumKey.EnumName);
			Item.SetStringField("resolvedEnumName", ResolvedName);
			Item.SetBoolField("nullEnumType", bNullEnum);
			Item.SetBoolField("invalidEnumFlag", bInvalidFlag);
			Item.SetBoolField("enumNameDrift", bNameDrift);
			BrokenEnums.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBlackboards", ScannedBlackboards);
Report.SetNumberField("enumKeysChecked", EnumKeysChecked);
Report.SetNumberField("brokenEnumKeyCount", BrokenEnums.Num());
Report.SetArrayField("brokenEnumKeys", BrokenEnums);

if (BrokenEnums.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} invalid or drifted Enum Blackboard keys out of {} inspected.", BrokenEnums.Num(), EnumKeysChecked);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Enum Blackboard keys across {} assets resolve cleanly.", EnumKeysChecked, ScannedBlackboards);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
