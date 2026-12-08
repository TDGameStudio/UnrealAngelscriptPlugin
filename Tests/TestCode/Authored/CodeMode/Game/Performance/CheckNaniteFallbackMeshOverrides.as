/**
 * @version v1
 * @summary Audit runtime StaticMeshComponents forced onto Nanite fallback proxies due to unsupported materials or runtime overrides.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-nanite-fallback-mesh-overrides
 */
/**
 * @begin check-nanite-fallback-mesh-overrides
 * @summary Scans live UStaticMeshComponent instances to detect Nanite-authored meshes currently rendering via fallback proxy geometry.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Nanite fallback runtime audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 NaniteEligibleCount = 0;
int32 ForcedFallbackCount = 0;
TMap<FString, int32> ReasonCounts;
FJsonArray FallbackSamples;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<UStaticMeshComponent> MeshComps;
	Actor.GetComponentsByClass(MeshComps);
	for (int32 CompIdx = 0; CompIdx < MeshComps.Num(); ++CompIdx)
	{
		UStaticMeshComponent MeshComp = MeshComps[CompIdx];
		if (MeshComp == nullptr || !MeshComp.IsVisible())
		{
			continue;
		}

		auto Eval = NaniteDebug::InspectComponentNaniteState(MeshComp);
		if (!Eval.bAssetHasNaniteData)
		{
			continue;
		}

		NaniteEligibleCount += 1;
		if (Eval.bRenderingFallbackProxy)
		{
			ForcedFallbackCount += 1;
			int32 PrevCount = ReasonCounts.Contains(Eval.FallbackReason) ? ReasonCounts[Eval.FallbackReason] : 0;
			ReasonCounts.Add(Eval.FallbackReason, PrevCount + 1);

			if (FallbackSamples.Num() < 30)
			{
				FJsonObject Sample;
				Sample.SetStringField("actor", Actor.GetActorNameOrLabel());
				Sample.SetStringField("component", MeshComp.GetName());
				Sample.SetStringField("mesh", Eval.MeshAssetPath);
				Sample.SetStringField("fallbackReason", Eval.FallbackReason);
				Sample.SetNumberField("fallbackTriangleCount", Eval.FallbackTriangles);
				FallbackSamples.AddObject(Sample);
			}
		}
	}
}

FJsonObject ReasonsJson;
for (auto& __Pair : ReasonCounts)
{
	auto Reason = __Pair.Key;
	auto Count = __Pair.Value;
	ReasonsJson.SetNumberField(Reason, Count);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("naniteEligibleComponents", NaniteEligibleCount);
Report.SetNumberField("forcedFallbackComponents", ForcedFallbackCount);
Report.SetObjectField("fallbackReasonBreakdown", ReasonsJson);
Report.SetArrayField("fallbackSamples", FallbackSamples);

UE_LOGFMT(LogAngelscript, Log, "Nanite fallback audit: {}/{} Nanite components are rendering fallback proxies.", ForcedFallbackCount, NaniteEligibleCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
