/**
 * @summary Headless verification of all nine explicit UAnimInstance bindings on a spawned pawn and standalone instance.
 * @topic Unreal, Animation, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin anim-instance-owner-and-component-queries
 * @summary Verifies TryGetPawnOwner and GetOwningComponent on a UAnimInstance created on a spawned pawn skeletal mesh component.
 */
UCLASS()
class AAnimQueryPawn : APawn
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach = Root)
	USkeletalMeshComponent Mesh;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AAnimQueryPawn Pawn = Cast<AAnimQueryPawn>(SpawnActor(AAnimQueryPawn::StaticClass()));
	if (Pawn == nullptr || Pawn.Mesh == nullptr)
	{
		return 2;
	}

	UAnimInstance Standalone = Cast<UAnimInstance>(NewObject(Pawn.Mesh, UAnimInstance::StaticClass()));
	if (Standalone == nullptr)
	{
		return 3;
	}

	USkeletalMeshComponent OwnerComp = Standalone.GetOwningComponent();
	if (OwnerComp != Pawn.Mesh)
	{
		return 4;
	}

	APawn OwnerPawn = Standalone.TryGetPawnOwner();
	if (OwnerPawn != Pawn)
	{
		return 5;
	}

	Pawn.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin anim-instance-montage-and-curve-queries
 * @summary Verifies IsAnyMontagePlaying, GetCurrentActiveMontage, Montage_IsPlaying, Montage_GetIsStopped, Montage_GetPosition, Montage_GetCurrentSection, and GetCurveValueWithDefault.
 */
UCLASS()
class AAnimMontageQueryPawn : APawn
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach = Root)
	USkeletalMeshComponent Mesh;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AAnimMontageQueryPawn Pawn = Cast<AAnimMontageQueryPawn>(SpawnActor(AAnimMontageQueryPawn::StaticClass()));
	if (Pawn == nullptr || Pawn.Mesh == nullptr)
	{
		return 2;
	}

	UAnimInstance Anim = Cast<UAnimInstance>(NewObject(Pawn.Mesh, UAnimInstance::StaticClass()));
	UAnimMontage Montage = Cast<UAnimMontage>(NewObject(GetTransientPackage(), UAnimMontage::StaticClass()));
	if (Anim == nullptr || Montage == nullptr)
	{
		return 3;
	}

	if (Anim.IsAnyMontagePlaying())
	{
		return 4;
	}
	if (Anim.GetCurrentActiveMontage() != nullptr)
	{
		return 5;
	}
	if (Anim.Montage_IsPlaying(Montage))
	{
		return 6;
	}
	if (Anim.Montage_IsPlaying(nullptr))
	{
		return 7;
	}
	if (!Anim.Montage_GetIsStopped(Montage))
	{
		return 8;
	}

	float32 Position = Anim.Montage_GetPosition(Montage);
	if (FMath::Abs(Position) > 0.001f)
	{
		return 9;
	}

	if (Anim.Montage_IsActive(Montage))
	{
		return 10;
	}

	FName DefaultSection = Anim.Montage_GetCurrentSection();
	if (DefaultSection != NAME_None)
	{
		return 11;
	}

	float32 CurveValue = 0.0f;
	bool bFound = Anim.GetCurveValueWithDefault(FName("MissingCurve"), 0.42f, CurveValue);
	if (bFound)
	{
		return 12;
	}
	if (FMath::Abs(CurveValue - 0.42f) > 0.001f)
	{
		return 13;
	}

	Pawn.DestroyActor();
	return 0;
}
/** @end */
