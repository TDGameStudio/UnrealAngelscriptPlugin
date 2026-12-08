/**
 * @version v1
 * @summary Audit loaded UPrimaryDataAsset instances to flag large resident assets inadvertently hard-referenced by always-loaded roots.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-soft-object-hard-ref-promotion
 */
/**
 * @begin check-soft-object-hard-ref-promotion
 * @summary Uses FObjectMemoryAnalyzer and GCDebug::FindReferenceChains on live UPrimaryDataAssets to spot accidental hard-reference memory bloat.
 * @topic CodeMode
 */
int32 ArrayNum = GUObjectArray::GetObjectArrayNum();
int32 TotalDataAssets = 0;
int32 HeavyHardPinnedCount = 0;
FJsonArray HeavyAssets;
int64 ThresholdBytes = 2 * 1024 * 1024;

for (int32 Idx = 0; Idx < ArrayNum; ++Idx)
{
	UObject Obj = GUObjectArray::IndexToObject(Idx);
	if (Obj == nullptr || GUObjectArray::IsUnreachable(Idx))
	{
		continue;
	}

	UPrimaryDataAsset DataAsset = Cast<UPrimaryDataAsset>(Obj);
	if (DataAsset == nullptr || DataAsset.HasAnyFlags(EObjectFlags::RF_ClassDefaultObject))
	{
		continue;
	}

	TotalDataAssets += 1;
	int64 InclusiveBytes = MemoryDebug::CalcInclusiveObjectMemoryBytes(DataAsset);
	if (InclusiveBytes >= ThresholdBytes)
	{
		TArray<FString> Chains;
		GCDebug::FindReferenceChains(DataAsset, EReferenceChainSearchMode::Shortest, Chains);

		bool bPinnedByCDOOrGameInstance = false;
		FString TopChain;
		for (int32 c = 0; c < Chains.Num(); ++c)
		{
			if (Chains[c].Contains("Default__") || Chains[c].Contains("GameInstance"))
			{
				bPinnedByCDOOrGameInstance = true;
				TopChain = Chains[c];
				break;
			}
		}

		if (bPinnedByCDOOrGameInstance)
		{
			HeavyHardPinnedCount += 1;
			if (HeavyAssets.Num() < 25)
			{
				FJsonObject Row;
				Row.SetStringField("assetPath", DataAsset.GetPathName());
				Row.SetStringField("className", DataAsset.GetClass().GetName());
				Row.SetNumberField("inclusiveMB", float(InclusiveBytes) / (1024.0f * 1024.0f));
				Row.SetStringField("rootChain", TopChain);
				HeavyAssets.AddObject(Row);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalPrimaryDataAssets", TotalDataAssets);
Report.SetNumberField("heavyHardPinnedCount", HeavyHardPinnedCount);
Report.SetNumberField("thresholdMB", 2.0f);
Report.SetArrayField("heavyHardPinnedAssets", HeavyAssets);

UE_LOGFMT(LogAngelscript, Log, "Hard-ref promotion audit: {} heavy UPrimaryDataAssets (>=2MB) pinned by CDO or GameInstance out of {}.", HeavyHardPinnedCount, TotalDataAssets);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
