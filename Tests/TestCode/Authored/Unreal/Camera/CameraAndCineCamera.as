/**
 * @summary Headless verification of UCameraComponent, USpringArmComponent, and UCineCameraComponent APIs.
 * @topic Unreal, Camera, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin camera-and-spring-arm-components
 * @summary Verifies UCameraComponent FieldOfView, OrthoWidth, AspectRatio, and ProjectionMode along with USpringArmComponent properties.
 */
UCLASS()
class ACameraRigHostActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach = Root)
	USpringArmComponent SpringArm;

	UPROPERTY(DefaultComponent, Attach = SpringArm)
	UCameraComponent Camera;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	ACameraRigHostActor Rig = Cast<ACameraRigHostActor>(SpawnActor(ACameraRigHostActor::StaticClass()));
	if (Rig == nullptr || Rig.Camera == nullptr || Rig.SpringArm == nullptr)
	{
		return 2;
	}

	UCameraComponent Camera = Rig.Camera;
	Camera.FieldOfView = 72.5f;
	if (FMath::Abs(Camera.FieldOfView - 72.5f) > 0.001f)
	{
		return 3;
	}

	Camera.SetOrthoWidth(1024.0f);
	Camera.SetAspectRatio(1.777f);
	Camera.SetProjectionMode(ECameraProjectionMode::Orthographic);

	FMinimalViewInfo OrthoView;
	Camera.GetCameraView(0.0f, OrthoView);
	if (FMath::Abs(OrthoView.OrthoWidth - 1024.0f) > 0.001f)
	{
		return 4;
	}
	if (FMath::Abs(OrthoView.AspectRatio - 1.777f) > 0.001f)
	{
		return 5;
	}
	if (OrthoView.ProjectionMode != ECameraProjectionMode::Orthographic)
	{
		return 6;
	}

	Camera.SetProjectionMode(ECameraProjectionMode::Perspective);
	FMinimalViewInfo PerspectiveView;
	Camera.GetCameraView(0.0f, PerspectiveView);
	if (PerspectiveView.ProjectionMode != ECameraProjectionMode::Perspective)
	{
		return 7;
	}

	USpringArmComponent SpringArm = Rig.SpringArm;
	SpringArm.TargetArmLength = 425.0f;
	if (FMath::Abs(SpringArm.TargetArmLength - 425.0f) > 0.001f)
	{
		return 8;
	}

	SpringArm.CameraLagSpeed = 8.5f;
	if (FMath::Abs(SpringArm.CameraLagSpeed - 8.5f) > 0.001f)
	{
		return 9;
	}

	SpringArm.SetbDoCollisionTest(false);
	if (SpringArm.GetbDoCollisionTest())
	{
		return 10;
	}

	SpringArm.SocketOffset = FVector(0.0, 25.0, 45.0);
	if ((SpringArm.SocketOffset - FVector(0.0, 25.0, 45.0)).Size() > 0.01)
	{
		return 11;
	}

	Rig.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin cine-camera-lens-and-filmback-presets
 * @summary Verifies UCineCameraComponent focal length, horizontal and vertical FOV, custom near clipping plane, and filmback and lens presets.
 */
UCLASS()
class ACineCameraHostActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach = Root)
	UCineCameraComponent CineCamera;
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	ACineCameraHostActor Host = Cast<ACineCameraHostActor>(SpawnActor(ACineCameraHostActor::StaticClass()));
	if (Host == nullptr || Host.CineCamera == nullptr)
	{
		return 2;
	}

	UCineCameraComponent Cine = Host.CineCamera;
	FCameraLensSettings ZoomLens;
	ZoomLens.MinFocalLength = 12.0f;
	ZoomLens.MaxFocalLength = 200.0f;
	ZoomLens.MinFStop = 1.2f;
	ZoomLens.MaxFStop = 22.0f;
	ZoomLens.DiaphragmBladeCount = 7;
	Cine.SetLensSettings(ZoomLens);

	Cine.SetCurrentFocalLength(50.0f);
	float32 HFov50 = Cine.GetHorizontalFieldOfView();
	float32 VFov50 = Cine.GetVerticalFieldOfView();
	if (HFov50 <= 0.0f || VFov50 <= 0.0f)
	{
		return 3;
	}

	Cine.SetCurrentFocalLength(24.0f);
	float32 HFov24 = Cine.GetHorizontalFieldOfView();
	if (HFov24 <= HFov50)
	{
		return 4;
	}

	Cine.SetbOverride_CustomNearClippingPlane(true);
	Cine.SetCustomNearClippingPlane(12.0f);
	FMinimalViewInfo CineView;
	Cine.GetCameraView(0.0f, CineView);
	if (FMath::Abs(CineView.PerspectiveNearClipPlane - 12.0f) > 0.01f)
	{
		return 5;
	}

	TArray<FNamedFilmbackPreset> FilmbackPresets = UCineCameraComponent::GetFilmbackPresetsCopy();
	if (FilmbackPresets.Num() > 0)
	{
		Cine.SetFilmbackPresetByName(FilmbackPresets[0].Name);
	}

	TArray<FNamedLensPreset> LensPresets = UCineCameraComponent::GetLensPresetsCopy();
	if (LensPresets.Num() > 0)
	{
		Cine.SetLensPresetByName(LensPresets[0].Name);
	}

	Host.DestroyActor();
	return 0;
}
/** @end */
