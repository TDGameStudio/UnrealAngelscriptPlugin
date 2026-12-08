/**
 * @version v1
 * @summary Hunt leaked UTextureRenderTarget2D and cube render targets in GUObjectArray and total their GPU surface memory footprint.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * hunt-leaked-render-targets-and-canvas
 */
/**
 * @begin hunt-leaked-render-targets-and-canvas
 * @summary Enumerates all live UTextureRenderTarget2D objects in GUObjectArray, estimates uncompressed surface bytes, and flags transient leaks.
 * @topic CodeMode
 */
int32 ArrayNum = GUObjectArray::GetObjectArrayNum();
int32 TotalRT2D = 0;
int32 TransientRT2D = 0;
int32 RootedRT2D = 0;
int64 TotalEstimatedBytes = 0;
FJsonArray RenderTargets;

for (int32 Idx = 0; Idx < ArrayNum; ++Idx)
{
	UObject Obj = GUObjectArray::IndexToObject(Idx);
	if (Obj == nullptr || GUObjectArray::IsUnreachable(Idx))
	{
		continue;
	}

	UTextureRenderTarget2D RT = Cast<UTextureRenderTarget2D>(Obj);
	if (RT == nullptr || RT.HasAnyFlags(EObjectFlags::RF_ClassDefaultObject))
	{
		continue;
	}

	TotalRT2D += 1;
	bool bIsTransient = RT.IsTransient();
	bool bIsRooted = RT.GetIsRooted();
	if (bIsTransient)
	{
		TransientRT2D += 1;
	}
	if (bIsRooted)
	{
		RootedRT2D += 1;
	}

	int64 SurfaceBytes = int64(RT.SizeX) * int64(RT.SizeY) * 8;
	TotalEstimatedBytes += SurfaceBytes;

	if (RenderTargets.Num() < 40)
	{
		FJsonObject Row;
		Row.SetStringField("name", RT.GetName());
		Row.SetStringField("path", RT.GetPathName());
		Row.SetNumberField("sizeX", RT.SizeX);
		Row.SetNumberField("sizeY", RT.SizeY);
		Row.SetNumberField("estimatedBytes", float(SurfaceBytes));
		Row.SetBoolField("isTransient", bIsTransient);
		Row.SetBoolField("isRooted", bIsRooted);
		RenderTargets.AddObject(Row);
	}
}

float TotalMB = float(TotalEstimatedBytes) / (1024.0f * 1024.0f);

FJsonObject Report;
Report.SetNumberField("totalLiveRT2D", TotalRT2D);
Report.SetNumberField("transientRT2D", TransientRT2D);
Report.SetNumberField("rootedRT2D", RootedRT2D);
Report.SetNumberField("totalEstimatedMB", TotalMB);
Report.SetArrayField("renderTargets", RenderTargets);

UE_LOGFMT(LogAngelscript, Log, "RenderTarget leak hunt: {} live RT2D surfaces ({} transient, {} rooted), est. {} MB.", TotalRT2D, TransientRT2D, RootedRT2D, TotalMB);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
