/**
 * @summary Migrated Gameplay NetPositive scenarios (18 cases).
 * @topic Unreal, Gameplay, GameTest
 */

/**
 * @begin network-role-and-mode-enums
 * @summary ENetRole and ENetMode enum values and ordering. C++ executes each entrypoint and compares the sums and comparisons with the native enumerators, so those names are part of the contract and are kept verbatim. The observers.
 */
namespace NetTest
{
	// Sum the four ENetRole enumerators.
	UFUNCTION()
	int NetworkRoleEnumValues()
	{
		return int(ENetRole::ROLE_None)
			+ int(ENetRole::ROLE_SimulatedProxy)
			+ int(ENetRole::ROLE_AutonomousProxy)
			+ int(ENetRole::ROLE_Authority);
	}

	// Compare ENetRole authority ordering from Authority down to None.
	UFUNCTION()
	bool AuthorityRoleComparison()
	{
		if (int(ENetRole::ROLE_Authority) <= int(ENetRole::ROLE_AutonomousProxy))
		{
			return false;
		}
		if (int(ENetRole::ROLE_AutonomousProxy) <= int(ENetRole::ROLE_SimulatedProxy))
		{
			return false;
		}
		return int(ENetRole::ROLE_SimulatedProxy) > int(ENetRole::ROLE_None);
	}

	// Sum the four ENetMode enumerators.
	UFUNCTION()
	int NetworkModeEnumValues()
	{
		return int(ENetMode::NM_Standalone)
			+ int(ENetMode::NM_DedicatedServer)
			+ int(ENetMode::NM_ListenServer)
			+ int(ENetMode::NM_Client);
	}

	// Compare distinct ENetMode values.
	UFUNCTION()
	bool NetworkModeComparisons()
	{
		if (ENetMode::NM_Client == ENetMode::NM_Standalone)
		{
			return false;
		}
		return ENetMode::NM_DedicatedServer != ENetMode::NM_ListenServer;
	}

	// Observe that the role enumerators sum to 6.
	UFUNCTION()
	bool RoleEnumValuesComplete()
	{
		return NetworkRoleEnumValues() == 6;
	}

	// Observe that the authority ordering comparison holds.
	UFUNCTION()
	bool AuthorityRoleOrderHolds()
	{
		return AuthorityRoleComparison();
	}

	// Observe that the mode enumerators sum to 6.
	UFUNCTION()
	bool ModeEnumValuesComplete()
	{
		return NetworkModeEnumValues() == 6;
	}

	// Observe that the mode comparisons hold.
	UFUNCTION()
	bool ModeComparisonsHold()
	{
		return NetworkModeComparisons();
	}

	// Observe that ROLE_None is the empty/zero enumerator.
	UFUNCTION()
	bool RoleNoneEmpty()
	{
		return int(ENetRole::ROLE_None) == 0;
	}

	// Observe that NM_Standalone is the empty/zero enumerator.
	UFUNCTION()
	bool ModeStandaloneEmpty()
	{
		return int(ENetMode::NM_Standalone) == 0;
	}
}
/** @end */

/**
 * @begin client-declaration-compiles
 * @summary A Client RPC declaration on a replicating actor. C++ compiles the class and checks that ClientReceiveUpdate carries FUNC_Net and FUNC_NetClient, so those names are part of the contract and are kept verbatim. The observer.
 * @topic Deferred
 */
UCLASS()
class AClientRPCTestActor : AActor
{
	default SetReplicates(true);

	// Client RPC entrypoint whose FUNC_Net / FUNC_NetClient flags C++ inspects.
	UFUNCTION(Client)
	void ClientReceiveUpdate()
	{
	}

	// Observe that a default-constructed actor is non-null.
	UFUNCTION()
	bool DefaultConstructed()
	{
		AClientRPCTestActor Actor;
		return Actor != nullptr;
	}
}
/** @end */

/**
 * @begin complex-replicated-types
 * @summary Complex replicated types including arrays, vector, rotator, transform, string, name, text and an actor reference with RepNotify. C++ compiles the class, so the UPROPERTY names are part of the contract and are kept.
 * @topic Deferred
 */
UCLASS()
class ACoverageNetworkingComplexTypesActor : AActor
{
	default SetReplicates(true);

	UPROPERTY(Replicated)
	TArray<int> ReplicatedIntArray;

	UPROPERTY(Replicated)
	TArray<FVector> ReplicatedVectorArray;

	UPROPERTY(Replicated)
	FVector ReplicatedVector;

	UPROPERTY(Replicated)
	FRotator ReplicatedRotator;

	UPROPERTY(Replicated)
	FTransform ReplicatedTransform;

	UPROPERTY(Replicated)
	FString ReplicatedString;

	UPROPERTY(Replicated)
	FName ReplicatedName;

	UPROPERTY(Replicated)
	FText ReplicatedText;

	UPROPERTY(ReplicatedUsing=OnRep_ReplicatedActor)
	AActor ReplicatedActorRef;

	// RepNotify for ReplicatedActorRef; C++ only requires the function to exist.
	UFUNCTION()
	void OnRep_ReplicatedActor()
	{
	}

	// Observe that an untouched actor keeps empty array, zero vector and null ref defaults.
	UFUNCTION()
	bool EmptyDefaults()
	{
		if (ReplicatedIntArray.Num() != 0)
		{
			return false;
		}
		if (ReplicatedVectorArray.Num() != 0)
		{
			return false;
		}
		if (!ReplicatedVector.Equals(FVector::ZeroVector))
		{
			return false;
		}
		if (!ReplicatedString.IsEmpty())
		{
			return false;
		}
		return ReplicatedActorRef == nullptr;
	}

	// Observe that assigning null and running the notify leaves the ref null.
	UFUNCTION()
	bool NullRepNotifyBoundary()
	{
		ReplicatedActorRef = nullptr;
		OnRep_ReplicatedActor();
		return ReplicatedActorRef == nullptr;
	}
}
/** @end */

/**
 * @begin game-mode-game-state-and-player-state-static-surface
 * @summary Static GameMode, GameState and PlayerState surfaces. C++ compiles the three classes and checks RecordPostLogin, RecordLogout and the replicated fields, so those names are part of the contract and are kept verbatim. The.
 */
UCLASS(Blueprintable)
class ACoverageNetworkingStaticGameMode : AGameModeBase
{
	UPROPERTY()
	int LoginCount = 0;

	// Increment LoginCount when the joining player is non-null.
	UFUNCTION()
	void RecordPostLogin(APlayerController NewPlayer)
	{
		if (NewPlayer != nullptr)
		{
			LoginCount += 1;
		}
	}

	// Decrement LoginCount when the exiting controller is non-null.
	UFUNCTION()
	void RecordLogout(AController Exiting)
	{
		if (Exiting != nullptr)
		{
			LoginCount -= 1;
		}
	}

	// Observe that an untouched game mode keeps LoginCount at 0.
	UFUNCTION()
	bool LoginCountDefault()
	{
		return LoginCount == 0;
	}

	// Observe that null login and logout leave LoginCount at 0.
	UFUNCTION()
	bool NullLoginLogoutBoundary()
	{
		RecordPostLogin(nullptr);
		RecordLogout(nullptr);
		return LoginCount == 0;
	}
}

/*
 * The static GameState sibling with replicated match seconds and a RepNotify team
 * score.
 */
UCLASS(Blueprintable)
class ACoverageNetworkingStaticGameState : AGameStateBase
{
	UPROPERTY(Replicated)
	int MatchSeconds = 0;

	UPROPERTY(ReplicatedUsing=OnRep_TeamScore)
	int TeamScore = 0;

	// RepNotify for TeamScore; C++ only requires the function to exist.
	UFUNCTION()
	void OnRep_TeamScore()
	{
	}

	// Observe that an untouched game state keeps MatchSeconds and TeamScore at 0.
	UFUNCTION()
	bool Defaults()
	{
		if (MatchSeconds != 0)
		{
			return false;
		}
		return TeamScore == 0;
	}
}

// The static PlayerState sibling with a replicated score bucket and DisplayName.
UCLASS(Blueprintable)
class ACoverageNetworkingStaticPlayerState : APlayerState
{
	UPROPERTY(Replicated)
	int ScoreBucket = 0;

	UPROPERTY(ReplicatedUsing=OnRep_DisplayName)
	FString DisplayName = "Player";

	// RepNotify for DisplayName; C++ only requires the function to exist.
	UFUNCTION()
	void OnRep_DisplayName()
	{
	}

	// Observe that an untouched player state keeps ScoreBucket 0 and DisplayName Player.
	UFUNCTION()
	bool DisplayNameDefault()
	{
		if (ScoreBucket != 0)
		{
			return false;
		}
		return DisplayName == "Player";
	}
}
/** @end */

/**
 * @begin mixed-declarations-compile
 * @summary Mixed RPC and replication declarations on one replicating actor. C++ compiles the class and checks ReplicatedScore, Health, ServerApplyDamage and the WithValidation companion, so those names are part of the contract and.
 * @topic Deferred
 */
UCLASS()
class AMixedRPCTestActor : AActor
{
	default SetReplicates(true);

	UPROPERTY(Replicated)
	int ReplicatedScore = 0;

	UPROPERTY(ReplicatedUsing=OnRep_Health)
	float Health = 100.0;

	// RepNotify for Health; C++ only requires the function to exist.
	UFUNCTION()
	void OnRep_Health()
	{
	}

	// Server RPC that subtracts 10 from Health.
	UFUNCTION(Server)
	void ServerApplyDamage()
	{
		Health -= 10.0;
	}

	// Client RPC notify entrypoint.
	UFUNCTION(Client)
	void ClientNotifyHit()
	{
	}

	// Unreliable NetMulticast effect entrypoint.
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayEffect()
	{
	}

	// Server WithValidation RPC entrypoint.
	UFUNCTION(Server, WithValidation)
	void ServerValidatedAttack()
	{
	}

	// Validation companion for ServerValidatedAttack.
	UFUNCTION()
	bool ServerValidatedAttack_Validate()
	{
		return true;
	}

	// Observe that the declared defaults and the validation companion hold.
	UFUNCTION()
	bool Defaults()
	{
		if (ReplicatedScore != 0)
		{
			return false;
		}
		if (Health != 100.0)
		{
			return false;
		}
		return ServerValidatedAttack_Validate();
	}

	// Observe that ServerApplyDamage reduces Health from 100 to 90.
	UFUNCTION()
	bool ApplyDamage()
	{
		ServerApplyDamage();
		return Health == 90.0;
	}
}
/** @end */

/**
 * @begin multiple-rp-cs-in-single-class
 * @summary Multiple Server, Client, NetMulticast and WithValidation RPCs on one replicating actor. C++ compiles the class and checks the flags, so those names are part of the contract and are kept verbatim. The observer covers both.
 * @topic Deferred
 */
UCLASS()
class ACoverageNetworkingMultiRPCActor : AActor
{
	default SetReplicates(true);

	// First Server RPC entrypoint.
	UFUNCTION(Server)
	void ServerAction1()
	{
	}

	// Second Server RPC entrypoint.
	UFUNCTION(Server)
	void ServerAction2()
	{
	}

	// First Client RPC entrypoint.
	UFUNCTION(Client)
	void ClientNotify1()
	{
	}

	// Second Client RPC entrypoint.
	UFUNCTION(Client)
	void ClientNotify2()
	{
	}

	// First Unreliable NetMulticast entrypoint.
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastEvent1()
	{
	}

	// Second Unreliable NetMulticast entrypoint.
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastEvent2()
	{
	}

	// First Server WithValidation RPC entrypoint.
	UFUNCTION(Server, WithValidation)
	void ServerValidated1()
	{
	}

	// Validation companion for ServerValidated1.
	UFUNCTION()
	bool ServerValidated1_Validate()
	{
		return true;
	}

	// Second Server WithValidation RPC entrypoint.
	UFUNCTION(Server, WithValidation)
	void ServerValidated2()
	{
	}

	// Validation companion for ServerValidated2.
	UFUNCTION()
	bool ServerValidated2_Validate()
	{
		return true;
	}

	// Observe that both validation companions return true.
	UFUNCTION()
	bool ValidateTrue()
	{
		if (!ServerValidated1_Validate())
		{
			return false;
		}
		return ServerValidated2_Validate();
	}
}
/** @end */

/**
 * @begin network-debug-logging-patterns
 * @summary Network debug logging from BeginPlay, OnRep and an RPC helper. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this and verifies the flags by path after BeginPlay, so this is a value oracle. The UPROPERTY.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ANetworkDebugLogTestActor : AActor
{
	default SetReplicates(true);

	UPROPERTY(ReplicatedUsing=OnRep_DebugValue)
	int DebugValue = 0;

	UPROPERTY()
	bool bLoggedAuthority = false;

	UPROPERTY()
	bool bLoggedOnRep = false;

	UPROPERTY()
	bool bLoggedRpc = false;

	// Emit the RPC debug Error line and mark bLoggedRpc.
	UFUNCTION()
	void LogRpcDebugValue(int InValue)
	{
		Error("CoverageNetworkDebug_RPC Value=" + InValue);
		bLoggedRpc = true;
	}

	// RepNotify that prints the OnRep line and marks bLoggedOnRep.
	UFUNCTION()
	void OnRep_DebugValue()
	{
		Print("CoverageNetworkDebug_OnRep DebugValue=" + DebugValue);
		bLoggedOnRep = true;
	}

	/*
	 * WorldStory: BeginPlay logs authority, writes DebugValue 17, runs OnRep and the
	 * RPC helper.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Print("CoverageNetworkDebug_Authority=" + HasAuthority());
		bLoggedAuthority = true;
		DebugValue = 17;
		OnRep_DebugValue();
		LogRpcDebugValue(DebugValue);
	}

	// Observe that a locally constructed actor keeps the false/zero defaults.
	UFUNCTION()
	bool Defaults()
	{
		if (DebugValue != 0)
		{
			return false;
		}
		if (bLoggedAuthority)
		{
			return false;
		}
		if (bLoggedOnRep)
		{
			return false;
		}
		return !bLoggedRpc;
	}

	/*
	 * Observe that driving OnRep and the RPC helper records DebugValue 17 and both
	 * log flags.
	 */
	UFUNCTION()
	bool OnRepAndRpc()
	{
		DebugValue = 17;
		OnRep_DebugValue();
		LogRpcDebugValue(DebugValue);

		if (DebugValue != 17)
		{
			return false;
		}
		if (!bLoggedOnRep)
		{
			return false;
		}
		return bLoggedRpc;
	}
}
/** @end */

/**
 * @begin player-controller-connection-surface-compiles
 * @summary PlayerController connection queries packed into a bitmask. C++ compiles the class and checks QueryControllerConnection, so that name is part of the contract and is kept verbatim. The observer covers both arguments being.
 */
UCLASS()
class ACoverageNetworkingPlayerControllerConnectionSurface : AActor
{
	// Collect controller and player-controller connection queries into one bitmask.
	UFUNCTION()
	int QueryControllerConnection(AController Controller, APlayerController PlayerController)
	{
		int Mask = 0;

		if (Controller != nullptr)
		{
			if (Controller.IsLocalController())
			{
				Mask |= 1;
			}
			if (Controller.IsPlayerController())
			{
				Mask |= 2;
			}
			if (Controller.IsLocalPlayerController())
			{
				Mask |= 4;
			}
		}

		if (PlayerController != nullptr)
		{
			if (PlayerController.GetPlayerState() == nullptr)
			{
				Mask |= 8;
			}
			if (PlayerController.GetLocalPlayer() == nullptr)
			{
				Mask |= 16;
			}
		}

		return Mask;
	}

	// Observe that two null arguments produce mask 0.
	UFUNCTION()
	bool BothNull()
	{
		return QueryControllerConnection(nullptr, nullptr) == 0;
	}
}
/** @end */

/**
 * @begin property-replication-condition-round-trip
 * @summary ReplicationCondition OwnerOnly and SkipReplay round-trip on a carrier actor. C++ compiles the class, executes Entry() expecting 42, and checks OwnerOnlyValue 11 and SkipReplayValue 31, so those names are part of the.
 */
UCLASS()
class APropertyReplicationConditionCarrier : AActor
{
	UPROPERTY(Replicated, ReplicationCondition=OwnerOnly)
	int OwnerOnlyValue = 11;

	UPROPERTY(Replicated, ReplicationCondition=SkipReplay)
	int SkipReplayValue = 31;

	// The entrypoint C++ executes, returning the compile-success sentinel.
	UFUNCTION()
	int Entry()
	{
		return 42;
	}

	// Observe that the entrypoint returns 42.
	UFUNCTION()
	bool EntryValue()
	{
		return Entry() == 42;
	}

	// Observe that an untouched carrier keeps the declared condition defaults.
	UFUNCTION()
	bool Defaults()
	{
		if (OwnerOnlyValue != 11)
		{
			return false;
		}
		return SkipReplayValue == 31;
	}

	// Observe that overwriting both fields with zero lands at zero.
	UFUNCTION()
	bool ZeroBoundary()
	{
		OwnerOnlyValue = 0;
		SkipReplayValue = 0;

		if (OwnerOnlyValue != 0)
		{
			return false;
		}
		return SkipReplayValue == 0;
	}
}
/** @end */

/**
 * @begin replicated-properties-and-lifetime-list
 * @summary Replicated lifetime metadata: plain Net, RepNotify Health, OwnerOnly ammo and SkipReplay frame. C++ compiles the class and checks CPF_Net plus the conditions, so the UPROPERTY names are part of the contract and are kept.
 * @topic Deferred
 */
UCLASS()
class ACoverageNetworkingReplicationActor : AActor
{
	default SetReplicates(true);

	UPROPERTY(Replicated)
	int ReplicatedScore = 0;

	UPROPERTY(ReplicatedUsing=OnRep_Health)
	float Health = 100.0;

	UPROPERTY(Replicated, ReplicationCondition=OwnerOnly)
	int OwnerOnlyAmmo = 30;

	UPROPERTY(Replicated, ReplicationCondition=SkipReplay)
	int SkipReplayFrame = 7;

	// RepNotify for Health; C++ only requires the function to exist.
	UFUNCTION()
	void OnRep_Health()
	{
	}

	// Observe that an untouched actor keeps the declared replicated defaults.
	UFUNCTION()
	bool Defaults()
	{
		if (ReplicatedScore != 0)
		{
			return false;
		}
		if (Health != 100.0)
		{
			return false;
		}
		if (OwnerOnlyAmmo != 30)
		{
			return false;
		}
		return SkipReplayFrame == 7;
	}

	// Observe that zeroing every replicated field and running the notify lands at zero.
	UFUNCTION()
	bool ZeroBoundary()
	{
		ReplicatedScore = 0;
		Health = 0.0;
		OwnerOnlyAmmo = 0;
		SkipReplayFrame = 0;
		OnRep_Health();

		if (ReplicatedScore != 0)
		{
			return false;
		}
		if (Health != 0.0)
		{
			return false;
		}
		if (OwnerOnlyAmmo != 0)
		{
			return false;
		}
		return SkipReplayFrame == 0;
	}
}
/** @end */

/**
 * @begin replicated-properties-with-defaults
 * @summary Replicated CDO defaults for health, speed, alive, player name and score. C++ compiles the class and checks those values, so the UPROPERTY names are part of the contract and are kept verbatim. The observers cover the CDO.
 * @topic Deferred
 */
UCLASS()
class ACoverageNetworkingDefaultsActor : AActor
{
	default SetReplicates(true);

	UPROPERTY(Replicated)
	int Health = 100;

	UPROPERTY(Replicated)
	float Speed = 600.0f;

	UPROPERTY(Replicated)
	bool bIsAlive = true;

	UPROPERTY(Replicated)
	FString PlayerName = "DefaultPlayer";

	UPROPERTY(ReplicatedUsing=OnRep_Score)
	int Score = 0;

	// RepNotify for Score; C++ only requires the function to exist.
	UFUNCTION()
	void OnRep_Score()
	{
	}

	// Observe that an untouched actor keeps the replicated CDO defaults.
	UFUNCTION()
	bool CDODefaults()
	{
		if (Health != 100)
		{
			return false;
		}
		if (Speed != 600.0f)
		{
			return false;
		}
		if (!bIsAlive)
		{
			return false;
		}
		if (PlayerName != "DefaultPlayer")
		{
			return false;
		}
		return Score == 0;
	}

	/*
	 * Observe that clearing alive and zeroing score through the notify lands at the
	 * false/empty boundary.
	 */
	UFUNCTION()
	bool FalseAliveBoundary()
	{
		bIsAlive = false;
		Score = 0;
		OnRep_Score();

		if (bIsAlive)
		{
			return false;
		}
		return Score == 0;
	}
}
/** @end */

/**
 * @begin rpc-reliability-variations
 * @summary Server, Client and NetMulticast RPCs in both reliable and Unreliable forms. C++ compiles the class and checks the six entry points, so those names are part of the contract and are kept verbatim. The observer covers a.
 * @topic Deferred
 */
UCLASS()
class ACoverageNetworkingRPCReliabilityActor : AActor
{
	default SetReplicates(true);

	// Reliable Server RPC with no Unreliable specifier.
	UFUNCTION(Server)
	void ServerReliableExplicit()
	{
	}

	// Unreliable Server RPC.
	UFUNCTION(Server, Unreliable)
	void ServerUnreliable()
	{
	}

	// Reliable Client RPC with no Unreliable specifier.
	UFUNCTION(Client)
	void ClientReliableExplicit()
	{
	}

	// Unreliable Client RPC.
	UFUNCTION(Client, Unreliable)
	void ClientUnreliable()
	{
	}

	// Reliable NetMulticast RPC with no Unreliable specifier.
	UFUNCTION(NetMulticast)
	void MulticastReliableExplicit()
	{
	}

	// Unreliable NetMulticast RPC.
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastUnreliable()
	{
	}

	// Observe that a default-constructed actor is non-null.
	UFUNCTION()
	bool DefaultConstructed()
	{
		ACoverageNetworkingRPCReliabilityActor Actor;
		return Actor != nullptr;
	}
}
/** @end */

/**
 * @begin rpc-with-parameters
 * @summary RPCs with typed parameters and a validation companion. C++ compiles the class and checks the signatures, so those names are part of the contract and are kept verbatim. The observers cover negative damage, a null target.
 * @topic Deferred
 */
UCLASS()
class ACoverageNetworkingRPCParamsActor : AActor
{
	default SetReplicates(true);

	// Server RPC taking one integer.
	UFUNCTION(Server)
	void ServerActionWithInt(int Value)
	{
	}

	// Server RPC taking an integer, a rate and a location.
	UFUNCTION(Server)
	void ServerActionWithMultipleParams(int Value, float Rate, FVector Location)
	{
	}

	// Client RPC taking a string message.
	UFUNCTION(Client)
	void ClientNotifyWithString(FString Message)
	{
	}

	// Unreliable NetMulticast RPC taking a location and a rotation.
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastEventWithLocation(FVector Location, FRotator Rotation)
	{
	}

	// Server WithValidation RPC taking damage and a target.
	UFUNCTION(Server, WithValidation)
	void ServerValidatedWithParams(int Damage, AActor Target)
	{
	}

	// Validation companion that accepts non-negative damage and a non-null target.
	UFUNCTION()
	bool ServerValidatedWithParams_Validate(int Damage, AActor Target)
	{
		if (Damage < 0)
		{
			return false;
		}
		return Target != nullptr;
	}

	// Observe that negative damage with a null target is refused.
	UFUNCTION()
	bool ValidateNegativeDamage()
	{
		return ServerValidatedWithParams_Validate(-1, nullptr) == false;
	}

	// Observe that zero damage with a null target is refused.
	UFUNCTION()
	bool ValidateNullTargetBoundary()
	{
		return ServerValidatedWithParams_Validate(0, nullptr) == false;
	}

	// Observe that empty location and empty string payloads are accepted as calls.
	UFUNCTION()
	bool EmptyLocationDefault()
	{
		ServerActionWithMultipleParams(0, 0.0f, FVector::ZeroVector);
		ClientNotifyWithString("");
		return true;
	}
}
/** @end */

/**
 * @begin server-declaration-compiles
 * @summary A Server RPC declaration on a replicating actor. C++ compiles the class and checks that ServerDoAction carries FUNC_Net, FUNC_NetServer and FUNC_NetReliable, so those names are part of the contract and are kept verbatim.
 * @topic Deferred
 */
UCLASS()
class AServerRPCTestActor : AActor
{
	default SetReplicates(true);

	/*
	 * Server RPC entrypoint whose FUNC_Net / FUNC_NetServer / FUNC_NetReliable flags
	 * C++ inspects.
	 */
	UFUNCTION(Server)
	void ServerDoAction()
	{
	}

	// Observe that a default-constructed actor is non-null.
	UFUNCTION()
	bool DefaultConstructed()
	{
		AServerRPCTestActor Actor;
		return Actor != nullptr;
	}
}
/** @end */

/**
 * @begin unreliable-declaration-compiles
 * @summary A Client Unreliable RPC declaration on a replicating actor. C++ compiles the class and checks that ClientUnreliableUpdate carries FUNC_NetClient without FUNC_NetReliable, so those names are part of the contract and are.
 * @topic Deferred
 */
UCLASS()
class AUnreliableRPCTestActor : AActor
{
	default SetReplicates(true);

	// Client Unreliable RPC entrypoint whose flags C++ inspects.
	UFUNCTION(Client, Unreliable)
	void ClientUnreliableUpdate()
	{
	}

	// Observe that a default-constructed actor is non-null.
	UFUNCTION()
	bool DefaultConstructed()
	{
		AUnreliableRPCTestActor Actor;
		return Actor != nullptr;
	}
}
/** @end */

/**
 * @begin with-validation-declaration-compiles
 * @summary A Server WithValidation RPC and its Validate companion. C++ compiles the class and checks FUNC_NetValidate on ServerValidatedAction, so those names are part of the contract and are kept verbatim. The observer covers.
 * @topic Deferred
 */
UCLASS()
class AValidationRPCTestActor : AActor
{
	default SetReplicates(true);

	// Server WithValidation RPC entrypoint whose FUNC_NetValidate flag C++ inspects.
	UFUNCTION(Server, WithValidation)
	void ServerValidatedAction()
	{
	}

	// Validation companion for ServerValidatedAction.
	UFUNCTION()
	bool ServerValidatedAction_Validate()
	{
		return true;
	}

	// Observe that the validation companion returns true.
	UFUNCTION()
	bool ValidateTrue()
	{
		return ServerValidatedAction_Validate();
	}
}
/** @end */

/**
 * @begin world-game-state-and-server-travel-surface
 * @summary UWorld.GetGameState and UWorld.ServerTravel as a compile-visible surface. C++ compiles the module and looks up QueryWorldGameState and QueryServerTravelSurface by name, so those names are part of the contract and are.
 */
namespace NetTest
{
	// Read GameState twice from a world and compare the two handles.
	UFUNCTION()
	bool QueryWorldGameState(UWorld World)
	{
		if (World == null)
		{
			return false;
		}

		AGameStateBase GameState = World.GetGameState();
		return GameState == World.GetGameState();
	}

	// Invoke ServerTravel on a world.
	UFUNCTION()
	bool QueryServerTravelSurface(UWorld World)
	{
		if (World == null)
		{
			return false;
		}

		return World.ServerTravel("/Game/Maps/NetworkingCoverage", false, true);
	}

	// Observe that a null world is refused by the GameState query.
	UFUNCTION()
	bool NullWorldGameState()
	{
		return QueryWorldGameState(null) == false;
	}

	// Observe that a null world is refused by the ServerTravel query.
	UFUNCTION()
	bool NullWorldServerTravel()
	{
		return QueryServerTravelSurface(null) == false;
	}
}
/** @end */

/**
 * @begin world-net-mode-query-is-visible
 * @summary UWorld.GetNetMode as a compile-visible helper. C++ compiles the module and looks up IsNetMode by name, so that name is part of the contract and is kept verbatim. The observers cover a null world against Standalone and.
 * @topic Deferred
 */
namespace NetTest
{
	// Compare a world's net mode with a baseline enumerator.
	UFUNCTION()
	bool IsNetMode(UWorld World, ENetMode BaselineMode)
	{
		if (World == null)
		{
			return false;
		}
		return World.GetNetMode() == BaselineMode;
	}

	// Observe that a null world does not match Standalone.
	UFUNCTION()
	bool NullWorld()
	{
		return IsNetMode(null, ENetMode::NM_Standalone) == false;
	}

	// Observe that a null world does not match Client.
	UFUNCTION()
	bool NullClientBoundary()
	{
		return IsNetMode(null, ENetMode::NM_Client) == false;
	}
}
/** @end */
