/**
 * @version v1
 * @summary Audits actors tagged for cutscene hiding to verify visibility and collision were restored after sequence playback ends.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:CollisionTrace
 *
 * audit-cutscene-hidden-actor-visibility-restore
 */
/**
 * @begin audit-cutscene-hidden-actor-visibility-restore
 * @summary Checks all HideDuringCutscene-tagged actors when no player is in a cutscene to detect actors left hidden or with collision disabled.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for cutscene hidden actor restoration audit.");
}

TArray<APlayerController> Players;
GetAllActorsOfClass(Players);

bool bAnyPlayerInCutscene = false;
for (int32 p = 0; p < Players.Num(); ++p)
{
	if (Players[p] != nullptr && Players[p].ActorHasTag(n"State:InCutscene"))
	{
		bAnyPlayerInCutscene = true;
		break;
	}
}

TArray<AActor> CutsceneHiddenActors;
GetAllActorsOfClassWithTag(n"HideDuringCutscene", CutsceneHiddenActors);

FJsonArray UnrestoredActors;
if (!bAnyPlayerInCutscene)
{
	for (int32 i = 0; i < CutsceneHiddenActors.Num(); ++i)
	{
		AActor Actor = CutsceneHiddenActors[i];
		if (Actor == nullptr)
		{
			continue;
		}

		bool bStillHidden = Actor.IsHidden();
		bool bCollisionDisabled = (!Actor.GetActorEnableCollision());

		if (bStillHidden || bCollisionDisabled)
		{
			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("class", Actor.GetClass().GetName());
			Entry.SetBoolField("stillHidden", bStillHidden);
			Entry.SetBoolField("collisionDisabled", bCollisionDisabled);
			UnrestoredActors.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetBoolField("anyPlayerInCutscene", bAnyPlayerInCutscene);
Report.SetNumberField("taggedActorsCount", CutsceneHiddenActors.Num());
Report.SetNumberField("unrestoredActorCount", UnrestoredActors.Num());
Report.SetArrayField("unrestoredActors", UnrestoredActors);

if (UnrestoredActors.Num() > 0)
{
	Warning(f"Cutscene visibility audit found {UnrestoredActors.Num()} actors left hidden or collision-disabled after cutscene end.");
}
else
{
	Log(f"Cutscene hidden-actor restoration audit passed across {CutsceneHiddenActors.Num()} tagged actors.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
