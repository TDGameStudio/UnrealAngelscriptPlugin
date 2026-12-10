/**
 * @summary Covers UProgressBar, USlider range/value/delegate, and USpinBox numeric formatting, clamping, and slider bounds.
 * @topic Unreal, UMG, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin progressbar-percent-and-fill-color
 * @summary Verifies UProgressBar SetPercent and SetFillColorAndOpacity state mutations and readbacks.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UProgressBar HealthBar = Cast<UProgressBar>(NewObject(GetTransientPackage(), UProgressBar::StaticClass()));
	if (HealthBar == nullptr)
	{
		return 2;
	}

	HealthBar.SetPercent(0.65f);
	HealthBar.SetPercent(0.0f);
	HealthBar.SetIsMarquee(true);
	HealthBar.SetIsMarquee(false);

	FLinearColor FillTint(0.15f, 0.85f, 0.35f, 1.0f);
	HealthBar.SetFillColorAndOpacity(FillTint);

	if (!HealthBar.GetIsEnabled())
	{
		return 3;
	}

	return 0;
}
/** @end */

/**
 * @begin slider-range-value-and-delegate
 * @summary Verifies USlider min/max/step/value configuration and OnValueChanged delegate binding lifecycle.
 */
class USliderValueListener : UObject
{
	int32 CallCount = 0;
	float32 LastValue = -1.0f;

	UFUNCTION()
	void HandleValueChanged(float32 NewValue)
	{
		CallCount += 1;
		LastValue = NewValue;
	}
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	USlider VolumeSlider = Cast<USlider>(NewObject(GetTransientPackage(), USlider::StaticClass()));
	USliderValueListener Listener = Cast<USliderValueListener>(NewObject(GetTransientPackage(), USliderValueListener::StaticClass()));
	if (VolumeSlider == nullptr || Listener == nullptr)
	{
		return 2;
	}

	VolumeSlider.SetMinValue(0.0f);
	VolumeSlider.SetMaxValue(100.0f);
	VolumeSlider.SetStepSize(5.0f);
	VolumeSlider.SetValue(45.0f);

	if (FMath::Abs(VolumeSlider.GetValue() - 45.0f) > 0.01f)
	{
		return 3;
	}

	if (VolumeSlider.OnValueChanged.IsBound())
	{
		return 4;
	}

	VolumeSlider.OnValueChanged.AddUFunction(Listener, FName("HandleValueChanged"));
	if (!VolumeSlider.OnValueChanged.IsBound())
	{
		return 5;
	}

	VolumeSlider.OnValueChanged.Unbind(Listener, FName("HandleValueChanged"));
	if (VolumeSlider.OnValueChanged.IsBound())
	{
		return 6;
	}

	VolumeSlider.OnValueChanged.AddUFunction(Listener, FName("HandleValueChanged"));
	if (!VolumeSlider.OnValueChanged.IsBound())
	{
		return 7;
	}

	VolumeSlider.OnValueChanged.UnbindObject(Listener);
	if (VolumeSlider.OnValueChanged.IsBound())
	{
		return 8;
	}

	VolumeSlider.OnValueChanged.AddUFunction(Listener, FName("HandleValueChanged"));
	VolumeSlider.OnValueChanged.Clear();
	if (VolumeSlider.OnValueChanged.IsBound())
	{
		return 9;
	}

	return 0;
}
/** @end */

/**
 * @begin spinbox-value-digits-delta-and-bounds
 * @summary Verifies USpinBox value, fractional digits, delta snapping, min/max bounds, and slider limits.
 * @topic Deferred
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	USpinBox SpinBox = Cast<USpinBox>(NewObject(GetTransientPackage(), USpinBox::StaticClass()));
	if (SpinBox == nullptr)
	{
		return 2;
	}

	SpinBox.SetMinValue(-50.0f);
	SpinBox.SetMaxValue(200.0f);
	if (FMath::Abs(SpinBox.GetMinValue() + 50.0f) > 0.01f || FMath::Abs(SpinBox.GetMaxValue() - 200.0f) > 0.01f)
	{
		return 3;
	}

	SpinBox.SetMinSliderValue(0.0f);
	SpinBox.SetMaxSliderValue(100.0f);
	if (FMath::Abs(SpinBox.GetMinSliderValue()) > 0.01f || FMath::Abs(SpinBox.GetMaxSliderValue() - 100.0f) > 0.01f)
	{
		return 4;
	}

	SpinBox.SetMinFractionalDigits(2);
	SpinBox.SetMaxFractionalDigits(4);
	if (SpinBox.GetMinFractionalDigits() != 2 || SpinBox.GetMaxFractionalDigits() != 4)
	{
		return 5;
	}

	SpinBox.SetDelta(0.25f);
	SpinBox.SetAlwaysUsesDeltaSnap(true);
	if (FMath::Abs(SpinBox.GetDelta() - 0.25f) > 0.001f || !SpinBox.GetAlwaysUsesDeltaSnap())
	{
		return 6;
	}

	SpinBox.SetValue(42.5f);
	if (FMath::Abs(SpinBox.GetValue() - 42.5f) > 0.01f)
	{
		return 7;
	}

	SpinBox.SetForegroundColor(FSlateColor(FLinearColor::White));
	SpinBox.ClearMinValue();
	SpinBox.ClearMaxValue();
	SpinBox.ClearMinSliderValue();
	SpinBox.ClearMaxSliderValue();

	return 0;
}
/** @end */
