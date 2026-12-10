/**
 * @summary Headless verification of APlayerCameraManager, UCameraModifier, UCameraShakeBase, and UCameraShakeSourceComponent APIs.
 * @topic Unreal, Camera, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin player-camera-manager-modifiers-and-fade
 * @summary Verifies APlayerCameraManager modifier lifecycle, GetFOVAngle, StartCameraFade, SetManualCameraFade, StopCameraFade, and UCameraModifier enable and disable state.
 */
UCLASS()
class UCustomProbeCameraModifier : UCameraModifier
{
	UCustomProbeCameraModifier()
	{
		Priority = 64;
	}
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	APlayerCameraManager CameraManager = Cast<APlayerCameraManager>(SpawnActor(APlayerCameraManager::StaticClass()));
	if (CameraManager == nullptr)
	{
		return 2;
	}

	UCameraModifier Added = CameraManager.AddNewCameraModifier(UCustomProbeCameraModifier::StaticClass());
	if (Added == nullptr)
	{
		return 3;
	}
	if (Added.Priority != 64)
	{
		return 4;
	}
	if (Added.Alpha < 0.0f)
	{
		return 5;
	}

	UCameraModifier Found = CameraManager.FindCameraModifierByClass(UCustomProbeCameraModifier::StaticClass());
	if (Found != Added)
	{
		return 6;
	}

	Added.DisableModifier(true);
	if (!Added.IsDisabled())
	{
		return 7;
	}

	Added.EnableModifier();
	if (Added.IsDisabled())
	{
		return 8;
	}

	if (!CameraManager.RemoveCameraModifier(Added))
	{
		return 9;
	}
	if (CameraManager.FindCameraModifierByClass(UCustomProbeCameraModifier::StaticClass()) != nullptr)
	{
		return 10;
	}

	float32 Fov = CameraManager.GetFOVAngle();
	if (Fov <= 0.0f)
	{
		return 11;
	}

	CameraManager.StartCameraFade(0.0f, 1.0f, 0.5f, FLinearColor::Black, false, true);
	CameraManager.SetManualCameraFade(0.5f, FLinearColor::Black, false);
	CameraManager.StopCameraFade();

	CameraManager.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin camera-shake-base-and-source-component
 * @summary Verifies UCameraShakeBase root shake pattern and ShakeScale along with UCameraShakeSourceComponent Start, StopAllCameraShakes, GetAttenuationFactor, and InnerAttenuationRadius.
 */
UCLASS()
class UTestProbeCameraShake : UCameraShakeBase
{
}

UCLASS()
class ACameraShakeSourceHostActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach = Root)
	UCameraShakeSourceComponent ShakeSource;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UTestProbeCameraShake Shake = Cast<UTestProbeCameraShake>(NewObject(GetTransientPackage(), UTestProbeCameraShake::StaticClass()));
	if (Shake == nullptr)
	{
		return 2;
	}

	Shake.ShakeScale = 1.75f;
	if (FMath::Abs(Shake.ShakeScale - 1.75f) > 0.001f)
	{
		return 3;
	}

	Shake.SetRootShakePattern(nullptr);
	if (Shake.GetRootShakePattern() != nullptr)
	{
		return 4;
	}

	ACameraShakeSourceHostActor Host = Cast<ACameraShakeSourceHostActor>(SpawnActor(ACameraShakeSourceHostActor::StaticClass(), FVector::ZeroVector));
	if (Host == nullptr || Host.ShakeSource == nullptr)
	{
		return 5;
	}

	UCameraShakeSourceComponent Source = Host.ShakeSource;
	Source.InnerAttenuationRadius = 150.0f;
	Source.OuterAttenuationRadius = 600.0f;
	if (FMath::Abs(Source.InnerAttenuationRadius - 150.0f) > 0.01f)
	{
		return 6;
	}

	float32 NearFactor = Source.GetAttenuationFactor(FVector(50.0, 0.0, 0.0));
	float32 FarFactor = Source.GetAttenuationFactor(FVector(1200.0, 0.0, 0.0));
	if (NearFactor < FarFactor)
	{
		return 7;
	}

	Source.Start();
	Source.StopAllCameraShakes(true);

	Host.DestroyActor();
	return 0;
}
/** @end */
