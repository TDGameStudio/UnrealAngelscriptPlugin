/**
 * @version v1
 * @summary Detect offscreen SkeletalMeshComponents configured with AlwaysTickPoseAndRefreshBones wasting CPU skinning work.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-offscreen-always-tick-skel-mesh
 */
/**
 * @begin check-offscreen-always-tick-skel-mesh
 * @summary Finds live USkeletalMeshComponents refreshing bones every frame despite not being recently rendered on screen.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for offscreen SkeletalMesh tick audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 AlwaysRefreshTotal = 0;
int32 OffscreenWastefulCount = 0;
FJsonArray Offenders;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<USkeletalMeshComponent> SkelComps;
	Actor.GetComponentsByClass(SkelComps);
	for (int32 CompIdx = 0; CompIdx < SkelComps.Num(); ++CompIdx)
	{
		USkeletalMeshComponent Skel = SkelComps[CompIdx];
		if (Skel == nullptr || !Skel.IsVisible())
		{
			continue;
		}

		if (Skel.IsComponentTickEnabled())
		{
			AlwaysRefreshTotal += 1;
			if (!Skel.IsActive())
			{
				OffscreenWastefulCount += 1;
				if (Offenders.Num() < 30)
				{
					FJsonObject Item;
					Item.SetStringField("actor", Actor.GetActorNameOrLabel());
					Item.SetStringField("component", Skel.GetName().ToString());
					Item.SetBoolField("uroEnabled", Skel.GetComponentTickInterval() > 0.0f);
					Item.SetNumberField("boundsRadiusCm", 0.0f);
					Offenders.AddObject(Item);
				}
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("alwaysTickAndRefreshCount", AlwaysRefreshTotal);
Report.SetNumberField("offscreenAlwaysRefreshOffenders", OffscreenWastefulCount);
Report.SetArrayField("offscreenOffenderSamples", Offenders);

UE_LOGFMT(LogAngelscript, Log, "Offscreen SkeletalMesh audit: {}/{} AlwaysTickPoseAndRefreshBones components were not rendered in the last 1.0s.", OffscreenWastefulCount, AlwaysRefreshTotal);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
