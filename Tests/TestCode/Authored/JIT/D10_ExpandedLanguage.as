/**
 * @version v1
 * @summary StaticJIT D10: Float specials (NaN/Inf/-0.0), Math::Pow/trig, deep nested exception unwinding.
 * @topic StaticJIT
 *
 * D10_ExpandedLanguage // StaticJIT D10: Float specials (NaN/Inf/-0.0), Math::Pow/trig, deep nested exception unwinding.
 */
/**
 * @begin D10_ExpandedLanguage
 * @summary StaticJIT D10: Float specials (NaN/Inf/-0.0), Math::Pow/trig, deep nested exception unwinding.
 * @topic StaticJIT
 */
int32 GD10_UnwindCounter = 0;

int32 D10_FloatSpecials(float32 Zero)
{
	float32 Huge = 1.0e38f + Zero;
	float32 PosInf = Huge * Huge;
	float32 NegInf = -Huge * Huge;
	float32 NanVal = PosInf - PosInf;
	float32 NegZero = -Zero;
	int32 Mask = 0;
	if (PosInf > 1000000.0f) Mask |= 1;
	if (NegInf < -1000000.0f) Mask |= 2;
	if (NanVal != NanVal) Mask |= 4;
	if (!(NanVal == NanVal)) Mask |= 8;
	if (NegZero == 0.0f) Mask |= 16;
	return Mask;
}

int32 D10_PowerAndMath(float32 Base, float32 Exp)
{
	float32 P = Math::Pow(Base, Exp);
	int32 Fl = Math::FloorToInt(P);
	int32 Ce = Math::CeilToInt(P);
	int32 Cl = Math::Clamp(Fl, 0, 1000);
	return Fl + Ce + Cl;
}

int32 D10_NestedInner(bool bThrowInner)
{
	TArray<FString> InnerLocal;
	InnerLocal.Add("inner");
	GD10_UnwindCounter += 100;
	if (bThrowInner)
	{
		Throw("D10_InnerException");
	}
	return InnerLocal.Num();
}

int32 D10_NestedMiddle(bool bThrowInner)
{
	TArray<FString> MidLocal;
	MidLocal.Add("mid");
	GD10_UnwindCounter += 10;
	int32 Res = D10_NestedInner(bThrowInner);
	return Res + MidLocal.Num();
}

int32 D10_NestedExceptionUnwind(bool bThrowInner)
{
	GD10_UnwindCounter = 0;
	TArray<FString> OuterLocal;
	OuterLocal.Add("outer");
	GD10_UnwindCounter += 1;
	int32 Res = D10_NestedMiddle(bThrowInner);
	return Res + OuterLocal.Num() + GD10_UnwindCounter;
}

int32 D10_GetUnwindCounter()
{
	return GD10_UnwindCounter;
}
/** @end */
