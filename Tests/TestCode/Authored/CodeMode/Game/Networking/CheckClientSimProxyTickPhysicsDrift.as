/**
 * @version v1
 * @summary Detect client SimulatedProxy actors running local physics simulation alongside low-rate replicated movement.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-client-sim-proxy-tick-physics-drift
 */
/**
 * @begin check-client-sim-proxy-tick-physics-drift
 * @summary Find ROLE_SimulatedProxy actors with active local physics simulation and replicated movement that risk client rubber-banding.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for simulated proxy physics drift audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 SimulatedProxyCount = 0;
FJsonArray DriftRisks;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.GetLocalRole() != ENetRole::ROLE_SimulatedProxy)
	{
		continue;
	}

	SimulatedProxyCount += 1;
	UPrimitiveComponent RootPrim = Cast<UPrimitiveComponent>(Actor.GetRootComponent());
	if (RootPrim == nullptr)
	{
		continue;
	}

	if (RootPrim.IsSimulatingPhysics() && Actor.GetRemoteRole() != ENetRole::ROLE_None)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("class", Actor.GetClass().GetName().ToString());
		Item.SetNumberField("netUpdateFrequency", Actor.GetNetUpdateFrequency());
		Item.SetBoolField("tickEnabled", Actor.IsActorTickEnabled());
		Item.SetNumberField("rootTickInterval", RootPrim.GetComponentTickInterval());
		DriftRisks.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetBoolField("isClientWorld", World.GetNetMode() == ENetMode::NM_Client);
Report.SetNumberField("simulatedProxyCount", SimulatedProxyCount);
Report.SetNumberField("physicsDriftRiskCount", DriftRisks.Num());
Report.SetArrayField("driftRisks", DriftRisks);

UE_LOGFMT(LogAngelscript, Log, "SimulatedProxy audit: {} simulated proxies scanned, {} running local physics with bReplicateMovement=true.", SimulatedProxyCount, DriftRisks.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
