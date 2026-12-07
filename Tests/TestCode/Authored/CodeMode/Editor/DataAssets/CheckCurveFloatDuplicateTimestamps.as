/**
 * @version v1
 * @summary Detects duplicate or near-duplicate timestamps in UCurveFloat FRichCurve key arrays that cause unstable cubic evaluation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:CurveAuthoring
 *
 * check-curve-float-duplicate-timestamps
 */
/**
 * @begin check-curve-float-duplicate-timestamps
 * @summary Compares adjacent sorted FRichCurveKey timestamps on UCurveFloat assets against a tight epsilon to flag stacked keys.
 * @topic CodeMode
 */
const float32 MinKeyTimeSeparation = 0.0001f;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game", Assets, true);

FJsonArray DuplicatePairs;
int32 ScannedCurves = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != n"CurveFloat")
	{
		continue;
	}

	UCurveFloat Curve = Cast<UCurveFloat>(Asset.GetAsset());
	if (Curve == nullptr)
	{
		continue;
	}

	ScannedCurves += 1;
	TArray<FRichCurveKey> Keys = Curve.FloatCurve.GetConstRefOfKeys();
	for (int32 KIdx = 1; KIdx < Keys.Num(); ++KIdx)
	{
		float32 DeltaTime = FMath::Abs(Keys[KIdx].Time - Keys[KIdx - 1].Time);
		if (DeltaTime <= MinKeyTimeSeparation)
		{
			FJsonObject Pair;
			Pair.SetStringField("curvePath", Curve.GetPathName());
			Pair.SetNumberField("firstKeyIndex", KIdx - 1);
			Pair.SetNumberField("secondKeyIndex", KIdx);
			Pair.SetNumberField("timestamp", Keys[KIdx].Time);
			Pair.SetNumberField("deltaTime", DeltaTime);
			Pair.SetNumberField("valueJump", FMath::Abs(Keys[KIdx].Value - Keys[KIdx - 1].Value));
			DuplicatePairs.AddObject(Pair);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedCurves", ScannedCurves);
Report.SetNumberField("minKeyTimeSeparation", MinKeyTimeSeparation);
Report.SetNumberField("duplicatePairCount", DuplicatePairs.Num());
Report.SetArrayField("duplicatePairs", DuplicatePairs);

if (DuplicatePairs.Num() > 0)
{
	Warning(f"Found {DuplicatePairs.Num()} duplicate or stacked timestamp key pairs across {ScannedCurves} UCurveFloat assets.");
}
else
{
	Log(f"No duplicate timestamps detected across {ScannedCurves} UCurveFloat assets.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
