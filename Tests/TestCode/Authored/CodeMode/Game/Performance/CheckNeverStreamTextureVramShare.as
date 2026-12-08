/**
 * @version v1
 * @summary Audit loaded NeverStream and non-streaming textures consuming disproportionate runtime VRAM outside mip streaming.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 * @topic Cap:TexturePixelInspect
 *
 * check-never-stream-texture-vram-share
 */
/**
 * @begin check-never-stream-texture-vram-share
 * @summary Scans live non-streaming UTexture resources and categorizes their VRAM footprint by texture group and resolution tier.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for NeverStream texture VRAM audit.");
}

auto NonStreamList = StreamingDebug::GetNonStreamingTextures();
float64 TotalNonStreamMB = 0.0;
int32 HighResNonStreamCount = 0;
TMap<FString, float64> GroupMemoryMB;
FJsonArray LargeSamples;

for (int32 Idx = 0; Idx < NonStreamList.Num(); ++Idx)
{
	auto Tex = NonStreamList[Idx];
	TotalNonStreamMB += Tex.MemoryMB;

	float64 PrevMB = GroupMemoryMB.Contains(Tex.TextureGroupName) ? GroupMemoryMB[Tex.TextureGroupName] : 0.0;
	GroupMemoryMB.Add(Tex.TextureGroupName, PrevMB + Tex.MemoryMB);

	if (Tex.SizeX >= 2048 || Tex.SizeY >= 2048)
	{
		HighResNonStreamCount += 1;
		if (LargeSamples.Num() < 25)
		{
			FJsonObject Item;
			Item.SetStringField("texturePath", Tex.TexturePath);
			Item.SetStringField("textureGroup", Tex.TextureGroupName);
			Item.SetNumberField("sizeX", Tex.SizeX);
			Item.SetNumberField("sizeY", Tex.SizeY);
			Item.SetNumberField("memoryMB", Tex.MemoryMB);
			Item.SetBoolField("isNeverStreamFlag", Tex.bNeverStream);
			LargeSamples.AddObject(Item);
		}
	}
}

FJsonObject GroupBreakdown;
for (auto& __Pair : GroupMemoryMB)
{
	auto GroupName = __Pair.Key;
	auto MemMB = __Pair.Value;
	GroupBreakdown.SetNumberField(GroupName, MemMB);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("nonStreamingTextureCount", NonStreamList.Num());
Report.SetNumberField("totalNonStreamingMB", TotalNonStreamMB);
Report.SetNumberField("highRes2kOrLargerCount", HighResNonStreamCount);
Report.SetObjectField("memoryByTextureGroupMB", GroupBreakdown);
Report.SetArrayField("largeNonStreamingSamples", LargeSamples);

UE_LOGFMT(LogAngelscript, Log, "Non-streaming texture audit: {} textures totaling {} MB ({} at >=2K).", NonStreamList.Num(), TotalNonStreamMB, HighResNonStreamCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
