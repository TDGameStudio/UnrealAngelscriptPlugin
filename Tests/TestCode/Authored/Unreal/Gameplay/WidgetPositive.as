/**
 * @summary Migrated Gameplay WidgetPositive scenarios (18 cases).
 * @topic Unreal, Gameplay, GameTest
 */

/**
 * @begin border-and-margin-state-round-trips
 * @summary UBorder setters plus FMargin totals. C++ executes BorderAndMarginOperations and expects 1, so that name is part of the contract and is kept verbatim. The observers cover the empty FMargin totals; a missed MakeWidget.
 * @topic Deferred
 */
namespace WidgetTest
{
	// Build a bordered text child and apply padding, brush, color and alignment.
	UFUNCTION()
	int BorderAndMarginOperations()
	{
		UBorder Border = Cast<UBorder>(MakeWidget(UBorder::StaticClass(), n"BorderProbe"));
		UTextBlock Content = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), n"BorderContentProbe"));
		if (Border == null || Content == null)
		{
			return 0;
		}

		FMargin Padding = FMargin(4.0f, 5.0f, 6.0f, 7.0f);
		if (Padding.GetTotalSpaceAlongHorizontal() != 10.0f
			|| Padding.GetTotalSpaceAlongVertical() != 12.0f)
		{
			return 10;
		}

		FSlateBrush Brush = FSlateBrush(FLinearColor(0.05f, 0.15f, 0.25f, 1.0f));
		Brush.DrawAs = ESlateBrushDrawType::Border;
		Brush.Margin = Padding;
		Brush.TintColor = FSlateColor(FLinearColor(0.35f, 0.45f, 0.55f, 1.0f));
		Border.SetBrush(Brush);
		Border.SetBrushColor(FLinearColor(0.65f, 0.55f, 0.45f, 1.0f));
		Border.SetContentColorAndOpacity(FLinearColor(0.25f, 0.5f, 0.75f, 1.0f));
		Border.SetPadding(Padding);
		Border.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
		Border.SetVerticalAlignment(EVerticalAlignment::VAlign_Bottom);
		return Border.SetContent(Content) != null && Content.GetParent() == Border ? 1 : 20;
	}

	// Observe that a default FMargin has zero totals on both axes.
	UFUNCTION()
	bool DefaultMarginEmptyTotals()
	{
		FMargin Padding;

		if (Padding.GetTotalSpaceAlongHorizontal() != 0.0f)
		{
			return false;
		}
		return Padding.GetTotalSpaceAlongVertical() == 0.0f;
	}
}
/** @end */

/**
 * @begin button-style-round-trip
 * @summary UButton WidgetStyle and SetStyle round-trip of an FButtonStyle. C++ executes ButtonStyleRoundTrip and expects 1, so that name is part of the contract and is kept verbatim. The observers cover a copied style that does not.
 * @topic Deferred
 */
namespace WidgetTest
{
	// Write a button style through WidgetStyle and then through SetStyle.
	UFUNCTION()
	int ButtonStyleRoundTrip()
	{
		UButton Button = Cast<UButton>(MakeWidget(UButton::StaticClass(), n"ButtonStyleProbe"));
		if (Button == null)
		{
			return 0;
		}

		FButtonStyle Style = Button.WidgetStyle;
		Style.Normal = FSlateBrush(FLinearColor(0.10f, 0.20f, 0.30f, 1.0f));
		Style.Hovered = FSlateBrush(FLinearColor(0.20f, 0.30f, 0.40f, 1.0f));
		Style.Pressed = FSlateBrush(FLinearColor(0.30f, 0.40f, 0.50f, 1.0f));
		Style.Disabled = FSlateBrush(FLinearColor(0.40f, 0.50f, 0.60f, 1.0f));
		Style.NormalPadding = FMargin(1.0f, 2.0f, 3.0f, 4.0f);
		Style.PressedPadding = FMargin(5.0f, 6.0f, 7.0f, 8.0f);
		Button.WidgetStyle = Style;

		FButtonStyle CopiedStyle = Button.WidgetStyle;
		CopiedStyle.Normal = FSlateBrush(FLinearColor(0.55f, 0.65f, 0.75f, 1.0f));
		CopiedStyle.PressedPadding = FMargin(9.0f, 10.0f, 11.0f, 12.0f);
		Button.SetStyle(CopiedStyle);
		return 1;
	}

	// Observe that mutating a copied FButtonStyle leaves the original padding alone.
	UFUNCTION()
	bool CopiedStyleIndependence()
	{
		FButtonStyle Style;
		Style.NormalPadding = FMargin(1.0f, 2.0f, 3.0f, 4.0f);
		FButtonStyle CopiedStyle = Style;
		CopiedStyle.NormalPadding = FMargin(9.0f, 10.0f, 11.0f, 12.0f);

		if (Style.NormalPadding.GetTotalSpaceAlongHorizontal() != 4.0f)
		{
			return false;
		}
		return CopiedStyle.NormalPadding.GetTotalSpaceAlongHorizontal() == 20.0f;
	}
}
/** @end */

/**
 * @begin combo-panel-size-box-and-brush-state-round-trips
 * @summary ComboBoxString options, PanelWidget children, SizeBox overrides and an FSlateBrush field write. C++ executes each helper and expects 1, so those names are part of the contract and are kept verbatim. Removing Medium.
 * @topic Deferred
 */
namespace WidgetTest
{
	// Add, select and remove combo-box string options.
	UFUNCTION()
	int ComboBoxStringOptions()
	{
		UComboBoxString Combo = Cast<UComboBoxString>(MakeWidget(UComboBoxString::StaticClass(), n"ComboProbe"));
		if (Combo == null)
		{
			return 0;
		}

		Combo.AddOption("Low");
		Combo.AddOption("Medium");
		Combo.AddOption("High");
		if (Combo.GetOptionCount() != 3 || Combo.FindOptionIndex("Medium") != 1)
		{
			return 10;
		}

		Combo.SetSelectedOption("High");
		if (Combo.GetSelectedOption() != "High")
		{
			return 20;
		}

		if (!Combo.RemoveOption("Medium"))
		{
			return 30;
		}
		if (Combo.GetOptionCount() != 2 || Combo.FindOptionIndex("Medium") != -1)
		{
			return 40;
		}

		return 1;
	}

	// Add, remove and clear children on a panel widget.
	UFUNCTION()
	int PanelWidgetBaseOperations()
	{
		UPanelWidget Panel = Cast<UPanelWidget>(MakeWidget(UVerticalBox::StaticClass(), n"PanelBaseProbe"));
		UTextBlock First = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), n"PanelBaseFirst"));
		UTextBlock Second = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), n"PanelBaseSecond"));
		if (Panel == null || First == null || Second == null)
		{
			return 0;
		}

		if (Panel.AddChild(First) == null || Panel.AddChild(Second) == null)
		{
			return 10;
		}
		if (Panel.GetChildrenCount() != 2 || Panel.GetChildAt(1) != Second)
		{
			return 20;
		}
		if (!Panel.RemoveChild(First) || First.GetParent() != null)
		{
			return 30;
		}
		if (Panel.GetChildrenCount() != 1 || Panel.GetChildAt(0) != Second)
		{
			return 40;
		}

		Panel.ClearChildren();
		return !Panel.HasAnyChildren() && Second.GetParent() == null ? 1 : 50;
	}

	// Write width, height and min-desired-width overrides onto a size box.
	UFUNCTION()
	int SizeBoxOverrideAccessors()
	{
		USizeBox SizeBox = Cast<USizeBox>(MakeWidget(USizeBox::StaticClass(), n"SizeBoxRoundTripProbe"));
		if (SizeBox == null)
		{
			return 0;
		}

		SizeBox.SetWidthOverride(321.0f);
		SizeBox.SetHeightOverride(123.0f);
		SizeBox.SetMinDesiredWidth(222.0f);
		return 1;
	}

	// Write an FSlateBrush onto an image.
	UFUNCTION()
	int SlateBrushFieldRoundTrip()
	{
		UImage Image = Cast<UImage>(MakeWidget(UImage::StaticClass(), n"BrushFieldProbe"));
		if (Image == null)
		{
			return 0;
		}

		FSlateBrush Brush = FSlateBrush(FLinearColor(0.15f, 0.25f, 0.35f, 1.0f));
		Brush.ImageSize = FVector2f(48.0f, 24.0f);
		Brush.DrawAs = ESlateBrushDrawType::Box;
		Brush.TintColor = FSlateColor(FLinearColor(0.45f, 0.55f, 0.65f, 1.0f));
		Image.SetBrush(Brush);
		return 1;
	}
}
/** @end */

/**
 * @begin common-control-property-methods
 * @summary Common control property methods for text, editable text, progress, slider, checkbox, image and button. C++ executes each helper and expects 1, so those names are part of the contract and are kept verbatim. Slider.
 * @topic Deferred
 */
namespace WidgetTest
{
	// Write text, color, font, width and justification onto a text block.
	UFUNCTION()
	int TextBlockControl()
	{
		UTextBlock Text = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), n"TextProbe"));
		if (Text == null)
		{
			return 0;
		}

		Text.SetText(FText::FromString("Score 42"));
		FText CurrentText = Text.GetText();
		Text.SetColorAndOpacity(FSlateColor(FLinearColor(0.25f, 0.5f, 0.75f, 1.0f)));
		FSlateFontInfo Font;
		Text.SetFont(Font);
		Text.SetFontSize(24);
		Text.SetMinDesiredWidth(128.0f);
		Text.SetJustification(ETextJustify::Center);
		return 1;
	}

	// Write text, hint, read-only and justification onto an editable text.
	UFUNCTION()
	int EditableTextControl()
	{
		UEditableText Editable = Cast<UEditableText>(MakeWidget(UEditableText::StaticClass(), n"EditableProbe"));
		if (Editable == null)
		{
			return 0;
		}

		Editable.SetText(FText::FromString("Player"));
		Editable.SetHintText(FText::FromString("Name"));
		Editable.SetIsReadOnly(true);
		Editable.SetJustification(ETextJustify::Right);
		FText CurrentText = Editable.GetText();
		return 1;
	}

	// Write percent and fill color onto a progress bar.
	UFUNCTION()
	int ProgressBarControl()
	{
		UProgressBar Bar = Cast<UProgressBar>(MakeWidget(UProgressBar::StaticClass(), n"ProgressProbe"));
		if (Bar == null)
		{
			return 0;
		}

		Bar.SetPercent(0.75f);
		Bar.SetFillColorAndOpacity(FLinearColor(0.1f, 0.2f, 0.3f, 1.0f));
		return 1;
	}

	// Write range, step and value onto a slider and read 1.5 back.
	UFUNCTION()
	int SliderControl()
	{
		USlider Slider = Cast<USlider>(MakeWidget(USlider::StaticClass(), n"SliderProbe"));
		if (Slider == null)
		{
			return 0;
		}

		Slider.SetMinValue(-2.0f);
		Slider.SetMaxValue(2.0f);
		Slider.SetStepSize(0.25f);
		Slider.SetValue(1.5f);
		return Slider.GetValue() == 1.5f ? 1 : 10;
	}

	// Check, uncheck and re-check a checkbox.
	UFUNCTION()
	int CheckBoxControl()
	{
		UCheckBox CheckBox = Cast<UCheckBox>(MakeWidget(UCheckBox::StaticClass(), n"CheckBoxProbe"));
		if (CheckBox == null)
		{
			return 0;
		}

		CheckBox.SetIsChecked(true);
		if (!CheckBox.IsChecked())
		{
			return 10;
		}

		CheckBox.SetCheckedState(ECheckBoxState::Unchecked);
		if (CheckBox.IsChecked())
		{
			return 20;
		}

		CheckBox.SetIsChecked(true);
		return CheckBox.IsChecked() ? 1 : 30;
	}

	// Write null texture and material brushes plus color, tint and size onto an image.
	UFUNCTION()
	int ImageControl()
	{
		UImage Image = Cast<UImage>(MakeWidget(UImage::StaticClass(), n"ImageProbe"));
		if (Image == null)
		{
			return 0;
		}

		UTexture2D Texture = nullptr;
		UMaterialInterface Material = nullptr;
		Image.SetBrushFromTexture(Texture, false);
		Image.SetBrushFromMaterial(Material);
		Image.SetColorAndOpacity(FLinearColor(0.2f, 0.3f, 0.4f, 1.0f));
		Image.SetBrushTintColor(FSlateColor(FLinearColor(0.4f, 0.6f, 0.8f, 1.0f)));
		Image.SetDesiredSizeOverride(FVector2D(64.0f, 32.0f));
		return 1;
	}

	// Disable a button and write its colors.
	UFUNCTION()
	int ButtonControl()
	{
		UButton Button = Cast<UButton>(MakeWidget(UButton::StaticClass(), n"ButtonProbe"));
		if (Button == null)
		{
			return 0;
		}

		Button.SetIsEnabled(false);
		Button.SetColorAndOpacity(FLinearColor(0.3f, 0.2f, 0.1f, 1.0f));
		Button.SetBackgroundColor(FLinearColor(0.8f, 0.7f, 0.6f, 1.0f));
		return !Button.GetIsEnabled() ? 1 : 10;
	}

	// Observe that the null-resource image path returns 1.
	UFUNCTION()
	bool ImageControlNullResources()
	{
		return ImageControl() == 1;
	}

	// Observe that the disabled button path returns 1.
	UFUNCTION()
	bool ButtonControlDisabled()
	{
		return ButtonControl() == 1;
	}
}
/** @end */

/**
 * @begin container-layout-operations
 * @summary Canvas, vertical-box, horizontal-box, overlay, scroll-box and size-box layout operations. C++ executes each helper and expects 1, so those names are part of the contract and are kept verbatim. A missed MakeWidget returns.
 * @topic Deferred
 */
namespace WidgetTest
{
	// Add a canvas child and write position, size and anchors.
	UFUNCTION()
	int CanvasSlotOperations()
	{
		UCanvasPanel Canvas = Cast<UCanvasPanel>(MakeWidget(UCanvasPanel::StaticClass(), n"CanvasProbe"));
		UTextBlock Child = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), n"CanvasChild"));
		if (Canvas == null || Child == null)
		{
			return 0;
		}

		UCanvasPanelSlot Slot = Canvas.AddChildToCanvas(Child);
		if (Slot == null || Child.GetParent() != Canvas)
		{
			return 10;
		}

		Slot.SetPosition(FVector2D(12.0f, 34.0f));
		Slot.SetSize(FVector2D(56.0f, 78.0f));
		Slot.SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		return 1;
	}

	// Add, reorder-remove and clear children on a vertical box.
	UFUNCTION()
	int BoxChildOperations()
	{
		UVerticalBox Vertical = Cast<UVerticalBox>(MakeWidget(UVerticalBox::StaticClass(), n"VerticalProbe"));
		UTextBlock First = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), n"VerticalFirst"));
		UTextBlock Second = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), n"VerticalSecond"));
		if (Vertical == null || First == null || Second == null)
		{
			return 0;
		}

		if (Vertical.AddChildToVerticalBox(First) == null || Vertical.AddChildToVerticalBox(Second) == null)
		{
			return 10;
		}
		if (First.GetParent() != Vertical || Second.GetParent() != Vertical)
		{
			return 20;
		}
		if (Vertical.GetChildAt(0) != First || Vertical.GetChildAt(1) != Second)
		{
			return 30;
		}
		if (!Vertical.RemoveChildAt(0))
		{
			return 40;
		}
		if (First.GetParent() != null || Vertical.GetChildAt(0) != Second)
		{
			return 50;
		}

		Vertical.ClearChildren();
		return Second.GetParent() == null && !Vertical.HasAnyChildren() ? 1 : 60;
	}

	// Parent horizontal and overlay children, then exercise scroll and size-box setters.
	UFUNCTION()
	int HorizontalOverlayAndScrollOperations()
	{
		UHorizontalBox Horizontal = Cast<UHorizontalBox>(MakeWidget(UHorizontalBox::StaticClass(), n"HorizontalProbe"));
		UOverlay Overlay = Cast<UOverlay>(MakeWidget(UOverlay::StaticClass(), n"OverlayProbe"));
		UScrollBox Scroll = Cast<UScrollBox>(MakeWidget(UScrollBox::StaticClass(), n"ScrollProbe"));
		USizeBox SizeBox = Cast<USizeBox>(MakeWidget(USizeBox::StaticClass(), n"SizeBoxProbe"));
		UTextBlock HorizontalChild = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), n"HorizontalChild"));
		UTextBlock OverlayChild = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), n"OverlayChild"));
		if (Horizontal == null || Overlay == null || Scroll == null || SizeBox == null || HorizontalChild == null || OverlayChild == null)
		{
			return 0;
		}

		if (Horizontal.AddChildToHorizontalBox(HorizontalChild) == null || HorizontalChild.GetParent() != Horizontal)
		{
			return 10;
		}
		if (Overlay.AddChildToOverlay(OverlayChild) == null || OverlayChild.GetParent() != Overlay)
		{
			return 20;
		}
		if (Horizontal.GetChildAt(0) != HorizontalChild || Overlay.GetChildAt(0) != OverlayChild)
		{
			return 30;
		}

		Scroll.SetScrollOffset(37.0f);
		Scroll.ScrollToStart();
		Scroll.ScrollToEnd();
		SizeBox.SetWidthOverride(200.0f);
		SizeBox.SetHeightOverride(50.0f);
		SizeBox.SetMinDesiredWidth(100.0f);
		return 1;
	}
}
/** @end */

/**
 * @begin create-widget-and-viewport-surface
 * @summary The compile surface for WidgetBlueprint::CreateWidget plus AddToViewport and RemoveFromViewport. C++ looks up both helpers by declaration and does not execute them, so those names are part of the contract and are kept.
 * @topic Deferred
 */
namespace WidgetTest
{
	// Create a user widget through the WidgetBlueprint namespace helper.
	UFUNCTION()
	UUserWidget CreateViaBlueprintNamespace(const TSubclassOf<UUserWidget>&in WidgetClass, APlayerController OwningPlayer)
	{
		return WidgetBlueprint::CreateWidget(WidgetClass, OwningPlayer);
	}

	// Add a widget to the viewport at Z-order 7 and then remove it.
	UFUNCTION()
	void AddAndRemoveViaViewportMethods(UUserWidget Widget)
	{
		Widget.AddToViewport(7);
		Widget.RemoveFromViewport();
	}
}
/** @end */

/**
 * @begin image-resource-brush-round-trip
 * @summary UImage texture brush resource round-trip. C++ executes ImageResourceBrushRoundTrip(Texture) and expects 1, so that name is part of the contract and is kept verbatim. A null texture returns 0.
 * @topic Deferred
 */
namespace WidgetTest
{
	// Assign a texture brush to an image, then overwrite it with a sized tinted brush.
	UFUNCTION()
	int ImageResourceBrushRoundTrip(UTexture2D Texture)
	{
		UImage Image = Cast<UImage>(MakeWidget(UImage::StaticClass(), n"ImageResourceProbe"));
		if (Image == null || Texture == null)
		{
			return 0;
		}

		Image.SetBrushFromTexture(Texture, true);
		FSlateBrush TextureBrush(Texture, FVector2D(32.0f, 16.0f), FLinearColor(0.2f, 0.4f, 0.6f, 1.0f));
		Image.SetBrush(TextureBrush);
		return 1;
	}

	// Observe that a null texture is refused.
	UFUNCTION()
	bool NullTexture()
	{
		return ImageResourceBrushRoundTrip(nullptr) == 0;
	}
}
/** @end */

/**
 * @begin overlay-layer-order-operations
 * @summary UOverlay multi-child layer order plus slot padding and alignment. C++ executes OverlayLayerOrderOperations and expects 1, so that name is part of the contract and is kept verbatim. A missed MakeWidget returns 0.
 * @topic Deferred
 */
namespace WidgetTest
{
	// Add back, middle and front overlay children and configure each slot.
	UFUNCTION()
	int OverlayLayerOrderOperations()
	{
		UOverlay Overlay = Cast<UOverlay>(MakeWidget(UOverlay::StaticClass(), n"LayeredOverlayProbe"));
		UTextBlock Back = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), n"OverlayBackLayer"));
		UTextBlock Middle = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), n"OverlayMiddleLayer"));
		UTextBlock Front = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), n"OverlayFrontLayer"));
		if (Overlay == null || Back == null || Middle == null || Front == null)
		{
			return 0;
		}

		UOverlaySlot BackSlot = Overlay.AddChildToOverlay(Back);
		UOverlaySlot MiddleSlot = Overlay.AddChildToOverlay(Middle);
		UOverlaySlot FrontSlot = Overlay.AddChildToOverlay(Front);
		if (BackSlot == null || MiddleSlot == null || FrontSlot == null)
		{
			return 10;
		}
		if (Overlay.GetChildrenCount() != 3)
		{
			return 20;
		}
		if (Overlay.GetChildAt(0) != Back || Overlay.GetChildAt(1) != Middle || Overlay.GetChildAt(2) != Front)
		{
			return 30;
		}

		BackSlot.SetPadding(FMargin(1.0f, 2.0f, 3.0f, 4.0f));
		MiddleSlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Center);
		FrontSlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Bottom);
		return 1;
	}
}
/** @end */

/**
 * @begin slate-style-value-types
 * @summary FSlateColor and FSlateBrush constructors applied to an image and a text block. C++ executes SlateColorAndBrushConstructors and expects 1, so that name is part of the contract and is kept verbatim. A missed MakeWidget.
 * @topic Deferred
 */
namespace WidgetTest
{
	// Construct linear and table slate colors plus color and style brushes, then apply them.
	UFUNCTION()
	int SlateColorAndBrushConstructors()
	{
		FSlateColor LinearColor = FSlateColor(FLinearColor(0.2f, 0.4f, 0.6f, 1.0f));
		FSlateColor TableColor = FSlateColor(EStyleColor::Foreground);
		FSlateBrush ColorBrush = FSlateBrush(FLinearColor(0.9f, 0.1f, 0.2f, 1.0f));
		FSlateBrush StyleBrush = FSlateBrush(n"WhiteBrush");

		UImage Image = Cast<UImage>(MakeWidget(UImage::StaticClass(), n"SlateStyleImageProbe"));
		UTextBlock Text = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), n"SlateStyleTextProbe"));
		if (Image == null || Text == null)
		{
			return 0;
		}

		Image.SetBrush(ColorBrush);
		Image.SetBrushTintColor(LinearColor);
		Text.SetColorAndOpacity(TableColor);
		Text.SetFontSize(18);
		return 1;
	}
}
/** @end */

/**
 * @begin text-block-text-and-color-round-trip
 * @summary UTextBlock SetText, GetText and SetColorAndOpacity. C++ executes TextBlockTextAndColor and expects 1, so that name is part of the contract and is kept verbatim. A missed MakeWidget returns 0.
 * @topic Deferred
 */
namespace WidgetTest
{
	// Write text twice and then a color onto a text block.
	UFUNCTION()
	int TextBlockTextAndColor()
	{
		UTextBlock Text = Cast<UTextBlock>(MakeWidget(UTextBlock::StaticClass(), n"FocusedTextProbe"));
		if (Text == null)
		{
			return 0;
		}

		Text.SetText(FText::FromString("Coverage Text"));
		if (Text.GetText().ToString() != "Coverage Text")
		{
			return 10;
		}

		Text.SetText(FText::FromString("Updated Coverage Text"));
		if (Text.GetText().ToString() != "Updated Coverage Text")
		{
			return 20;
		}

		Text.SetColorAndOpacity(FSlateColor(FLinearColor(0.125f, 0.375f, 0.625f, 1.0f)));
		return 1;
	}
}
/** @end */

/**
 * @begin additional-widget-dynamic-events-invoke-script-handlers
 * @summary A harness whose Bind attaches commit, slider and combo handlers that C++ then broadcasts. C++ compiles the class and looks up Bind plus the UPROPERTY names, so those names are part of the contract and are kept verbatim.
 * @topic Deferred
 */
UCLASS()
class UCoverageWidgetAdditionalEventHarness : UObject
{
	UPROPERTY()
	int TextCommittedCount = 0;

	UPROPERTY()
	int SliderChangedCount = 0;

	UPROPERTY()
	int ComboSelectionChangedCount = 0;

	UPROPERTY()
	FString LastCommittedText;

	UPROPERTY()
	int LastCommitMethod = -1;

	UPROPERTY()
	float LastSliderValue = 0.0f;

	UPROPERTY()
	FString LastSelectedItem;

	UPROPERTY()
	int LastSelectionType = -1;

	// Bind commit, slider and combo events onto this harness.
	UFUNCTION()
	void Bind(UEditableText Editable, USlider Slider, UComboBoxString Combo)
	{
		Editable.OnTextCommitted.AddUFunction(this, n"HandleTextCommitted");
		Slider.OnValueChanged.AddUFunction(this, n"HandleSliderValueChanged");
		Combo.OnSelectionChanged.AddUFunction(this, n"HandleSelectionChanged");
	}

	// Record a committed text event.
	UFUNCTION()
	void HandleTextCommitted(const FText&in Text, ETextCommit CommitMethod)
	{
		TextCommittedCount += 1;
		LastCommittedText = Text.ToString();
		LastCommitMethod = int(CommitMethod);
	}

	// Record a slider value-changed event.
	UFUNCTION()
	void HandleSliderValueChanged(float32 Value)
	{
		SliderChangedCount += 1;
		LastSliderValue = Value;
	}

	// Record a combo selection-changed event.
	UFUNCTION()
	void HandleSelectionChanged(FString SelectedItem, ESelectInfo SelectionType)
	{
		ComboSelectionChangedCount += 1;
		LastSelectedItem = SelectedItem;
		LastSelectionType = int(SelectionType);
	}

	// Observe that an untouched harness has no events and sentinel defaults.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (TextCommittedCount != 0)
		{
			return false;
		}
		if (SliderChangedCount != 0)
		{
			return false;
		}
		if (ComboSelectionChangedCount != 0)
		{
			return false;
		}
		if (LastCommittedText.Len() != 0)
		{
			return false;
		}
		if (LastCommitMethod != -1)
		{
			return false;
		}
		if (LastSliderValue != 0.0f)
		{
			return false;
		}
		if (LastSelectedItem.Len() != 0)
		{
			return false;
		}
		return LastSelectionType == -1;
	}

	// Observe that the C++ broadcast values land on this harness.
	UFUNCTION()
	bool BroadcastValues()
	{
		HandleTextCommitted(FText::FromString("Committed"), ETextCommit::OnEnter);
		HandleSliderValueChanged(0.625f);
		HandleSelectionChanged("High", ESelectInfo::OnMouseClick);

		if (TextCommittedCount != 1)
		{
			return false;
		}
		if (LastCommittedText != "Committed")
		{
			return false;
		}
		if (LastCommitMethod != int(ETextCommit::OnEnter))
		{
			return false;
		}
		if (SliderChangedCount != 1)
		{
			return false;
		}
		if (LastSliderValue != 0.625f)
		{
			return false;
		}
		if (ComboSelectionChangedCount != 1)
		{
			return false;
		}
		if (LastSelectedItem != "High")
		{
			return false;
		}
		return LastSelectionType == int(ESelectInfo::OnMouseClick);
	}

	// Observe that an empty selected item is stored as an empty string.
	UFUNCTION()
	bool EmptySelection()
	{
		HandleSelectionChanged("", ESelectInfo::OnMouseClick);

		if (ComboSelectionChangedCount != 1)
		{
			return false;
		}
		if (LastSelectedItem.Len() != 0)
		{
			return false;
		}
		return LastSelectionType == int(ESelectInfo::OnMouseClick);
	}

	// Observe that writing this harness leaves another harness at its defaults.
	UFUNCTION()
	bool CopyIndependence(UCoverageWidgetAdditionalEventHarness Second)
	{
		if (Second is null)
		{
			throw("AdditionalWidgetDynamicEventsInvokeScriptHandlers setup: required Second is null");
		}
		HandleTextCommitted(FText::FromString("Committed"), ETextCommit::OnEnter);

		if (TextCommittedCount != 1)
		{
			return false;
		}
		if (Second.TextCommittedCount != 0)
		{
			return false;
		}
		return Second.LastCommitMethod == -1;
	}
}
/** @end */

/**
 * @begin create-widget-target
 * @summary An empty UUserWidget subclass used as the WidgetBlueprint::CreateWidget target. C++ compiles the class on a fresh engine and then looks up the viewport helpers in a second module, so the class name is part of the.
 */
UCLASS()
class UCoverageCreateWidgetTarget : UUserWidget
{
}
/** @end */

/**
 * @begin event-widget-event-instances
 * @summary A harness whose Bind attaches button, slider and editable-text handlers that C++ then broadcasts. C++ compiles the class and looks up Bind plus the UPROPERTY names, so those names are part of the contract and are kept.
 * @topic Deferred
 */
UCLASS()
class UCoverageEventWidgetHarness : UObject
{
	UPROPERTY()
	int ClickCount = 0;

	UPROPERTY()
	int PressCount = 0;

	UPROPERTY()
	int ReleaseCount = 0;

	UPROPERTY()
	float SliderValue = 0.0f;

	UPROPERTY()
	FString LastText;

	// Bind button, slider and text events onto this harness.
	UFUNCTION()
	void Bind(UButton Button, USlider Slider, UEditableText Text)
	{
		Button.OnClicked.AddUFunction(this, n"HandleClicked");
		Button.OnPressed.AddUFunction(this, n"HandlePressed");
		Button.OnReleased.AddUFunction(this, n"HandleReleased");
		Slider.OnValueChanged.AddUFunction(this, n"HandleSliderChanged");
		Text.OnTextChanged.AddUFunction(this, n"HandleTextChanged");
	}

	// Record a button clicked event.
	UFUNCTION()
	void HandleClicked()
	{
		ClickCount += 1;
	}

	// Record a button pressed event.
	UFUNCTION()
	void HandlePressed()
	{
		PressCount += 1;
	}

	// Record a button released event.
	UFUNCTION()
	void HandleReleased()
	{
		ReleaseCount += 1;
	}

	// Record a slider value-changed event.
	UFUNCTION()
	void HandleSliderChanged(float32 Value)
	{
		SliderValue = Value;
	}

	// Record an editable-text changed event.
	UFUNCTION()
	void HandleTextChanged(const FText&in Value)
	{
		LastText = Value.ToString();
	}

	// Observe that an untouched harness has no events.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (ClickCount != 0)
		{
			return false;
		}
		if (PressCount != 0)
		{
			return false;
		}
		if (ReleaseCount != 0)
		{
			return false;
		}
		if (SliderValue != 0.0f)
		{
			return false;
		}
		return LastText.Len() == 0;
	}

	// Observe that the C++ broadcast values land on this harness.
	UFUNCTION()
	bool BroadcastValues()
	{
		HandleClicked();
		HandlePressed();
		HandleReleased();
		HandleSliderChanged(0.75f);
		HandleTextChanged(FText::FromString("Changed"));

		if (ClickCount != 1)
		{
			return false;
		}
		if (PressCount != 1)
		{
			return false;
		}
		if (ReleaseCount != 1)
		{
			return false;
		}
		if (SliderValue != 0.75f)
		{
			return false;
		}
		return LastText == "Changed";
	}

	// Observe that a zero slider write leaves the click count at 0.
	UFUNCTION()
	bool ZeroSliderBoundary()
	{
		HandleSliderChanged(0.0f);

		if (SliderValue != 0.0f)
		{
			return false;
		}
		return ClickCount == 0;
	}

	// Observe that writing this harness leaves another harness at its defaults.
	UFUNCTION()
	bool CopyIndependence(UCoverageEventWidgetHarness Second)
	{
		if (Second is null)
		{
			throw("EventWidgetEventInstances setup: required Second is null");
		}
		HandleClicked();

		if (ClickCount != 1)
		{
			return false;
		}
		return Second.ClickCount == 0;
	}
}
/** @end */

/**
 * @begin runtime-api-widget
 * @summary An empty UUserWidget subclass used as the runtime API fixture class. C++ compiles it in BEFORE_ALL and then constructs named widgets from it, so the class name is part of the contract and is kept verbatim. The empty.
 */
UCLASS()
class UCoverageRuntimeApiWidget : UUserWidget
{
}
/** @end */

/**
 * @begin widget-class-and-bind-widget-reflection
 * @summary A user widget whose BindWidget UPROPERTYs are found by C++ through reflection, alongside the Construct and Tick overrides. C++ compiles the widget class and looks up the three bound widgets and both functions by name, so.
 * @topic Deferred
 */
UCLASS()
class UCoverageScoreWidget : UUserWidget
{
	UPROPERTY(BindWidget)
	UTextBlock ScoreText;

	UPROPERTY(BindWidget)
	UProgressBar HealthBar;

	UPROPERTY(BindWidget)
	UButton RestartButton;

	UPROPERTY()
	bool bConstructCalled = false;

	UPROPERTY()
	float LastTickDelta = 0.0f;

	// WorldStory: Construct records that the widget was built.
	UFUNCTION(BlueprintOverride)
	void Construct()
	{
		bConstructCalled = true;
	}

	// WorldStory: Tick keeps the delta it was given.
	UFUNCTION(BlueprintOverride)
	void Tick(FGeometry MyGeometry, float DeltaTime)
	{
		LastTickDelta = DeltaTime;
	}

	// Observe that a locally constructed widget has no bound widgets and no state.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (ScoreText != nullptr)
		{
			return false;
		}
		if (HealthBar != nullptr)
		{
			return false;
		}
		if (RestartButton != nullptr)
		{
			return false;
		}
		if (bConstructCalled)
		{
			return false;
		}
		return LastTickDelta == 0.0f;
	}

	// Observe that writing this widget leaves another widget untouched.
	UFUNCTION()
	bool CopyIndependence(UCoverageScoreWidget Second)
	{
		if (Second is null)
		{
			throw("WidgetClassAndBindWidgetReflection setup: required Second is null");
		}
		bConstructCalled = true;
		LastTickDelta = 0.016f;

		if (!bConstructCalled)
		{
			return false;
		}
		if (LastTickDelta != 0.016f)
		{
			return false;
		}
		if (Second.bConstructCalled)
		{
			return false;
		}
		if (Second.LastTickDelta != 0.0f)
		{
			return false;
		}
		return Second.ScoreText == nullptr;
	}
}
/** @end */

/**
 * @begin widget-dynamic-events-invoke-script-handlers
 * @summary A harness whose Bind attaches button, checkbox and editable-text handlers that C++ then broadcasts. C++ compiles the class and looks up Bind plus the UPROPERTY names, so those names are part of the contract and are kept.
 * @topic Deferred
 */
UCLASS()
class UCoverageWidgetEventHarness : UObject
{
	UPROPERTY()
	int ClickCount = 0;

	UPROPERTY()
	int PressCount = 0;

	UPROPERTY()
	int ReleaseCount = 0;

	UPROPERTY()
	int HoverCount = 0;

	UPROPERTY()
	int UnhoverCount = 0;

	UPROPERTY()
	int CheckChangedCount = 0;

	UPROPERTY()
	int TextChangedCount = 0;

	UPROPERTY()
	bool bLastChecked = false;

	UPROPERTY()
	FString LastText;

	// Bind button, checkbox and text events onto this harness.
	UFUNCTION()
	void Bind(UButton Button, UCheckBox CheckBox, UEditableText Editable)
	{
		Button.OnClicked.AddUFunction(this, n"HandleClicked");
		Button.OnPressed.AddUFunction(this, n"HandlePressed");
		Button.OnReleased.AddUFunction(this, n"HandleReleased");
		Button.OnHovered.AddUFunction(this, n"HandleHovered");
		Button.OnUnhovered.AddUFunction(this, n"HandleUnhovered");
		CheckBox.OnCheckStateChanged.AddUFunction(this, n"HandleCheckStateChanged");
		Editable.OnTextChanged.AddUFunction(this, n"HandleTextChanged");
	}

	// Record a button clicked event.
	UFUNCTION()
	void HandleClicked()
	{
		ClickCount += 1;
	}

	// Record a button pressed event.
	UFUNCTION()
	void HandlePressed()
	{
		PressCount += 1;
	}

	// Record a button released event.
	UFUNCTION()
	void HandleReleased()
	{
		ReleaseCount += 1;
	}

	// Record a button hovered event.
	UFUNCTION()
	void HandleHovered()
	{
		HoverCount += 1;
	}

	// Record a button unhovered event.
	UFUNCTION()
	void HandleUnhovered()
	{
		UnhoverCount += 1;
	}

	// Record a checkbox check-state event.
	UFUNCTION()
	void HandleCheckStateChanged(bool bChecked)
	{
		CheckChangedCount += 1;
		bLastChecked = bChecked;
	}

	// Record an editable-text changed event.
	UFUNCTION()
	void HandleTextChanged(const FText&in Text)
	{
		TextChangedCount += 1;
		LastText = Text.ToString();
	}

	// Observe that an untouched harness has no events.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (ClickCount != 0)
		{
			return false;
		}
		if (PressCount != 0)
		{
			return false;
		}
		if (ReleaseCount != 0)
		{
			return false;
		}
		if (HoverCount != 0)
		{
			return false;
		}
		if (UnhoverCount != 0)
		{
			return false;
		}
		if (CheckChangedCount != 0)
		{
			return false;
		}
		if (TextChangedCount != 0)
		{
			return false;
		}
		if (bLastChecked)
		{
			return false;
		}
		return LastText.Len() == 0;
	}

	// Observe that the C++ broadcast values land on this harness.
	UFUNCTION()
	bool BroadcastValues()
	{
		HandleClicked();
		HandlePressed();
		HandleReleased();
		HandleHovered();
		HandleUnhovered();
		HandleCheckStateChanged(true);
		HandleTextChanged(FText::FromString("Changed"));

		if (ClickCount != 1)
		{
			return false;
		}
		if (PressCount != 1)
		{
			return false;
		}
		if (ReleaseCount != 1)
		{
			return false;
		}
		if (HoverCount != 1)
		{
			return false;
		}
		if (UnhoverCount != 1)
		{
			return false;
		}
		if (CheckChangedCount != 1)
		{
			return false;
		}
		if (!bLastChecked)
		{
			return false;
		}
		if (TextChangedCount != 1)
		{
			return false;
		}
		return LastText == "Changed";
	}

	// Observe that an unchecked broadcast stores false.
	UFUNCTION()
	bool UncheckedBoundary()
	{
		HandleCheckStateChanged(false);

		if (CheckChangedCount != 1)
		{
			return false;
		}
		return bLastChecked == false;
	}

	// Observe that writing this harness leaves another harness at its defaults.
	UFUNCTION()
	bool CopyIndependence(UCoverageWidgetEventHarness Second)
	{
		if (Second is null)
		{
			throw("WidgetDynamicEventsInvokeScriptHandlers setup: required Second is null");
		}
		HandleClicked();

		if (ClickCount != 1)
		{
			return false;
		}
		return Second.ClickCount == 0;
	}
}
/** @end */

/**
 * @begin widget-tree-runtime-operations
 * @summary An empty UUserWidget subclass used as the WidgetTree runtime fixture. C++ compiles the class, injects a tree script against a transient instance, and checks that the native tree is empty afterwards, so the class name is.
 */
UCLASS()
class UCoverageRuntimeWidget : UUserWidget
{
}
/** @end */

/**
 * @begin widget-visibility-enabled-and-focus-queries
 * @summary Widget visibility, enabled-state and keyboard-focus queries. C++ executes each helper and expects 1, so those names are part of the contract and are kept verbatim. A null widget refuses SetAndReadVisibility.
 * @topic Deferred
 */
namespace WidgetTest
{
	// Write a visibility and read it back.
	UFUNCTION()
	bool SetAndReadVisibility(UWidget Widget, ESlateVisibility Visibility)
	{
		if (Widget == null)
		{
			return false;
		}

		Widget.SetVisibility(Visibility);
		return Widget.GetVisibility() == Visibility;
	}

	// Round-trip every ESlateVisibility value on a button.
	UFUNCTION()
	int VisibilityEnumRoundTrip()
	{
		UWidget Widget = MakeWidget(UButton::StaticClass(), n"VisibilityProbe");
		if (Widget == null)
		{
			return 0;
		}

		if (!SetAndReadVisibility(Widget, ESlateVisibility::Visible))
		{
			return 10;
		}
		if (!SetAndReadVisibility(Widget, ESlateVisibility::Collapsed))
		{
			return 20;
		}
		if (!SetAndReadVisibility(Widget, ESlateVisibility::Hidden))
		{
			return 30;
		}
		if (!SetAndReadVisibility(Widget, ESlateVisibility::HitTestInvisible))
		{
			return 40;
		}
		if (!SetAndReadVisibility(Widget, ESlateVisibility::SelfHitTestInvisible))
		{
			return 50;
		}

		return 1;
	}

	// Disable then enable a button and read the flag back.
	UFUNCTION()
	int EnabledRoundTrip()
	{
		UWidget Widget = MakeWidget(UButton::StaticClass(), n"EnabledProbe");
		if (Widget == null)
		{
			return 0;
		}

		Widget.SetIsEnabled(false);
		if (Widget.GetIsEnabled())
		{
			return 10;
		}

		Widget.SetIsEnabled(true);
		return Widget.GetIsEnabled() ? 1 : 20;
	}

	// Query HasKeyboardFocus on a headless button.
	UFUNCTION()
	int KeyboardFocusQueryIsCallable()
	{
		UWidget Widget = MakeWidget(UButton::StaticClass(), n"FocusProbe");
		if (Widget == null)
		{
			return 0;
		}

		return Widget.HasKeyboardFocus() ? 2 : 1;
	}

	// Observe that the headless focus query reports no keyboard focus.
	UFUNCTION()
	bool KeyboardFocusQueryHeadless()
	{
		return KeyboardFocusQueryIsCallable() == 1;
	}

	// Observe that a null widget refuses a visibility write.
	UFUNCTION()
	bool SetAndReadVisibilityNullWidget()
	{
		return SetAndReadVisibility(nullptr, ESlateVisibility::Visible) == false;
	}
}
/** @end */
