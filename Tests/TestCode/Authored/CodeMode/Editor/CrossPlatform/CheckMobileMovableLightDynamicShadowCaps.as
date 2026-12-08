/**
 * @version v1
 * @summary Audits movable local lights, dynamic shadow casters, and overlapping light volumes in the current level against Mobile Forward Shading hardware limits.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-mobile-movable-light-dynamic-shadow-caps
 */
/**
 * @begin check-mobile-movable-light-dynamic-shadow-caps
 * @summary Scans all ULocalLightComponent instances in the level to flag movable shadow-casting lights and spatial clusters exceeding 4 overlapping movable lights.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for mobile movable light audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

const int32 MaxMobileShadowCasters = 2;
const int32 MaxOverlappingMovableLights = 4;

TArray<FVector> MovablePositions;
TArray<float32> MovableRadii;
TArray<FString> MovableLabels;

int32 TotalLocalLights = 0;
int32 MovableShadowCasters = 0;
FJsonArray ShadowViolations;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<ULocalLightComponent> LocalLights;
	Actor.GetComponentsByClass(LocalLights);

	for (int32 LightIdx = 0; LightIdx < LocalLights.Num(); ++LightIdx)
	{
		ULocalLightComponent Light = LocalLights[LightIdx];
		TotalLocalLights += 1;

		if (Light.Mobility != EComponentMobility::Movable)
		{
			continue;
		}

		FVector Origin;
		FVector Extent;
		Actor.GetActorBounds(false, Origin, Extent);
		float32 ApproxRadius = float32(FMath::Max(Extent.Size(), 500.0));

		MovablePositions.Add(Actor.GetActorLocation());
		MovableRadii.Add(ApproxRadius);
		MovableLabels.Add(Actor.GetActorNameOrLabel());

		MovableShadowCasters += 1;
		FJsonObject Hit;
		Hit.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Hit.SetStringField("component", Light.GetName().ToString());
		Hit.SetNumberField("approxRadius", ApproxRadius);
		ShadowViolations.AddObject(Hit);
	}
}

FJsonArray OverlapHotspots;
for (int32 FirstIdx = 0; FirstIdx < MovablePositions.Num(); ++FirstIdx)
{
	int32 OverlapCount = 1;
	for (int32 OtherIdx = 0; OtherIdx < MovablePositions.Num(); ++OtherIdx)
	{
		if (FirstIdx == OtherIdx)
		{
			continue;
		}
		float64 Dist = MovablePositions[FirstIdx].Distance(MovablePositions[OtherIdx]);
		if (Dist < float64(MovableRadii[FirstIdx] + MovableRadii[OtherIdx]))
		{
			OverlapCount += 1;
		}
	}

	if (OverlapCount > MaxOverlappingMovableLights)
	{
		FJsonObject Spot;
		Spot.SetStringField("actorLabel", MovableLabels[FirstIdx]);
		Spot.SetNumberField("overlappingMovableLights", OverlapCount);
		Spot.SetNumberField("mobileLimit", MaxOverlappingMovableLights);
		OverlapHotspots.AddObject(Spot);
	}
}

FJsonObject Report;
Report.SetNumberField("totalLocalLights", TotalLocalLights);
Report.SetNumberField("movableLocalLights", MovablePositions.Num());
Report.SetNumberField("movableShadowCasters", MovableShadowCasters);
Report.SetNumberField("shadowCasterBudget", MaxMobileShadowCasters);
Report.SetNumberField("overlapHotspotCount", OverlapHotspots.Num());
Report.SetArrayField("movableShadowCastersList", ShadowViolations);
Report.SetArrayField("overlapHotspots", OverlapHotspots);

if (MovableShadowCasters > MaxMobileShadowCasters || OverlapHotspots.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Mobile light audit flagged {} movable shadow casters and {} light overlap hotspots (> {}).", MovableShadowCasters, OverlapHotspots.Num(), MaxOverlappingMovableLights);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Mobile light audit passed: {} movable lights, {} shadow casters.", MovablePositions.Num(), MovableShadowCasters);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
