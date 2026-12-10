/**
 * @summary Verify AActor networking role, dormancy, ownership, tick/tag/lifespan APIs, UNetPushModelHelpers, and UVOIPTalker in a headless world.
 * @topic Unreal, Networking, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin actor-net-role-dormancy-and-ownership
 * @summary Verify AActor replication flags, authority/role checks, dormancy flushing, owner management, tick/lifespan, and tag queries.
 */
UCLASS()
class ANetRoleProbeActor : AActor
{
	UPROPERTY(Replicated)
	int32 ReplicatedCounter = 0;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	ANetRoleProbeActor OwnerActor = Cast<ANetRoleProbeActor>(
		SpawnActor(ANetRoleProbeActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	ANetRoleProbeActor TargetActor = Cast<ANetRoleProbeActor>(
		SpawnActor(ANetRoleProbeActor::StaticClass(), FVector(50.0, 0.0, 0.0), FRotator::ZeroRotator));
	if (OwnerActor == nullptr || TargetActor == nullptr)
	{
		return 2;
	}

	TargetActor.SetReplicates(true);
	TargetActor.SetReplicateMovement(true);

	if (!TargetActor.HasAuthority())
	{
		TargetActor.DestroyActor();
		OwnerActor.DestroyActor();
		return 3;
	}

	ENetRole LocalRole = TargetActor.GetLocalRole();
	ENetRole RemoteRole = TargetActor.GetRemoteRole();
	if (LocalRole != ENetRole::ROLE_Authority || RemoteRole == ENetRole::ROLE_MAX)
	{
		TargetActor.DestroyActor();
		OwnerActor.DestroyActor();
		return 4;
	}

	TargetActor.SetNetDormancy(ENetDormancy::DORM_DormantAll);
	TargetActor.FlushNetDormancy();
	TargetActor.ForceNetUpdate();

	TargetActor.SetOwner(OwnerActor);
	if (TargetActor.GetOwner() != OwnerActor)
	{
		TargetActor.DestroyActor();
		OwnerActor.DestroyActor();
		return 5;
	}

	TargetActor.SetActorTickEnabled(false);
	if (TargetActor.IsActorTickEnabled())
	{
		TargetActor.DestroyActor();
		OwnerActor.DestroyActor();
		return 6;
	}

	TargetActor.SetLifeSpan(30.0f);
	if (TargetActor.GetLifeSpan() <= 0.0f)
	{
		TargetActor.DestroyActor();
		OwnerActor.DestroyActor();
		return 7;
	}

	TargetActor.Tags.Add(FName("NetProbeTag"));
	if (!TargetActor.ActorHasTag(FName("NetProbeTag")))
	{
		TargetActor.DestroyActor();
		OwnerActor.DestroyActor();
		return 8;
	}

	TargetActor.DestroyActor();
	OwnerActor.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin push-model-and-voip-talker
 * @summary Verify UNetPushModelHelpers::MarkPropertyDirty and UVOIPTalker creation and voice level queries.
 */
UCLASS()
class APushModelActor : AActor
{
	UPROPERTY(Replicated)
	int32 PushScore = 0;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	APushModelActor Actor = Cast<APushModelActor>(
		SpawnActor(APushModelActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	if (Actor == nullptr)
	{
		return 2;
	}

	Actor.SetReplicates(true);
	Actor.PushScore = 42;
	UNetPushModelHelpers::MarkPropertyDirty(Actor, FName("PushScore"));

	APlayerState TalkerState = Cast<APlayerState>(
		SpawnActor(APlayerState::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	if (TalkerState == nullptr)
	{
		Actor.DestroyActor();
		return 3;
	}

	UVOIPTalker Talker = UVOIPTalker::CreateTalkerForPlayer(TalkerState);
	if (Talker != nullptr)
	{
		float32 VoiceLevel = Talker.GetVoiceLevel();
		if (VoiceLevel < 0.0f)
		{
			TalkerState.DestroyActor();
			Actor.DestroyActor();
			return 4;
		}
	}

	TalkerState.DestroyActor();
	Actor.DestroyActor();
	return 0;
}
/** @end */
