/**
 * @summary Covers UWidgetComponent 3D UI configuration and UWidgetInteractionComponent headless input and hit queries.
 * @topic Unreal, UMG, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin widget-component-configuration
 * @summary Verifies UWidgetComponent widget assignment, draw size, pivot, space, two-sided, geometry mode, and redraw controls.
 */
class UTestWorldPanelWidget : UUserWidget
{
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor HostActor = SpawnActor(AActor::StaticClass(), FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator);
	if (HostActor == nullptr)
	{
		return 2;
	}

	UWidgetComponent WidgetComp = Cast<UWidgetComponent>(HostActor.CreateComponent(UWidgetComponent::StaticClass(), FName("WorldPanel")));
	UUserWidget PanelWidget = UWidgetBlueprintStatics::CreateWidget(UTestWorldPanelWidget::StaticClass(), nullptr);
	if (WidgetComp == nullptr || PanelWidget == nullptr)
	{
		return 3;
	}

	WidgetComp.SetWidget(PanelWidget);
	if (WidgetComp.GetWidget() != PanelWidget || WidgetComp.GetUserWidgetObject() != PanelWidget)
	{
		return 4;
	}

	WidgetComp.SetDrawSize(FVector2D(640.0, 360.0));
	FVector2D DrawSize = WidgetComp.GetDrawSize();
	if (FMath::Abs(DrawSize.X - 640.0) > 0.01 || FMath::Abs(DrawSize.Y - 360.0) > 0.01)
	{
		return 5;
	}

	WidgetComp.SetPivot(FVector2D(0.25, 0.75));
	FVector2D Pivot = WidgetComp.GetPivot();
	if (FMath::Abs(Pivot.X - 0.25) > 0.01 || FMath::Abs(Pivot.Y - 0.75) > 0.01)
	{
		return 6;
	}

	WidgetComp.SetWidgetSpace(EWidgetSpace::Screen);
	if (WidgetComp.GetWidgetSpace() != EWidgetSpace::Screen)
	{
		return 7;
	}
	WidgetComp.SetWidgetSpace(EWidgetSpace::World);
	if (WidgetComp.GetWidgetSpace() != EWidgetSpace::World)
	{
		return 8;
	}

	WidgetComp.SetTwoSided(true);
	if (!WidgetComp.GetTwoSided())
	{
		return 9;
	}

	WidgetComp.SetManuallyRedraw(true);
	if (!WidgetComp.GetManuallyRedraw())
	{
		return 10;
	}

	WidgetComp.SetDrawAtDesiredSize(true);
	if (!WidgetComp.GetDrawAtDesiredSize())
	{
		return 11;
	}

	WidgetComp.SetRedrawTime(0.5f);
	if (FMath::Abs(WidgetComp.GetRedrawTime() - 0.5f) > 0.01f)
	{
		return 12;
	}

	WidgetComp.SetGeometryMode(EWidgetGeometryMode::Cylinder);
	WidgetComp.SetCylinderArcAngle(120.0);
	if (WidgetComp.GetGeometryMode() != EWidgetGeometryMode::Cylinder || FMath::Abs(WidgetComp.GetCylinderArcAngle() - 120.0) > 0.01)
	{
		return 13;
	}

	WidgetComp.SetBackgroundColor(FLinearColor(0.05f, 0.05f, 0.1f, 0.8f));
	WidgetComp.SetTintColorAndOpacity(FLinearColor::White);
	WidgetComp.SetTickWhenOffscreen(false);
	WidgetComp.SetWindowFocusable(true);
	WidgetComp.SetWindowVisibility(EWindowVisibility::Visible);
	WidgetComp.SetTickMode(ETickMode::Enabled);
	WidgetComp.RequestRenderUpdate();

	if (WidgetComp.GetTickWhenOffscreen() || !WidgetComp.GetWindowFocusable())
	{
		return 14;
	}

	return 0;
}
/** @end */

/**
 * @begin widget-interaction-component-input
 * @summary Verifies UWidgetInteractionComponent pointer keys, keyboard input, scroll wheel, distance, and hover queries.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor InteractorActor = SpawnActor(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	if (InteractorActor == nullptr)
	{
		return 2;
	}

	UWidgetInteractionComponent Interaction = Cast<UWidgetInteractionComponent>(
		InteractorActor.CreateComponent(UWidgetInteractionComponent::StaticClass(), FName("PointerInteractor")));
	if (Interaction == nullptr)
	{
		return 3;
	}

	Interaction.InteractionDistance = 750.0f;
	if (FMath::Abs(Interaction.InteractionDistance - 750.0f) > 0.01f)
	{
		return 4;
	}

	Interaction.PressPointerKey(EKeys::LeftMouseButton);
	Interaction.ReleasePointerKey(EKeys::LeftMouseButton);
	Interaction.PressKey(EKeys::SpaceBar, false);
	Interaction.ReleaseKey(EKeys::SpaceBar);
	Interaction.PressAndReleaseKey(EKeys::Enter);
	Interaction.SendKeyChar("A", false);
	Interaction.ScrollWheel(2.0f);

	if (Interaction.GetHoveredWidgetComponent() != nullptr)
	{
		return 5;
	}
	if (Interaction.IsOverInteractableWidget() || Interaction.IsOverFocusableWidget() || Interaction.IsOverHitTestVisibleWidget())
	{
		return 6;
	}

	FHitResult CustomHit;
	Interaction.SetCustomHitResult(CustomHit);
	FVector2D Hit2D = Interaction.Get2DHitLocation();
	if (Hit2D.X != Hit2D.X || Hit2D.Y != Hit2D.Y)
	{
		return 7;
	}

	return 0;
}
/** @end */
