/**
 * @version v1
 * @summary Audit Virtual Shadow Map directional clipmap level ranges, resolution bias, and per-clipmap physical page consumption.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-vsm-clipmap-range-and-lod-bias
 */
/**
 * @begin inspect-vsm-clipmap-range-and-lod-bias
 * @summary Inspects directional VSM clipmap CVar bounds and per-level page counts to detect oversized clipmap ranges wasting pool capacity.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for VSM directional clipmap audit.");
}

int32 FirstLevel = Console::FindCVar("r.Shadow.Virtual.Clipmap.FirstLevel").GetInt();
int32 LastLevel = Console::FindCVar("r.Shadow.Virtual.Clipmap.LastLevel").GetInt();
float32 ResLodBias = Console::FindCVar("r.Shadow.Virtual.ResolutionLodBiasDirectional").GetFloat();

auto ClipmapLevels = VSMDebug::GetDirectionalClipmapStats(World);
int32 TotalClipmapPages = 0;
int32 RenderedPagesThisFrame = 0;
FJsonArray LevelBreakdown;

for (int32 Idx = 0; Idx < ClipmapLevels.Num(); ++Idx)
{
	auto Lv = ClipmapLevels[Idx];
	TotalClipmapPages += Lv.AllocatedPages;
	RenderedPagesThisFrame += Lv.RenderedPagesThisFrame;

	FJsonObject Obj;
	Obj.SetNumberField("clipmapLevel", Lv.ClipmapLevel);
	Obj.SetNumberField("worldRadiusCm", Lv.WorldRadiusCm);
	Obj.SetNumberField("allocatedPages", Lv.AllocatedPages);
	Obj.SetNumberField("renderedPagesThisFrame", Lv.RenderedPagesThisFrame);
	Obj.SetNumberField("cachedPages", Lv.CachedPages);
	LevelBreakdown.AddObject(Obj);
}

bool bExcessiveSpan = (LastLevel - FirstLevel) > 16;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("clipmapFirstLevel", FirstLevel);
Report.SetNumberField("clipmapLastLevel", LastLevel);
Report.SetNumberField("resolutionLodBiasDirectional", ResLodBias);
Report.SetNumberField("totalClipmapPages", TotalClipmapPages);
Report.SetNumberField("renderedPagesThisFrame", RenderedPagesThisFrame);
Report.SetBoolField("excessiveClipmapSpan", bExcessiveSpan);
Report.SetArrayField("clipmapLevels", LevelBreakdown);

UE_LOGFMT(LogAngelscript, Log, "VSM directional clipmap audit: levels [{}..{}], {} allocated pages ({} rendered this frame).", FirstLevel, LastLevel, TotalClipmapPages, RenderedPagesThisFrame);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
