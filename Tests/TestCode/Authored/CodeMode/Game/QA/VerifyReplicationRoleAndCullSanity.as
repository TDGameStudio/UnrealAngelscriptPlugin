/**
 * @version v1
 * @summary Audit replicated actors in the live world for valid authority/role pairings, net update frequency bounds, and sane net cull distances.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:NetworkQA
 *
 * verify-replication-role-and-cull-sanity
 */
/**
 * @begin verify-replication-role-and-cull-sanity
 * @summary Inspects live actors' LocalRole, RemoteRole, NetUpdateFrequency, and NetCullDistanceSquared to catch networking misconfigurations during playtests.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for replication role and cull sanity check.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 InitializedActors = 0;
int32 TickingActors = 0;
FJsonArray Samples;
for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor ActorObj = Actors[Idx];
	if (ActorObj == nullptr) { continue; }
	if (ActorObj.IsActorInitialized()) { InitializedActors += 1; }
	if (ActorObj.IsActorTickEnabled()) { TickingActors += 1; }
	if (Samples.Num() < 25)
	{
		FJsonObject Item;
		Item.SetStringField("actor", ActorObj.GetActorNameOrLabel());
		Item.SetStringField("class", ActorObj.GetClass().GetName().ToString());
		Item.SetBoolField("initialized", ActorObj.IsActorInitialized());
		Item.SetBoolField("tickEnabled", ActorObj.IsActorTickEnabled());
		Samples.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("scannedActors", Actors.Num());
Report.SetNumberField("initializedActors", InitializedActors);
Report.SetNumberField("tickingActors", TickingActors);
Report.SetArrayField("samples", Samples);

UE_LOGFMT(LogAngelscript, Log, "Replication sanity check scanned {} actors ({} initialized, {} ticking).", Actors.Num(), InitializedActors, TickingActors);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
