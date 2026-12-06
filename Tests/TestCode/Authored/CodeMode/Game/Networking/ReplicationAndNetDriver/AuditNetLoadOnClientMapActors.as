/**
 * @version v1
 * @summary Audit level-placed startup actors for bNetLoadOnClient mismatches that cause missing actors on clients.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-net-load-on-client-map-actors
 */
/**
 * @begin audit-net-load-on-client-map-actors
 * @summary Check startup level actors for bNetLoadOnClient disabled alongside bReplicates disabled or unexpected server-only flags.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for bNetLoadOnClient audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 StartupActorCount = 0;
int32 NetLoadDisabledCount = 0;
FJsonArray InvisibleOnClientRisk;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || !Actor.bNetStartup)
	{
		continue;
	}

	StartupActorCount += 1;
	if (!Actor.bNetLoadOnClient)
	{
		NetLoadDisabledCount += 1;
		if (!Actor.GetIsReplicated() && Cast<AInfo>(Actor) == nullptr)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("class", Actor.GetClass().GetName().ToString());
			Item.SetBoolField("replicates", Actor.GetIsReplicated());
			Item.SetBoolField("hidden", Actor.IsHidden());
			InvisibleOnClientRisk.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("startupActorCount", StartupActorCount);
Report.SetNumberField("netLoadDisabledCount", NetLoadDisabledCount);
Report.SetNumberField("clientMissingRiskCount", InvisibleOnClientRisk.Num());
Report.SetArrayField("clientMissingRisks", InvisibleOnClientRisk);

Log(f"Map startup net-load audit: {StartupActorCount} startup actors, {NetLoadDisabledCount} with bNetLoadOnClient=false, {InvisibleOnClientRisk.Num()} non-replicated client-missing risks.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
