/**
 * @version v1
 * @summary Detects NaN or infinite particle positions and extreme vertex velocities in live Chaos Cloth simulation buffers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosCloth
 *
 * detect-chaos-cloth-simulation-nan-particle-positions
 */
/**
 * @begin detect-chaos-cloth-simulation-nan-particle-positions
 * @summary Scans simulated cloth particle position and velocity arrays across skeletal meshes to catch exploded or corrupted cloth geometry.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Chaos Cloth NaN particle detection.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 ScannedMeshes = 0;
int32 CorruptedMeshes = 0;
float32 MaxSaneParticleSpeed = 10000.0f;
FJsonArray CorruptedList;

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
		if (Skel == nullptr)
		{
			continue;
		}

		FChaosClothParticleHealth Health = ChaosClothDebug::CheckParticleBufferHealth(Skel, MaxSaneParticleSpeed);
		if (Health.TotalParticleCount <= 0)
		{
			continue;
		}

		ScannedMeshes++;
		if (Health.NanPositionCount > 0 || Health.ExplodedVelocityCount > 0)
		{
			CorruptedMeshes++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Skel.GetName()));
			Item.SetNumberField("totalParticles", Health.TotalParticleCount);
			Item.SetNumberField("nanPositions", Health.NanPositionCount);
			Item.SetNumberField("explodedVelocities", Health.ExplodedVelocityCount);
			Item.SetNumberField("peakSpeedCmPerSec", Health.PeakParticleSpeed);
			CorruptedList.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("scannedClothMeshes", ScannedMeshes);
Report.SetNumberField("corruptedClothMeshes", CorruptedMeshes);
Report.SetArrayField("corruptedMeshes", CorruptedList);

if (CorruptedMeshes > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} Chaos Cloth meshes with NaN particle positions or exploded vertex velocities.", CorruptedMeshes);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Scanned {} Chaos Cloth particle buffers with zero NaN or velocity explosions.", ScannedMeshes);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
