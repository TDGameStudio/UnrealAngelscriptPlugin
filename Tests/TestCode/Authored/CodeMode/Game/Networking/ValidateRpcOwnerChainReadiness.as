/**
 * @version v1
 * @summary Walk actor owner chains to verify whether replicated actors have a valid PlayerController owner for RPC routing.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * validate-rpc-owner-chain-readiness
 */
/**
 * @begin validate-rpc-owner-chain-readiness
 * @summary Traverse GetOwner chains on replicated actors to detect missing PlayerController owners or cyclic ownership that silently drops RPCs.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for RPC owner chain validation.");
}

const int32 MaxOwnerChainDepth = 16;
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 ReadyForRpcCount = 0;
int32 MissingOwnerCount = 0;
int32 CyclicOrDeepChainCount = 0;
FJsonArray UnownedOwnerRelevantActors;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.GetRemoteRole() == ENetRole::ROLE_None)
	{
		continue;
	}

	if (Cast<AGameStateBase>(Actor) != nullptr || Cast<AInfo>(Actor) != nullptr)
	{
		continue;
	}

	AActor Cursor = Actor;
	int32 Depth = 0;
	bool bFoundPlayerController = false;
	bool bExceededDepth = false;

	while (Cursor != nullptr)
	{
		if (Cast<APlayerController>(Cursor) != nullptr)
		{
			bFoundPlayerController = true;
			break;
		}

		APawn AsPawn = Cast<APawn>(Cursor);
		if (AsPawn != nullptr && Cast<APlayerController>(AsPawn.GetController()) != nullptr)
		{
			bFoundPlayerController = true;
			break;
		}

		Cursor = Cursor.GetOwner();
		Depth += 1;
		if (Depth > MaxOwnerChainDepth)
		{
			bExceededDepth = true;
			break;
		}
	}

	if (bExceededDepth)
	{
		CyclicOrDeepChainCount += 1;
	}
	else if (bFoundPlayerController)
	{
		ReadyForRpcCount += 1;
	}
	else
	{
		MissingOwnerCount += 1;
		if (Actor.ActorHasTag(FName("RequiresRpcOwner")))
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("class", Actor.GetClass().GetName().ToString());
			Item.SetBoolField("requiresRpcOwnerTag", true);
			Item.SetNumberField("traversedDepth", Depth);
			UnownedOwnerRelevantActors.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("rpcOwnerReadyCount", ReadyForRpcCount);
Report.SetNumberField("missingPlayerControllerOwnerCount", MissingOwnerCount);
Report.SetNumberField("cyclicOrDeepChainCount", CyclicOrDeepChainCount);
Report.SetArrayField("criticalUnownedActors", UnownedOwnerRelevantActors);

UE_LOGFMT(LogAngelscript, Log, "RPC owner validation: {} ready, {} unowned, {} critical owner-relevant actors missing connection owner.", ReadyForRpcCount, MissingOwnerCount, UnownedOwnerRelevantActors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
