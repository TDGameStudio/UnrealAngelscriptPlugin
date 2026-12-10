/**
 * @summary Covers UWidget visibility, enablement, focus, parenting, render transform mixin, and UWidgetNavigation rules.
 * @topic Unreal, UMG, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin widget-visibility-and-enablement
 * @summary Verifies UWidget visibility transitions and enabled state toggles on a constructed child widget.
 */
class UTestVisHostWidget : UUserWidget
{
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UUserWidget Host = UWidgetBlueprintStatics::CreateWidget(UTestVisHostWidget::StaticClass(), nullptr);
	if (Host == nullptr)
	{
		return 2;
	}

	UTextBlock Label = Cast<UTextBlock>(Host.ConstructWidget(UTextBlock::StaticClass(), FName("StatusLabel")));
	if (Label == nullptr)
	{
		return 3;
	}

	Label.SetVisibility(ESlateVisibility::Hidden);
	if (Label.GetVisibility() != ESlateVisibility::Hidden)
	{
		return 4;
	}

	Label.SetVisibility(ESlateVisibility::Collapsed);
	if (Label.GetVisibility() != ESlateVisibility::Collapsed)
	{
		return 5;
	}

	Label.SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	if (Label.GetVisibility() != ESlateVisibility::SelfHitTestInvisible)
	{
		return 6;
	}

	Label.SetVisibility(ESlateVisibility::Visible);
	if (Label.GetVisibility() != ESlateVisibility::Visible)
	{
		return 7;
	}

	Label.SetIsEnabled(false);
	if (Label.GetIsEnabled())
	{
		return 8;
	}

	Label.SetIsEnabled(true);
	if (!Label.GetIsEnabled())
	{
		return 9;
	}

	return 0;
}
/** @end */

/**
 * @begin widget-parent-focus-and-render-transform
 * @summary Verifies UWidget GetParent, keyboard and user focus calls, and RenderTransform property round-trip.
 */
class UTestFocusHostWidget : UUserWidget
{
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	APlayerController PlayerController = Cast<APlayerController>(SpawnActor(APlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	if (PlayerController == nullptr)
	{
		return 2;
	}

	UUserWidget Host = UWidgetBlueprintStatics::CreateWidget(UTestFocusHostWidget::StaticClass(), nullptr);
	if (Host == nullptr)
	{
		return 3;
	}

	UVerticalBox Container = Cast<UVerticalBox>(Host.ConstructWidget(UVerticalBox::StaticClass(), FName("FocusContainer")));
	UButton ActionButton = Cast<UButton>(Host.ConstructWidget(UButton::StaticClass(), FName("ActionButton")));
	if (Container == nullptr || ActionButton == nullptr)
	{
		return 4;
	}

	Host.SetRootWidget(Container);
	if (ActionButton.GetParent() != nullptr)
	{
		return 5;
	}

	Container.AddChild(ActionButton);
	if (ActionButton.GetParent() != Container)
	{
		return 6;
	}

	ActionButton.SetKeyboardFocus();
	ActionButton.SetUserFocus(PlayerController);
	if (!ActionButton.GetIsEnabled())
	{
		return 7;
	}
	ActionButton.SetIsEnabled(false);
	if (ActionButton.HasKeyboardFocus() || ActionButton.HasUserFocus(PlayerController))
	{
		return 8;
	}
	ActionButton.SetIsEnabled(true);

	FWidgetTransform DesiredTransform;
	DesiredTransform.Translation = FVector2D(18.0, -24.0);
	DesiredTransform.Scale = FVector2D(1.5, 2.0);
	DesiredTransform.Shear = FVector2D(0.25, -0.5);
	DesiredTransform.Angle = 45.0f;
	ActionButton.SetRenderTransform(DesiredTransform);
	if (FMath::Abs(ActionButton.GetRenderTransformAngle() - 45.0f) > 0.01f)
	{
		return 9;
	}

	ActionButton.SetRenderTransformAngle(90.0f);
	if (FMath::Abs(ActionButton.GetRenderTransformAngle() - 90.0f) > 0.01f)
	{
		return 10;
	}

	ActionButton.SetRenderOpacity(0.5f);
	if (FMath::Abs(ActionButton.GetRenderOpacity() - 0.5f) > 0.01f)
	{
		return 11;
	}

	return 0;
}
/** @end */

/**
 * @begin widget-navigation-rules
 * @summary Verifies UWidget navigation rule configuration and UWidgetNavigation data inspection inside a widget tree.
 */
class UTestVisHostWidget : UUserWidget
{
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UUserWidget Host = UWidgetBlueprintStatics::CreateWidget(UTestVisHostWidget::StaticClass(), nullptr);
	if (Host == nullptr)
	{
		return 2;
	}

	UVerticalBox RootPanel = Cast<UVerticalBox>(Host.ConstructWidget(UVerticalBox::StaticClass(), FName("NavRoot")));
	UButton TopButton = Cast<UButton>(Host.ConstructWidget(UButton::StaticClass(), FName("TopNavButton")));
	UButton BottomButton = Cast<UButton>(Host.ConstructWidget(UButton::StaticClass(), FName("BottomNavButton")));
	if (RootPanel == nullptr || TopButton == nullptr || BottomButton == nullptr)
	{
		return 3;
	}

	Host.SetRootWidget(RootPanel);
	RootPanel.AddChild(TopButton);
	RootPanel.AddChild(BottomButton);

	TopButton.SetAllNavigationRules(EUINavigationRule::Stop, NAME_None);
	TopButton.SetNavigationRuleBase(EUINavigation::Up, EUINavigationRule::Wrap);
	TopButton.SetNavigationRuleExplicit(EUINavigation::Down, BottomButton);

	UWidgetNavigation Nav = TopButton.Navigation;
	if (Nav == nullptr)
	{
		return 4;
	}
	if (Nav.Up.Rule != EUINavigationRule::Wrap)
	{
		return 5;
	}
	if (Nav.Down.Rule != EUINavigationRule::Explicit)
	{
		return 6;
	}
	if (Nav.Left.Rule != EUINavigationRule::Stop || Nav.Right.Rule != EUINavigationRule::Stop)
	{
		return 7;
	}

	return 0;
}
/** @end */
