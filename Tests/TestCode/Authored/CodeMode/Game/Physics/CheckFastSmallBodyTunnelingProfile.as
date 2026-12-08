/**
 * @version v1
 * @summary Audits Continuous Collision Detection usage across simulating bodies to catch wasteful CCD on slow large props and missing CCD on fast small objects.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PhysicsRuntime
 *
 * check-fast-small-body-tunneling-profile
 */
/**
 * @begin check-fast-small-body-tunneling-profile
 * @summary Classifies simulating primitives with CCD enabled on large slow bodies versus fast small bodies lacking CCD.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for CCD audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 TotalSimulating = 0;
int32 WastefulCcdCount = 0;
int32 MissingCcdCount = 0;
FJsonArray Findings;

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
		if (Prim == nullptr || !Prim.IsSimulatingPhysics())
		{
			continue;
		}

		TotalSimulating++;
		bool bUsesCcd = (Prim.GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics && Prim.GetMass() < 10.0f);
		float64 Speed = Prim.GetPhysicsLinearVelocity().Size();
		float64 Radius = Prim.GetBoundsRadius();

		if (bUsesCcd && Radius > 120.0 && Speed < 200.0)
		{
			WastefulCcdCount++;
			FJsonObject Entry;
			Entry.SetStringField("issue", "WastefulCCDOnLargeSlowBody");
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("component", FString::Format("{}", Prim.GetName()));
			Entry.SetNumberField("boundsRadiusCm", Radius);
			Entry.SetNumberField("speedCmS", Speed);
			Findings.AddObject(Entry);
		}
		else if (!bUsesCcd && Radius < 30.0 && Speed > 1200.0)
		{
			MissingCcdCount++;
			FJsonObject Entry;
			Entry.SetStringField("issue", "MissingCCDOnFastSmallBody");
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("component", FString::Format("{}", Prim.GetName()));
			Entry.SetNumberField("boundsRadiusCm", Radius);
			Entry.SetNumberField("speedCmS", Speed);
			Findings.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalSimulating", TotalSimulating);
Report.SetNumberField("wastefulCcdCount", WastefulCcdCount);
Report.SetNumberField("missingCcdCount", MissingCcdCount);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "CCD audit complete across {} simulating bodies: {} wasteful, {} missing.", TotalSimulating, WastefulCcdCount, MissingCcdCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
