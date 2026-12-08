/**
 * @version v1
 * @summary Audits UBlackboardData assets for excessive Vector and Rotator key proliferation and estimates per-instance Blackboard memory footprint.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BlackboardInspect
 *
 * check-bb-vector-and-rotator-key-usage-hygiene
 */
/**
 * @begin check-bb-vector-and-rotator-key-usage-hygiene
 * @summary Counts Vector, Rotator, and total spatial keys per UBlackboardData asset and flags assets exceeding spatial-key or estimated per-AI memory budgets.
 * @topic CodeMode
 */
int32 MaxSpatialKeysPerAsset = 10;
int32 MaxEstimatedBytesPerInstance = 512;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray HeavyBlackboards;
int32 ScannedBlackboards = 0;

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
	int32 VectorKeys = 0;
	int32 RotatorKeys = 0;
	int32 EstimatedBytes = 0;

	for (int32 KIdx = 0; KIdx < BB.Keys.Num(); ++KIdx)
	{
		UBlackboardKeyType KeyType = BB.Keys[KIdx].KeyType;
		if (KeyType == nullptr)
		{
			continue;
		}

		if (Cast<UBlackboardKeyType_Vector>(KeyType) != nullptr)
		{
			VectorKeys += 1;
			EstimatedBytes += 24;
		}
		else if (Cast<UBlackboardKeyType_Rotator>(KeyType) != nullptr)
		{
			RotatorKeys += 1;
			EstimatedBytes += 24;
		}
		else
		{
			EstimatedBytes += BlackboardAudit::EstimateKeyValueBytes(KeyType);
		}
	}

	int32 SpatialKeys = VectorKeys + RotatorKeys;
	if (SpatialKeys > MaxSpatialKeysPerAsset || EstimatedBytes > MaxEstimatedBytesPerInstance)
	{
		FJsonObject Item;
		Item.SetStringField("blackboardPath", BB.GetPathName());
		Item.SetNumberField("totalKeys", BB.Keys.Num());
		Item.SetNumberField("vectorKeyCount", VectorKeys);
		Item.SetNumberField("rotatorKeyCount", RotatorKeys);
		Item.SetNumberField("estimatedBytesPerInstance", EstimatedBytes);
		HeavyBlackboards.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBlackboards", ScannedBlackboards);
Report.SetNumberField("maxSpatialKeysPerAsset", MaxSpatialKeysPerAsset);
Report.SetNumberField("maxEstimatedBytesPerInstance", MaxEstimatedBytesPerInstance);
Report.SetNumberField("heavyBlackboardCount", HeavyBlackboards.Num());
Report.SetArrayField("heavyBlackboards", HeavyBlackboards);

if (HeavyBlackboards.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} Blackboard assets exceeding spatial-key or memory-footprint budgets.", HeavyBlackboards.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Blackboard assets stay within spatial-key and per-instance memory budgets.", ScannedBlackboards);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
