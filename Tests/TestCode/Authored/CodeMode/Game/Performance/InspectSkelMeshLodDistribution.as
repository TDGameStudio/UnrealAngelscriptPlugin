/**
 * @version v1
 * @summary Audit live SkeletalMesh LOD distribution, active bone counts, and ForcedLodModel overrides across spawned characters.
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
 * inspect-skel-mesh-lod-distribution
 */
/**
 * @begin inspect-skel-mesh-lod-distribution
 * @summary Queries predicted LOD levels and active skinning bone counts to flag distant characters stuck at LOD0 or forced LOD overrides.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for SkeletalMesh LOD distribution audit.");
}

auto LodEntries = AnimBudgetDebug::GetSkeletalMeshLodTelemetry(World);
TMap<int32, int32> LodHistogram;
int32 ForcedLodCount = 0;
int32 DistantLod0Count = 0;
int32 TotalActiveBones = 0;
FJsonArray DistantLod0Samples;

for (int32 Idx = 0; Idx < LodEntries.Num(); ++Idx)
{
	auto Entry = LodEntries[Idx];
	TotalActiveBones += Entry.ActiveBoneCount;

	int32 Prev = LodHistogram.Contains(Entry.CurrentLod) ? LodHistogram[Entry.CurrentLod] : 0;
	LodHistogram.Add(Entry.CurrentLod, Prev + 1);

	if (Entry.ForcedLodModel > 0)
	{
		ForcedLodCount += 1;
	}

	if (Entry.CurrentLod == 0 && Entry.DistanceToCameraCm > 2500.0f)
	{
		DistantLod0Count += 1;
		if (DistantLod0Samples.Num() < 25)
		{
			FJsonObject Item;
			Item.SetStringField("actorName", Entry.ActorName);
			Item.SetStringField("meshPath", Entry.SkeletalMeshPath);
			Item.SetNumberField("distanceToCameraCm", Entry.DistanceToCameraCm);
			Item.SetNumberField("activeBoneCount", Entry.ActiveBoneCount);
			Item.SetNumberField("totalLodCount", Entry.TotalLodCount);
			Item.SetNumberField("forcedLodModel", Entry.ForcedLodModel);
			DistantLod0Samples.AddObject(Item);
		}
	}
}

FJsonObject HistogramJson;
for (auto& __Pair : LodHistogram)
{
	auto LodLevel = __Pair.Key;
	auto Count = __Pair.Value;
	HistogramJson.SetNumberField(FString::Format("LOD{}", LodLevel), Count);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("skeletalComponentCount", LodEntries.Num());
Report.SetNumberField("totalActiveBonesEvaluated", TotalActiveBones);
Report.SetNumberField("forcedLodOverrideCount", ForcedLodCount);
Report.SetNumberField("distantLod0Offenders", DistantLod0Count);
Report.SetObjectField("lodDistribution", HistogramJson);
Report.SetArrayField("distantLod0Samples", DistantLod0Samples);

UE_LOGFMT(LogAngelscript, Log, "SkeletalMesh LOD audit: {} components ({} active bones), {} stuck at LOD0 > 25m.", LodEntries.Num(), TotalActiveBones, DistantLod0Count);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
