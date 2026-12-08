/**
 * @version v1
 * @summary Audits landscape spline mesh components for missing draw distance culling, expensive shadow casting, and unoptimized collision.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-landscape-spline-mesh-shadow-lod
 */
/**
 * @begin check-landscape-spline-mesh-shadow-lod
 * @summary Inspects ULandscapeSplineSegment rendering flags including LDMaxDrawDistance, CastShadow, and bCastFarShadow against open-world road budgets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape spline mesh rendering audit.");
}

const float32 MaxRecommendedDrawDistanceCm = 60000.0f;

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

int32 SplineMeshCompsChecked = 0;
FJsonArray RenderViolations;

for (int32 ProxyIdx = 0; ProxyIdx < Proxies.Num(); ++ProxyIdx)
{
	ALandscapeProxy Proxy = Proxies[ProxyIdx];
	if (Proxy == nullptr)
	{
		continue;
	}

	TArray<USplineMeshComponent> SplineMeshComps;
	Proxy.GetComponentsByClass(SplineMeshComps);

	for (int32 CompIdx = 0; CompIdx < SplineMeshComps.Num(); ++CompIdx)
	{
		USplineMeshComponent Comp = SplineMeshComps[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		SplineMeshCompsChecked += 1;
		bool bNoDrawDistance = Comp.LDMaxDrawDistance <= 0.0f || Comp.LDMaxDrawDistance > MaxRecommendedDrawDistanceCm;
		bool bWastedShadow = Comp.CastShadow && Comp.bCastFarShadow;
		bool bOverlapEnabled = Comp.GetGenerateOverlapEvents();

		if (bNoDrawDistance || bWastedShadow || bOverlapEnabled)
		{
			FJsonObject Issue;
			Issue.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
			Issue.SetStringField("componentName", Comp.GetName());
			Issue.SetNumberField("ldMaxDrawDistance", Comp.LDMaxDrawDistance);
			Issue.SetBoolField("castShadow", Comp.CastShadow);
			Issue.SetBoolField("castFarShadow", Comp.bCastFarShadow);
			Issue.SetBoolField("generateOverlapEvents", bOverlapEnabled);
			RenderViolations.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("splineMeshComponentsChecked", SplineMeshCompsChecked);
Report.SetNumberField("renderViolationCount", RenderViolations.Num());
Report.SetArrayField("renderViolations", RenderViolations);

if (RenderViolations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} landscape spline mesh components with uncapped draw distance, far shadows, or overlap events.", RenderViolations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} landscape spline mesh components with compliant rendering settings.", SplineMeshCompsChecked);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
