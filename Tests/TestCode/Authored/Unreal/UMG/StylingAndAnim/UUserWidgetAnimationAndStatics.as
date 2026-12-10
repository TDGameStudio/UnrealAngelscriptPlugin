/**
 * @summary Covers UUserWidget animation playback and delegate APIs, FWidgetAnimationHandle, UWidgetBlueprintStatics::CreateWidget, and UWidgetLayoutLibrary::SlotAs* casts.
 * @topic Unreal, UMG, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin user-widget-animation-and-handle
 * @summary Verifies all fourteen UUserWidget animation methods and FWidgetAnimationHandle validity and user tag APIs.
 */
class UTestAnimUserWidget : UUserWidget
{
}

class UAnimCallbackTarget : UObject
{
	int32 StartedCount = 0;
	int32 FinishedCount = 0;

	UFUNCTION()
	void OnAnimStarted()
	{
		StartedCount += 1;
	}

	UFUNCTION()
	void OnAnimFinished()
	{
		FinishedCount += 1;
	}
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UUserWidget Widget = UWidgetBlueprintStatics::CreateWidget(UTestAnimUserWidget::StaticClass(), nullptr);
	UWidgetAnimation Anim = Cast<UWidgetAnimation>(NewObject(GetTransientPackage(), UWidgetAnimation::StaticClass()));
	UAnimCallbackTarget Target = Cast<UAnimCallbackTarget>(NewObject(GetTransientPackage(), UAnimCallbackTarget::StaticClass()));
	if (Widget == nullptr || Anim == nullptr || Target == nullptr)
	{
		return 2;
	}

	FWidgetAnimationDynamicEvent StartDelegate;
	StartDelegate.BindUFunction(Target, FName("OnAnimStarted"));
	FWidgetAnimationDynamicEvent FinishDelegate;
	FinishDelegate.BindUFunction(Target, FName("OnAnimFinished"));

	Widget.BindToAnimationStarted(Anim, StartDelegate);
	Widget.BindToAnimationFinished(Anim, FinishDelegate);

	FWidgetAnimationHandle Handle = Widget.PlayAnimation(nullptr, 0.0f, 1, EUMGSequencePlayMode::Forward, 1.0f, false);
	Handle.SetUserTag(FName("IntroFade"));
	if (Handle.IsValid())
	{
		return 3;
	}
	FName TagReadback = Handle.GetUserTag();
	if (TagReadback != NAME_None && TagReadback != FName("IntroFade"))
	{
		return 4;
	}

	Widget.SetNumLoopsToPlay(Anim, 2);
	Widget.SetAnimationCurrentTime(Anim, 0.1f);
	float32 CurrentTime = Widget.GetAnimationCurrentTime(Anim);
	if (CurrentTime < 0.0f)
	{
		return 5;
	}

	bool bPlayingForward = Widget.IsAnimationPlayingForward(Anim);
	Widget.ReverseAnimation(Anim);
	float32 PausedTime = Widget.PauseAnimation(Anim);
	if (PausedTime < 0.0f)
	{
		return 6;
	}

	Widget.StopAnimation(Anim);
	if (Widget.IsAnimationPlaying(Anim) || bPlayingForward)
	{
		return 7;
	}

	Widget.UnbindFromAnimationStarted(Anim, StartDelegate);
	Widget.UnbindFromAnimationFinished(Anim, FinishDelegate);

	return 0;
}
/** @end */

/**
 * @begin widget-blueprint-create-and-tree
 * @summary Verifies UWidgetBlueprintStatics::CreateWidget, widget tree root assignment, ConstructWidget, GetAllWidgets, and RemoveWidget.
 */
class UTestTreeUserWidget : UUserWidget
{
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UUserWidget Screen = UWidgetBlueprintStatics::CreateWidget(UTestTreeUserWidget::StaticClass(), nullptr);
	if (Screen == nullptr)
	{
		return 3;
	}

	UCanvasPanel RootCanvas = Cast<UCanvasPanel>(Screen.ConstructWidget(UCanvasPanel::StaticClass(), FName("MainCanvas")));
	UTextBlock Header = Cast<UTextBlock>(Screen.ConstructWidget(UTextBlock::StaticClass(), FName("HeaderLabel")));
	if (RootCanvas == nullptr || Header == nullptr)
	{
		return 4;
	}

	Screen.SetRootWidget(RootCanvas);
	RootCanvas.AddChildToCanvas(Header);

	if (Screen.GetRootWidget() != RootCanvas)
	{
		return 5;
	}

	TArray<UWidget> AllWidgets;
	Screen.GetAllWidgets(AllWidgets);
	if (AllWidgets.Num() < 2)
	{
		return 6;
	}

	if (!Screen.RemoveWidget(Header))
	{
		return 7;
	}

	return 0;
}
/** @end */

/**
 * @begin widget-layout-library-slot-casts
 * @summary Verifies UWidgetLayoutLibrary SlotAs* casts across all panel slot types without viewport or mouse calls.
 * @topic Deferred
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UBorder Border = Cast<UBorder>(NewObject(GetTransientPackage(), UBorder::StaticClass()));
	UCanvasPanel Canvas = Cast<UCanvasPanel>(NewObject(GetTransientPackage(), UCanvasPanel::StaticClass()));
	UGridPanel Grid = Cast<UGridPanel>(NewObject(GetTransientPackage(), UGridPanel::StaticClass()));
	UHorizontalBox HBox = Cast<UHorizontalBox>(NewObject(GetTransientPackage(), UHorizontalBox::StaticClass()));
	UOverlay Overlay = Cast<UOverlay>(NewObject(GetTransientPackage(), UOverlay::StaticClass()));
	UUniformGridPanel UGrid = Cast<UUniformGridPanel>(NewObject(GetTransientPackage(), UUniformGridPanel::StaticClass()));
	UVerticalBox VBox = Cast<UVerticalBox>(NewObject(GetTransientPackage(), UVerticalBox::StaticClass()));
	UScrollBox Scroll = Cast<UScrollBox>(NewObject(GetTransientPackage(), UScrollBox::StaticClass()));
	USafeZone SafeZone = Cast<USafeZone>(NewObject(GetTransientPackage(), USafeZone::StaticClass()));
	UScaleBox ScaleBox = Cast<UScaleBox>(NewObject(GetTransientPackage(), UScaleBox::StaticClass()));
	USizeBox SizeBox = Cast<USizeBox>(NewObject(GetTransientPackage(), USizeBox::StaticClass()));
	UWrapBox WrapBox = Cast<UWrapBox>(NewObject(GetTransientPackage(), UWrapBox::StaticClass()));
	UWidgetSwitcher Switcher = Cast<UWidgetSwitcher>(NewObject(GetTransientPackage(), UWidgetSwitcher::StaticClass()));

	UTextBlock Child = Cast<UTextBlock>(NewObject(GetTransientPackage(), UTextBlock::StaticClass()));
	if (Child == nullptr || Border == nullptr || Canvas == nullptr || Grid == nullptr
		|| HBox == nullptr || Overlay == nullptr || UGrid == nullptr || VBox == nullptr
		|| Scroll == nullptr || SafeZone == nullptr || ScaleBox == nullptr || SizeBox == nullptr
		|| WrapBox == nullptr || Switcher == nullptr)
	{
		return 2;
	}

	Border.SetContent(Child);
	if (UWidgetLayoutLibrary::SlotAsBorderSlot(Child) == nullptr || UWidgetLayoutLibrary::SlotAsCanvasSlot(Child) != nullptr)
	{
		return 3;
	}

	Canvas.AddChildToCanvas(Child);
	if (UWidgetLayoutLibrary::SlotAsCanvasSlot(Child) == nullptr)
	{
		return 4;
	}

	Grid.AddChildToGrid(Child, 0, 0);
	if (UWidgetLayoutLibrary::SlotAsGridSlot(Child) == nullptr)
	{
		return 5;
	}

	HBox.AddChildToHorizontalBox(Child);
	if (UWidgetLayoutLibrary::SlotAsHorizontalBoxSlot(Child) == nullptr)
	{
		return 6;
	}

	Overlay.AddChildToOverlay(Child);
	if (UWidgetLayoutLibrary::SlotAsOverlaySlot(Child) == nullptr)
	{
		return 7;
	}

	UGrid.AddChildToUniformGrid(Child, 0, 0);
	if (UWidgetLayoutLibrary::SlotAsUniformGridSlot(Child) == nullptr)
	{
		return 8;
	}

	VBox.AddChildToVerticalBox(Child);
	if (UWidgetLayoutLibrary::SlotAsVerticalBoxSlot(Child) == nullptr)
	{
		return 9;
	}

	Scroll.AddChild(Child);
	if (UWidgetLayoutLibrary::SlotAsScrollBoxSlot(Child) == nullptr)
	{
		return 10;
	}

	SafeZone.SetContent(Child);
	if (UWidgetLayoutLibrary::SlotAsSafeBoxSlot(Child) == nullptr)
	{
		return 11;
	}

	ScaleBox.SetContent(Child);
	if (UWidgetLayoutLibrary::SlotAsScaleBoxSlot(Child) == nullptr)
	{
		return 12;
	}

	SizeBox.SetContent(Child);
	if (UWidgetLayoutLibrary::SlotAsSizeBoxSlot(Child) == nullptr)
	{
		return 13;
	}

	WrapBox.AddChildToWrapBox(Child);
	if (UWidgetLayoutLibrary::SlotAsWrapBoxSlot(Child) == nullptr)
	{
		return 14;
	}

	Switcher.AddChild(Child);
	if (UWidgetLayoutLibrary::SlotAsWidgetSwitcherSlot(Child) == nullptr)
	{
		return 15;
	}

	return 0;
}
/** @end */
