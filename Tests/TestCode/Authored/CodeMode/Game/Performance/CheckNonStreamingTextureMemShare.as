/**
 * @version v1
 * @summary Audit the share of the texture streaming pool consumed by non-streaming textures and list the largest non-streaming offenders.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-non-streaming-texture-mem-share
 */
/**
 * @begin check-non-streaming-texture-mem-share
 * @summary Reads non-streaming memory totals and per-texture states from StreamingDebug to identify NeverStream textures starving the pool.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for non-streaming texture memory share audit.");
}

auto PoolStats = StreamingDebug::GetTextureStreamingStats();
auto TextureStates = StreamingDebug::GetStreamingTextureStates();

float64 NonStreamingSharePct = PoolStats.PoolSizeMB > 0.01 ? (PoolStats.NonStreamingMemoryMB / PoolStats.PoolSizeMB) * 100.0 : 0.0;
int32 NeverStreamLargeCount = 0;
FJsonArray LargeNonStreamingTextures;

for (int32 Idx = 0; Idx < TextureStates.Num(); ++Idx)
{
	auto Tex = TextureStates[Idx];
	if (Tex.bNeverStream && Tex.ResidentSizeMB >= 4.0)
	{
		NeverStreamLargeCount += 1;
		if (LargeNonStreamingTextures.Num() < 40)
		{
			FJsonObject Item;
			Item.SetStringField("texturePath", Tex.AssetPath);
			Item.SetNumberField("residentSizeMB", Tex.ResidentSizeMB);
			Item.SetNumberField("sizeX", Tex.SizeX);
			Item.SetNumberField("sizeY", Tex.SizeY);
			Item.SetStringField("lodGroup", Tex.LODGroupName);
			LargeNonStreamingTextures.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("poolSizeMB", PoolStats.PoolSizeMB);
Report.SetNumberField("nonStreamingMemoryMB", PoolStats.NonStreamingMemoryMB);
Report.SetNumberField("nonStreamingSharePct", NonStreamingSharePct);
Report.SetNumberField("largeNeverStreamCount", NeverStreamLargeCount);
Report.SetBoolField("excessiveNonStreamingShare", NonStreamingSharePct > 35.0);
Report.SetArrayField("largeNonStreamingTextures", LargeNonStreamingTextures);

UE_LOGFMT(LogAngelscript, Log, "Non-streaming texture share: {} MB ({}% of pool), {} NeverStream textures >= 4 MB.", PoolStats.NonStreamingMemoryMB, NonStreamingSharePct, NeverStreamLargeCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
