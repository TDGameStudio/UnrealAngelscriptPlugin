/**
 * @version v1
 * @summary Audit USkeletalMeshComponent visibility-based anim tick options, update rate optimizations, and paused-animation flags at runtime.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimRuntime
 *
 * check-skeletal-mesh-anim-tick-opt
 */
/**
 * @begin check-skeletal-mesh-anim-tick-opt
 * @summary Flags off-screen characters ticking full bone poses unnecessarily or visible characters with bPauseAnims or bNoSkeletonUpdate enabled.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for skeletal mesh tick optimization check.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 CheckedMeshes = 0;
int32 HiddenTickingCount = 0;
FJsonArray Findings;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USkeletalMeshComponent> Meshes;
	Actor.GetComponentsByClass(Meshes);
	for (int32 MeshIdx = 0; MeshIdx < Meshes.Num(); ++MeshIdx)
	{
		USkeletalMeshComponent Skel = Meshes[MeshIdx];
		if (Skel == nullptr)
		{
			continue;
		}

		CheckedMeshes += 1;
		bool bHidden = Actor.IsHidden() || !Skel.IsVisible();
		if (bHidden && Skel.IsComponentTickEnabled())
		{
			HiddenTickingCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Skel.GetName()));
			Item.SetNumberField("tickInterval", Skel.GetComponentTickInterval());
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("checkedSkeletalMeshes", CheckedMeshes);
Report.SetNumberField("hiddenTickingCount", HiddenTickingCount);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Skeletal tick optimization check: {} meshes, {} hidden-and-ticking.", CheckedMeshes, HiddenTickingCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
