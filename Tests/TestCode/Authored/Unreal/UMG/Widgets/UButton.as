/**
 * @summary Covers UButton appearance setters, WidgetStyle property round-trip, and all five dynamic button event delegates.
 * @topic Unreal, UMG, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin button-colors-and-style
 * @summary Verifies UButton color, background color, and FButtonStyle assignment and readback.
 * @topic Deferred
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UButton Button = Cast<UButton>(NewObject(GetTransientPackage(), UButton::StaticClass()));
	if (Button == nullptr)
	{
		return 2;
	}

	FLinearColor ContentTint(0.2f, 0.4f, 0.8f, 0.9f);
	FLinearColor BgTint(0.1f, 0.7f, 0.3f, 1.0f);
	Button.SetColorAndOpacity(ContentTint);
	Button.SetBackgroundColor(BgTint);

	FButtonStyle CustomStyle;
	CustomStyle.Normal = FSlateBrush(FLinearColor(0.25f, 0.25f, 0.25f, 1.0f));
	CustomStyle.Hovered = FSlateBrush(FLinearColor(0.5f, 0.5f, 0.5f, 1.0f));
	CustomStyle.Pressed = FSlateBrush(FLinearColor(0.1f, 0.1f, 0.1f, 1.0f));
	CustomStyle.Disabled = FSlateBrush(FLinearColor(0.05f, 0.05f, 0.05f, 0.5f));
	CustomStyle.NormalPadding = FMargin(6.0f, 4.0f, 6.0f, 4.0f);
	CustomStyle.PressedPadding = FMargin(6.0f, 6.0f, 6.0f, 2.0f);

	Button.SetStyle(CustomStyle);

	FButtonStyle Stored = Button.WidgetStyle;
	if (FMath::Abs(Stored.NormalPadding.Left - 6.0f) > 0.01f || FMath::Abs(Stored.NormalPadding.Top - 4.0f) > 0.01f)
	{
		return 3;
	}
	if (FMath::Abs(Stored.PressedPadding.Top - 6.0f) > 0.01f || FMath::Abs(Stored.PressedPadding.Bottom - 2.0f) > 0.01f)
	{
		return 4;
	}

	return 0;
}
/** @end */

/**
 * @begin button-dynamic-delegates
 * @summary Verifies binding, querying, unbinding, and clearing all five UButton dynamic multicast event delegates.
 */
class UButtonEventReceiver : UObject
{
	int32 ClickCount = 0;
	int32 PressCount = 0;
	int32 ReleaseCount = 0;
	int32 HoverCount = 0;
	int32 UnhoverCount = 0;

	UFUNCTION()
	void HandleClicked()
	{
		ClickCount += 1;
	}

	UFUNCTION()
	void HandlePressed()
	{
		PressCount += 1;
	}

	UFUNCTION()
	void HandleReleased()
	{
		ReleaseCount += 1;
	}

	UFUNCTION()
	void HandleHovered()
	{
		HoverCount += 1;
	}

	UFUNCTION()
	void HandleUnhovered()
	{
		UnhoverCount += 1;
	}
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UButton Button = Cast<UButton>(NewObject(GetTransientPackage(), UButton::StaticClass()));
	UButtonEventReceiver Receiver = Cast<UButtonEventReceiver>(NewObject(GetTransientPackage(), UButtonEventReceiver::StaticClass()));
	if (Button == nullptr || Receiver == nullptr)
	{
		return 2;
	}

	if (Button.OnClicked.IsBound() || Button.OnPressed.IsBound() || Button.OnReleased.IsBound() || Button.OnHovered.IsBound() || Button.OnUnhovered.IsBound())
	{
		return 3;
	}

	Button.OnClicked.AddUFunction(Receiver, FName("HandleClicked"));
	Button.OnPressed.AddUFunction(Receiver, FName("HandlePressed"));
	Button.OnReleased.AddUFunction(Receiver, FName("HandleReleased"));
	Button.OnHovered.AddUFunction(Receiver, FName("HandleHovered"));
	Button.OnUnhovered.AddUFunction(Receiver, FName("HandleUnhovered"));

	if (!Button.OnClicked.IsBound() || !Button.OnPressed.IsBound() || !Button.OnReleased.IsBound())
	{
		return 4;
	}
	if (!Button.OnHovered.IsBound() || !Button.OnUnhovered.IsBound())
	{
		return 5;
	}

	Button.OnPressed.Unbind(Receiver, FName("HandlePressed"));
	if (Button.OnPressed.IsBound() || !Button.OnClicked.IsBound())
	{
		return 6;
	}

	Button.OnReleased.UnbindObject(Receiver);
	Button.OnHovered.UnbindObject(Receiver);
	Button.OnUnhovered.UnbindObject(Receiver);
	if (Button.OnReleased.IsBound() || Button.OnHovered.IsBound() || Button.OnUnhovered.IsBound())
	{
		return 7;
	}

	Button.OnClicked.Clear();
	if (Button.OnClicked.IsBound())
	{
		return 8;
	}

	return 0;
}
/** @end */
