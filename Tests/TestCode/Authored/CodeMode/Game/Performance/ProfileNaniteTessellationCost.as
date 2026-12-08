/**
 * @version v1
 * @summary Audit runtime Nanite tessellation and displacement dicing overhead against active console variable budgets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * profile-nanite-tessellation-cost
 */
/**
 * @begin profile-nanite-tessellation-cost
 * @summary Inspects Nanite tessellation CVars and live split-patch GPU counters to catch excessive micro-triangle dicing on displaced surfaces.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Nanite tessellation runtime audit.");
}

auto TessStats = NaniteDebug::GetTessellationStats(World);
bool bTessEnabled = Console::FindCVar("r.Nanite.Tessellation").GetInt() != 0;
float32 MaxPixelsPerEdge = Console::FindCVar("r.Nanite.MaxPixelsPerEdge").GetFloat();
int32 MaxSplitPatches = Console::FindCVar("r.Nanite.Tessellation.MaxPatches").GetInt();

float64 PatchBudgetPct = MaxSplitPatches > 0
	? (float64(TessStats.VisibleSplitPatches) / float64(MaxSplitPatches)) * 100.0
	: 0.0;

FJsonArray DisplacedMaterials;
for (int32 Idx = 0; Idx < TessStats.DisplacedMaterials.Num() && Idx < 20; ++Idx)
{
	auto Mat = TessStats.DisplacedMaterials[Idx];
	FJsonObject Obj;
	Obj.SetStringField("materialName", Mat.MaterialName);
	Obj.SetNumberField("splitPatches", Mat.SplitPatchCount);
	Obj.SetNumberField("dicedTriangles", Mat.DicedTriangleCount);
	Obj.SetNumberField("displacementMagnitudeCm", Mat.MaxDisplacementCm);
	DisplacedMaterials.AddObject(Obj);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetBoolField("tessellationEnabled", bTessEnabled);
Report.SetNumberField("maxPixelsPerEdge", MaxPixelsPerEdge);
Report.SetNumberField("visibleSplitPatches", TessStats.VisibleSplitPatches);
Report.SetNumberField("maxSplitPatchBudget", MaxSplitPatches);
Report.SetNumberField("patchBudgetUtilizationPct", PatchBudgetPct);
Report.SetNumberField("totalDicedTriangles", TessStats.TotalDicedTriangles);
Report.SetBoolField("dicingOverflowRisk", PatchBudgetPct > 80.0 || TessStats.SplitQueueOverflowCount > 0);
Report.SetArrayField("topDisplacedMaterials", DisplacedMaterials);

UE_LOGFMT(LogAngelscript, Log, "Nanite tessellation audit: enabled={}, splitPatches={} ({}%), dicedTris={}.", bTessEnabled, TessStats.VisibleSplitPatches, PatchBudgetPct, TessStats.TotalDicedTriangles);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
