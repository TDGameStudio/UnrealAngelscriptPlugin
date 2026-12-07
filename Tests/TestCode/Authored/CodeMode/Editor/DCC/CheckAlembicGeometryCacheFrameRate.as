/**
 * @version v1
 * @summary Audits Alembic UGeometryCache assets for non-standard frame rates, excessive playback durations, and misaligned start-frame offsets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-alembic-geometry-cache-frame-rate
 */
/**
 * @begin check-alembic-geometry-cache-frame-rate
 * @summary Inspects UGeometryCache assets under /Game/VFX/Alembic to enforce 24/30/60 fps frame rates and cap simulation duration under 15 seconds.
 * @topic CodeMode
 */
TArray<FAssetData> CacheAssets;
IAssetRegistry::GetAssetsByPath(n"/Game/VFX/Alembic", CacheAssets, true);

const float32 MaxDurationSeconds = 15.0f;
int32 CachesChecked = 0;
int32 BadFpsCount = 0;
int32 OverDurationCount = 0;
int32 NonZeroStartCount = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < CacheAssets.Num(); ++Index)
{
	FAssetData Asset = CacheAssets[Index];
	if (Asset.AssetClassPath.AssetName != n"GeometryCache")
	{
		continue;
	}

	UObject CacheObj = Asset.GetAsset();
	if (CacheObj == nullptr)
	{
		continue;
	}

	CachesChecked += 1;
	float32 Fps = 0.0f;
	int32 StartFrame = 0;
	int32 EndFrame = 0;
	float32 DurationSec = 0.0f;
	GeometryCacheAudit::GetTimingInfo(CacheObj, Fps, StartFrame, EndFrame, DurationSec);

	bool bStandardFps = FMath::Abs(Fps - 24.0f) < 0.05f
		|| FMath::Abs(Fps - 30.0f) < 0.05f
		|| FMath::Abs(Fps - 60.0f) < 0.05f;
	bool bOverDuration = DurationSec > MaxDurationSeconds;
	bool bBadStart = StartFrame != 0;

	if (!bStandardFps)
	{
		BadFpsCount += 1;
	}
	if (bOverDuration)
	{
		OverDurationCount += 1;
	}
	if (bBadStart)
	{
		NonZeroStartCount += 1;
	}

	if (!bStandardFps || bOverDuration || bBadStart)
	{
		FJsonObject Item;
		Item.SetStringField("packageName", f"{Asset.PackageName}");
		Item.SetNumberField("fps", Fps);
		Item.SetNumberField("startFrame", StartFrame);
		Item.SetNumberField("endFrame", EndFrame);
		Item.SetNumberField("durationSeconds", DurationSec);
		Item.SetBoolField("nonStandardFps", !bStandardFps);
		Violations.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("geometryCachesChecked", CachesChecked);
Report.SetNumberField("nonStandardFpsCount", BadFpsCount);
Report.SetNumberField("overDurationCount", OverDurationCount);
Report.SetNumberField("nonZeroStartCount", NonZeroStartCount);
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	Warning(f"Alembic timing audit flagged {Violations.Num()} GeometryCaches ({BadFpsCount} bad FPS, {OverDurationCount} over {MaxDurationSeconds}s).");
}
else
{
	Log(f"Alembic timing audit passed across {CachesChecked} GeometryCache assets.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
