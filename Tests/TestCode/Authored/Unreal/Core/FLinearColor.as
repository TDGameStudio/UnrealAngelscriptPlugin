/**
 * @summary FLinearColor host API observes merged from Bindings leftovers.
 * @topic Unreal, CoreStructs, Colors, GameTest
 */

/**
 * @begin color
 * @summary FLinearColor(), RGB with omitted A=1, and copy.
 * @topic JIT, Deferred
 */
bool ObserveColorNominal()
{
	FLinearColor DefaultColor;
	FLinearColor Rgb(0.2, 0.4, 0.6);
	FLinearColor Copied(Rgb);
	return DefaultColor.R == 0.0 && Rgb.A == 1.0 && Copied.B == 0.6;
}
/** @end */

/**
 * @begin surface-004
 * @summary FLinearColor.
 * @topic JIT, Deferred
 */
// R of (0.2,0.4,0.6,1) is 0.2. Query, no fixture.
bool ObserveSurface004Nominal()
{
	return FLinearColor(0.2, 0.4, 0.6, 1.0).R == 0.2;
}
/** @end */

/**
 * @begin surface-005
 * @summary FLinearColor.
 * @topic JIT, Deferred
 */
// G of (0.2,0.4,0.6,1) is 0.4. Query, no fixture.
bool ObserveSurface005Nominal()
{
	return FLinearColor(0.2, 0.4, 0.6, 1.0).G == 0.4;
}
/** @end */

/**
 * @begin surface-006
 * @summary FLinearColor.
 * @topic JIT, Deferred
 */
// B of (0.2,0.4,0.6,1) is 0.6. Query, no fixture.
bool ObserveSurface006Nominal()
{
	return FLinearColor(0.2, 0.4, 0.6, 1.0).B == 0.6;
}
/** @end */

/**
 * @begin surface-007
 * @summary FLinearColor.
 * @topic JIT
 */
// A of (0.2,0.4,0.6,0.5) is 0.5. Query, no fixture.
bool ObserveSurface007Nominal()
{
	return FLinearColor(0.2, 0.4, 0.6, 0.5).A == 0.5;
}
/** @end */

/**
 * @begin linear-rgb-to-hsv
 * @summary LinearRGBToHSV of Red has hue 0 with full saturation and value.
 * @topic JIT
 */
bool ObserveLinearRGBToHSVNominal()
{
	FLinearColor Hsv = FLinearColor::Red.LinearRGBToHSV();
	return Hsv.R == 0.0 && Hsv.G == 1.0 && Hsv.B == 1.0;
}
/** @end */

/**
 * @begin hsv-to-linear-rgb
 * @summary HSVToLinearRGB of Red's HSV recovers a color whose R exceeds G.
 * @topic JIT
 */
bool ObserveHSVToLinearRGBNominal()
{
	FLinearColor Hsv = FLinearColor::Red.LinearRGBToHSV();
	FLinearColor RoundTrip = Hsv.HSVToLinearRGB();
	return RoundTrip.R > RoundTrip.G;
}
/** @end */

/**
 * @begin FLinearColor-Behavior_02-color
 * @summary according to FColor conversion rules.
 * @topic JIT
 */
bool ObserveColorNominal()
{
	FLinearColor FromRed(FColor::Red);
	FLinearColor FromBlack(FColor::Black);
	FLinearColor FromTransparent(FColor::Transparent);
	return FromRed.R > FromRed.G &&
		FromBlack.R == 0.0 &&
		FromBlack.G == 0.0 &&
		FromBlack.B == 0.0 &&
		FromTransparent.A == 0.0;
}
/** @end */

/**
 * @begin assignment
 * @summary Boundary/ownership: Compound operators mutate Color.
 * @topic JIT, Deferred
 */
bool ObserveAssignmentNominal()
{
	FLinearColor Left(0.2, 0.4, 0.6, 1.0);
	FLinearColor Right(0.1, 0.1, 0.1, 0.5);
	Left = Right;
	FLinearColor Sum = Left + Right;
	return Left.R == 0.1 && Sum.R == 0.2;
}
/** @end */

/**
 * @begin add-assign
 * @summary Boundary/ownership: Compound operators mutate Color.
 * @topic JIT, Deferred
 */
bool ObserveAddAssignNominal()
{
	FLinearColor Color(0.2, 0.4, 0.6, 1.0);
	Color += FLinearColor(0.1, 0.1, 0.1, 0.0);
	return Color.R == 0.3 && Color.A == 1.0;
}
/** @end */

/**
 * @begin subtract-assign
 * @summary Boundary/ownership: Compound operators mutate Color.
 * @topic JIT, Deferred
 */
bool ObserveSubtractAssignNominal()
{
	FLinearColor Color(0.2, 0.4, 0.6, 1.0);
	FLinearColor Difference = Color - FLinearColor(0.1, 0.1, 0.1, 0.0);
	Color -= FLinearColor(0.1, 0.1, 0.1, 0.0);
	return Difference.R == 0.1 && Color.R == 0.1;
}
/** @end */

/**
 * @begin multiply-assign
 * @summary Boundary/ownership: Compound operators mutate Color.
 * @topic JIT, Deferred
 */
bool ObserveMultiplyAssignNominal()
{
	FLinearColor Color(0.2, 0.4, 0.6, 1.0);
	FLinearColor ByColor = Color * FLinearColor(0.5, 1.0, 1.0, 1.0);
	Color *= FLinearColor(0.5, 1.0, 1.0, 1.0);
	FLinearColor ByScalar = FLinearColor(0.2, 0.4, 0.6, 1.0) * 2.0;
	FLinearColor Scaled = FLinearColor(0.2, 0.4, 0.6, 1.0);
	Scaled *= 2.0;
	return ByColor.R == 0.1 && Color.R == 0.1 && ByScalar.R == 0.4 && Scaled.G == 0.8;
}
/** @end */

/**
 * @begin divide-assign
 * @summary invoked in the nominal path.
 * @topic JIT, Deferred
 */
// Inputs: (0.4,0.4,0.4,1)

bool ObserveDivideAssignNominal()
{
	FLinearColor Color(0.4, 0.4, 0.4, 1.0);
	FLinearColor ByColor = Color / FLinearColor(2.0, 2.0, 2.0, 1.0);
	Color /= FLinearColor(2.0, 2.0, 2.0, 1.0);
	FLinearColor ByScalar = FLinearColor(0.4, 0.4, 0.4, 1.0) / 2.0;
	FLinearColor Scaled(0.4, 0.4, 0.4, 1.0);
	Scaled /= 2.0;
	return ByColor.R == 0.2 && Color.R == 0.2 && ByScalar.R == 0.2 && Scaled.R == 0.2;
}
/** @end */

/**
 * @begin FLinearColor-ConstructionAndAssignment_02-assignment
 * @summary invoked in the nominal path.
 * @topic JIT
 */
// Inputs: (0.4,0.4,0.4,1)

bool ObserveAssignmentNominal()
{
	FLinearColor Color(0.2, 0.4, 0.6, 1.0);
	FString Text = FString::Format("{}", Color);
	FString BlackText = FString::Format("{}", FLinearColor::Black);
	return Text.Len() > 0 && BlackText.Len() > 0;
}
/** @end */

/**
 * @begin make-random-color
 * @summary FLinearColor::MakeRandomColor is opaque with RGB in [0,1].
 * @topic JIT
 */
bool ObserveMakeRandomColorNominal()
{
	FLinearColor Random = FLinearColor::MakeRandomColor();
	return Random.A == 1.0 &&
		Random.R >= 0.0 && Random.R <= 1.0 &&
		Random.G >= 0.0 && Random.G <= 1.0 &&
		Random.B >= 0.0 && Random.B <= 1.0;
}
/** @end */

/**
 * @begin make-from-color-temperature
 * @summary MakeFromColorTemperature(6500) and (2000) stay opaque with non-negative red.
 * @topic JIT
 */
bool ObserveMakeFromColorTemperatureNominal()
{
	FLinearColor Daylight = FLinearColor::MakeFromColorTemperature(6500.0);
	FLinearColor Warm = FLinearColor::MakeFromColorTemperature(2000.0);
	return Daylight.A == 1.0 && Warm.R >= 0.0 && Warm.A == 1.0;
}
/** @end */

/**
 * @begin make-from-hsv-8
 * @summary MakeFromHSV8(0,255,255) is red-dominant.
 * @topic JIT
 */
bool ObserveMakeFromHSV8Nominal()
{
	FLinearColor Red = FLinearColor::MakeFromHSV8(0, 255, 255);
	FLinearColor Black = FLinearColor::MakeFromHSV8(0, 0, 0);
	return Red.R > Red.G && Black.IsAlmostBlack();
}
/** @end */

/**
 * @begin lerp-using-hsv
 * @summary LerpUsingHSV at 0 matches From, at 1 matches To, midpoint G is non-negative.
 * @topic JIT
 */
bool ObserveLerpUsingHSVNominal()
{
	FLinearColor From = FLinearColor::Red;
	FLinearColor To = FLinearColor::Blue;
	FLinearColor Start = FLinearColor::LerpUsingHSV(From, To, 0.0);
	FLinearColor Mid = FLinearColor::LerpUsingHSV(From, To, 0.5);
	FLinearColor End = FLinearColor::LerpUsingHSV(From, To, 1.0);
	return Start.Equals(From) && End.Equals(To) && Mid.G >= 0.0;
}
/** @end */

/**
 * @begin make-from-hex
 * @summary MakeFromHex(0xFF0000) has R>0 for sRGB and linear.
 * @topic JIT
 */
bool ObserveMakeFromHexNominal()
{
	FLinearColor Srgb = FLinearColor::MakeFromHex(0xFF0000);
	FLinearColor Linear = FLinearColor::MakeFromHex(0xFF0000, false);
	FLinearColor Zero = FLinearColor::MakeFromHex(0);
	return Srgb.R > 0.0 && Linear.R > 0.0 && Zero.R == 0.0;
}
/** @end */

/**
 * @begin container-api
 * @summary Observe the container API.
 * @topic JIT
 */
// FLinearColor::White is (1,1,1,1). Palette constant.
bool ObserveSurface035Nominal()
{
	return FLinearColor::White.R == 1.0 && FLinearColor::White.A == 1.0;
}
/** @end */

/**
 * @begin flinearcolor-gray-r-strictly
 * @summary FLinearColor::Gray R is strictly between 0 and 1.
 * @topic JIT
 */
bool ObserveSurface036Nominal()
{
	return FLinearColor::Gray.R > 0.0 && FLinearColor::Gray.R < 1.0;
}
/** @end */

/**
 * @begin FLinearColor-NamespaceAndGlobalFunctions_01-container-api
 * @summary Observe the container API.
 * @topic JIT
 */
// FLinearColor::Black is (0,*,*,1). Palette constant.
bool ObserveSurface037Nominal()
{
	return FLinearColor::Black.R == 0.0 && FLinearColor::Black.A == 1.0;
}
/** @end */

/**
 * @begin flinearcolor-transparent-has-0
 * @summary FLinearColor::Transparent has A=0.
 * @topic JIT
 */
bool ObserveSurface038Nominal()
{
	return FLinearColor::Transparent.A == 0.0;
}
/** @end */

/**
 * @begin flinearcolor-red-has-r
 * @summary FLinearColor::Red has R>G and A=1.
 * @topic JIT
 */
bool ObserveSurface039Nominal()
{
	return FLinearColor::Red.R > FLinearColor::Red.G && FLinearColor::Red.A == 1.0;
}
/** @end */

/**
 * @begin flinearcolor-green-g-exceeds
 * @summary FLinearColor::Green G exceeds R.
 * @topic JIT
 */
bool ObserveSurface040Nominal()
{
	return FLinearColor::Green.G > FLinearColor::Green.R;
}
/** @end */

/**
 * @begin flinearcolor-blue-b-exceeds
 * @summary FLinearColor::Blue B exceeds R.
 * @topic JIT
 */
bool ObserveSurface041Nominal()
{
	return FLinearColor::Blue.B > FLinearColor::Blue.R;
}
/** @end */

/**
 * @begin flinearcolor-yellow-has-positive
 * @summary FLinearColor::Yellow has positive R and G.
 * @topic JIT
 */
bool ObserveSurface042Nominal()
{
	return FLinearColor::Yellow.R > 0.0 && FLinearColor::Yellow.G > 0.0;
}
/** @end */

/**
 * @begin flinearcolor-lucblue-has-positive
 * @summary FLinearColor::LucBlue has positive B and A=1.
 * @topic JIT
 */
bool ObserveSurface043Nominal()
{
	return FLinearColor::LucBlue.B > 0.0 && FLinearColor::LucBlue.A == 1.0;
}
/** @end */

/**
 * @begin flinearcolor-dpink-not-black
 * @summary FLinearColor::DPink is not Black.
 * @topic JIT
 */
bool ObserveSurface044Nominal()
{
	return !(FLinearColor::DPink == FLinearColor::Black);
}
/** @end */

/**
 * @begin flinearcolor-teal-has-positive
 * @summary FLinearColor::Teal has positive G and B.
 * @topic JIT
 */
bool ObserveSurface045Nominal()
{
	return FLinearColor::Teal.G > 0.0 && FLinearColor::Teal.B > 0.0;
}
/** @end */

/**
 * @begin flinearcolor-purple-has-positive
 * @summary FLinearColor::Purple has positive R and B.
 * @topic JIT
 */
bool ObserveSurface046Nominal()
{
	return FLinearColor::Purple.R > 0.0 && FLinearColor::Purple.B > 0.0;
}
/** @end */

/**
 * @begin equality
 * @summary Verify FLinearColor equality behavior.
 * @topic JIT
 */
bool ObserveEqualityNominal()
{
	FLinearColor Left(0.2, 0.4, 0.6, 1.0);
	FLinearColor Right(0.2, 0.4, 0.6, 1.0);
	FLinearColor Alpha(0.2, 0.4, 0.6, 0.0);
	return (Left == Right) && !(Left == FLinearColor::Black) && !(Left == Alpha);
}
/** @end */

/**
 * @begin get-clamped
 * @summary Boundary/ownership: GetClamped returns a new color.
 * @topic JIT
 */
bool ObserveGetClampedNominal()
{
	FLinearColor Color(1.5, -0.2, 0.4, 1.0);
	FLinearColor Clamped = Color.GetClamped();
	FLinearColor Custom = Color.GetClamped(0.0, 0.5);
	return Clamped.R == 1.0 && Clamped.G == 0.0 && Custom.R == 0.5;
}
/** @end */

/**
 * @begin equals
 * @summary Boundary/ownership: GetClamped returns a new color.
 * @topic JIT
 */
bool ObserveEqualsNominal()
{
	FLinearColor Left(0.2, 0.4, 0.6, 1.0);
	FLinearColor Right(0.2, 0.4, 0.6, 1.0);
	FLinearColor Perturbed(0.2 + KINDA_SMALL_NUMBER * 0.5, 0.4, 0.6, 1.0);
	return Left.Equals(Right) && Left.Equals(Perturbed);
}
/** @end */

/**
 * @begin is-almost-black
 * @summary Boundary/ownership: GetClamped returns a new color.
 * @topic JIT
 */
bool ObserveIsAlmostBlackNominal()
{
	return FLinearColor::Black.IsAlmostBlack() && !FLinearColor::White.IsAlmostBlack();
}
/** @end */

/**
 * @begin get-min
 * @summary Boundary/ownership: GetClamped returns a new color.
 * @topic JIT, Deferred
 */
bool ObserveGetMinNominal()
{
	FLinearColor Color(0.2, 0.4, 0.1, 1.0);
	return Color.GetMin() == 0.1;
}
/** @end */

/**
 * @begin get-max
 * @summary Boundary/ownership: GetClamped returns a new color.
 * @topic JIT, Deferred
 */
bool ObserveGetMaxNominal()
{
	FLinearColor Color(0.2, 0.4, 0.1, 1.0);
	return Color.GetMax() == 0.4;
}
/** @end */

/**
 * @begin get-luminance
 * @summary Boundary/ownership: GetClamped returns a new color.
 * @topic JIT
 */
bool ObserveGetLuminanceNominal()
{
	float32 WhiteLum = FLinearColor::White.GetLuminance();
	float32 BlackLum = FLinearColor::Black.GetLuminance();
	return WhiteLum > BlackLum && BlackLum == 0.0;
}
/** @end */

/**
 * @begin advanced-methods
 * @summary Compare two nearby colors with a 0.01 tolerance.
 * @topic JIT
 */
bool EqualsWithinTolerance()
{
	FLinearColor a = FLinearColor(0.2, 0.4, 0.6, 1.0);
	FLinearColor b = FLinearColor(0.201, 0.399, 0.6, 1.0);
	return a.Equals(b, 0.01);
}
/** @end */

/**
 * @begin linear-color-arithmetic-operators
 * @summary Scale a color in place.
 * @topic JIT, Deferred
 */
UFUNCTION()
bool OpAddNominal()
{
	return OpAdd().Equals(FLinearColor(0.6, 0.6, 0.6, 0.6));
}
/** @end */

/**
 * @begin linear-color-comparison-operators
 * @summary Compare two identical colors for equality.
 * @topic JIT
 */
bool OpEquals_True()
{
	FLinearColor a = FLinearColor(0.5, 0.6, 0.7, 0.8);
	FLinearColor b = FLinearColor(0.5, 0.6, 0.7, 0.8);
	return a == b;
}
/** @end */

/**
 * @begin linear-color-construction
 * @summary Read the yellow constant.
 * @topic JIT, Deferred
 */
UFUNCTION()
bool ConstructDefaultNominal()
{
	return ConstructDefault().Equals(FLinearColor(0.0, 0.0, 0.0, 1.0));
}
/** @end */

/**
 * @begin linear-color-member-access
 * @summary Observe that reading every component yields the expected values.
 * @topic JIT, Deferred
 */
bool GettersNominal()
{
	if (GetR() != 0.1)
	{
		return false;
	}
	if (GetG() != 0.2)
	{
		return false;
	}
	if (GetB() != 0.3)
	{
		return false;
	}
	return GetA() == 0.4;
}
/** @end */

/**
 * @begin linear-color-methods
 * @summary Observe that sRGB conversion of white is opaque white.
 * @topic JIT, Deferred
 */
bool ToFColorSRGBNominal()
{
	FColor Result = ToFColorSRGB();

	if (Result.R != 255)
	{
		return false;
	}
	if (Result.G != 255)
	{
		return false;
	}
	if (Result.B != 255)
	{
		return false;
	}
	return Result.A == 255;
}
/** @end */

/**
 * @begin runtime-curve-linear-color-add-default-key
 * @summary Write two default keys onto a runtime color curve.
 * @topic JIT
 */
int PopulateCurve(FRuntimeCurveLinearColor& Curve)
{
	Curve.AddDefaultKey(0.0f, FLinearColor(1.0f, 0.0f, 0.0f, 0.25f));
	Curve.AddDefaultKey(2.5f, FLinearColor(0.125f, 0.5f, 0.75f, 1.0f));
	return 1;
}
/** @end */

/**
 * @begin class-member-execution
 * @summary WorldStory: BeginPlay clamps the runtime tint against the editable color and records three history entries.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageFLinearColorClassMemberActor : AActor
{
	UPROPERTY()
	FLinearColor EditableColor = FLinearColor(0.2, 0.4, 0.6, 0.8);

	UPROPERTY()
	TArray<FLinearColor> ColorHistory;

	FLinearColor RuntimeTint = FLinearColor::LucBlue;

	/*
	 * WorldStory: BeginPlay clamps the runtime tint against the editable color and records
	 * three history entries.
	 */
	UFUNCTION(BlueprintOverride)

	void BeginPlay()
	{
		FLinearColor LocalTint = EditableColor + RuntimeTint.GetClamped(0.0, 1.0);
		RuntimeTint = LocalTint.GetClamped(0.0, 1.0);
		ColorHistory.Add(EditableColor);
		ColorHistory.Add(ReadConstTint());
		ColorHistory.Add(FLinearColor::MakeFromHex(0xFFFFFFFF, false));
	}
/** @end */

/**
 * @begin container-properties
 * @summary WorldStory: BeginPlay fills the array with red, green and blue and the map with white, black and yellow.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageFLinearColorContainerActor : AActor
{
	UPROPERTY()
	TArray<FLinearColor> ColorArray;

	UPROPERTY()
	TMap<int, FLinearColor> IntToColorMap;

	/*
	 * WorldStory: BeginPlay fills the array with red, green and blue and the map with
	 * white, black and yellow.
	 */
	UFUNCTION(BlueprintOverride)

	void BeginPlay()
	{
		ColorArray.Add(FLinearColor::Red);
		ColorArray.Add(FLinearColor::Green);
		ColorArray.Add(FLinearColor::Blue);

		IntToColorMap.Add(1, FLinearColor::White);
		IntToColorMap.Add(2, FLinearColor::Black);
		IntToColorMap.Add(3, FLinearColor::Yellow);
	}
/** @end */

/**
 * @begin declaration-defaults
 * @summary FLinearColor UPROPERTY declaration defaults read off a spawned actor.
 */
UCLASS()
class ACoverageFLinearColorDefaultsActor : AActor
{
	UPROPERTY()
	FLinearColor WhiteColor = FLinearColor::White;

	UPROPERTY()
	FLinearColor RedColor = FLinearColor::Red;

	UPROPERTY()
	FLinearColor BlackColor = FLinearColor::Black;

	UPROPERTY()
	FLinearColor CustomColor = FLinearColor(0.5, 0.25, 0.75, 1.0);

	UPROPERTY()
	FLinearColor NoDefaultColor;

	UPROPERTY()
	FLinearColor BlueColor = FLinearColor::Blue;

	/*
	 * Observe that the white default reads as opaque white.
	 * WhiteColor reads (1, 1, 1, 1)
	 */
	UFUNCTION()
	bool WhiteColorNominal()
	{
		if (WhiteColor.R != 1.0)
		{
			return false;
		}
		if (WhiteColor.G != 1.0)
		{
			return false;
		}
		if (WhiteColor.B != 1.0)
		{
			return false;
		}
		return WhiteColor.A == 1.0;
	}
/** @end */

/**
 * @begin write-round-trip
 * @summary Writing a FLinearColor UPROPERTY and reading it back across a populated value, zero and full white.
 */
UCLASS()
class ACoverageFLinearColorWriteActor : AActor
{
	UPROPERTY()
	FLinearColor ColorValue;

	/*
	 * Observe that an untouched property is black with alpha 1.
	 * ColorValue reads (0, 0, 0, 1)
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (ColorValue.R != 0.0)
		{
			return false;
		}
		if (ColorValue.G != 0.0)
		{
			return false;
		}
		if (ColorValue.B != 0.0)
		{
			return false;
		}
		return ColorValue.A == 1.0;
	}
/** @end */

/**
 * @begin function-default-parameters
 * @summary A defaulted FLinearColor parameter, exercised both with and without the caller supplying it. C++ executes each entrypoint and checks the value it produces, so those names are part of the contract and are kept verbatim.
 * @topic JIT
 */
namespace FLinearColorTest
{
	// Blend two colors, where the second defaults to black.
	UFUNCTION()
	FLinearColor BlendWithDefault(FLinearColor a, FLinearColor b = FLinearColor::Black)
	{
		return a * 0.5 + b * 0.5;
	}

	// Blend a color relying on the parameter default.
	UFUNCTION()
	FLinearColor BlendWithImplicitDefault(FLinearColor a)
	{
		return BlendWithDefault(a);
	}

	// Observe that an explicitly supplied second argument is used.
	UFUNCTION()
	bool BlendWithDefaultExplicit()
	{
		FLinearColor Result = BlendWithDefault(FLinearColor::Red, FLinearColor::Blue);

		if (Result.R <= 0.4)
		{
			return false;
		}
		return Result.B > 0.4;
	}

	// Observe that the parameter default is applied when the caller omits it.
	UFUNCTION()
	bool BlendWithImplicitDefaultWhite()
	{
		FLinearColor Result = BlendWithImplicitDefault(FLinearColor::White);

		if (Result.R <= 0.4)
		{
			return false;
		}
		return Result.R < 0.6;
	}

	/*
	 * Observe that blending a default color with the black default stays at black with
	 * alpha 1.
	 */
	UFUNCTION()
	bool BlendWithDefaultDefaultEmpty()
	{
		FLinearColor Result = BlendWithDefault(FLinearColor());
		return Result.Equals(FLinearColor(0.0, 0.0, 0.0, 1.0), 0.001);
	}

	// Observe that mutating the returned blend leaves the caller's argument alone.
	UFUNCTION()
	bool BlendWithImplicitDefaultCopyIndependence()
	{
		FLinearColor Input = FLinearColor::White;
		FLinearColor Result = BlendWithImplicitDefault(Input);
		Result.R = 0.0;
		return Input.Equals(FLinearColor::White);
	}
}
/** @end */

/**
 * @begin function-parameters-in
 * @summary A FLinearColor passed by read-only reference, where the callee reads through the caller's value without taking a copy. C++ executes the entrypoint and checks the value it produces, so the name is part of the contract and.
 * @topic JIT
 */
namespace FLinearColorTest
{
	// Measure the luminance of a color passed by read-only reference.
	UFUNCTION()
	float AcceptColorIn(const FLinearColor& c)
	{
		return c.GetLuminance();
	}

	// Observe that white measures as a high luminance.
	UFUNCTION()
	bool AcceptColorInWhite()
	{
		FLinearColor Input = FLinearColor::White;
		return AcceptColorIn(Input) > 0.9;
	}

	// Observe that an empty argument measures zero.
	UFUNCTION()
	bool AcceptColorInDefaultEmpty()
	{
		FLinearColor Empty = FLinearColor();
		return AcceptColorIn(Empty) == 0.0;
	}

	// Observe that black measures zero.
	UFUNCTION()
	bool AcceptColorInBlackBoundary()
	{
		FLinearColor Input = FLinearColor::Black;
		return AcceptColorIn(Input) == 0.0;
	}
}
/** @end */

/**
 * @begin function-parameters-in-out
 * @summary A FLinearColor passed by mutable reference and scaled in place. C++ executes the entrypoint and checks the value written back, so the name is part of the contract and is kept verbatim. The observers cover a zero scale.
 * @topic JIT
 */
namespace FLinearColorTest
{
	// Scale a color in place through a mutable reference.
	UFUNCTION()
	void BrightenColor(FLinearColor& c, float amount)
	{
		c = c * amount;
	}

	// Observe that the caller's color is scaled in place.
	UFUNCTION()
	bool BrightenColorNominal()
	{
		FLinearColor Value = FLinearColor(0.5, 0.5, 0.5, 1.0);
		BrightenColor(Value, 2.0);
		return Value.Equals(FLinearColor(1.0, 1.0, 1.0, 2.0), 0.001);
	}

	// Observe that a zero scale lands every component at zero.
	UFUNCTION()
	bool BrightenColorZeroAmount()
	{
		FLinearColor Value = FLinearColor(0.5, 0.5, 0.5, 1.0);
		BrightenColor(Value, 0.0);
		return Value.Equals(FLinearColor(0.0, 0.0, 0.0, 0.0), 0.001);
	}

	// Observe that scaling an empty color doubles only the default alpha.
	UFUNCTION()
	bool BrightenColorDefaultEmpty()
	{
		FLinearColor Value = FLinearColor();
		BrightenColor(Value, 2.0);
		return Value.Equals(FLinearColor(0.0, 0.0, 0.0, 2.0), 0.001);
	}
}
/** @end */

/**
 * @begin function-parameters-out
 * @summary FLinearColors written through out parameters, where the callee fills in the caller's variable. C++ executes each entrypoint and checks the values written, so those names are part of the contract and are kept verbatim.
 * @topic JIT
 */
namespace FLinearColorTest
{
	// Write a fixed color into an out parameter.
	UFUNCTION()
	void WriteColor(FLinearColor& c)
	{
		c = FLinearColor(0.25, 0.5, 0.75, 1.0);
	}

	// Write two named colors into two out parameters.
	UFUNCTION()
	void WriteMultipleColors(FLinearColor& a, FLinearColor& b)
	{
		a = FLinearColor::Red;
		b = FLinearColor::Green;
	}

	// Observe that the single out parameter receives the written value.
	UFUNCTION()
	bool WriteColorNominal()
	{
		FLinearColor OutValue;
		WriteColor(OutValue);
		return OutValue.Equals(FLinearColor(0.25, 0.5, 0.75, 1.0), 0.001);
	}

	// Observe that both out parameters receive their own color.
	UFUNCTION()
	bool WriteMultipleColorsNominal()
	{
		FLinearColor OutA;
		FLinearColor OutB;
		WriteMultipleColors(OutA, OutB);

		if (OutA != FLinearColor::Red)
		{
			return false;
		}
		return OutB == FLinearColor::Green;
	}

	// Observe that an out parameter starts empty before it is written.
	UFUNCTION()
	bool WriteColorDefaultEmptyBeforeWrite()
	{
		FLinearColor OutValue;
		return OutValue.Equals(FLinearColor(0.0, 0.0, 0.0, 1.0));
	}

	// Observe that mutating one out value leaves the other untouched.
	UFUNCTION()
	bool WriteMultipleColorsCopyIndependence()
	{
		FLinearColor OutA;
		FLinearColor OutB;
		WriteMultipleColors(OutA, OutB);
		OutA.G = 1.0;

		if (OutB != FLinearColor::Green)
		{
			return false;
		}
		return OutA.R == 1.0;
	}
}
/** @end */

/**
 * @begin function-parameters-value
 * @summary FLinearColors passed by value, where the callee receives its own copy. C++ executes each entrypoint and checks the value it produces, so those names are part of the contract and are kept verbatim. The observers cover the.
 * @topic JIT
 */
namespace FLinearColorTest
{
	// Double every component of a color passed by value.
	UFUNCTION()
	FLinearColor AcceptColor(FLinearColor c)
	{
		return c * 2.0;
	}

	// Blend two colors passed by value.
	UFUNCTION()
	FLinearColor BlendColors(FLinearColor a, FLinearColor b)
	{
		return a * 0.5 + b * 0.5;
	}

	// Observe that doubling matches the expected value.
	UFUNCTION()
	bool AcceptColorNominal()
	{
		return AcceptColor(FLinearColor(0.2, 0.3, 0.4, 0.5)).Equals(FLinearColor(0.4, 0.6, 0.8, 1.0), 0.001);
	}

	// Observe that blending red and blue keeps both channels above 0.4.
	UFUNCTION()
	bool BlendColorsNominal()
	{
		FLinearColor Result = BlendColors(FLinearColor::Red, FLinearColor::Blue);

		if (Result.R <= 0.4)
		{
			return false;
		}
		return Result.B > 0.4;
	}

	// Observe that doubling an empty color doubles only the default alpha.
	UFUNCTION()
	bool AcceptColorDefaultEmpty()
	{
		return AcceptColor(FLinearColor()).Equals(FLinearColor(0.0, 0.0, 0.0, 2.0), 0.001);
	}

	// Observe that mutating the returned blend leaves both arguments alone.
	UFUNCTION()
	bool BlendColorsCopyIndependence()
	{
		FLinearColor A = FLinearColor::Red;
		FLinearColor B = FLinearColor::Blue;
		FLinearColor Mid = BlendColors(A, B);
		Mid.R = 0.0;

		if (!A.Equals(FLinearColor::Red))
		{
			return false;
		}
		return B.Equals(FLinearColor::Blue);
	}
}
/** @end */

/**
 * @begin function-return-values
 * @summary Colors returned from functions: a constant, a literal and a computed mix. C++ executes each entrypoint and compares the result with the native equivalent, so those names are part of the contract and are kept verbatim.
 * @topic JIT
 */
namespace FLinearColorTest
{
	// Return a color constant.
	UFUNCTION()
	FLinearColor ReturnWhite()
	{
		return FLinearColor::White;
	}

	// Return a literal color.
	UFUNCTION()
	FLinearColor ReturnCustomColor()
	{
		return FLinearColor(0.3, 0.6, 0.9, 1.0);
	}

	// Return a color computed from two others.
	UFUNCTION()
	FLinearColor ReturnComputedColor()
	{
		FLinearColor a = FLinearColor::Red;
		FLinearColor b = FLinearColor::Blue;
		return a * 0.5 + b * 0.5;
	}

	// Observe that the constant return matches white.
	UFUNCTION()
	bool ReturnWhiteNominal()
	{
		return ReturnWhite() == FLinearColor::White;
	}

	// Observe that the literal return matches the expected value.
	UFUNCTION()
	bool ReturnCustomColorNominal()
	{
		return ReturnCustomColor().Equals(FLinearColor(0.3, 0.6, 0.9, 1.0), 0.001);
	}

	// Observe that the computed return keeps both red and blue above 0.4.
	UFUNCTION()
	bool ReturnComputedColorNominal()
	{
		FLinearColor Result = ReturnComputedColor();

		if (Result.R <= 0.4)
		{
			return false;
		}
		return Result.B > 0.4;
	}

	// Observe that a default color is not white.
	UFUNCTION()
	bool ReturnWhiteNotDefaultEmpty()
	{
		return FLinearColor() != FLinearColor::White;
	}

	// Observe that mutating a copy leaves a fresh computed return untouched.
	UFUNCTION()
	bool ReturnComputedColorCopyIndependence()
	{
		FLinearColor Result = ReturnComputedColor();
		Result.R = 0.0;
		return ReturnComputedColor().R > 0.4;
	}
}
/** @end */
