/**
 * @version v1
 * @summary Audit actors carrying purely visual components that still tick on a dedicated server or have dedicated-server ticking enabled.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-server-visual-actor-ticks
 */
/**
 * @begin check-server-visual-actor-ticks
 * @summary Checks net mode and inspects actors with UDecalComponent or UAudioComponent whose actor or component tick remains enabled.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for dedicated server visual tick audit.");
}

ENetMode NetMode = World.GetNetMode();
bool bIsDedicatedServer = NetMode == ENetMode::NM_DedicatedServer;

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 VisualOnlyTickingActors = 0;
int32 TickingAudioComps = 0;
int32 TickingDecalComps = 0;
FJsonArray Offenders;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UAudioComponent> AudioComps;
	Actor.GetComponentsByClass(AudioComps);
	TArray<UDecalComponent> DecalComps;
	Actor.GetComponentsByClass(DecalComps);

	int32 ActiveAudio = 0;
	for (int32 Idx = 0; Idx < AudioComps.Num(); ++Idx)
	{
		if (AudioComps[Idx] != nullptr && AudioComps[Idx].IsComponentTickEnabled())
		{
			ActiveAudio += 1;
		}
	}

	int32 ActiveDecals = 0;
	for (int32 Idx = 0; Idx < DecalComps.Num(); ++Idx)
	{
		if (DecalComps[Idx] != nullptr && DecalComps[Idx].IsComponentTickEnabled())
		{
			ActiveDecals += 1;
		}
	}

	TickingAudioComps += ActiveAudio;
	TickingDecalComps += ActiveDecals;

	if ((ActiveAudio > 0 || ActiveDecals > 0) && Actor.IsActorTickEnabled() && Actor.HasAuthority())
	{
		VisualOnlyTickingActors += 1;
		if (Offenders.Num() < 40)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("className", Actor.GetClass() != nullptr ? Actor.GetClass().GetName().ToString() : "Unknown");
			Item.SetNumberField("tickingAudioComponents", ActiveAudio);
			Item.SetNumberField("tickingDecalComponents", ActiveDecals);
			Offenders.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetBoolField("isDedicatedServer", bIsDedicatedServer);
Report.SetNumberField("visualTickingAuthorityActors", VisualOnlyTickingActors);
Report.SetNumberField("tickingAudioComponents", TickingAudioComps);
Report.SetNumberField("tickingDecalComponents", TickingDecalComps);
Report.SetArrayField("offenders", Offenders);

UE_LOGFMT(LogAngelscript, Log, "Server visual tick audit (DedicatedServer={}): {} authority actors with ticking audio/decal components.", bIsDedicatedServer, VisualOnlyTickingActors);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
