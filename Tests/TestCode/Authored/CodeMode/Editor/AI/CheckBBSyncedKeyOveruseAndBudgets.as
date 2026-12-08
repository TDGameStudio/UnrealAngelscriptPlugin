/**
 * @version v1
 * @summary Audits FBlackboardEntry::bInstanceSynced usage across UBlackboardData assets to prevent unintended cross-AI state sharing and enforce per-asset budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BlackboardInspect
 *
 * check-bb-synced-key-overuse-and-budgets
 */
/**
 * @begin check-bb-synced-key-overuse-and-budgets
 * @summary Scans all UBlackboardData keys for bInstanceSynced flags, flagging assets exceeding the synced-key budget or syncing per-agent target keys.
 * @topic CodeMode
 */
int32 MaxSyncedKeysPerAsset = 2;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray FlaggedAssets;
int32 ScannedBlackboards = 0;
int32 TotalSyncedKeys = 0;
int32 SuspiciousTargetSyncCount = 0;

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
	FJsonArray SyncedKeyNames;
	bool bHasSuspiciousTargetSync = false;

	for (int32 KIdx = 0; KIdx < BB.Keys.Num(); ++KIdx)
	{
		if (!BB.Keys[KIdx].bInstanceSynced)
		{
			continue;
		}

		TotalSyncedKeys += 1;
		FString KeyStr = BB.Keys[KIdx].EntryName.ToString();
		SyncedKeyNames.AddString(KeyStr);

		if (KeyStr.Contains("Target") || KeyStr.Contains("Self") || KeyStr.Contains("MoveLocation"))
		{
			bHasSuspiciousTargetSync = true;
			SuspiciousTargetSyncCount += 1;
		}
	}

	if (SyncedKeyNames.Num() > MaxSyncedKeysPerAsset || bHasSuspiciousTargetSync)
	{
		FJsonObject Entry;
		Entry.SetStringField("blackboardPath", BB.GetPathName());
		Entry.SetNumberField("syncedKeyCount", SyncedKeyNames.Num());
		Entry.SetBoolField("exceedsBudget", SyncedKeyNames.Num() > MaxSyncedKeysPerAsset);
		Entry.SetBoolField("suspiciousPerAgentKeySynced", bHasSuspiciousTargetSync);
		Entry.SetArrayField("syncedKeys", SyncedKeyNames);
		FlaggedAssets.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBlackboards", ScannedBlackboards);
Report.SetNumberField("totalSyncedKeys", TotalSyncedKeys);
Report.SetNumberField("maxSyncedKeysPerAsset", MaxSyncedKeysPerAsset);
Report.SetNumberField("suspiciousTargetSyncCount", SuspiciousTargetSyncCount);
Report.SetArrayField("flaggedAssets", FlaggedAssets);

if (FlaggedAssets.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} Blackboard assets for instance-synced key overuse or suspicious per-agent synced keys ({} total synced keys).", FlaggedAssets.Num(), TotalSyncedKeys);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Blackboard assets comply with instance-synced key budgets ({} synced keys total).", ScannedBlackboards, TotalSyncedKeys);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
