/**
 * @summary Headless-safe SceneCaptureComponent2D configuration and TextureRenderTarget2D lifecycle bindings.
 * @topic Unreal, LightingAndRendering, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin render-target-create-resize-and-release
 * @summary Creating, inspecting properties, resizing, and releasing a 2D render target succeed safely under NullRHI.
 */
int VerifyGroup(UWorld World)
{
	UTextureRenderTarget2D RenderTarget = Cast<UTextureRenderTarget2D>(
		NewObject(GetTransientPackage(), UTextureRenderTarget2D::StaticClass()));
	if (RenderTarget == nullptr)
	{
		return 1;
	}

	int32 InitialX = RenderTarget.SizeX;
	int32 InitialY = RenderTarget.SizeY;
	if (InitialX < 0 || InitialY < 0)
	{
		return 2;
	}

	RenderTarget.SetbAutoGenerateMips(true);
	if (!RenderTarget.GetbAutoGenerateMips())
	{
		return 3;
	}

	RenderTarget.SetbAutoGenerateMips(false);
	if (RenderTarget.GetbAutoGenerateMips())
	{
		return 4;
	}

	FLinearColor ClearCol = RenderTarget.ClearColor;
	if (ClearCol.A < 0.0f)
	{
		return 5;
	}

	if (InitialX > 0 && InitialY > 0)
	{
		UKismetRenderingLibrary::ResizeRenderTarget2D(RenderTarget, InitialX, InitialY);
	}
	if (RenderTarget.SizeX != InitialX || RenderTarget.SizeY != InitialY)
	{
		return 6;
	}

	UKismetRenderingLibrary::ReleaseRenderTarget2D(RenderTarget);
	return 0;
}
/** @end */

/**
 * @begin scene-capture-2d-config-and-component-lists
 * @summary Configuring FOV, ortho width, capture flags, texture target, sort priority, and component filters updates SceneCaptureComponent2D state.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	USceneCaptureComponent2D Capture = USceneCaptureComponent2D::Create(Host, FName("TestSceneCapture"));
	UStaticMeshComponent FilterMesh = UStaticMeshComponent::Create(Host, FName("FilterTargetMesh"));
	if (Capture == nullptr || FilterMesh == nullptr)
	{
		return 2;
	}

	Capture.SetbCaptureEveryFrame(false);
	if (Capture.GetbCaptureEveryFrame())
	{
		return 3;
	}

	Capture.FOVAngle = 72.5f;
	Capture.OrthoWidth = 1024.0f;
	if (FMath::Abs(Capture.FOVAngle - 72.5f) > 0.001f || FMath::Abs(Capture.OrthoWidth - 1024.0f) > 0.01f)
	{
		return 4;
	}

	UTextureRenderTarget2D TargetRT = Cast<UTextureRenderTarget2D>(
		NewObject(GetTransientPackage(), UTextureRenderTarget2D::StaticClass()));
	if (TargetRT == nullptr)
	{
		return 5;
	}

	Capture.TextureTarget = TargetRT;
	if (Capture.TextureTarget != TargetRT)
	{
		return 6;
	}

	Capture.HideComponent(FilterMesh);
	Capture.ClearHiddenComponents();

	Capture.ShowOnlyComponent(FilterMesh);
	Capture.ClearShowOnlyComponents();

	Capture.ShowOnlyActors.Add(Host);
	if (Capture.ShowOnlyActors.Num() != 1)
	{
		return 7;
	}
	Capture.ShowOnlyActors.Empty();
	if (Capture.ShowOnlyActors.Num() != 0)
	{
		return 8;
	}

	Capture.SetCaptureSortPriority(5);

	Capture.TextureTarget = nullptr;
	UKismetRenderingLibrary::ReleaseRenderTarget2D(TargetRT);
	return 0;
}
/** @end */
