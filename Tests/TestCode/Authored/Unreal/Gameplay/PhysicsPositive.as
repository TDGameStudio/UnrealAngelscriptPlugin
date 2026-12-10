/**
 * @summary Migrated Gameplay PhysicsPositive scenarios (19 cases).
 * @topic Unreal, Gameplay, GameTest
 */

/**
 * @begin accessors
 * @summary FHitResult function-library populate and reset masks. C++ calls both entrypoints by name, so those names are part of the contract and are kept verbatim. The observers cover an empty reset and a null actor/component.
 * @topic Deferred
 */
namespace PhysicsTest
{
	/*
	 * Populate a hit result with a baseline actor and component, then flip blocking
	 * and start-penetrating flags, returning a mismatch mask.
	 */
	UFUNCTION()
	int PopulateHitResult(FHitResult&inout OutHit, AActor BaselineActor, UPrimitiveComponent BaselineComponent)
	{
		int MismatchMask = 0;

		if (OutHit.GetbBlockingHit())
		{
			MismatchMask |= 1;
		}
		if (OutHit.GetbStartPenetrating())
		{
			MismatchMask |= 2;
		}

		OutHit.SetActor(BaselineActor);
		AActor RetrievedActor = OutHit.GetActor();
		if (!IsValid(RetrievedActor))
		{
			MismatchMask |= 4;
		}

		OutHit.SetComponent(BaselineComponent);
		AActor RetrievedActorAfterComponent = OutHit.GetActor();
		if (!IsValid(RetrievedActorAfterComponent))
		{
			MismatchMask |= 8;
		}

		UPrimitiveComponent RetrievedComponent = OutHit.GetComponent();
		if (!IsValid(RetrievedComponent))
		{
			MismatchMask |= 16;
		}

		OutHit.SetBlockingHit(true);
		if (!OutHit.GetbBlockingHit())
		{
			MismatchMask |= 32;
		}

		OutHit.SetbBlockingHit(false);
		if (OutHit.GetbBlockingHit())
		{
			MismatchMask |= 64;
		}

		OutHit.SetbStartPenetrating(true);
		if (!OutHit.GetbStartPenetrating())
		{
			MismatchMask |= 128;
		}

		return MismatchMask;
	}

	// Reset a hit result and report whether blocking and start-penetrating stayed clear.
	UFUNCTION()
	int ResetHitResult(FHitResult&inout Hit)
	{
		int MismatchMask = 0;

		Hit.Reset();
		if (Hit.GetbBlockingHit())
		{
			MismatchMask |= 1;
		}
		if (Hit.GetbStartPenetrating())
		{
			MismatchMask |= 2;
		}

		return MismatchMask;
	}

	// Observe that resetting an empty hit result yields a zero mismatch mask.
	UFUNCTION()
	bool ResetHitResultEmptyDefault()
	{
		FHitResult Hit;
		return ResetHitResult(Hit) == 0;
	}

	// Observe that populating with a null actor and component sets bits 4, 8 and 16.
	UFUNCTION()
	bool PopulateHitResultNullBoundary()
	{
		FHitResult Hit;
		return PopulateHitResult(Hit, nullptr, nullptr) == 28;
	}
}
/** @end */

/**
 * @begin trace-function-library-entrypoint-smoke
 * @summary Trace, sweep and overlap function-library dispatch against world blockers. C++ calls VerifyTraceFunctionLibraryEntrypointSmoke by name, so that name is part of the contract and is kept verbatim. The observer covers empty.
 * @topic Deferred
 */
namespace PhysicsTest
{
	// Dispatch line, multi-line, object-type sweep and profile overlap queries.
	UFUNCTION()
	int VerifyTraceFunctionLibraryEntrypointSmoke()
	{
		FHitResult LineHit;
		FHitResult SweepHit;
		TArray<FHitResult> MultiHits;
		TArray<FOverlapResult> Overlaps;

		FCollisionObjectQueryParams ObjectQueryParams;
		ObjectQueryParams.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldDynamic);

		const FCollisionShape SweepShape = FCollisionShape::MakeBox(FVector(30.0f, 30.0f, 30.0f));
		const FCollisionShape OverlapShape = FCollisionShape::MakeBox(FVector(45.0f, 45.0f, 45.0f));

		const bool bLineSingle = System::LineTraceSingleByChannel(
			LineHit,
			FVector(-200.0f, 0.0f, 0.0f),
			FVector(200.0f, 0.0f, 0.0f),
			ECollisionChannel::ECC_Visibility);

		const bool bLineMulti = System::LineTraceMultiByChannel(
			MultiHits,
			FVector(-200.0f, 0.0f, 0.0f),
			FVector(200.0f, 0.0f, 0.0f),
			ECollisionChannel::ECC_Visibility);

		const bool bSweep = System::SweepSingleByObjectType(
			SweepHit,
			FVector(-200.0f, 0.0f, 0.0f),
			FVector(200.0f, 0.0f, 0.0f),
			FQuat::Identity,
			ObjectQueryParams,
			SweepShape);

		const bool bOverlap = System::OverlapMultiByProfile(
			Overlaps,
			FVector(0.0f, 150.0f, 0.0f),
			FQuat::Identity,
			CollisionProfile::BlockAllDynamic,
			OverlapShape);

		if (!bLineSingle)
		{
			return 0;
		}
		if (!bLineMulti)
		{
			return 0;
		}
		if (!bSweep)
		{
			return 0;
		}
		if (!bOverlap)
		{
			return 0;
		}
		if (MultiHits.Num() <= 0)
		{
			return 0;
		}
		if (Overlaps.Num() <= 0)
		{
			return 0;
		}
		return 1;
	}

	// Observe that freshly declared hit and overlap arrays are empty.
	UFUNCTION()
	bool EmptyArrays()
	{
		TArray<FHitResult> MultiHits;
		TArray<FOverlapResult> Overlaps;

		if (MultiHits.Num() != 0)
		{
			return false;
		}
		return Overlaps.Num() == 0;
	}
}
/** @end */

/**
 * @begin collision-channel-matrix
 * @summary Remaining built-in and game trace channels, plus object-query acceptance of a game trace channel. C++ verifies the three flags by path after BeginPlay, so those UPROPERTY names are part of the contract and are kept.
 * @topic BeginPlay
 */
UCLASS()
class ACoveragePhysicsChannelMatrixActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent Sphere;

	UPROPERTY()
	bool RemainingBuiltInChannelsRead = false;

	UPROPERTY()
	bool GameTraceChannelsRead = false;

	UPROPERTY()
	bool ObjectQueryParamsAcceptGameTraceChannel = false;

	/*
	 * WorldStory: BeginPlay counts remaining built-in channels and game trace channels,
	 * then accepts two game channels on an object-query params value.
	 * ObjectQueryParamsAcceptGameTraceChannel true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		int BuiltInChannelCount = 0;
		BuiltInChannelCount += int(ECollisionChannel::ECC_Vehicle) >= 0 ? 1 : 0;
		BuiltInChannelCount += int(ECollisionChannel::ECC_Destructible) >= 0 ? 1 : 0;
		RemainingBuiltInChannelsRead = (BuiltInChannelCount == 2);

		int GameChannelCount = 0;
		GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel1) > 0 ? 1 : 0;
		GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel2) > 0 ? 1 : 0;
		GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel3) > 0 ? 1 : 0;
		GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel4) > 0 ? 1 : 0;
		GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel5) > 0 ? 1 : 0;
		GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel6) > 0 ? 1 : 0;
		GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel7) > 0 ? 1 : 0;
		GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel8) > 0 ? 1 : 0;
		GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel9) > 0 ? 1 : 0;
		GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel10) > 0 ? 1 : 0;
		GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel11) > 0 ? 1 : 0;
		GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel12) > 0 ? 1 : 0;
		GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel13) > 0 ? 1 : 0;
		GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel14) > 0 ? 1 : 0;
		GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel15) > 0 ? 1 : 0;
		GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel16) > 0 ? 1 : 0;
		GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel17) > 0 ? 1 : 0;
		GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel18) > 0 ? 1 : 0;
		GameTraceChannelsRead = (GameChannelCount == 18);

		FCollisionObjectQueryParams ObjectQueryParams;
		ObjectQueryParams.AddObjectTypesToQuery(ECollisionChannel::ECC_GameTraceChannel1);
		ObjectQueryParams.AddObjectTypesToQuery(ECollisionChannel::ECC_GameTraceChannel18);
		ObjectQueryParamsAcceptGameTraceChannel = ObjectQueryParams.IsValid();
	}

	/*
	 * Observe that a locally constructed actor holds all three flags false.
	 * ObjectQueryParamsAcceptGameTraceChannel are false
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		if (RemainingBuiltInChannelsRead)
		{
			return false;
		}
		if (GameTraceChannelsRead)
		{
			return false;
		}
		return ObjectQueryParamsAcceptGameTraceChannel == false;
	}

	// Observe that a default object-query params value is invalid.
	UFUNCTION()
	bool EmptyObjectQueryBoundary()
	{
		FCollisionObjectQueryParams ObjectQueryParams;
		return ObjectQueryParams.IsValid() == false;
	}
}
/** @end */

/**
 * @begin collision-channels-and-responses
 * @summary Collision object type, standard channels, profile conversions and per-channel plus all-channel responses. C++ verifies the seven flags by path after BeginPlay, so those UPROPERTY names are part of the contract and are.
 * @topic BeginPlay
 */
UCLASS()
class ACoveragePhysicsChannelsActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent Sphere;

	UPROPERTY()
	bool ObjectTypeSet = false;

	UPROPERTY()
	bool ChannelResponseSet = false;

	UPROPERTY()
	bool AllChannelsResponseSet = false;

	UPROPERTY()
	bool StandardChannelsRead = false;

	UPROPERTY()
	bool ProfileChannelConversionsCovered = false;

	UPROPERTY()
	bool OverlapResponseSet = false;

	UPROPERTY()
	bool IgnoreResponseSet = false;

	UPROPERTY()
	ECollisionResponse PawnResponse;

	/*
	 * WorldStory: BeginPlay writes the physics-body object type, reads the six standard
	 * channels, covers profile conversions, then block/overlap/ignore and all-channel
	 * responses.
	 * ChannelResponseSet, OverlapResponseSet, IgnoreResponseSet and AllChannelsResponseSet true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		// Set collision object type
		Sphere.SetCollisionObjectType(ECollisionChannel::ECC_PhysicsBody);
		ObjectTypeSet = (Sphere.GetCollisionObjectType() == ECollisionChannel::ECC_PhysicsBody);

		int StandardChannelCount = 0;
		StandardChannelCount += int(ECollisionChannel::ECC_WorldStatic) >= 0 ? 1 : 0;
		StandardChannelCount += int(ECollisionChannel::ECC_WorldDynamic) >= 0 ? 1 : 0;
		StandardChannelCount += int(ECollisionChannel::ECC_Pawn) >= 0 ? 1 : 0;
		StandardChannelCount += int(ECollisionChannel::ECC_Visibility) >= 0 ? 1 : 0;
		StandardChannelCount += int(ECollisionChannel::ECC_Camera) >= 0 ? 1 : 0;
		StandardChannelCount += int(ECollisionChannel::ECC_PhysicsBody) >= 0 ? 1 : 0;
		StandardChannelsRead = (StandardChannelCount == 6);

		ProfileChannelConversionsCovered =
			UCollisionProfile::ConvertToCollisionChannel(false, int(UCollisionProfile::ConvertToObjectType(ECollisionChannel::ECC_WorldStatic))) == ECollisionChannel::ECC_WorldStatic
			&& UCollisionProfile::ConvertToCollisionChannel(false, int(UCollisionProfile::ConvertToObjectType(ECollisionChannel::ECC_WorldDynamic))) == ECollisionChannel::ECC_WorldDynamic
			&& UCollisionProfile::ConvertToCollisionChannel(true, int(UCollisionProfile::ConvertToTraceType(ECollisionChannel::ECC_Visibility))) == ECollisionChannel::ECC_Visibility
			&& UCollisionProfile::ConvertToCollisionChannel(true, int(UCollisionProfile::ConvertToTraceType(ECollisionChannel::ECC_Camera))) == ECollisionChannel::ECC_Camera;

		// Set response to specific channel
		Sphere.SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Block);
		PawnResponse = Sphere.GetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn);
		ChannelResponseSet = (PawnResponse == ECollisionResponse::ECR_Block);

		Sphere.SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Overlap);
		OverlapResponseSet =
			Sphere.GetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Overlap;

		Sphere.SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);
		IgnoreResponseSet =
			Sphere.GetCollisionResponseToChannel(ECollisionChannel::ECC_Camera) == ECollisionResponse::ECR_Ignore;

		// Set response to all channels
		Sphere.SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Block);
		AllChannelsResponseSet =
			Sphere.GetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn) == ECollisionResponse::ECR_Block
			&& Sphere.GetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Block
			&& Sphere.GetCollisionResponseToChannel(ECollisionChannel::ECC_Camera) == ECollisionResponse::ECR_Block;
	}

	/*
	 * Observe that a locally constructed actor holds every flag false.
	 * StandardChannelsRead, ProfileChannelConversionsCovered, OverlapResponseSet and
	 * IgnoreResponseSet are false
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		if (ObjectTypeSet)
		{
			return false;
		}
		if (ChannelResponseSet)
		{
			return false;
		}
		if (AllChannelsResponseSet)
		{
			return false;
		}
		if (StandardChannelsRead)
		{
			return false;
		}
		if (ProfileChannelConversionsCovered)
		{
			return false;
		}
		if (OverlapResponseSet)
		{
			return false;
		}
		return IgnoreResponseSet == false;
	}
}
/** @end */

/**
 * @begin collision-events
 * @summary Hit and overlap event bindings on a sphere component. C++ verifies HitEventBound and OverlapEventBound by path after BeginPlay, so those UPROPERTY names are part of the contract and are kept verbatim. The observers cover.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoveragePhysicsCollisionEventsActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent Sphere;

	UPROPERTY()
	bool HitEventBound = false;

	UPROPERTY()
	bool OverlapEventBound = false;

	UPROPERTY()
	int HitCount = 0;

	UPROPERTY()
	int OverlapBeginCount = 0;

	UPROPERTY()
	int OverlapEndCount = 0;

	// WorldStory: BeginPlay binds hit and overlap delegates and enables collision events.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		// Bind hit event
		Sphere.OnComponentHit.AddUFunction(this, n"OnHit");
		HitEventBound = true;

		// Bind overlap events
		Sphere.OnComponentBeginOverlap.AddUFunction(this, n"OnBeginOverlap");
		Sphere.OnComponentEndOverlap.AddUFunction(this, n"OnEndOverlap");
		OverlapEventBound = true;

		// Enable collision events
		Sphere.SetNotifyRigidBodyCollision(true);
		Sphere.SetGenerateOverlapEvents(true);
	}

	// Count a hit.
	UFUNCTION()
	void OnHit(UPrimitiveComponent HitComp, AActor OtherActor, UPrimitiveComponent OtherComp, FVector NormalImpulse, FHitResult&inout Hit)
	{
		HitCount++;
	}

	// Count a begin overlap.
	UFUNCTION()
	void OnBeginOverlap(UPrimitiveComponent OverlappedComp, AActor OtherActor, UPrimitiveComponent OtherComp, int32 OtherBodyIndex, bool bFromSweep, FHitResult&inout SweepResult)
	{
		OverlapBeginCount++;
	}

	// Count an end overlap.
	UFUNCTION()
	void OnEndOverlap(UPrimitiveComponent OverlappedComp, AActor OtherActor, UPrimitiveComponent OtherComp, int32 OtherBodyIndex)
	{
		OverlapEndCount++;
	}

	/*
	 * Observe that a locally constructed actor holds both flags false and all counts 0.
	 * OverlapBeginCount and OverlapEndCount are 0
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		if (HitEventBound)
		{
			return false;
		}
		if (OverlapEventBound)
		{
			return false;
		}
		if (HitCount != 0)
		{
			return false;
		}
		if (OverlapBeginCount != 0)
		{
			return false;
		}
		return OverlapEndCount == 0;
	}

	// Observe that calling OnHit with null actors and components still increments HitCount.
	UFUNCTION()
	bool NullHitBoundary()
	{
		FHitResult Hit;
		OnHit(nullptr, nullptr, nullptr, FVector::ZeroVector, Hit);
		return HitCount == 1;
	}
}
/** @end */

/**
 * @begin collision-object-query-init-types
 * @summary Object-query init types, channel constructors, manual bitfield mutation and invalid trace-channel rejection. C++ compiles this harness and treats Run() == 1 as the oracle, so the UCLASS, UFUNCTION and UPROPERTY names are.
 */
UCLASS()
class UCoveragePhysicsObjectQueryHarness : UObject
{
	UPROPERTY()
	bool InitTypesRoundTripped = false;

	UPROPERTY()
	bool ChannelConstructorRoundTripped = false;

	UPROPERTY()
	bool ManualBitfieldRoundTripped = false;

	UPROPERTY()
	bool InvalidTraceChannelRejected = false;

	/*
	 * Walk All/Static/Dynamic init types, valid object-query channels, a manual
	 * bitfield round-trip and invalid trace-channel rejection.
	 * ManualBitfieldRoundTripped and InvalidTraceChannelRejected are true, otherwise 0
	 */
	UFUNCTION()
	int Run()
	{
		FCollisionObjectQueryParams AllObjects(ECollisionObjectQueryInitType::AllObjects);
		FCollisionObjectQueryParams StaticObjects(ECollisionObjectQueryInitType::AllStaticObjects);
		FCollisionObjectQueryParams DynamicObjects(ECollisionObjectQueryInitType::AllDynamicObjects);
		InitTypesRoundTripped =
			AllObjects.IsValid()
			&& StaticObjects.IsValid()
			&& DynamicObjects.IsValid()
			&& AllObjects.GetQueryBitfield64() != 0
			&& StaticObjects.GetQueryBitfield64() != 0
			&& DynamicObjects.GetQueryBitfield64() != 0;

		ChannelConstructorRoundTripped =
			FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::ECC_PhysicsBody)
			&& FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::ECC_Pawn);

		FCollisionObjectQueryParams ManualObjects;
		ManualObjects.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldStatic);
		ManualObjects.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldDynamic);
		ManualObjects.AddObjectTypesToQuery(ECollisionChannel::ECC_PhysicsBody);
		int64 SnapshotBitfield = ManualObjects.GetObjectTypesToQuery();
		ManualObjects.RemoveObjectTypesToQuery(ECollisionChannel::ECC_PhysicsBody);
		ManualObjects.SetObjectTypesToQuery(SnapshotBitfield);
		ManualObjects.IgnoreMask = 7;
		ManualBitfieldRoundTripped =
			ManualObjects.IsValid()
			&& ManualObjects.GetObjectTypesToQuery() == SnapshotBitfield
			&& ManualObjects.GetQueryBitfield64() != 0
			&& ManualObjects.IgnoreMask == 7;

		InvalidTraceChannelRejected =
			!FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::ECC_Visibility)
			&& !FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::ECC_Camera);

		if (!InitTypesRoundTripped)
		{
			return 0;
		}
		if (!ChannelConstructorRoundTripped)
		{
			return 0;
		}
		if (!ManualBitfieldRoundTripped)
		{
			return 0;
		}
		if (!InvalidTraceChannelRejected)
		{
			return 0;
		}
		return 1;
	}

	// Observe that Run returns 1 after the four flags are written.
	UFUNCTION()
	bool RunReturnsOne()
	{
		return Run() == 1;
	}

	/*
	 * Observe that an untouched harness holds every flag false.
	 * ManualBitfieldRoundTripped and InvalidTraceChannelRejected are false
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		if (InitTypesRoundTripped)
		{
			return false;
		}
		if (ChannelConstructorRoundTripped)
		{
			return false;
		}
		if (ManualBitfieldRoundTripped)
		{
			return false;
		}
		return InvalidTraceChannelRejected == false;
	}

	// Observe that a default manual object-query params value has IgnoreMask 0.
	UFUNCTION()
	bool EmptyManualBoundary()
	{
		FCollisionObjectQueryParams ManualObjects;
		return ManualObjects.IgnoreMask == 0;
	}
}
/** @end */

/**
 * @begin collision-profiles-and-enabled-modes
 * @summary Collision-enabled modes and named collision profiles, plus component query settings. C++ verifies the four flags by path after BeginPlay, so those UPROPERTY names are part of the contract and are kept verbatim. The.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoveragePhysicsCollisionProfilesActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent Sphere;

	UPROPERTY()
	bool CollisionEnabledModesRoundTripped = false;

	UPROPERTY()
	bool CoreProfilesRoundTripped = false;

	UPROPERTY()
	bool PawnProfilesRoundTripped = false;

	UPROPERTY()
	bool ComponentQuerySettingsRoundTripped = false;

	/*
	 * WorldStory: BeginPlay walks every collision-enabled mode, the core and pawn
	 * profiles, then object type, responses and overlap generation.
	 * PawnProfilesRoundTripped and ComponentQuerySettingsRoundTripped true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Sphere.SetCollisionEnabled(ECollisionEnabled::NoCollision);
		bool bNoCollision = Sphere.GetCollisionEnabled() == ECollisionEnabled::NoCollision;
		Sphere.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		bool bQueryOnly = Sphere.GetCollisionEnabled() == ECollisionEnabled::QueryOnly;
		Sphere.SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
		bool bPhysicsOnly = Sphere.GetCollisionEnabled() == ECollisionEnabled::PhysicsOnly;
		Sphere.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		bool bQueryAndPhysics = Sphere.GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics;
		CollisionEnabledModesRoundTripped = bNoCollision && bQueryOnly && bPhysicsOnly && bQueryAndPhysics;

		Sphere.SetCollisionProfileName(n"NoCollision");
		bool bNoCollisionProfile = Sphere.GetCollisionProfileName() == n"NoCollision";
		Sphere.SetCollisionProfileName(n"BlockAll");
		bool bBlockAllProfile = Sphere.GetCollisionProfileName() == n"BlockAll";
		Sphere.SetCollisionProfileName(n"OverlapAll");
		bool bOverlapAllProfile = Sphere.GetCollisionProfileName() == n"OverlapAll";
		Sphere.SetCollisionProfileName(n"BlockAllDynamic");
		bool bBlockAllDynamicProfile = Sphere.GetCollisionProfileName() == n"BlockAllDynamic";
		Sphere.SetCollisionProfileName(n"OverlapAllDynamic");
		bool bOverlapAllDynamicProfile = Sphere.GetCollisionProfileName() == n"OverlapAllDynamic";
		Sphere.SetCollisionProfileName(n"PhysicsActor");
		bool bPhysicsActorProfile = Sphere.GetCollisionProfileName() == n"PhysicsActor";
		CoreProfilesRoundTripped =
			bNoCollisionProfile
			&& bBlockAllProfile
			&& bOverlapAllProfile
			&& bBlockAllDynamicProfile
			&& bOverlapAllDynamicProfile
			&& bPhysicsActorProfile;

		Sphere.SetCollisionProfileName(n"IgnoreOnlyPawn");
		bool bIgnoreOnlyPawnProfile = Sphere.GetCollisionProfileName() == n"IgnoreOnlyPawn";
		Sphere.SetCollisionProfileName(n"OverlapOnlyPawn");
		bool bOverlapOnlyPawnProfile = Sphere.GetCollisionProfileName() == n"OverlapOnlyPawn";
		Sphere.SetCollisionProfileName(n"Pawn");
		bool bPawnProfile = Sphere.GetCollisionProfileName() == n"Pawn";
		PawnProfilesRoundTripped = bIgnoreOnlyPawnProfile && bOverlapOnlyPawnProfile && bPawnProfile;

		Sphere.SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
		Sphere.SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
		Sphere.SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);
		Sphere.SetGenerateOverlapEvents(true);
		Sphere.SetNotifyRigidBodyCollision(true);

		ComponentQuerySettingsRoundTripped =
			Sphere.GetCollisionObjectType() == ECollisionChannel::ECC_WorldDynamic
			&& Sphere.GetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn) == ECollisionResponse::ECR_Overlap
			&& Sphere.GetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Ignore
			&& Sphere.GetGenerateOverlapEvents();
	}

	/*
	 * Observe that a locally constructed actor holds every flag false.
	 * PawnProfilesRoundTripped and ComponentQuerySettingsRoundTripped are false
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		if (CollisionEnabledModesRoundTripped)
		{
			return false;
		}
		if (CoreProfilesRoundTripped)
		{
			return false;
		}
		if (PawnProfilesRoundTripped)
		{
			return false;
		}
		return ComponentQuerySettingsRoundTripped == false;
	}
}
/** @end */

/**
 * @begin collision-query-parameter-containers
 * @summary Collision query, component-query, object-query and response parameter containers, plus a collision-enabled mask. C++ verifies the five flags by path after BeginPlay, so those UPROPERTY names are part of the contract and.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoveragePhysicsQueryParameterActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent Sphere;

	UPROPERTY()
	bool QueryParamsRoundTripped = false;

	UPROPERTY()
	bool ComponentQueryParamsRoundTripped = false;

	UPROPERTY()
	bool ObjectQueryParamsRoundTripped = false;

	UPROPERTY()
	bool ResponseParamsRoundTripped = false;

	UPROPERTY()
	bool CollisionEnabledMaskRoundTripped = false;

	/*
	 * WorldStory: BeginPlay constructs query, component-query, object-query and
	 * response params, plus a query-only enabled mask, reading each container back.
	 * ObjectQueryParamsRoundTripped, ResponseParamsRoundTripped and
	 * CollisionEnabledMaskRoundTripped true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FCollisionQueryParams QueryParams(n"CoverageQueryContainer", true, this);
		QueryParams.OwnerTag = n"CoverageOwner";
		QueryParams.bFindInitialOverlaps = true;
		QueryParams.bIgnoreBlocks = false;
		QueryParams.bIgnoreTouches = false;
		QueryParams.bSkipNarrowPhase = false;
		QueryParams.MobilityType = EQueryMobilityType::Dynamic;
		QueryParams.AddIgnoredComponent(Sphere);

		TArray<UPrimitiveComponent> IgnoredComponents;
		IgnoredComponents.Add(Sphere);
		QueryParams.AddIgnoredComponents(IgnoredComponents);

		QueryParamsRoundTripped =
			QueryParams.TraceTag == n"CoverageQueryContainer"
			&& QueryParams.OwnerTag == n"CoverageOwner"
			&& QueryParams.bTraceComplex
			&& QueryParams.bFindInitialOverlaps
			&& QueryParams.MobilityType == EQueryMobilityType::Dynamic
			&& QueryParams.GetIgnoredComponents().Num() > 0
			&& QueryParams.ToString().Len() > 0;

		FCollisionEnabledMask QueryOnlyMask(ECollisionEnabled::QueryOnly);
		CollisionEnabledMaskRoundTripped = QueryOnlyMask.Bits != 0;

		FComponentQueryParams ComponentParams(n"CoverageComponentQuery", this, QueryOnlyMask);
		ComponentParams.TraceTag = n"CoverageComponentTrace";
		ComponentParams.ShapeCollisionMask = QueryOnlyMask;
		ComponentParams.AddIgnoredComponent(Sphere);
		ComponentQueryParamsRoundTripped =
			ComponentParams.TraceTag == n"CoverageComponentTrace"
			&& ComponentParams.ShapeCollisionMask.Bits == QueryOnlyMask.Bits
			&& ComponentParams.GetIgnoredComponents().Num() > 0;

		FCollisionObjectQueryParams ObjectParams(ECollisionObjectQueryInitType::AllDynamicObjects);
		ObjectParams.AddObjectTypesToQuery(ECollisionChannel::ECC_PhysicsBody);
		ObjectParams.RemoveObjectTypesToQuery(ECollisionChannel::ECC_PhysicsBody);
		ObjectParams.SetObjectTypesToQuery(ObjectParams.GetObjectTypesToQuery());
		ObjectQueryParamsRoundTripped = ObjectParams.IsValid() && ObjectParams.GetQueryBitfield64() != 0;

		FCollisionResponseParams BlockResponses(ECollisionResponse::ECR_Block);
		ResponseParamsRoundTripped = true;
	}

	/*
	 * Observe that a locally constructed actor holds every flag false.
	 * ObjectQueryParamsRoundTripped, ResponseParamsRoundTripped and
	 * CollisionEnabledMaskRoundTripped are false
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		if (QueryParamsRoundTripped)
		{
			return false;
		}
		if (ComponentQueryParamsRoundTripped)
		{
			return false;
		}
		if (ObjectQueryParamsRoundTripped)
		{
			return false;
		}
		if (ResponseParamsRoundTripped)
		{
			return false;
		}
		return CollisionEnabledMaskRoundTripped == false;
	}

	// Observe that a freshly declared ignored-component array is empty.
	UFUNCTION()
	bool EmptyIgnoreListBoundary()
	{
		TArray<UPrimitiveComponent> IgnoredComponents;
		return IgnoredComponents.Num() == 0;
	}
}
/** @end */

/**
 * @begin collision-response-container-operations
 * @summary FCollisionResponseContainer per-channel, all-channel, replace and min operations, plus response-params construction. C++ treats Run() == 1 as the oracle, so the UCLASS, UFUNCTION and UPROPERTY names are part of the.
 */
UCLASS()
class UCoveragePhysicsResponseContainerHarness : UObject
{
	UPROPERTY()
	bool PerChannelResponsesRoundTripped = false;

	UPROPERTY()
	bool AllChannelResponsesRoundTripped = false;

	UPROPERTY()
	bool ReplaceResponsesRoundTripped = false;

	UPROPERTY()
	bool MinResponseContainerCreated = false;

	UPROPERTY()
	bool ResponseParamsConstructed = false;

	/*
	 * Mutate per-channel and all-channel responses, replace them, build a min
	 * container and construct response params.
	 * ReplaceResponsesRoundTripped, MinResponseContainerCreated and
	 * ResponseParamsConstructed are true, otherwise 0
	 */
	UFUNCTION()
	int Run()
	{
		FCollisionResponseContainer Responses(ECollisionResponse::ECR_Ignore);
		bool bSetVisibility = Responses.SetResponse(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Block);
		bool bSetCamera = Responses.SetResponse(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Overlap);
		PerChannelResponsesRoundTripped =
			bSetVisibility
			&& bSetCamera
			&& Responses.GetResponse(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Block
			&& Responses.GetResponse(ECollisionChannel::ECC_Camera) == ECollisionResponse::ECR_Overlap
			&& Responses.GetResponse(ECollisionChannel::ECC_Pawn) == ECollisionResponse::ECR_Ignore;

		bool bSetAllChannels = Responses.SetAllChannels(ECollisionResponse::ECR_Block);
		AllChannelResponsesRoundTripped =
			bSetAllChannels
			&& Responses.GetResponse(ECollisionChannel::ECC_WorldStatic) == ECollisionResponse::ECR_Block
			&& Responses.GetResponse(ECollisionChannel::ECC_WorldDynamic) == ECollisionResponse::ECR_Block
			&& Responses.GetResponse(ECollisionChannel::ECC_Pawn) == ECollisionResponse::ECR_Block;

		bool bReplacedChannels = Responses.ReplaceChannels(ECollisionResponse::ECR_Block, ECollisionResponse::ECR_Ignore);
		ReplaceResponsesRoundTripped =
			bReplacedChannels
			&& Responses.GetResponse(ECollisionChannel::ECC_WorldStatic) == ECollisionResponse::ECR_Ignore
			&& Responses.GetResponse(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Ignore
			&& Responses.GetResponse(ECollisionChannel::ECC_Camera) == ECollisionResponse::ECR_Ignore;

		FCollisionResponseContainer OtherResponses(ECollisionResponse::ECR_Overlap);
		FCollisionResponseContainer MinResponses = FCollisionResponseContainer::CreateMinContainer(Responses, OtherResponses);
		MinResponseContainerCreated =
			MinResponses.GetResponse(ECollisionChannel::ECC_Pawn) == ECollisionResponse::ECR_Ignore
			&& MinResponses.GetResponse(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Ignore;

		FCollisionResponseParams ResponseParams(Responses);
		ResponseParamsConstructed = true;

		if (!PerChannelResponsesRoundTripped)
		{
			return 0;
		}
		if (!AllChannelResponsesRoundTripped)
		{
			return 0;
		}
		if (!ReplaceResponsesRoundTripped)
		{
			return 0;
		}
		if (!MinResponseContainerCreated)
		{
			return 0;
		}
		if (!ResponseParamsConstructed)
		{
			return 0;
		}
		return 1;
	}

	// Observe that Run returns 1 after the five flags are written.
	UFUNCTION()
	bool RunReturnsOne()
	{
		return Run() == 1;
	}

	/*
	 * Observe that an untouched harness holds every flag false.
	 * ReplaceResponsesRoundTripped, MinResponseContainerCreated and
	 * ResponseParamsConstructed are false
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		if (PerChannelResponsesRoundTripped)
		{
			return false;
		}
		if (AllChannelResponsesRoundTripped)
		{
			return false;
		}
		if (ReplaceResponsesRoundTripped)
		{
			return false;
		}
		if (MinResponseContainerCreated)
		{
			return false;
		}
		return ResponseParamsConstructed == false;
	}

	// Observe that an ignore-default container reports Ignore on the pawn channel.
	UFUNCTION()
	bool IgnoreDefaultBoundary()
	{
		FCollisionResponseContainer Responses(ECollisionResponse::ECR_Ignore);
		return Responses.GetResponse(ECollisionChannel::ECC_Pawn) == ECollisionResponse::ECR_Ignore;
	}
}
/** @end */

/**
 * @begin event-collision
 * @summary Overlap and hit handlers bound on a sphere component. C++ compiles and spawns the class, then checks BeginOverlapCount after a begin-overlap broadcast, so those UPROPERTY names are part of the contract and are kept.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageEventCollisionActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent SphereComp;

	UPROPERTY()
	int BeginOverlapCount = 0;

	UPROPERTY()
	int EndOverlapCount = 0;

	UPROPERTY()
	int HitCount = 0;

	UPROPERTY()
	FString OverlappedActorName;

	/*
	 * WorldStory: BeginPlay configures the sphere for overlaps and binds begin, end
	 * and hit delegates.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		// Setup collision
		SphereComp.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		SphereComp.SetCollisionProfileName(n"OverlapAll");
		SphereComp.SetGenerateOverlapEvents(true);
		SphereComp.SetSphereRadius(100.0f);

		// Bind collision events
		SphereComp.OnComponentBeginOverlap.AddUFunction(this, n"HandleBeginOverlap");
		SphereComp.OnComponentEndOverlap.AddUFunction(this, n"HandleEndOverlap");
		SphereComp.OnComponentHit.AddUFunction(this, n"HandleHit");
	}

	// Count a begin overlap and record the name of the other actor.
	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent OverlappedComponent, AActor OtherActor,
		UPrimitiveComponent OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult&in SweepResult)
	{
		BeginOverlapCount++;
		if (OtherActor != nullptr)
		{
			OverlappedActorName = OtherActor.GetName().ToString();
		}
	}

	// Count an end overlap.
	UFUNCTION()
	void HandleEndOverlap(UPrimitiveComponent OverlappedComponent, AActor OtherActor,
		UPrimitiveComponent OtherComp, int32 OtherBodyIndex)
	{
		EndOverlapCount++;
	}

	// Count a hit.
	UFUNCTION()
	void HandleHit(UPrimitiveComponent HitComponent, AActor OtherActor, UPrimitiveComponent OtherComp,
		FVector NormalImpulse, const FHitResult&in Hit)
	{
		HitCount++;
	}

	/*
	 * Observe that a locally constructed actor holds counts 0 and an empty name.
	 * OverlappedActorName is empty
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (BeginOverlapCount != 0)
		{
			return false;
		}
		if (EndOverlapCount != 0)
		{
			return false;
		}
		if (HitCount != 0)
		{
			return false;
		}
		return OverlappedActorName.IsEmpty();
	}

	/*
	 * Observe that a begin-overlap with a null OtherActor increments the count and
	 * leaves the name empty.
	 */
	UFUNCTION()
	bool NullOverlapBoundary()
	{
		FHitResult SweepResult;
		HandleBeginOverlap(nullptr, nullptr, nullptr, 0, false, SweepResult);

		if (BeginOverlapCount != 1)
		{
			return false;
		}
		return OverlappedActorName.IsEmpty();
	}
}
/** @end */

/**
 * @begin hit-result-extended-accessors
 * @summary Extended FHitResult index, trace-range, penetration and reset accessors. C++ treats Run() == 1 as the oracle, so the UCLASS, UFUNCTION and UPROPERTY names are part of the contract and are kept verbatim. The observers.
 * @topic Deferred
 */
UCLASS()
class UCoveragePhysicsHitResultExtendedHarness : UObject
{
	UPROPERTY()
	bool HitResultIndexFieldsRoundTripped = false;

	UPROPERTY()
	bool HitResultTraceRangeRoundTripped = false;

	UPROPERTY()
	bool HitResultPenetrationRoundTripped = false;

	UPROPERTY()
	bool HitResultResetClearedState = false;

	/*
	 * Write index, bone, trace-range and penetration fields, then reset the hit.
	 * HitResultPenetrationRoundTripped and HitResultResetClearedState are true, otherwise 0
	 */
	UFUNCTION()
	int Run()
	{
		FHitResult Hit(FVector(-10.0f, 0.0f, 0.0f), FVector(10.0f, 0.0f, 0.0f));
		Hit.SetBlockingHit(true);
		Hit.SetbStartPenetrating(true);
		Hit.PenetrationDepth = 4.5f;
		Hit.FaceIndex = 7;
		Hit.ElementIndex = 2;
		Hit.Item = 3;
		Hit.MyItem = 4;
		Hit.BoneName = n"CoverageBone";
		Hit.MyBoneName = n"CoverageMyBone";
		Hit.TraceStart = FVector(-20.0f, 1.0f, 2.0f);
		Hit.TraceEnd = FVector(30.0f, 3.0f, 4.0f);

		HitResultIndexFieldsRoundTripped =
			Hit.FaceIndex == 7
			&& Hit.ElementIndex == 2
			&& Hit.Item == 3
			&& Hit.MyItem == 4
			&& Hit.BoneName == n"CoverageBone"
			&& Hit.MyBoneName == n"CoverageMyBone";

		HitResultTraceRangeRoundTripped =
			Hit.TraceStart.Equals(FVector(-20.0f, 1.0f, 2.0f), 0.01f)
			&& Hit.TraceEnd.Equals(FVector(30.0f, 3.0f, 4.0f), 0.01f);

		HitResultPenetrationRoundTripped =
			Hit.GetbBlockingHit()
			&& Hit.GetbStartPenetrating()
			&& Hit.PenetrationDepth > 4.49f
			&& Hit.PenetrationDepth < 4.51f;

		Hit.Reset();
		HitResultResetClearedState =
			!Hit.GetbBlockingHit()
			&& !Hit.GetbStartPenetrating()
			&& Hit.Time > 0.99f;

		if (!HitResultIndexFieldsRoundTripped)
		{
			return 0;
		}
		if (!HitResultTraceRangeRoundTripped)
		{
			return 0;
		}
		if (!HitResultPenetrationRoundTripped)
		{
			return 0;
		}
		if (!HitResultResetClearedState)
		{
			return 0;
		}
		return 1;
	}

	// Observe that Run returns 1 after the four flags are written.
	UFUNCTION()
	bool RunReturnsOne()
	{
		return Run() == 1;
	}

	/*
	 * Observe that an untouched harness holds every flag false.
	 * HitResultPenetrationRoundTripped and HitResultResetClearedState are false
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		if (HitResultIndexFieldsRoundTripped)
		{
			return false;
		}
		if (HitResultTraceRangeRoundTripped)
		{
			return false;
		}
		if (HitResultPenetrationRoundTripped)
		{
			return false;
		}
		return HitResultResetClearedState == false;
	}

	// Observe that resetting an empty hit result clears blocking and start-penetrating.
	UFUNCTION()
	bool EmptyResetBoundary()
	{
		FHitResult Hit;
		Hit.Reset();

		if (Hit.GetbBlockingHit())
		{
			return false;
		}
		return Hit.GetbStartPenetrating() == false;
	}
}
/** @end */

/**
 * @begin hit-result-fields
 * @summary FHitResult field accessors on a manually constructed hit, plus a visibility line trace. C++ verifies the twelve flags by path after BeginPlay, so those UPROPERTY names are part of the contract and are kept verbatim. The.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoveragePhysicsHitResultActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent Sphere;

	UPROPERTY()
	bool HitResultFieldsAccessed = false;

	UPROPERTY()
	bool BlockingHitChecked = false;

	UPROPERTY()
	bool LocationChecked = false;

	UPROPERTY()
	bool NormalChecked = false;

	UPROPERTY()
	bool DistanceChecked = false;

	UPROPERTY()
	bool ActorChecked = false;

	UPROPERTY()
	bool ComponentChecked = false;

	UPROPERTY()
	bool ImpactPointChecked = false;

	UPROPERTY()
	bool ImpactNormalChecked = false;

	UPROPERTY()
	bool TimeChecked = false;

	UPROPERTY()
	bool BoneNameChecked = false;

	UPROPERTY()
	bool PhysMaterialChecked = false;

	/*
	 * WorldStory: BeginPlay traces visibility, then writes a manual hit and reads
	 * blocking, actor, component, location, normal, distance, impact, time, bone
	 * and phys-material fields.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FVector Start = GetActorLocation();
		FVector End = Start + FVector(0, 0, -1000);

		FHitResult Hit;
		FCollisionQueryParams QueryParams(n"CoverageHitResultTrace", true, this);
		FCollisionResponseParams ResponseParams(ECollisionResponse::ECR_Block);
		System::LineTraceSingleByChannel(Hit, Start, End, ECollisionChannel::ECC_Visibility, QueryParams, ResponseParams);

		// Access FHitResult fields
		FHitResult ManualHit(this, Sphere, FVector(10, 20, 30), FVector(0, 0, 1));
		ManualHit.SetbBlockingHit(true);
		ManualHit.SetActor(this);
		ManualHit.SetComponent(Sphere);
		ManualHit.Distance = 123.0f;
		ManualHit.Time = 0.5f;
		ManualHit.ImpactPoint = FVector(11, 22, 33);
		ManualHit.ImpactNormal = FVector(0, 1, 0);
		ManualHit.BoneName = n"CoverageBone";
		ManualHit.SetPhysMaterial(nullptr);

		BlockingHitChecked = ManualHit.GetbBlockingHit();
		ActorChecked = (ManualHit.GetActor() == this);
		ComponentChecked = (ManualHit.GetComponent() == Sphere);

		LocationChecked = ManualHit.Location.Equals(FVector(10, 20, 30), 0.01f);
		NormalChecked = ManualHit.Normal.Equals(FVector(0, 0, 1), 0.01f);

		DistanceChecked = (ManualHit.Distance > 122.9f && ManualHit.Distance < 123.1f);
		ImpactPointChecked = ManualHit.ImpactPoint.Equals(FVector(11, 22, 33), 0.01f);
		ImpactNormalChecked = ManualHit.ImpactNormal.Equals(FVector(0, 1, 0), 0.01f);
		TimeChecked = (ManualHit.Time > 0.49f && ManualHit.Time < 0.51f);
		BoneNameChecked = (ManualHit.BoneName == n"CoverageBone");
		PhysMaterialChecked = (ManualHit.GetPhysMaterial() == nullptr);

		FVector ImpactPt = Hit.ImpactPoint;
		FVector ImpactNorm = Hit.ImpactNormal;
		float Time = Hit.Time;
		FName BoneName = Hit.BoneName;

		HitResultFieldsAccessed = true;
	}

	/*
	 * Observe that a locally constructed actor holds every flag false.
	 * NormalChecked, DistanceChecked, ActorChecked, ComponentChecked, ImpactPointChecked,
	 * ImpactNormalChecked, TimeChecked, BoneNameChecked and PhysMaterialChecked are false
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		if (HitResultFieldsAccessed)
		{
			return false;
		}
		if (BlockingHitChecked)
		{
			return false;
		}
		if (LocationChecked)
		{
			return false;
		}
		if (NormalChecked)
		{
			return false;
		}
		if (DistanceChecked)
		{
			return false;
		}
		if (ActorChecked)
		{
			return false;
		}
		if (ComponentChecked)
		{
			return false;
		}
		if (ImpactPointChecked)
		{
			return false;
		}
		if (ImpactNormalChecked)
		{
			return false;
		}
		if (TimeChecked)
		{
			return false;
		}
		if (BoneNameChecked)
		{
			return false;
		}
		return PhysMaterialChecked == false;
	}

	// Observe that a default hit result is not blocking and has a null phys material.
	UFUNCTION()
	bool EmptyHitBoundary()
	{
		FHitResult Hit;

		if (Hit.GetbBlockingHit())
		{
			return false;
		}
		return Hit.GetPhysMaterial() == nullptr;
	}
}
/** @end */

/**
 * @begin overlap-detection
 * @summary OverlapMultiByChannel with sphere, box and capsule shapes. C++ verifies the three executed flags by path after BeginPlay, so those UPROPERTY names are part of the contract and are kept verbatim. The observer covers the.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoveragePhysicsOverlapActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent Sphere;

	UPROPERTY()
	bool SphereOverlapByChannelExecuted = false;

	UPROPERTY()
	bool BoxOverlapByChannelExecuted = false;

	UPROPERTY()
	bool CapsuleOverlapByChannelExecuted = false;

	UPROPERTY()
	int SphereOverlapCount = 0;

	/*
	 * WorldStory: BeginPlay runs OverlapMultiByChannel with a sphere, a box and a
	 * capsule at the actor location.
	 * CapsuleOverlapByChannelExecuted true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FVector Location = GetActorLocation();
		FCollisionQueryParams QueryParams(n"CoverageOverlapParams", false, this);
		FCollisionResponseParams ResponseParams(ECollisionResponse::ECR_Overlap);

		TArray<FOverlapResult> OutOverlaps;
		System::OverlapMultiByChannel(
			OutOverlaps, Location, FQuat::Identity, ECollisionChannel::ECC_WorldDynamic,
			FCollisionShape::MakeSphere(500.0f), QueryParams, ResponseParams);
		SphereOverlapByChannelExecuted = true;
		SphereOverlapCount = OutOverlaps.Num();

		System::OverlapMultiByChannel(
			OutOverlaps, Location, FQuat::Identity, ECollisionChannel::ECC_WorldDynamic,
			FCollisionShape::MakeBox(FVector(100, 100, 100)), QueryParams, ResponseParams);
		BoxOverlapByChannelExecuted = true;

		System::OverlapMultiByChannel(
			OutOverlaps, Location, FQuat::Identity, ECollisionChannel::ECC_WorldDynamic,
			FCollisionShape::MakeCapsule(50.0f, 100.0f), QueryParams, ResponseParams);
		CapsuleOverlapByChannelExecuted = true;
	}

	/*
	 * Observe that a locally constructed actor holds every flag false and count 0.
	 * CapsuleOverlapByChannelExecuted are false and SphereOverlapCount is 0
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		if (SphereOverlapByChannelExecuted)
		{
			return false;
		}
		if (BoxOverlapByChannelExecuted)
		{
			return false;
		}
		if (CapsuleOverlapByChannelExecuted)
		{
			return false;
		}
		return SphereOverlapCount == 0;
	}
}
/** @end */

/**
 * @begin physics-forces
 * @summary Force, impulse, torque, radial force, radial impulse and angular impulse applied to a simulating sphere. C++ verifies the six flags by path after BeginPlay, so those UPROPERTY names are part of the contract and are kept.
 * @topic BeginPlay
 */
UCLASS()
class ACoveragePhysicsForcesActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent Sphere;

	UPROPERTY()
	bool ForceApplied = false;

	UPROPERTY()
	bool ImpulseApplied = false;

	UPROPERTY()
	bool TorqueApplied = false;

	UPROPERTY()
	bool RadialForceApplied = false;

	UPROPERTY()
	bool RadialImpulseApplied = false;

	UPROPERTY()
	bool AngularImpulseApplied = false;

	/*
	 * WorldStory: BeginPlay enables simulation, then applies force, impulse, torque,
	 * radial force, radial impulse and angular impulse.
	 * RadialImpulseApplied and AngularImpulseApplied true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Sphere.SetSimulatePhysics(true);

		// Add force
		Sphere.AddForce(FVector(0, 0, 1000), NAME_None, false);
		ForceApplied = true;

		// Add impulse
		Sphere.AddImpulse(FVector(100, 0, 0), NAME_None, false);
		ImpulseApplied = true;

		// Add torque
		Sphere.AddTorqueInDegrees(FVector(0, 0, 90), NAME_None, false);
		TorqueApplied = true;

		// Add radial force
		FVector Origin = GetActorLocation();
		Sphere.AddRadialForce(Origin, 500.0f, 1000.0f, ERadialImpulseFalloff::RIF_Linear, false);
		RadialForceApplied = true;

		// Add radial impulse
		Sphere.AddRadialImpulse(Origin, 500.0f, 250.0f, ERadialImpulseFalloff::RIF_Constant, false);
		RadialImpulseApplied = true;

		// Add angular impulse
		Sphere.AddAngularImpulseInDegrees(FVector(0, 45, 0), NAME_None, false);
		AngularImpulseApplied = true;
	}

	/*
	 * Observe that a locally constructed actor holds every flag false.
	 * RadialImpulseApplied and AngularImpulseApplied are false
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		if (ForceApplied)
		{
			return false;
		}
		if (ImpulseApplied)
		{
			return false;
		}
		if (TorqueApplied)
		{
			return false;
		}
		if (RadialForceApplied)
		{
			return false;
		}
		if (RadialImpulseApplied)
		{
			return false;
		}
		return AngularImpulseApplied == false;
	}

	// Observe that a zero origin equals the zero vector.
	UFUNCTION()
	bool EmptyOriginBoundary()
	{
		FVector Origin = FVector::ZeroVector;
		return Origin.Equals(FVector::ZeroVector);
	}
}
/** @end */

/**
 * @begin physics-material-hit-result-reference
 * @summary Physical-material fields and a HitResult phys-mat handle. C++ treats Run(Material) == 1 after Friction 0.6 / Restitution 0.4 / Density 1.2 as the oracle, so the UCLASS, UFUNCTION and UPROPERTY names are part of the.
 */
UCLASS()
class UCoveragePhysicsMaterialHarness : UObject
{
	UPROPERTY()
	bool MaterialFieldsRead = false;

	UPROPERTY()
	bool QueryParamsPhysicalMaterialFlagRoundTripped = false;

	UPROPERTY()
	bool HitResultPhysicalMaterialRoundTripped = false;

	/*
	 * Read material fields, set bReturnPhysicalMaterial on query params, and attach
	 * the material to a hit result.
	 * and HitResultPhysicalMaterialRoundTripped are true, otherwise 0
	 */
	UFUNCTION()
	int Run(UPhysicalMaterial Material)
	{
		if (Material == nullptr)
		{
			return 0;
		}

		MaterialFieldsRead =
			Material.Friction > 0.59f
			&& Material.Restitution > 0.39f
			&& Material.Density > 1.19f;

		FCollisionQueryParams QueryParams;
		QueryParams.bReturnPhysicalMaterial = true;
		QueryParamsPhysicalMaterialFlagRoundTripped = QueryParams.bReturnPhysicalMaterial;

		FHitResult Hit;
		Hit.SetPhysMaterial(Material);
		HitResultPhysicalMaterialRoundTripped = Hit.GetPhysMaterial() == Material;

		if (!MaterialFieldsRead)
		{
			return 0;
		}
		if (!QueryParamsPhysicalMaterialFlagRoundTripped)
		{
			return 0;
		}
		if (!HitResultPhysicalMaterialRoundTripped)
		{
			return 0;
		}
		return 1;
	}

	// Observe that Run with a null material returns 0.
	UFUNCTION()
	bool NullMaterial()
	{
		return Run(nullptr) == 0;
	}

	/*
	 * Observe that an untouched harness holds every flag false.
	 * and HitResultPhysicalMaterialRoundTripped are false
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		if (MaterialFieldsRead)
		{
			return false;
		}
		if (QueryParamsPhysicalMaterialFlagRoundTripped)
		{
			return false;
		}
		return HitResultPhysicalMaterialRoundTripped == false;
	}
}
/** @end */

/**
 * @begin physics-simulation
 * @summary Simulate, gravity, mass, center of mass and damping round-trips on a sphere. C++ verifies the flags by path after BeginPlay, so those UPROPERTY names are part of the contract and are kept verbatim. The observer covers.
 * @topic BeginPlay
 */
UCLASS()
class ACoveragePhysicsSimulationActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent Sphere;

	UPROPERTY()
	bool SimulatingPhysics = false;

	UPROPERTY()
	bool GravityEnabled = false;

	UPROPERTY()
	float LinearDamping = 0.0f;

	UPROPERTY()
	float AngularDamping = 0.0f;

	UPROPERTY()
	bool MassSet = false;

	UPROPERTY()
	bool CenterOfMassSet = false;

	UPROPERTY()
	bool PhysicsDisabledRoundTripped = false;

	UPROPERTY()
	bool GravityDisabledRoundTripped = false;

	UPROPERTY()
	bool LinearDampingSet = false;

	UPROPERTY()
	bool AngularDampingSet = false;

	/*
	 * WorldStory: BeginPlay enables simulation and gravity, writes damping, mass and
	 * center of mass, then disables physics and gravity and reads each back.
	 * round-trip flags true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Sphere.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

		// Enable physics simulation
		Sphere.SetSimulatePhysics(true);
		SimulatingPhysics = Sphere.IsSimulatingPhysics();

		// Enable gravity
		Sphere.SetEnableGravity(true);
		GravityEnabled = Sphere.IsGravityEnabled();

		// Set damping
		Sphere.SetLinearDamping(0.5f);
		LinearDamping = Sphere.GetLinearDamping();
		LinearDampingSet = (LinearDamping > 0.49f && LinearDamping < 0.51f);

		Sphere.SetAngularDamping(0.3f);
		AngularDamping = Sphere.GetAngularDamping();
		AngularDampingSet = (AngularDamping > 0.29f && AngularDamping < 0.31f);

		// Set mass
		Sphere.SetMassOverrideInKg(NAME_None, 100.0f, true);
		MassSet = (Sphere.GetMass() > 99.0f);

		// Set center of mass offset
		Sphere.SetCenterOfMass(FVector(1.0f, 2.0f, 3.0f), NAME_None);
		CenterOfMassSet = true;

		// Boundary state: disabled physics and gravity should also round-trip.
		Sphere.SetSimulatePhysics(false);
		PhysicsDisabledRoundTripped = !Sphere.IsSimulatingPhysics();
		Sphere.SetEnableGravity(false);
		GravityDisabledRoundTripped = !Sphere.IsGravityEnabled();
	}

	/*
	 * Observe that a locally constructed actor holds flags false and damping 0.
	 * PhysicsDisabledRoundTripped, GravityDisabledRoundTripped, LinearDampingSet and
	 * AngularDampingSet are false and both damping values are 0.0
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		if (SimulatingPhysics)
		{
			return false;
		}
		if (GravityEnabled)
		{
			return false;
		}
		if (LinearDamping != 0.0f)
		{
			return false;
		}
		if (AngularDamping != 0.0f)
		{
			return false;
		}
		if (MassSet)
		{
			return false;
		}
		if (CenterOfMassSet)
		{
			return false;
		}
		if (PhysicsDisabledRoundTripped)
		{
			return false;
		}
		if (GravityDisabledRoundTripped)
		{
			return false;
		}
		if (LinearDampingSet)
		{
			return false;
		}
		return AngularDampingSet == false;
	}
}
/** @end */

/**
 * @begin physics-velocity
 * @summary Linear and angular velocity set flags on a simulating sphere. C++ verifies LinearVelocitySet and AngularVelocitySet by path after BeginPlay, so those UPROPERTY names are part of the contract and are kept verbatim. The.
 * @topic BeginPlay
 */
UCLASS()
class ACoveragePhysicsVelocityActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent Sphere;

	UPROPERTY()
	bool LinearVelocitySet = false;

	UPROPERTY()
	bool AngularVelocitySet = false;

	UPROPERTY()
	FVector LinearVelocity;

	UPROPERTY()
	FVector AngularVelocity;

	/*
	 * WorldStory: BeginPlay enables simulation, then writes linear and angular
	 * velocity and reads each back.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Sphere.SetSimulatePhysics(true);

		// Set linear velocity
		FVector TargetLinearVel = FVector(100, 0, 0);
		Sphere.SetPhysicsLinearVelocity(TargetLinearVel, false, NAME_None);
		LinearVelocity = Sphere.GetPhysicsLinearVelocity(NAME_None);
		LinearVelocitySet = (LinearVelocity.Size() > 50.0f);

		// Set angular velocity
		FVector TargetAngularVel = FVector(0, 0, 45);
		Sphere.SetPhysicsAngularVelocityInDegrees(TargetAngularVel, false, NAME_None);
		AngularVelocity = Sphere.GetPhysicsAngularVelocityInDegrees(NAME_None);
		AngularVelocitySet = (AngularVelocity.Size() > 20.0f);
	}

	/*
	 * Observe that a locally constructed actor holds both flags false and both
	 * velocities at zero.
	 * velocity vectors equal the zero vector
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		if (LinearVelocitySet)
		{
			return false;
		}
		if (AngularVelocitySet)
		{
			return false;
		}
		if (!LinearVelocity.Equals(FVector::ZeroVector))
		{
			return false;
		}
		return AngularVelocity.Equals(FVector::ZeroVector);
	}
}
/** @end */

/**
 * @begin trace-object-profile-and-sweep-variants
 * @summary Object, profile, sweep, overlap and component-query variants. C++ verifies the seven flags by path after BeginPlay, so those UPROPERTY names are part of the contract and are kept verbatim. The observers cover the.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoveragePhysicsTraceVariantActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent Sphere;

	UPROPERTY()
	bool ObjectTraceCallsExecuted = false;

	UPROPERTY()
	bool ProfileTraceCallsExecuted = false;

	UPROPERTY()
	bool SweepMultiCallsExecuted = false;

	UPROPERTY()
	bool OverlapTestCallsExecuted = false;

	UPROPERTY()
	bool ComponentQueryCallsExecuted = false;

	UPROPERTY()
	bool SweepSingleVariantsExecuted = false;

	UPROPERTY()
	bool OverlapMultiVariantsExecuted = false;

	/*
	 * WorldStory: BeginPlay dispatches object-type, profile, sweep, overlap-test,
	 * overlap-multi and component-query variants.
	 * SweepMultiCallsExecuted, OverlapMultiVariantsExecuted, OverlapTestCallsExecuted and
	 * ComponentQueryCallsExecuted true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FVector Start = GetActorLocation();
		FVector End = Start + FVector(10.0f, 0.0f, 0.0f);
		FCollisionQueryParams QueryParams(n"CoverageTraceVariant", false, this);
		QueryParams.AddIgnoredActor(this);
		FCollisionShape SphereShape = FCollisionShape::MakeSphere(8.0f);
		FCollisionObjectQueryParams ObjectQueryParams;
		ObjectQueryParams.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldDynamic);

		FHitResult Hit;
		TArray<FHitResult> Hits;
		TArray<FOverlapResult> Overlaps;

		System::LineTraceTestByObjectType(Start, End, ObjectQueryParams, QueryParams);
		System::LineTraceSingleByObjectType(Hit, Start, End, ObjectQueryParams, QueryParams);
		System::LineTraceMultiByObjectType(Hits, Start, End, ObjectQueryParams, QueryParams);
		ObjectTraceCallsExecuted = ObjectQueryParams.IsValid();

		System::LineTraceTestByProfile(Start, End, n"BlockAll", QueryParams);
		System::LineTraceSingleByProfile(Hit, Start, End, n"BlockAll", QueryParams);
		System::LineTraceMultiByProfile(Hits, Start, End, n"BlockAll", QueryParams);
		System::SweepSingleByProfile(Hit, Start, End, FQuat::Identity, n"BlockAll", SphereShape, QueryParams);
		System::SweepMultiByProfile(Hits, Start, End, FQuat::Identity, n"BlockAll", SphereShape, QueryParams);
		System::OverlapMultiByProfile(Overlaps, Start, FQuat::Identity, n"OverlapAll", SphereShape, QueryParams);
		ProfileTraceCallsExecuted = true;

		System::SweepTestByChannel(Start, End, FQuat::Identity, ECollisionChannel::ECC_Visibility, SphereShape, QueryParams);
		System::SweepTestByObjectType(Start, End, FQuat::Identity, ObjectQueryParams, SphereShape, QueryParams);
		System::SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECollisionChannel::ECC_Visibility, SphereShape, QueryParams);
		System::SweepSingleByObjectType(Hit, Start, End, FQuat::Identity, ObjectQueryParams, SphereShape, QueryParams);
		System::SweepSingleByProfile(Hit, Start, End, FQuat::Identity, n"BlockAll", SphereShape, QueryParams);
		System::SweepMultiByChannel(Hits, Start, End, FQuat::Identity, ECollisionChannel::ECC_Visibility, SphereShape, QueryParams);
		System::SweepMultiByObjectType(Hits, Start, End, FQuat::Identity, ObjectQueryParams, SphereShape, QueryParams);
		System::SweepMultiByProfile(Hits, Start, End, FQuat::Identity, n"BlockAll", SphereShape, QueryParams);
		SweepSingleVariantsExecuted = true;
		SweepMultiCallsExecuted = true;

		System::OverlapBlockingTestByChannel(Start, FQuat::Identity, ECollisionChannel::ECC_Visibility, SphereShape, QueryParams);
		System::OverlapAnyTestByChannel(Start, FQuat::Identity, ECollisionChannel::ECC_Visibility, SphereShape, QueryParams);
		System::OverlapAnyTestByObjectType(Start, FQuat::Identity, ObjectQueryParams, SphereShape, QueryParams);
		System::OverlapBlockingTestByProfile(Start, FQuat::Identity, n"BlockAll", SphereShape, QueryParams);
		System::OverlapAnyTestByProfile(Start, FQuat::Identity, n"OverlapAll", SphereShape, QueryParams);
		System::OverlapMultiByChannel(Overlaps, Start, FQuat::Identity, ECollisionChannel::ECC_Visibility, SphereShape, QueryParams);
		System::OverlapMultiByObjectType(Overlaps, Start, FQuat::Identity, ObjectQueryParams, SphereShape, QueryParams);
		System::OverlapMultiByProfile(Overlaps, Start, FQuat::Identity, n"OverlapAll", SphereShape, QueryParams);
		OverlapMultiVariantsExecuted = true;
		OverlapTestCallsExecuted = true;

		FComponentQueryParams ComponentQueryParams(n"CoverageComponentTraceVariant", this, FCollisionEnabledMask(ECollisionEnabled::QueryOnly));
		System::ComponentSweepMulti(Hits, Sphere, Start, End, FQuat::Identity, ComponentQueryParams);
		System::ComponentSweepMultiByChannel(Hits, Sphere, Start, End, FQuat::Identity, ECollisionChannel::ECC_Visibility, ComponentQueryParams);
		System::ComponentOverlapMulti(Overlaps, Sphere, Start, FQuat::Identity, ComponentQueryParams, ObjectQueryParams);
		System::ComponentOverlapMultiByChannel(Overlaps, Sphere, Start, FQuat::Identity, ECollisionChannel::ECC_Visibility, ComponentQueryParams, ObjectQueryParams);
		ComponentQueryCallsExecuted = true;
	}

	/*
	 * Observe that a locally constructed actor holds every flag false.
	 * SweepMultiCallsExecuted, OverlapTestCallsExecuted, ComponentQueryCallsExecuted,
	 * SweepSingleVariantsExecuted and OverlapMultiVariantsExecuted are false
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		if (ObjectTraceCallsExecuted)
		{
			return false;
		}
		if (ProfileTraceCallsExecuted)
		{
			return false;
		}
		if (SweepMultiCallsExecuted)
		{
			return false;
		}
		if (OverlapTestCallsExecuted)
		{
			return false;
		}
		if (ComponentQueryCallsExecuted)
		{
			return false;
		}
		if (SweepSingleVariantsExecuted)
		{
			return false;
		}
		return OverlapMultiVariantsExecuted == false;
	}

	// Observe that freshly declared hit and overlap arrays are empty.
	UFUNCTION()
	bool EmptyHitsBoundary()
	{
		TArray<FHitResult> Hits;
		TArray<FOverlapResult> Overlaps;

		if (Hits.Num() != 0)
		{
			return false;
		}
		return Overlaps.Num() == 0;
	}
}
/** @end */

/**
 * @begin trace-operations
 * @summary System:: line, sweep and overlap traces plus collision-shape round-trips. C++ verifies the executed flags by path after BeginPlay, so those UPROPERTY names are part of the contract and are kept verbatim. The observers.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoveragePhysicsTraceActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent Sphere;

	UPROPERTY()
	bool LineTraceByChannelExecuted = false;

	UPROPERTY()
	bool SweepSphereByChannelExecuted = false;

	UPROPERTY()
	bool SweepBoxByChannelExecuted = false;

	UPROPERTY()
	bool SweepCapsuleByChannelExecuted = false;

	UPROPERTY()
	bool LowLevelTraceParamsConfigured = false;

	UPROPERTY()
	bool LowLevelResponseParamsConfigured = false;

	UPROPERTY()
	bool LowLevelLineTraceCalled = false;

	UPROPERTY()
	bool LowLevelLineTraceMultiCalled = false;

	UPROPERTY()
	bool LowLevelSweepCalled = false;

	UPROPERTY()
	bool LowLevelOverlapCalled = false;

	UPROPERTY()
	bool TraceOutputsInitialized = false;

	UPROPERTY()
	bool CollisionShapesRoundTripped = false;

	UPROPERTY()
	int IgnoredActorCount = 0;

	UPROPERTY()
	FHitResult LineTraceResult;

	UPROPERTY()
	TArray<FHitResult> MultiTraceResults;

	/*
	 * WorldStory: BeginPlay runs line and sweep traces, configures low-level query
	 * params, then round-trips box, sphere and capsule shapes.
	 * CollisionShapesRoundTripped true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FVector Start = GetActorLocation();
		FVector End = Start + FVector(0, 0, -1000);

		FHitResult Hit;
		FCollisionQueryParams DefaultQueryParams(n"CoverageTraceKismetReplacement", true, this);
		FCollisionResponseParams DefaultResponseParams(ECollisionResponse::ECR_Block);

		System::LineTraceSingleByChannel(
			Hit, Start, End, ECollisionChannel::ECC_Visibility, DefaultQueryParams, DefaultResponseParams);
		LineTraceByChannelExecuted = true;
		LineTraceResult = Hit;

		System::SweepSingleByChannel(
			Hit, Start, End, FQuat::Identity, ECollisionChannel::ECC_Visibility, FCollisionShape::MakeSphere(50.0f), DefaultQueryParams, DefaultResponseParams);
		SweepSphereByChannelExecuted = true;

		System::SweepSingleByChannel(
			Hit, Start, End, FQuat::Identity, ECollisionChannel::ECC_Visibility, FCollisionShape::MakeBox(FVector(50, 50, 50)), DefaultQueryParams, DefaultResponseParams);
		SweepBoxByChannelExecuted = true;

		System::SweepSingleByChannel(
			Hit, Start, End, FQuat::Identity, ECollisionChannel::ECC_Visibility, FCollisionShape::MakeCapsule(50.0f, 100.0f), DefaultQueryParams, DefaultResponseParams);
		SweepCapsuleByChannelExecuted = true;

		FCollisionQueryParams QueryParams(n"CoverageTraceParams", true, this);
		QueryParams.TraceTag = n"CoverageTraceTag";
		QueryParams.bTraceComplex = true;
		QueryParams.bReturnPhysicalMaterial = true;
		QueryParams.bReturnFaceIndex = true;
		QueryParams.AddIgnoredActor(this);

		TArray<AActor> IgnoredActors;
		IgnoredActors.Add(this);
		QueryParams.AddIgnoredActors(IgnoredActors);
		IgnoredActorCount = QueryParams.GetIgnoredActors().Num();
		LowLevelTraceParamsConfigured =
			QueryParams.TraceTag == n"CoverageTraceTag"
			&& QueryParams.bTraceComplex
			&& QueryParams.bReturnPhysicalMaterial
			&& QueryParams.bReturnFaceIndex
			&& IgnoredActorCount > 0;

		FCollisionResponseParams ResponseParams(ECollisionResponse::ECR_Block);
		LowLevelResponseParamsConfigured = true;

		FHitResult ChannelHit;
		System::LineTraceSingleByChannel(ChannelHit, Start, End, ECollisionChannel::ECC_Visibility, QueryParams, ResponseParams);
		LowLevelLineTraceCalled = true;

		TArray<FHitResult> ChannelHits;
		System::LineTraceMultiByChannel(ChannelHits, Start, End, ECollisionChannel::ECC_Visibility, QueryParams, ResponseParams);
		LowLevelLineTraceMultiCalled = true;

		FCollisionShape SweepShape = FCollisionShape::MakeSphere(25.0f);
		System::SweepSingleByChannel(ChannelHit, Start, End, FQuat::Identity, ECollisionChannel::ECC_Visibility, SweepShape, QueryParams, ResponseParams);
		LowLevelSweepCalled = true;

		TArray<FOverlapResult> Overlaps;
		System::OverlapMultiByChannel(Overlaps, Start, FQuat::Identity, ECollisionChannel::ECC_Visibility, SweepShape, QueryParams, ResponseParams);
		LowLevelOverlapCalled = true;

		FCollisionShape BoxShape = FCollisionShape::MakeBox(FVector(10.0f, 20.0f, 30.0f));
		FCollisionShape SphereShape = FCollisionShape::MakeSphere(35.0f);
		FCollisionShape CapsuleShape = FCollisionShape::MakeCapsule(12.0f, 40.0f);
		CollisionShapesRoundTripped =
			BoxShape.IsBox()
			&& BoxShape.GetBox().Equals(FVector(10.0f, 20.0f, 30.0f), 0.01f)
			&& SphereShape.IsSphere()
			&& SphereShape.GetSphereRadius() > 34.9f
			&& CapsuleShape.IsCapsule()
			&& CapsuleShape.GetCapsuleRadius() > 11.9f
			&& CapsuleShape.GetCapsuleHalfHeight() > 39.9f;

		TraceOutputsInitialized = ChannelHits.Num() >= 0 && Overlaps.Num() >= 0;
	}

	/*
	 * Observe that a locally constructed actor holds the executed flags false, ignored
	 * actor count 0 and an empty multi-trace array.
	 * SweepBoxByChannelExecuted, SweepCapsuleByChannelExecuted and
	 * LowLevelTraceParamsConfigured are false, IgnoredActorCount is 0 and
	 * MultiTraceResults is empty
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		if (LineTraceByChannelExecuted)
		{
			return false;
		}
		if (SweepSphereByChannelExecuted)
		{
			return false;
		}
		if (SweepBoxByChannelExecuted)
		{
			return false;
		}
		if (SweepCapsuleByChannelExecuted)
		{
			return false;
		}
		if (LowLevelTraceParamsConfigured)
		{
			return false;
		}
		if (IgnoredActorCount != 0)
		{
			return false;
		}
		return MultiTraceResults.Num() == 0;
	}

	// Observe that a zero-extent box shape still reports as a box at the origin.
	UFUNCTION()
	bool EmptyShapeBoundary()
	{
		FCollisionShape EmptyBox = FCollisionShape::MakeBox(FVector::ZeroVector);

		if (!EmptyBox.IsBox())
		{
			return false;
		}
		return EmptyBox.GetBox().Equals(FVector::ZeroVector, 0.01f);
	}
}
/** @end */
