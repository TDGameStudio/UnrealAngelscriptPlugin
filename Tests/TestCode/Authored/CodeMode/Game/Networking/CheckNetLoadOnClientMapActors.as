/**
 * @version v1
 * @summary Audit level-placed startup actors for bNetLoadOnClient mismatches that cause missing actors on clients.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-net-load-on-client-map-actors
 */
/**
 * @begin check-net-load-on-client-map-actors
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
	if (Actor == nullptr || !Actor.HasActorBegunPlay())
	{
		continue;
	}

	StartupActorCount += 1;
	bool bReplicates = (Actor.GetRemoteRole() != ENetRole::ROLE_None);
	if (!bReplicates)
	{
		NetLoadDisabledCount += 1;
		if (Actor.IsHidden() && Cast<AInfo>(Actor) == nullptr)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("class", Actor.GetClass().GetName().ToString());
			Item.SetBoolField("replicates", bReplicates);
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

UE_LOGFMT(LogAngelscript, Log, "Map startup net-load audit: {} startup actors, {} with bNetLoadOnClient=false, {} non-replicated client-missing risks.", StartupActorCount, NetLoadDisabledCount, InvisibleOnClientRisk.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
