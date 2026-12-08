/**
 * @version v1
 * @summary World component attach, tick, collision, and accessors.
 * @topic Unreal
 * @topic World
 */
/**
 * @begin component-query-entrypoint-smoke
 * @summary Sweep and overlap entrypoints driven from a world collision function library. C++ builds the blocking, overlap and query boxes, then calls both entrypoints by name through ExpectGlobalReturn. The names are part of the.
 * @topic Component
 */
namespace ComponentTest
{
	/**
	 * Run both query entrypoints against a real query component.
	 *
	 * @Kind Observe
	 * @Covers Component.QueryEntrypointSmoke
	 * @Inputs a query component swept across and overlapped with the built boxes
	 * @Return 1 when both queries report hits and overlaps, otherwise 0
	 * @Param QueryComponent the component to query with
	 */
	UFUNCTION()
	int VerifyComponentQueryEntrypointSmoke(UPrimitiveComponent QueryComponent)
	{
		TArray<FHitResult> Hits;
		TArray<FOverlapResult> Overlaps;

		FComponentQueryParams Params = FComponentQueryParams::DefaultComponentQueryParams;
		Params.AddIgnoredComponent(QueryComponent);

		FCollisionObjectQueryParams ObjectQueryParams;
		ObjectQueryParams.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldDynamic);

		UWorld World = QueryComponent.GetWorld();

		const bool bSweep = World.ComponentSweepMulti(
			Hits,
			QueryComponent,
			FVector(-200.0f, 0.0f, 0.0f),
			FVector(200.0f, 0.0f, 0.0f),
			FQuat::Identity,
			Params);

		const bool bOverlap = World.ComponentOverlapMulti(
			Overlaps,
			QueryComponent,
			FVector(0.0f, 150.0f, 0.0f),
			FQuat::Identity,
			Params,
			ObjectQueryParams);

		if (!bSweep)
		{
			return 0;
		}
		if (!bOverlap)
		{
			return 0;
		}
		if (Hits.Num() <= 0)
		{
			return 0;
		}
		if (Overlaps.Num() <= 0)
		{
			return 0;
		}
		return 1;
	}

	/**
	 * Run both query entrypoints with a null component, which must be refused.
	 *
	 * @Kind Observe
	 * @Covers Component.QueryEntrypointSmoke
	 * @Inputs a null query component
	 * @Return 1 when both queries refuse and both arrays stay empty, otherwise 0
	 * @Boundary null query component
	 */
	UFUNCTION()
	int VerifyNullComponentQueryGuards()
	{
		TArray<FHitResult> Hits;
		TArray<FOverlapResult> Overlaps;

		FComponentQueryParams Params = FComponentQueryParams::DefaultComponentQueryParams;
		FCollisionObjectQueryParams ObjectQueryParams;
		ObjectQueryParams.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldDynamic);

		UWorld World = GetCurrentWorld();

		const bool bSweep = World.ComponentSweepMulti(
			Hits,
			nullptr,
			FVector(-200.0f, 0.0f, 0.0f),
			FVector(200.0f, 0.0f, 0.0f),
			FQuat::Identity,
			Params);

		const bool bOverlap = World.ComponentOverlapMulti(
			Overlaps,
			nullptr,
			FVector(0.0f, 150.0f, 0.0f),
			FQuat::Identity,
			Params,
			ObjectQueryParams);

		if (bSweep)
		{
			return 0;
		}
		if (bOverlap)
		{
			return 0;
		}
		if (Hits.Num() != 0)
		{
			return 0;
		}
		if (Overlaps.Num() != 0)
		{
			return 0;
		}
		return 1;
	}

	/**
	 * Observe that freshly declared result arrays are empty.
	 *
	 * @Kind Observe
	 * @Covers Component.QueryEntrypointSmoke
	 * @Inputs newly declared hit and overlap arrays
	 * @Return 1 when both are empty, otherwise 0
	 * @Boundary empty arrays
	 */
	UFUNCTION()
	int EmptyArrays()
	{
		TArray<FHitResult> Hits;
		TArray<FOverlapResult> Overlaps;

		if (Hits.Num() != 0)
		{
			return 0;
		}
		if (Overlaps.Num() != 0)
		{
			return 0;
		}
		return 1;
	}
}
/** @end */
/**
 * @begin actor-owner
 * @summary A component whose BeginPlay reads a value off its owning script actor. C++ spawns the owner, attaches the component and verifies ReadOwnerValue through its path. The observers cover the local-construct default and copy.
 * @topic Component
 */
UCLASS()
class ATestComponentOwnerActor : AActor
{
	UPROPERTY()
	int OwnerValue = 42;
}

UCLASS()
class UTestComponentActorOwner : UActorComponent
{
	UPROPERTY()
	int ReadOwnerValue = 0;

	/**
	 * WorldStory: BeginPlay reads OwnerValue off the owning script actor.
	 *
	 * @Kind WorldStory
	 * @Covers Component.ActorOwner
	 * @Inputs owning ATestComponentOwnerActor with OwnerValue 42
	 * @Return ReadOwnerValue == 42; stays 0 when the owner is not an ATestComponentOwnerActor
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ATestComponentOwnerActor OwnerActor = Cast<ATestComponentOwnerActor>(GetOwner());
		if (OwnerActor != null)
		{
			ReadOwnerValue = OwnerActor.OwnerValue;
		}
	}

	/**
	 * Observe that a locally constructed component leaves the value at zero.
	 *
	 * @Kind Observe
	 * @Covers Component.ActorOwner
	 * @Inputs a component that has not run BeginPlay against an owner
	 * @Return true when ReadOwnerValue is 0
	 * @Boundary null owner path
	 */
	UFUNCTION()
	bool DefaultReadZero()
	{
		return ReadOwnerValue == 0;
	}

	/**
	 * Observe that writing this instance leaves another instance untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.ActorOwner
	 * @Inputs this component plus a second component
	 * @Return true when this reads 42 and the other still reads 0
	 * @Param Second the other component, expected to stay at 0
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(UTestComponentActorOwner Second)
	{
		if (Second == nullptr)
		{
			throw("ActorOwner setup: required Second is null");
		}
		ReadOwnerValue = 42;
		if (ReadOwnerValue != 42)
		{
			return false;
		}
		return Second.ReadOwnerValue == 0;
	}
}
/** @end */
/**
 * @begin advanced-input-component-binding-collections
 * @summary A pawn whose SetupInput binds a chord, an axis key and a vector axis. C++ runs SetupInput once and counts one binding of each kind. The observers cover the local-construct default and copy independence.
 * @topic Component
 */
UCLASS()
class AAdvancedInputBindingPawn : APawn
{
	UPROPERTY()
	int SetupCallCount = 0;

	/**
	 * WorldStory: SetupInput runs once and installs one chord, one axis key and
	 * one vector axis binding.
	 *
	 * @Kind WorldStory
	 * @Covers Component.AdvancedInputComponentBindingCollections
	 * @Inputs a player input component
	 * @Return SetupCallCount == 1; C++ counts Key/AxisKey/VectorAxis bindings = 1
	 * @Param PlayerInputComponent the component to bind against
	 */
	UFUNCTION()
	void SetupInput(UInputComponent PlayerInputComponent)
	{
		SetupCallCount++;

		FInputActionHandlerDynamicSignature ChordDelegate;
		PlayerInputComponent.BindChord(FInputChord(EKeys::LeftMouseButton, true, false, false, false), EInputEvent::IE_Pressed, ChordDelegate);

		FInputAxisHandlerDynamicSignature AxisKeyDelegate;
		PlayerInputComponent.BindAxisKey(FName("MouseX"), AxisKeyDelegate);

		FInputVectorAxisHandlerDynamicSignature VectorAxisDelegate;
		PlayerInputComponent.BindVectorAxis(EKeys::Tilt, VectorAxisDelegate);
	}

	/**
	 * Observe that a locally constructed pawn has not run SetupInput.
	 *
	 * @Kind Observe
	 * @Covers Component.AdvancedInputComponentBindingCollections
	 * @Inputs a pawn that has not been set up
	 * @Return the setup call count, expected to be 0
	 * @Boundary local construct
	 */
	UFUNCTION()
	int DefaultCallCount()
	{
		return SetupCallCount;
	}

	/**
	 * Observe that writing this pawn leaves another pawn untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.AdvancedInputComponentBindingCollections
	 * @Inputs this pawn plus a second pawn
	 * @Return true when this counts 1 and the other still counts 0
	 * @Param Second the other pawn, expected to stay at 0
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(AAdvancedInputBindingPawn Second)
	{
		if (Second == nullptr)
		{
			throw("AdvancedInputComponentBindingCollections setup: required Second is null");
		}
		SetupCallCount = 1;
		if (SetupCallCount != 1)
		{
			return false;
		}
		return Second.SetupCallCount == 0;
	}
}
/** @end */
/**
 * @begin audio-component-declaration-and-controls
 * @summary An actor whose UAudioComponent BeginPlay exercises the playback and parameter controls. C++ verifies the four outcome flags. A null audio component is the early-out vector: only the validity flag is written and the rest.
 * @topic Component
 */
UCLASS()
class ACoverageAudioComponentActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root)
	UAudioComponent Audio;

	UPROPERTY()
	bool bAudioComponentValid = false;

	UPROPERTY()
	bool bPlaybackControlsCallable = false;

	UPROPERTY()
	bool bParameterControlsCallable = false;

	UPROPERTY()
	bool bAudioRemainsStoppedWithoutSound = false;

	/**
	 * WorldStory: BeginPlay drives volume, pitch, UI sound, pause, play, stop and
	 * the three typed parameters, then records that playback stayed stopped.
	 *
	 * @Kind WorldStory
	 * @Covers Component.AudioComponentDeclarationAndControls
	 * @Inputs a default-attached UAudioComponent
	 * @Return all four flags true; with a null component only bAudioComponentValid is written
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		bAudioComponentValid = Audio != nullptr;
		if (Audio == nullptr)
		{
			return;
		}

		Audio.SetVolumeMultiplier(0.25f);
		Audio.SetPitchMultiplier(1.50f);
		Audio.SetUISound(true);
		Audio.SetPaused(true);
		Audio.SetPaused(false);
		Audio.Play(0.0f);
		Audio.Stop();
		bPlaybackControlsCallable = true;

		Audio.SetBoolParameter(FName("CoverageBool"), true);
		Audio.SetFloatParameter(FName("CoverageFloat"), 0.75f);
		Audio.SetIntParameter(FName("CoverageInt"), 12);
		bParameterControlsCallable = true;

		bAudioRemainsStoppedWithoutSound = !Audio.IsPlaying();
	}
}
/** @end */
/**
 * @begin audio-component-fade-and-filter-controls
 * @summary An actor whose UAudioComponent BeginPlay exercises the fade and filter controls. C++ verifies both outcome flags by path. A null audio component is the early-out vector that leaves both flags false.
 * @topic Component
 */
UCLASS()
class ACoverageAudioFadeActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root)
	UAudioComponent Audio;

	UPROPERTY()
	bool bFadeControlsCallable = false;

	UPROPERTY()
	bool bFilterControlsCallable = false;

	/**
	 * WorldStory: BeginPlay fades in, adjusts volume and fades out, then enables
	 * both the low pass and the high pass filter.
	 *
	 * @Kind WorldStory
	 * @Covers Component.AudioComponentFadeAndFilterControls
	 * @Inputs a default-attached UAudioComponent
	 * @Return both flags true; with a null component both stay false
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (Audio == nullptr)
		{
			return;
		}

		Audio.FadeIn(0.01f, 0.5f, 0.0f);
		Audio.AdjustVolume(0.01f, 0.25f);
		Audio.FadeOut(0.01f, 0.0f);
		bFadeControlsCallable = true;

		Audio.SetLowPassFilterEnabled(true);
		Audio.SetLowPassFilterFrequency(1200.0f);
		Audio.SetHighPassFilterEnabled(true);
		Audio.SetHighPassFilterFrequency(300.0f);
		bFilterControlsCallable = true;
	}
}
/** @end */
/**
 * @begin audio-component-routing-and-reflection-surface
 * @summary An actor whose UAudioComponent BeginPlay clears the sound and attenuation routing. C++ verifies the flag and reads the reflected Sound / Attenuation / Concurrency properties. A null audio component leaves the flag false.
 * @topic Component
 */
UCLASS()
class ACoverageAudioRoutingActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root)
	UAudioComponent Audio;

	UPROPERTY()
	bool bRoutingSurfaceCallable = false;

	/**
	 * WorldStory: BeginPlay clears both routing slots to nullptr.
	 *
	 * @Kind WorldStory
	 * @Covers Component.AudioComponentRoutingAndReflectionSurface
	 * @Inputs a default-attached UAudioComponent
	 * @Return bRoutingSurfaceCallable true; with a null component it stays false
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (Audio == nullptr)
		{
			return;
		}

		Audio.SetSound(nullptr);
		Audio.SetAttenuationSettings(nullptr);
		bRoutingSurfaceCallable = true;
	}
}
/** @end */
/**
 * @begin begin-play
 * @summary A component whose BeginPlay sets bReady. C++ creates the component, runs BeginPlay and verifies bReady through its path. The observers cover the local-construct default and copy independence.
 * @topic Component
 */
UCLASS()
class UTestComponentBeginPlay : UActorComponent
{
	UPROPERTY()
	bool bReady = false;

	/**
	 * WorldStory: BeginPlay flips bReady to true.
	 *
	 * @Kind WorldStory
	 * @Covers Component.BeginPlay
	 * @Inputs none
	 * @Return bReady == true once BeginPlay has run
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		bReady = true;
	}

	/**
	 * Observe that a locally constructed component is not ready.
	 *
	 * @Kind Observe
	 * @Covers Component.BeginPlay
	 * @Inputs a component that has not run BeginPlay
	 * @Return true when bReady is false
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		return bReady == false;
	}

	/**
	 * Observe that writing this component leaves another component untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.BeginPlay
	 * @Inputs this component plus a second component
	 * @Return true when this is ready and the other is not
	 * @Param Second the other component, expected to stay false
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(UTestComponentBeginPlay Second)
	{
		if (Second == nullptr)
		{
			throw("BeginPlay setup: required Second is null");
		}
		bReady = true;
		if (!bReady)
		{
			return false;
		}
		return Second.bReady == false;
	}
}
/** @end */
/**
 * @begin box-component
 * @summary An actor whose UBoxComponent BeginPlay records the extent before and after SetBoxExtent. The observers cover the local-construct default and copy independence.
 * @topic Component
 */
UCLASS()
class ACoverageSpecialBoxActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UBoxComponent BoxComp;

	UPROPERTY()
	FVector InitialExtent;

	UPROPERTY()
	FVector NewExtent;

	/**
	 * WorldStory: BeginPlay reads the unscaled extent, resizes the box, then reads
	 * it again.
	 *
	 * @Kind WorldStory
	 * @Covers Component.BoxComponent
	 * @Inputs a default-attached UBoxComponent
	 * @Return NewExtent == (100, 200, 300) after SetBoxExtent
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		InitialExtent = BoxComp.GetUnscaledBoxExtent();

		BoxComp.SetBoxExtent(FVector(100.0f, 200.0f, 300.0f));

		NewExtent = BoxComp.GetUnscaledBoxExtent();
	}

	/**
	 * Observe that a locally constructed actor has no extents and no component.
	 *
	 * @Kind Observe
	 * @Covers Component.BoxComponent
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when both extents are empty and BoxComp is null
	 * @Boundary null default component
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (InitialExtent.X != 0.0f)
		{
			return false;
		}
		if (NewExtent.X != 0.0f)
		{
			return false;
		}
		if (NewExtent.Y != 0.0f)
		{
			return false;
		}
		if (NewExtent.Z != 0.0f)
		{
			return false;
		}
		return BoxComp == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.BoxComponent
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds the new extent and the other stays empty
	 * @Param Second the other actor, expected to stay at zero
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageSpecialBoxActor Second)
	{
		if (Second == nullptr)
		{
			throw("BoxComponent setup: required Second is null");
		}
		NewExtent = FVector(100.0f, 200.0f, 300.0f);

		if (NewExtent.X != 100.0f)
		{
			return false;
		}
		if (NewExtent.Z != 300.0f)
		{
			return false;
		}
		if (Second.NewExtent.X != 0.0f)
		{
			return false;
		}
		return Second.NewExtent.Z == 0.0f;
	}
}
/** @end */
/**
 * @begin camera-component
 * @summary An actor whose UCameraComponent BeginPlay writes and reads FieldOfView. The observers cover the local-construct default and copy independence.
 * @topic Component
 */
UCLASS()
class ACoverageSpecialCameraActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root)
	UCameraComponent CameraComp;

	UPROPERTY()
	float InitialFOV = 0.0f;

	UPROPERTY()
	float NewFOV = 0.0f;

	UPROPERTY()
	bool FieldOfViewSet = false;

	/**
	 * WorldStory: BeginPlay reads the field of view, widens it to 120, then reads
	 * it back and records that the write took.
	 *
	 * @Kind WorldStory
	 * @Covers Component.CameraComponent
	 * @Inputs a default-attached UCameraComponent
	 * @Return NewFOV == 120 and FieldOfViewSet true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (CameraComp != nullptr)
		{
			InitialFOV = CameraComp.FieldOfView;

			CameraComp.FieldOfView = 120.0f;

			NewFOV = CameraComp.FieldOfView;
			FieldOfViewSet = NewFOV > 119.0f;
		}
	}

	/**
	 * Observe that a locally constructed actor has no field of view and no component.
	 *
	 * @Kind Observe
	 * @Covers Component.CameraComponent
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when both fields of view are 0, the flag is clear and both components are null
	 * @Boundary null default component
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (InitialFOV != 0.0f)
		{
			return false;
		}
		if (NewFOV != 0.0f)
		{
			return false;
		}
		if (FieldOfViewSet)
		{
			return false;
		}
		if (CameraComp != nullptr)
		{
			return false;
		}
		return Root == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.CameraComponent
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds 120 with the flag set and the other stays at 0
	 * @Param Second the other actor, expected to stay at zero
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageSpecialCameraActor Second)
	{
		if (Second == nullptr)
		{
			throw("CameraComponent setup: required Second is null");
		}
		NewFOV = 120.0f;
		FieldOfViewSet = true;

		if (NewFOV != 120.0f)
		{
			return false;
		}
		if (!FieldOfViewSet)
		{
			return false;
		}
		if (Second.NewFOV != 0.0f)
		{
			return false;
		}
		return !Second.FieldOfViewSet;
	}
}
/** @end */
/**
 * @begin capsule-component
 * @summary An actor whose UCapsuleComponent BeginPlay records radius and half-height before and after SetCapsuleSize. The observers cover the local-construct default and copy independence.
 * @topic Component
 */
UCLASS()
class ACoverageSpecialCapsuleActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UCapsuleComponent CapsuleComp;

	UPROPERTY()
	float InitialRadius = 0.0f;

	UPROPERTY()
	float InitialHalfHeight = 0.0f;

	UPROPERTY()
	float NewRadius = 0.0f;

	UPROPERTY()
	float NewHalfHeight = 0.0f;

	/**
	 * WorldStory: BeginPlay reads both capsule dimensions, resizes the capsule,
	 * then reads them back.
	 *
	 * @Kind WorldStory
	 * @Covers Component.CapsuleComponent
	 * @Inputs a default-attached UCapsuleComponent
	 * @Return NewRadius == 50 and NewHalfHeight == 100
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		InitialRadius = CapsuleComp.GetUnscaledCapsuleRadius();
		InitialHalfHeight = CapsuleComp.GetUnscaledCapsuleHalfHeight();

		CapsuleComp.SetCapsuleSize(50.0f, 100.0f);

		NewRadius = CapsuleComp.GetUnscaledCapsuleRadius();
		NewHalfHeight = CapsuleComp.GetUnscaledCapsuleHalfHeight();
	}

	/**
	 * Observe that a locally constructed actor has all four dimensions at zero.
	 *
	 * @Kind Observe
	 * @Covers Component.CapsuleComponent
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all four are 0 and CapsuleComp is null
	 * @Boundary null default component
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (InitialRadius != 0.0f)
		{
			return false;
		}
		if (InitialHalfHeight != 0.0f)
		{
			return false;
		}
		if (NewRadius != 0.0f)
		{
			return false;
		}
		if (NewHalfHeight != 0.0f)
		{
			return false;
		}
		return CapsuleComp == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.CapsuleComponent
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds 50/100 and the other stays at zero
	 * @Param Second the other actor, expected to stay at zero
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageSpecialCapsuleActor Second)
	{
		if (Second == nullptr)
		{
			throw("CapsuleComponent setup: required Second is null");
		}
		NewRadius = 50.0f;
		NewHalfHeight = 100.0f;

		if (NewRadius != 50.0f)
		{
			return false;
		}
		if (NewHalfHeight != 100.0f)
		{
			return false;
		}
		if (Second.NewRadius != 0.0f)
		{
			return false;
		}
		return Second.NewHalfHeight == 0.0f;
	}
}
/** @end */
/**
 * @begin character-movement-component
 * @summary An actor whose UCharacterMovementComponent BeginPlay writes and reads MaxWalkSpeed, JumpZVelocity and GravityScale. The observers cover the local-construct default and copy independence.
 * @topic Component
 */
UCLASS()
class ACoverageSpecialCharacterMovementActor : AActor
{
	UPROPERTY(DefaultComponent)
	UCharacterMovementComponent MovementComp;

	UPROPERTY()
	float InitialMaxWalkSpeed = 0.0f;

	UPROPERTY()
	float NewMaxWalkSpeed = 0.0f;

	UPROPERTY()
	float InitialJumpVelocity = 0.0f;

	UPROPERTY()
	float NewJumpVelocity = 0.0f;

	UPROPERTY()
	float InitialGravityScale = 0.0f;

	UPROPERTY()
	float NewGravityScale = 0.0f;

	/**
	 * WorldStory: BeginPlay reads all three movement values, writes new ones, then
	 * reads them back.
	 *
	 * @Kind WorldStory
	 * @Covers Component.CharacterMovementComponent
	 * @Inputs a default-attached UCharacterMovementComponent
	 * @Return NewMaxWalkSpeed == 800, NewJumpVelocity == 500, NewGravityScale == 1.5
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (MovementComp != nullptr)
		{
			// Read initial values
			InitialMaxWalkSpeed = MovementComp.MaxWalkSpeed;
			InitialJumpVelocity = MovementComp.JumpZVelocity;
			InitialGravityScale = MovementComp.GravityScale;

			// Set new values
			MovementComp.MaxWalkSpeed = 800.0f;
			MovementComp.JumpZVelocity = 500.0f;
			MovementComp.GravityScale = 1.5f;

			// Read back
			NewMaxWalkSpeed = MovementComp.MaxWalkSpeed;
			NewJumpVelocity = MovementComp.JumpZVelocity;
			NewGravityScale = MovementComp.GravityScale;
		}
	}

	/**
	 * Observe that a locally constructed actor has all three new values at zero.
	 *
	 * @Kind Observe
	 * @Covers Component.CharacterMovementComponent
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all three new values are 0 and MovementComp is null
	 * @Boundary null default component
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (NewMaxWalkSpeed != 0.0f)
		{
			return false;
		}
		if (NewJumpVelocity != 0.0f)
		{
			return false;
		}
		if (NewGravityScale != 0.0f)
		{
			return false;
		}
		return MovementComp == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.CharacterMovementComponent
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds 800/500 and the other stays at zero
	 * @Param Second the other actor, expected to stay at zero
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageSpecialCharacterMovementActor Second)
	{
		if (Second == nullptr)
		{
			throw("CharacterMovementComponent setup: required Second is null");
		}
		NewMaxWalkSpeed = 800.0f;
		NewJumpVelocity = 500.0f;

		if (NewMaxWalkSpeed != 800.0f)
		{
			return false;
		}
		if (NewJumpVelocity != 500.0f)
		{
			return false;
		}
		if (Second.NewMaxWalkSpeed != 0.0f)
		{
			return false;
		}
		return Second.NewJumpVelocity == 0.0f;
	}
}
/** @end */
/**
 * @begin component-activation
 * @summary A component whose BeginPlay walks IsActive through Deactivate and Activate. C++ verifies the three outcome flags by path. The observers cover the local-construct defaults and copy independence.
 * @topic Component
 */
UCLASS()
class UCoverageActivationComponent : UActorComponent
{
}

UCLASS()
class ACoverageComponentActivationActor : AActor
{
	UPROPERTY(DefaultComponent)
	UCoverageActivationComponent TestComp;

	UPROPERTY()
	bool InitiallyActive = false;

	UPROPERTY()
	bool AfterDeactivate = true;

	UPROPERTY()
	bool AfterReactivate = false;

	/**
	 * WorldStory: BeginPlay records the active state, deactivates, then reactivates.
	 *
	 * @Kind WorldStory
	 * @Covers Component.ComponentActivation
	 * @Inputs a default-attached UCoverageActivationComponent
	 * @Return InitiallyActive false, AfterDeactivate false, AfterReactivate true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		InitiallyActive = TestComp.IsActive();

		TestComp.Deactivate();
		AfterDeactivate = TestComp.IsActive();

		TestComp.Activate(true);
		AfterReactivate = TestComp.IsActive();
	}

	/**
	 * Observe that a locally constructed actor keeps its declared defaults.
	 *
	 * @Kind Observe
	 * @Covers Component.ComponentActivation
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when the declared defaults hold and TestComp is null
	 * @Boundary declared defaults
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (InitiallyActive)
		{
			return false;
		}
		if (!AfterDeactivate)
		{
			return false;
		}
		if (AfterReactivate)
		{
			return false;
		}
		return TestComp == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.ComponentActivation
	 * @Inputs this actor plus a second actor
	 * @Return true when this is reactivated and the other keeps its defaults
	 * @Param Second the other actor, expected to keep the declared defaults
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageComponentActivationActor Second)
	{
		if (Second == nullptr)
		{
			throw("ComponentActivation setup: required Second is null");
		}
		AfterReactivate = true;
		AfterDeactivate = false;

		if (!AfterReactivate)
		{
			return false;
		}
		if (AfterDeactivate)
		{
			return false;
		}
		if (Second.AfterReactivate)
		{
			return false;
		}
		return Second.AfterDeactivate;
	}
}
/** @end */
/**
 * @begin component-actor-multi-and-dynamic-lifecycle-ordering
 * @summary Root, child and later default components plus one runtime-created component, each recording the position at which its BeginPlay ran. C++ captures the default orders and creates the runtime probe, then compares the.
 * @topic Component
 */
/**
 * The root scene component, which records its BeginPlay position in the owner tag
 * order.
 *
 * @Covers Component.LifecycleOrdering
 * @Inputs none
 * @Return a scene component tagging "RootBeginPlay" on its owner
 */
UCLASS()
class UCoverageRootLifecycleComponent : USceneComponent
{
	UPROPERTY()
	int BeginPlayOrder = 0;

	/**
	 * WorldStory: tag the owner and record the position this BeginPlay took.
	 *
	 * @Kind WorldStory
	 * @Covers Component.LifecycleOrdering
	 * @Inputs the owning actor
	 * @Return BeginPlayOrder set to the owner tag count after appending
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		AActor Owner = GetOwner();
		if (Owner != nullptr)
		{
			Owner.Tags.Add(FName("RootBeginPlay"));
			BeginPlayOrder = Owner.Tags.Num();
		}
	}
}

/**
 * The child scene component, attached under the root.
 *
 * @Covers Component.LifecycleOrdering
 * @Inputs none
 * @Return a scene component tagging "ChildBeginPlay" on its owner
 */
UCLASS()
class UCoverageChildLifecycleComponent : USceneComponent
{
	UPROPERTY()
	int BeginPlayOrder = 0;

	/**
	 * WorldStory: tag the owner and record the position this BeginPlay took.
	 *
	 * @Kind WorldStory
	 * @Covers Component.LifecycleOrdering
	 * @Inputs the owning actor
	 * @Return BeginPlayOrder set to the owner tag count after appending
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		AActor Owner = GetOwner();
		if (Owner != nullptr)
		{
			Owner.Tags.Add(FName("ChildBeginPlay"));
			BeginPlayOrder = Owner.Tags.Num();
		}
	}
}

/**
 * A non-scene default component declared after the scene components.
 *
 * @Covers Component.LifecycleOrdering
 * @Inputs none
 * @Return an actor component tagging "LaterBeginPlay" on its owner
 */
UCLASS()
class UCoverageLaterLifecycleComponent : UActorComponent
{
	UPROPERTY()
	int BeginPlayOrder = 0;

	/**
	 * WorldStory: tag the owner and record the position this BeginPlay took.
	 *
	 * @Kind WorldStory
	 * @Covers Component.LifecycleOrdering
	 * @Inputs the owning actor
	 * @Return BeginPlayOrder set to the owner tag count after appending
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		AActor Owner = GetOwner();
		if (Owner != nullptr)
		{
			Owner.Tags.Add(FName("LaterBeginPlay"));
			BeginPlayOrder = Owner.Tags.Num();
		}
	}
}

/**
 * The component created at runtime rather than declared as a default component.
 *
 * @Covers Component.LifecycleOrdering
 * @Inputs none
 * @Return an actor component tagging "DynamicBeginPlay" on its owner
 */
UCLASS()
class UCoverageDynamicLifecycleComponent : UActorComponent
{
	UPROPERTY()
	int BeginPlayOrder = 0;

	/**
	 * WorldStory: tag the owner and record the position this BeginPlay took.
	 *
	 * @Kind WorldStory
	 * @Covers Component.LifecycleOrdering
	 * @Inputs the owning actor
	 * @Return BeginPlayOrder set to the owner tag count after appending
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		AActor Owner = GetOwner();
		if (Owner != nullptr)
		{
			Owner.Tags.Add(FName("DynamicBeginPlay"));
			BeginPlayOrder = Owner.Tags.Num();
		}
	}
}

UCLASS()
class ACoverageComponentMultiDynamicLifecycleActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UCoverageRootLifecycleComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root)
	UCoverageChildLifecycleComponent ChildProbe;

	UPROPERTY(DefaultComponent)
	UCoverageLaterLifecycleComponent LaterProbe;

	UPROPERTY()
	UCoverageDynamicLifecycleComponent DynamicProbe;

	UPROPERTY()
	int ActorBeginPlayOrder = 0;

	UPROPERTY()
	int RootBeginPlayOrder = 0;

	UPROPERTY()
	int ChildBeginPlayOrder = 0;

	UPROPERTY()
	int LaterBeginPlayOrder = 0;

	UPROPERTY()
	int DynamicBeginPlayOrder = 0;

	UPROPERTY()
	bool DynamicCreated = false;

	/**
	 * WorldStory: the actor tags itself last and records its own position.
	 *
	 * @Kind WorldStory
	 * @Covers Component.LifecycleOrdering
	 * @Inputs none
	 * @Return ActorBeginPlayOrder greater than 0
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Tags.Add(FName("ActorBeginPlay"));
		ActorBeginPlayOrder = Tags.Num();
	}

	/**
	 * Create the runtime probe component and record the BeginPlay position it took.
	 *
	 * @Kind Action
	 * @Covers Component.LifecycleOrdering
	 * @Inputs none
	 * @Return DynamicCreated set and DynamicBeginPlayOrder copied off the new probe
	 */
	UFUNCTION()
	void CreateRuntimeProbe()
	{
		DynamicProbe = UCoverageDynamicLifecycleComponent::Create(this, FName("DynamicProbe"));
		if (DynamicProbe == nullptr)
		{
			return;
		}

		DynamicCreated = true;
		DynamicBeginPlayOrder = DynamicProbe.BeginPlayOrder;
	}

	/**
	 * Copy the BeginPlay positions recorded by the three default components.
	 *
	 * @Kind Action
	 * @Covers Component.LifecycleOrdering
	 * @Inputs none
	 * @Return Root/Child/LaterBeginPlayOrder copied off their components
	 */
	UFUNCTION()
	void CaptureDefaultOrders()
	{
		RootBeginPlayOrder = Root.BeginPlayOrder;
		ChildBeginPlayOrder = ChildProbe.BeginPlayOrder;
		LaterBeginPlayOrder = LaterProbe.BeginPlayOrder;
	}
}
/** @end */
/**
 * @begin component-basic-declaration
 * @summary DefaultComponent declaration of a root, an attached child and a plain logic component. C++ verifies the four outcome flags by path. All flags stay false until BeginPlay runs.
 * @topic Component
 */
UCLASS()
class UCoverageBasicLogicComponent : UActorComponent
{
}

UCLASS()
class ACoverageComponentBasicActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root)
	USceneComponent Child;

	UPROPERTY(DefaultComponent)
	UCoverageBasicLogicComponent LogicComponent;

	UPROPERTY()
	bool RootIsValid = false;

	UPROPERTY()
	bool ChildIsValid = false;

	UPROPERTY()
	bool ChildIsAttached = false;

	UPROPERTY()
	bool LogicComponentIsValid = false;

	/**
	 * WorldStory: BeginPlay records that all three components exist and that the
	 * child really is attached to the root.
	 *
	 * @Kind WorldStory
	 * @Covers Component.BasicDeclaration
	 * @Inputs three default components
	 * @Return all four flags true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		RootIsValid = (Root != nullptr);
		ChildIsValid = (Child != nullptr);
		LogicComponentIsValid = (LogicComponent != nullptr);

		if (Child != nullptr && Root != nullptr)
		{
			ChildIsAttached = Child.IsAttachedTo(Root);
		}
	}
}
/** @end */
/**
 * @begin component-special-type-declarations
 * @summary Arrow, audio and input components declared as default components. C++ reads the validity flags by path. All flags stay false until BeginPlay runs.
 * @topic Component
 */
UCLASS()
class ACoverageComponentSpecialTypeActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root)
	UArrowComponent Arrow;

	UPROPERTY(DefaultComponent, Attach=Root)
	UAudioComponent Audio;

	UPROPERTY(DefaultComponent)
	UInputComponent Input;

	UPROPERTY()
	bool ArrowValid = false;

	UPROPERTY()
	bool AudioValid = false;

	UPROPERTY()
	bool InputValid = false;

	UPROPERTY()
	bool SceneTypesAttached = false;

	/**
	 * WorldStory: BeginPlay records which default components resolved and whether
	 * both scene types ended up attached to the root.
	 *
	 * @Kind WorldStory
	 * @Covers Component.SpecialTypeDeclarations
	 * @Inputs four default components
	 * @Return all four flags true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ArrowValid = Arrow != nullptr;
		AudioValid = Audio != nullptr;
		InputValid = Input != nullptr;
		SceneTypesAttached = ArrowValid && AudioValid && Arrow.IsAttachedTo(Root) && Audio.IsAttachedTo(Root);
	}
}
/** @end */
