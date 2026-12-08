/**
 * @version v1
 * @summary Detect live Texture2D assets locked at full resolution by ForceMipLevelsToBeResident or permanent residency flags.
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
 * detect-forced-mip-resident-texture-offenders
 */
/**
 * @begin detect-forced-mip-resident-texture-offenders
 * @summary Enumerates streamed textures via StreamingDebug to identify assets with active forced-mip locks pinning VRAM out of the pool.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for forced-mip texture offender detection.");
}

auto ForcedList = StreamingDebug::GetForcedResidentTextures();
float64 TotalLockedMB = 0.0;
int32 PermanentLockCount = 0;
int32 TimedLockCount = 0;
FJsonArray OffenderSamples;

for (int32 Idx = 0; Idx < ForcedList.Num(); ++Idx)
{
	auto Tex = ForcedList[Idx];
	TotalLockedMB += Tex.ResidentMemoryMB;

	if (Tex.bForceMiplevelsToBeResident)
	{
		PermanentLockCount += 1;
	}
	else if (Tex.RemainingForceSeconds > 0.0f)
	{
		TimedLockCount += 1;
	}

	if (OffenderSamples.Num() < 30)
	{
		FJsonObject Item;
		Item.SetStringField("texturePath", Tex.TexturePath);
		Item.SetStringField("textureGroup", Tex.TextureGroupName);
		Item.SetNumberField("residentMemoryMB", Tex.ResidentMemoryMB);
		Item.SetNumberField("residentMips", Tex.ResidentMips);
		Item.SetNumberField("wantedMips", Tex.WantedMips);
		Item.SetBoolField("permanentForceResident", Tex.bForceMiplevelsToBeResident);
		Item.SetNumberField("remainingForceSeconds", Tex.RemainingForceSeconds);
		OffenderSamples.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("forcedTextureCount", ForcedList.Num());
Report.SetNumberField("permanentLockCount", PermanentLockCount);
Report.SetNumberField("timedLockCount", TimedLockCount);
Report.SetNumberField("totalLockedMemoryMB", TotalLockedMB);
Report.SetArrayField("offenderSamples", OffenderSamples);

if (TotalLockedMB > 128.0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Forced-mip textures are pinning {} MB across {} textures ({} permanent).", TotalLockedMB, ForcedList.Num(), PermanentLockCount);
}
UE_LOGFMT(LogAngelscript, Log, "Forced-mip texture audit: {} textures locking {} MB VRAM.", ForcedList.Num(), TotalLockedMB);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
