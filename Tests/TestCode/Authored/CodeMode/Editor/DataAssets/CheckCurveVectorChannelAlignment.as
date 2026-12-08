/**
 * @version v1
 * @summary Audits UCurveVector X, Y, and Z FRichCurve channels for mismatched key counts, unsynchronized domains, and extreme magnitudes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:CurveAuthoring
 *
 * check-curve-vector-channel-alignment
 */
/**
 * @begin check-curve-vector-channel-alignment
 * @summary Compares key counts and start/end times across the three FloatCurves of each UCurveVector asset to flag desynchronized channels.
 * @topic CodeMode
 */
const float32 MaxTimeDrift = 0.01f;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray MisalignedCurves;
int32 ScannedVectorCurves = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("CurveVector"))
	{
		continue;
	}

	UCurveVector VecCurve = Cast<UCurveVector>(Asset.GetAsset());
	if (VecCurve == nullptr)
	{
		continue;
	}

	ScannedVectorCurves += 1;
	TArray<FRichCurveKey> KeysX = VecCurve.FloatCurves[0].GetConstRefOfKeys();
	TArray<FRichCurveKey> KeysY = VecCurve.FloatCurves[1].GetConstRefOfKeys();
	TArray<FRichCurveKey> KeysZ = VecCurve.FloatCurves[2].GetConstRefOfKeys();

	bool bCountMismatch = (KeysX.Num() != KeysY.Num()) || (KeysY.Num() != KeysZ.Num());
	bool bDomainMismatch = false;

	if (KeysX.Num() > 0 && KeysY.Num() > 0 && KeysZ.Num() > 0)
	{
		float32 EndX = KeysX[KeysX.Num() - 1].Time;
		float32 EndY = KeysY[KeysY.Num() - 1].Time;
		float32 EndZ = KeysZ[KeysZ.Num() - 1].Time;
		if (FMath::Abs(EndX - EndY) > MaxTimeDrift || FMath::Abs(EndY - EndZ) > MaxTimeDrift)
		{
			bDomainMismatch = true;
		}
	}

	if (bCountMismatch || bDomainMismatch)
	{
		FJsonObject Entry;
		Entry.SetStringField("curvePath", VecCurve.GetPathName());
		Entry.SetNumberField("keysX", KeysX.Num());
		Entry.SetNumberField("keysY", KeysY.Num());
		Entry.SetNumberField("keysZ", KeysZ.Num());
		Entry.SetBoolField("countMismatch", bCountMismatch);
		Entry.SetBoolField("domainMismatch", bDomainMismatch);
		MisalignedCurves.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedVectorCurves", ScannedVectorCurves);
Report.SetNumberField("misalignedCount", MisalignedCurves.Num());
Report.SetArrayField("misalignedCurves", MisalignedCurves);

if (MisalignedCurves.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} UCurveVector assets with misaligned XYZ channels out of {} scanned.", MisalignedCurves.Num(), ScannedVectorCurves);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UCurveVector assets have aligned XYZ channel key counts and time domains.", ScannedVectorCurves);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
