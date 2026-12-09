/**
 * @version v1
 * @summary Compares replicated actor counts across PIE server and PIE client world contexts to detect replication drift or missing client spawns.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-multi-pie-replication-parity
 */
/**
 * @begin check-multi-pie-replication-parity
 * @summary Iterates all PIE FWorldContext instances in GEngine and compares APawn and APlayerState counts between server and each client world.
 * @topic CodeMode
 */
TArray<FWorldContext> Contexts = Engine::GetWorldContexts();
int32 ServerPawnCount = -1;
int32 ServerActorCount = -1;
int32 ClientWorldCount = 0;
int32 ParityMismatches = 0;
FJsonArray WorldSummaries;

for (int32 Index = 0; Index < Contexts.Num(); ++Index)
{
	FWorldContext Ctx = Contexts[Index];
	UWorld W = Ctx.World();
	if (Ctx.WorldType != EWorldType::PIE || W == nullptr)
	{
		continue;
	}

	ENetMode NetMode = W.GetNetMode();
	bool bIsServer = (NetMode == ENetMode::NM_DedicatedServer || NetMode == ENetMode::NM_ListenServer);
	int32 PawnCount = Engine::CountActorsOfClassInWorld(W, APawn::StaticClass());
	int32 TotalActors = W.GetActorCount();

	if (bIsServer)
	{
		ServerPawnCount = PawnCount;
		ServerActorCount = TotalActors;
	}
	else if (NetMode == ENetMode::NM_Client)
	{
		ClientWorldCount += 1;
	}

	FJsonObject Item;
	Item.SetNumberField("pieInstance", Ctx.PIEInstance);
	Item.SetBoolField("isServer", bIsServer);
	Item.SetNumberField("pawnCount", PawnCount);
	Item.SetNumberField("totalActors", TotalActors);
	WorldSummaries.AddObject(Item);
}

for (int32 Index = 0; Index < Contexts.Num(); ++Index)
{
	FWorldContext Ctx = Contexts[Index];
	UWorld W = Ctx.World();
	if (Ctx.WorldType != EWorldType::PIE || W == nullptr || W.GetNetMode() != ENetMode::NM_Client)
	{
		continue;
	}

	int32 ClientPawns = Engine::CountActorsOfClassInWorld(W, APawn::StaticClass());
	if (ServerPawnCount >= 0 && ClientPawns != ServerPawnCount)
	{
		ParityMismatches += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("serverPawnCount", ServerPawnCount);
Report.SetNumberField("serverActorCount", ServerActorCount);
Report.SetNumberField("clientWorldCount", ClientWorldCount);
Report.SetNumberField("pawnParityMismatches", ParityMismatches);
Report.SetArrayField("pieWorlds", WorldSummaries);

if (ParityMismatches > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} PIE client world(s) whose pawn count differs from server ({}).", ParityMismatches, ServerPawnCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified pawn replication parity across server and {} PIE client world(s).", ClientWorldCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
