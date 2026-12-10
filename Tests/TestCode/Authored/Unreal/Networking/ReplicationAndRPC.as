/**
 * @summary Verify AngelScript replicated UPROPERTY declarations, ReplicatedUsing callbacks, replication conditions, and Server/Client/NetMulticast RPC execution.
 * @topic Unreal, Networking, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin replicated-properties-and-conditions
 * @summary Verify Replicated, ReplicatedUsing, and COND_* replication specifiers compile, reflect, and execute cleanly on spawned actors.
 */
UCLASS()
class AReplicatedPropertiesActor : AActor
{
	UPROPERTY(Replicated)
	int32 Health = 100;

	UPROPERTY(ReplicatedUsing = OnRep_Shield)
	int32 Shield = 50;

	UPROPERTY(Replicated, ReplicationCondition = OwnerOnly)
	int32 PrivateAmmo = 12;

	UPROPERTY(Replicated, ReplicationCondition = SkipOwner)
	int32 PublicAura = 3;

	UPROPERTY()
	int32 OnRepCallCount = 0;

	UFUNCTION()
	void OnRep_Shield()
	{
		OnRepCallCount++;
	}
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AReplicatedPropertiesActor Actor = Cast<AReplicatedPropertiesActor>(
		SpawnActor(AReplicatedPropertiesActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	if (Actor == nullptr)
	{
		return 2;
	}

	Actor.SetReplicates(true);

	if (Actor.Health != 100 || Actor.Shield != 50 || Actor.PrivateAmmo != 12 || Actor.PublicAura != 3)
	{
		Actor.DestroyActor();
		return 3;
	}

	Actor.Shield = 75;
	Actor.OnRep_Shield();
	if (Actor.Shield != 75 || Actor.OnRepCallCount != 1)
	{
		Actor.DestroyActor();
		return 4;
	}

	UFunction RepFn = AReplicatedPropertiesActor::StaticClass().FindFunctionByName(FName("OnRep_Shield"));
	if (RepFn == nullptr)
	{
		Actor.DestroyActor();
		return 5;
	}

	Actor.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin rpc-server-client-and-multicast
 * @summary Verify UFUNCTION(Server), UFUNCTION(Client), and UFUNCTION(NetMulticast) RPCs declare, reflect, and invoke in standalone authority mode.
 */
UCLASS()
class ANetworkRpcProbeActor : AActor
{
	UPROPERTY()
	int32 ServerHits = 0;

	UPROPERTY()
	int32 ClientHits = 0;

	UPROPERTY()
	int32 MulticastHits = 0;

	UFUNCTION(Server)
	void ServerReportAction(int32 Delta)
	{
		ServerHits += Delta;
	}

	UFUNCTION(Client)
	void ClientNotifyResult(int32 Delta)
	{
		ClientHits += Delta;
	}

	UFUNCTION(NetMulticast)
	void MulticastBroadcastState(int32 Delta)
	{
		MulticastHits += Delta;
	}
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	ANetworkRpcProbeActor Actor = Cast<ANetworkRpcProbeActor>(
		SpawnActor(ANetworkRpcProbeActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	if (Actor == nullptr)
	{
		return 2;
	}

	Actor.SetReplicates(true);

	UClass ActorClass = ANetworkRpcProbeActor::StaticClass();
	if (ActorClass.FindFunctionByName(FName("ServerReportAction")) == nullptr)
	{
		Actor.DestroyActor();
		return 3;
	}
	if (ActorClass.FindFunctionByName(FName("ClientNotifyResult")) == nullptr)
	{
		Actor.DestroyActor();
		return 4;
	}
	if (ActorClass.FindFunctionByName(FName("MulticastBroadcastState")) == nullptr)
	{
		Actor.DestroyActor();
		return 5;
	}

	Actor.ServerReportAction(3);
	Actor.ClientNotifyResult(4);
	Actor.MulticastBroadcastState(5);

	if (Actor.ServerHits != 3 || Actor.ClientHits != 4 || Actor.MulticastHits != 5)
	{
		Actor.DestroyActor();
		return 6;
	}

	Actor.DestroyActor();
	return 0;
}
/** @end */
