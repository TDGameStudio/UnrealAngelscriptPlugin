/**
 * @version v1
 * @summary Identify streaming textures currently showing blurry mips where ResidentMips lags behind WantedMips in IStreamingManager.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-texture-wanted-mips-deficit
 */
/**
 * @begin check-texture-wanted-mips-deficit
 * @summary Iterates streaming texture states to count resident-versus-wanted mip deficits and report the worst blurry textures.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for texture streaming wanted-mip deficit audit.");
}

auto TextureStates = StreamingDebug::GetStreamingTextureStates();
int32 DeficientCount = 0;
int32 SevereDeficitCount = 0;
int32 MaxMipDeficit = 0;
FJsonArray BlurryTextures;

for (int32 Idx = 0; Idx < TextureStates.Num(); ++Idx)
{
	auto Tex = TextureStates[Idx];
	int32 Deficit = Tex.WantedMips - Tex.ResidentMips;
	if (Deficit > 0)
	{
		DeficientCount += 1;
		if (Deficit > MaxMipDeficit)
		{
			MaxMipDeficit = Deficit;
		}
		if (Deficit >= 2)
		{
			SevereDeficitCount += 1;
			if (BlurryTextures.Num() < 40)
			{
				FJsonObject Item;
				Item.SetStringField("texturePath", Tex.AssetPath);
				Item.SetNumberField("residentMips", Tex.ResidentMips);
				Item.SetNumberField("wantedMips", Tex.WantedMips);
				Item.SetNumberField("mipDeficit", Deficit);
				Item.SetNumberField("residentSizeMB", Tex.ResidentSizeMB);
				BlurryTextures.AddObject(Item);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedTextureCount", TextureStates.Num());
Report.SetNumberField("deficientTextureCount", DeficientCount);
Report.SetNumberField("severeMipDeficitCount", SevereDeficitCount);
Report.SetNumberField("maxMipDeficit", MaxMipDeficit);
Report.SetArrayField("severeBlurryTextures", BlurryTextures);

UE_LOGFMT(LogAngelscript, Log, "Texture mip deficit audit: {} deficient ({} missing >= 2 mips, max deficit={}).", DeficientCount, SevereDeficitCount, MaxMipDeficit);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
