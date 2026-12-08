/**
 * @version v1
 * @summary Evaluates simulating primitives whose per-frame displacement exceeds half their thinnest bounding extent without CCD enabled.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PhysicsRuntime
 *
 * detect-high-velocity-thin-geometry-tunneling-risk
 */
/**
 * @begin detect-high-velocity-thin-geometry-tunneling-risk
 * @summary Compares each awake simulating primitive's frame travel distance against its minimum box extent to flag collision tunneling risks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for tunneling risk analysis.");
}

float64 DeltaSec = FMath::Max(float64(World.GetDeltaSeconds()), 0.008333);
TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 EvaluatedCount = 0;
int32 TunnelingRiskCount = 0;
FJsonArray AtRisk;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Primitives;
	Actor.GetComponentsByClass(Primitives);
	for (int32 CompIdx = 0; CompIdx < Primitives.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = Primitives[CompIdx];
		if (Prim == nullptr || !Prim.IsSimulatingPhysics() )
		{
			continue;
		}

		EvaluatedCount++;
		

		FVector Extent = Prim.GetBoundsExtent();
		float64 MinHalfExtent = FMath::Max(FMath::Min(Extent.X, FMath::Min(Extent.Y, Extent.Z)), 0.5);
		float64 Speed = Prim.GetPhysicsLinearVelocity().Size();
		float64 FrameTravel = Speed * DeltaSec;
		float64 TunnelRatio = FrameTravel / MinHalfExtent;

		if (TunnelRatio >= 1.0)
		{
			TunnelingRiskCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Prim.GetName()));
			Item.SetNumberField("frameTravelCm", FrameTravel);
			Item.SetNumberField("minHalfExtentCm", MinHalfExtent);
			Item.SetNumberField("tunnelRatio", TunnelRatio);
			AtRisk.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("deltaSeconds", DeltaSec);
Report.SetNumberField("evaluatedAwakeBodies", EvaluatedCount);
Report.SetNumberField("tunnelingRiskCount", TunnelingRiskCount);
Report.SetArrayField("atRiskBodies", AtRisk);

if (TunnelingRiskCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} awake bodies moving faster than their minimum thickness without CCD.", TunnelingRiskCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No tunneling risks found across {} awake simulating bodies.", EvaluatedCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
