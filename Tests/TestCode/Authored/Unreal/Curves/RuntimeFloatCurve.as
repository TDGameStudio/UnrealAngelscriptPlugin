/**
 * @summary Complete coverage of FRuntimeFloatCurve and UCurveFloat script mixin methods.
 * @topic Unreal, Curves, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin runtime-float-curve-keys-ranges-and-equality
 * @summary Adding default keys, evaluating float values, querying float and double ranges, and comparing runtime float curves work accurately.
 */
int VerifyGroup()
{
	FRuntimeFloatCurve CurveA;
	FRuntimeFloatCurve CurveB;

	if (CurveA.GetNumKeys() != 0)
	{
		return 1;
	}

	float32 EmptyEval = CurveA.GetFloatValue(0.5f, 7.25f);
	if (FMath::Abs(EmptyEval - 7.25f) > 0.001f)
	{
		return 2;
	}

	CurveA.AddDefaultKey(0.0f, 10.0f);
	CurveA.AddDefaultKey(2.0f, 30.0f);

	CurveB.AddDefaultKey(0.0f, 10.0f);
	CurveB.AddDefaultKey(2.0f, 30.0f);

	if (CurveA.GetNumKeys() != 2)
	{
		return 3;
	}

	if (!CurveA.Equals(CurveB))
	{
		return 4;
	}

	float32 MidVal = CurveA.GetFloatValue(1.0f, 0.0f);
	if (FMath::Abs(MidVal - 20.0f) > 0.5f)
	{
		return 5;
	}

	float32 MinTimeF = 0.0f;
	float32 MaxTimeF = 0.0f;
	CurveA.GetTimeRange(MinTimeF, MaxTimeF);
	if (FMath::Abs(MinTimeF) > 0.001f || FMath::Abs(MaxTimeF - 2.0f) > 0.001f)
	{
		return 6;
	}

	float32 MinValF = 0.0f;
	float32 MaxValF = 0.0f;
	CurveA.GetValueRange(MinValF, MaxValF);
	if (FMath::Abs(MinValF - 10.0f) > 0.001f || FMath::Abs(MaxValF - 30.0f) > 0.001f)
	{
		return 7;
	}

	float64 MinTimeD = 0.0;
	float64 MaxTimeD = 0.0;
	CurveA.GetTimeRange(MinTimeD, MaxTimeD);
	if (FMath::Abs(MinTimeD) > 0.001 || FMath::Abs(MaxTimeD - 2.0) > 0.001)
	{
		return 8;
	}

	float64 MinValD = 0.0;
	float64 MaxValD = 0.0;
	CurveA.GetValueRange(MinValD, MaxValD);
	if (FMath::Abs(MinValD - 10.0) > 0.001 || FMath::Abs(MaxValD - 30.0) > 0.001)
	{
		return 9;
	}

	CurveB.AddDefaultKey(4.0f, 50.0f);
	if (CurveA.Equals(CurveB))
	{
		return 10;
	}

	return 0;
}
/** @end */

/**
 * @begin curve-float-default-extrapolation-and-key-modes
 * @summary Configuring default value, pre and post extrapolation, interp mode, tangent mode, and tangent weights updates UCurveFloat evaluation.
 */
int VerifyGroup()
{
	UCurveFloat Curve = Cast<UCurveFloat>(NewObject(GetTransientPackage(), UCurveFloat::StaticClass()));
	if (Curve == nullptr)
	{
		return 1;
	}

	Curve.SetDefaultValue(4.5f);
	if (FMath::Abs(Curve.GetFloatValue(0.0f) - 4.5f) > 0.001f)
	{
		return 2;
	}

	FCurveKeyHandle Key0 = Curve.AddCurveKey(0.0f, 0.0f);
	FCurveKeyHandle Key1 = Curve.AddCurveKey(1.0f, 10.0f);

	Curve.SetPreInfinityExtrap(ERichCurveExtrapolation::RCCE_Linear);
	Curve.SetPostInfinityExtrap(ERichCurveExtrapolation::RCCE_Constant);

	Curve.SetKeyInterpMode(Key0, ERichCurveInterpMode::RCIM_Cubic, true);
	Curve.SetKeyTangentMode(Key0, ERichCurveTangentMode::RCTM_User, false);
	Curve.SetKeyTangentWeightMode(Key0, ERichCurveTangentWeightMode::RCTWM_WeightedBoth, false);
	Curve.SetKeyUserTangents(Key0, 2.0f, 2.0f);
	Curve.SetKeyUserTangentWeights(Key0, 0.25f, 0.25f);
	Curve.SetKeyInterpMode(Key1, ERichCurveInterpMode::RCIM_Linear, true);
	Curve.AutoSetTangents();

	float32 AtZero = Curve.GetFloatValue(0.0f);
	float32 AtOne = Curve.GetFloatValue(1.0f);
	float32 PastOne = Curve.GetFloatValue(3.0f);
	if (FMath::Abs(AtZero) > 0.01f || FMath::Abs(AtOne - 10.0f) > 0.01f || FMath::Abs(PastOne - 10.0f) > 0.01f)
	{
		return 3;
	}

	return 0;
}
/** @end */

/**
 * @begin curve-float-typed-key-factories-and-weighted-tangents
 * @summary Adding constant, linear, auto, smart-auto, tangent, broken-tangent, and weighted-tangent keys builds valid evaluable curves.
 */
int VerifyGroup()
{
	UCurveFloat ConstantCurve = Cast<UCurveFloat>(NewObject(GetTransientPackage(), UCurveFloat::StaticClass()));
	UCurveFloat LinearCurve = Cast<UCurveFloat>(NewObject(GetTransientPackage(), UCurveFloat::StaticClass()));
	UCurveFloat CubicCurve = Cast<UCurveFloat>(NewObject(GetTransientPackage(), UCurveFloat::StaticClass()));
	if (ConstantCurve == nullptr || LinearCurve == nullptr || CubicCurve == nullptr)
	{
		return 1;
	}

	ConstantCurve.AddConstantCurveKey(0.0f, 5.0f);
	ConstantCurve.AddConstantCurveKey(2.0f, 15.0f);
	if (FMath::Abs(ConstantCurve.GetFloatValue(1.5f) - 5.0f) > 0.001f)
	{
		return 2;
	}

	LinearCurve.AddLinearCurveKey(0.0f, 0.0f);
	LinearCurve.AddLinearCurveKey(2.0f, 10.0f);
	if (FMath::Abs(LinearCurve.GetFloatValue(1.0f) - 5.0f) > 0.001f)
	{
		return 3;
	}

	CubicCurve.AddAutoCurveKey(0.0f, 0.0f);
	CubicCurve.AddSmartAutoCurveKey(1.0f, 2.0f);
	CubicCurve.AddCurveKeyTangent(2.0f, 4.0f, 1.5f);
	CubicCurve.AddCurveKeyBrokenTangent(3.0f, 6.0f, 0.5f, 2.5f);
	CubicCurve.AddCurveKeyWeightedArriveTangent(4.0f, 8.0f, true, 1.0f, 1.5f, 0.3f, 0.0f);
	CubicCurve.AddCurveKeyWeightedLeaveTangent(5.0f, 10.0f, true, 1.0f, 1.5f, 0.0f, 0.3f);
	CubicCurve.AddCurveKeyWeightedBothTangent(6.0f, 12.0f, false, 1.0f, 1.0f, 0.25f, 0.25f);

	if (FMath::Abs(CubicCurve.GetFloatValue(0.0f)) > 0.01f)
	{
		return 4;
	}

	if (FMath::Abs(CubicCurve.GetFloatValue(3.0f) - 6.0f) > 0.01f)
	{
		return 5;
	}

	if (FMath::Abs(CubicCurve.GetFloatValue(6.0f) - 12.0f) > 0.01f)
	{
		return 6;
	}

	return 0;
}
/** @end */
