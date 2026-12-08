/**
 * @version v1
 * @summary Audits every key in UCurveTable rows for NaN, infinite values, duplicate key times, and extreme rich-curve tangent spikes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:CurveTables
 *
 * check-curve-table-na-n-and-infinite-key-values
 */
/**
 * @begin check-curve-table-na-n-and-infinite-key-values
 * @summary Inspects FRealCurve and FRichCurve keys across all UCurveTable assets to flag non-finite coordinates, duplicate timestamps, and tangent spikes.
 * @topic CodeMode
 */
TArray<FAssetData> CurveAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("CurveTable")), CurveAssets);

FJsonArray NonFiniteKeys;
FJsonArray DuplicateTimeKeys;
FJsonArray ExtremeTangents;
int32 ScannedKeys = 0;
float32 MaxSafeTangent = 10000.0f;

for (int32 i = 0; i < CurveAssets.Num(); ++i)
{
	UCurveTable Table = Cast<UCurveTable>(CurveAssets[i].GetAsset());
	if (Table == nullptr)
	{
		continue;
	}

	FString TablePath = Table.GetPathName();
	TMap<FName, FRealCurve> RowMap = Table.GetRowMap();
	bool bIsRich = (Table.GetCurveTableMode() == ECurveTableMode::RichCurves);

	for (auto& __Pair : RowMap)
	{
		auto RowName = __Pair.Key;
		auto CurvePtr = __Pair.Value;
		if (CurvePtr == nullptr)
		{
			continue;
		}

		TArray<float32> KeyTimes;
		TArray<float32> KeyValues;
		TArray<float32> ArriveTangents;
		TArray<float32> LeaveTangents;
		CurveDebug::ExtractCurveKeys(CurvePtr, bIsRich, KeyTimes, KeyValues, ArriveTangents, LeaveTangents);

		for (int32 k = 0; k < KeyTimes.Num(); ++k)
		{
			ScannedKeys++;
			float32 T = KeyTimes[k];
			float32 V = KeyValues[k];

			if (!FMath::IsFinite(T) || !FMath::IsFinite(V))
			{
				FJsonObject BadKey;
				BadKey.SetStringField("curveTable", TablePath);
				BadKey.SetStringField("rowName", RowName.ToString());
				BadKey.SetNumberField("keyIndex", k);
				NonFiniteKeys.AddObject(BadKey);
				continue;
			}

			if (k > 0 && FMath::IsNearlyEqual(T, KeyTimes[k - 1], 0.0001f))
			{
				FJsonObject DupTime;
				DupTime.SetStringField("curveTable", TablePath);
				DupTime.SetStringField("rowName", RowName.ToString());
				DupTime.SetNumberField("time", T);
				DupTime.SetNumberField("keyIndex", k);
				DuplicateTimeKeys.AddObject(DupTime);
			}

			if (bIsRich && k < ArriveTangents.Num() && k < LeaveTangents.Num())
			{
				if (!FMath::IsFinite(ArriveTangents[k]) || !FMath::IsFinite(LeaveTangents[k]) || FMath::Abs(ArriveTangents[k]) > MaxSafeTangent || FMath::Abs(LeaveTangents[k]) > MaxSafeTangent)
				{
					FJsonObject Spike;
					Spike.SetStringField("curveTable", TablePath);
					Spike.SetStringField("rowName", RowName.ToString());
					Spike.SetNumberField("keyIndex", k);
					Spike.SetNumberField("time", T);
					ExtremeTangents.AddObject(Spike);
				}
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedCurveTables", CurveAssets.Num());
Report.SetNumberField("scannedKeys", ScannedKeys);
Report.SetNumberField("nonFiniteKeyCount", NonFiniteKeys.Num());
Report.SetNumberField("duplicateTimeCount", DuplicateTimeKeys.Num());
Report.SetNumberField("extremeTangentCount", ExtremeTangents.Num());
Report.SetArrayField("nonFiniteKeys", NonFiniteKeys);
Report.SetArrayField("duplicateTimeKeys", DuplicateTimeKeys);
Report.SetArrayField("extremeTangents", ExtremeTangents);

UE_LOGFMT(LogAngelscript, Log, "CurveTable key integrity: {} keys checked; {} NaN/Inf, {} duplicate times, {} tangent spikes.", ScannedKeys, NonFiniteKeys.Num(), DuplicateTimeKeys.Num(), ExtremeTangents.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
