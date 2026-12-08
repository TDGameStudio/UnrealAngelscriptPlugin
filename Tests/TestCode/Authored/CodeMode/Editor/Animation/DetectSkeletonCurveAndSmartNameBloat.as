/**
 * @version v1
 * @summary Detects skeleton curve metadata bloat and flags uncategorized or excessive animation curves.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * detect-skeleton-curve-and-smartname-bloat
 */
/**
 * @begin detect-skeleton-curve-and-smartname-bloat
 * @summary Queries USkeleton curve metadata tables to count morph target, material, and unflagged curves against per-skeleton budgets.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 MaxTotalCurves = 128;
int32 ScannedCount = 0;
FJsonArray BloatedSkeletons;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USkeleton Skeleton = Cast<USkeleton>(Assets[Index].GetAsset());
	if (Skeleton == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	TArray<FName> CurveNames;
	Skeleton.GetCurveMetaDataNames(CurveNames);

	int32 MorphCurveCount = 0;
	int32 MaterialCurveCount = 0;
	int32 UnflaggedCurveCount = 0;
	FJsonArray SampleUnflagged;

	for (int32 CurveIdx = 0; CurveIdx < CurveNames.Num(); ++CurveIdx)
	{
		FName CurveName = CurveNames[CurveIdx];
		FCurveMetaData MetaData = Skeleton.GetCurveMetaData(CurveName);
		bool bMorph = MetaData.Type.bMorphtarget;
		bool bMaterial = MetaData.Type.bMaterial;

		if (bMorph)
		{
			MorphCurveCount += 1;
		}
		if (bMaterial)
		{
			MaterialCurveCount += 1;
		}
		if (!bMorph && !bMaterial)
		{
			UnflaggedCurveCount += 1;
			if (SampleUnflagged.Num() < 10)
			{
				SampleUnflagged.AddString(FString::Format("{}", CurveName));
			}
		}
	}

	if (CurveNames.Num() > MaxTotalCurves || UnflaggedCurveCount > 32)
	{
		FJsonObject Entry;
		Entry.SetStringField("skeleton", Skeleton.GetPathName());
		Entry.SetNumberField("totalCurves", CurveNames.Num());
		Entry.SetNumberField("morphCurves", MorphCurveCount);
		Entry.SetNumberField("materialCurves", MaterialCurveCount);
		Entry.SetNumberField("unflaggedCurves", UnflaggedCurveCount);
		Entry.SetArrayField("sampleUnflagged", SampleUnflagged);
		BloatedSkeletons.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "Skeleton {} has {} total curves ({} unflagged).", Skeleton.GetName(), CurveNames.Num(), UnflaggedCurveCount);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSkeletons", ScannedCount);
Report.SetNumberField("maxTotalCurves", MaxTotalCurves);
Report.SetNumberField("bloatedCount", BloatedSkeletons.Num());
Report.SetArrayField("bloatedSkeletons", BloatedSkeletons);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} skeletons for curve bloat; flagged {} assets.", ScannedCount, BloatedSkeletons.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
