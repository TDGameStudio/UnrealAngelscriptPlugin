/**
 * @version v1
 * @summary Audits active Chaos Cloth simulation particle budgets and flags off-screen skeletal meshes still stepping cloth solvers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * profile-chaos-cloth-particle-budget
 */
/**
 * @begin profile-chaos-cloth-particle-budget
 * @summary Inspects Chaos clothing simulation proxies across skeletal meshes to sum simulated cloth particles and detect unculled off-screen cloth.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos Cloth particle budget audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 ActiveClothMeshes = 0;
int32 TotalSimulatedParticles = 0;
int32 OffscreenActiveCloth = 0;
FJsonArray OffscreenList;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USkeletalMeshComponent> SkelMeshes;
	Actor.GetComponentsByClass(SkelMeshes);
	for (int32 CompIdx = 0; CompIdx < SkelMeshes.Num(); ++CompIdx)
	{
		USkeletalMeshComponent Skel = SkelMeshes[CompIdx];
		if (Skel == nullptr || Skel.bDisableClothSimulation)
		{
			continue;
		}

		FChaosClothRuntimeStats ClothStats = ChaosDebug::GetClothRuntimeStats(Skel);
		if (ClothStats.ActiveClothActors <= 0)
		{
			continue;
		}

		ActiveClothMeshes++;
		TotalSimulatedParticles += ClothStats.SimulatedParticleCount;

		if (!Skel.WasRecentlyRendered(1.0f) && !Skel.bSuspendClothingSimulation)
		{
			OffscreenActiveCloth++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Skel.GetName()));
			Item.SetNumberField("simulatedParticles", ClothStats.SimulatedParticleCount);
			Item.SetNumberField("substepCount", ClothStats.SubstepCount);
			OffscreenList.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("activeClothMeshes", ActiveClothMeshes);
Report.SetNumberField("totalSimulatedClothParticles", TotalSimulatedParticles);
Report.SetNumberField("offscreenActiveClothCount", OffscreenActiveCloth);
Report.SetArrayField("offscreenActiveCloth", OffscreenList);

if (OffscreenActiveCloth > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} off-screen skeletal meshes still stepping Chaos Cloth ({} total particles).", OffscreenActiveCloth, TotalSimulatedParticles);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Chaos Cloth budget check: {} active meshes, {} simulated particles.", ActiveClothMeshes, TotalSimulatedParticles);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
