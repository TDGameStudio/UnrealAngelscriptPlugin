/**
 * @version v1
 * @summary Audit active SkeletalMesh morph target counts, live cloth simulation meshes, and vertex skinning hotspots at runtime.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 * @topic Cap:AnimAudioNiagara
 *
 * check-skel-mesh-morph-and-cloth-cost
 */
/**
 * @begin check-skel-mesh-morph-and-cloth-cost
 * @summary Inspects live skeletal skinning vertex counts, non-zero morph targets, and active Chaos cloth assets to surface GPU/CPU skinning spikes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for skeletal morph target and cloth audit.");
}

auto SkinStats = AnimBudgetDebug::GetSkeletalSkinningTelemetry(World);
int32 TotalSkinnedVertices = 0;
int32 TotalActiveMorphs = 0;
int32 ActiveClothComponents = 0;
FJsonArray HeavyHotspots;

for (int32 Idx = 0; Idx < SkinStats.Num(); ++Idx)
{
	auto Entry = SkinStats[Idx];
	TotalSkinnedVertices += Entry.SkinnedVertexCount;
	TotalActiveMorphs += Entry.ActiveMorphTargetCount;
	if (Entry.bClothSimulationActive)
	{
		ActiveClothComponents += 1;
	}

	bool bHeavySkinning = Entry.SkinnedVertexCount > 50000 || Entry.ActiveMorphTargetCount > 20 || (Entry.bClothSimulationActive && Entry.DistanceToCameraCm > 3000.0f);
	if (bHeavySkinning && HeavyHotspots.Num() < 25)
	{
		FJsonObject Item;
		Item.SetStringField("actorName", Entry.ActorName);
		Item.SetNumberField("skinnedVertexCount", Entry.SkinnedVertexCount);
		Item.SetNumberField("activeMorphTargetCount", Entry.ActiveMorphTargetCount);
		Item.SetBoolField("clothSimulationActive", Entry.bClothSimulationActive);
		Item.SetNumberField("clothVertexCount", Entry.ClothVertexCount);
		Item.SetNumberField("distanceToCameraCm", Entry.DistanceToCameraCm);
		HeavyHotspots.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("evaluatedSkeletalComponents", SkinStats.Num());
Report.SetNumberField("totalSkinnedVertices", TotalSkinnedVertices);
Report.SetNumberField("totalActiveMorphTargets", TotalActiveMorphs);
Report.SetNumberField("activeClothComponents", ActiveClothComponents);
Report.SetNumberField("hotspotCount", HeavyHotspots.Num());
Report.SetArrayField("skinningHotspots", HeavyHotspots);

UE_LOGFMT(LogAngelscript, Log, "Skeletal skinning audit: {} skinned verts, {} active morphs, {} active cloth meshes.", TotalSkinnedVertices, TotalActiveMorphs, ActiveClothComponents);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
