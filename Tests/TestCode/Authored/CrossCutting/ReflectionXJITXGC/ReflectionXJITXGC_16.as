/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 16.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_16.
 * @topic CrossCutting
 */
class UCC_96_Reflection_16_Node : UObject
{
	UPROPERTY()
	int32 Factor = 96;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_96_Reflection_16_V1() { return UCC_96_Reflection_16_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_16.
 * @topic CrossCutting
 */
int32 Run_CC_96_Reflection_16_Parity(int32 Input)
{
	int32 Acc = 96;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_16.
 * @topic CrossCutting
 */
struct FCC_96_Reflection_16_Payload { int32 A = 96; float64 B = 96.25; }
bool Run_CC_96_Reflection_16_Struct()
{
	FCC_96_Reflection_16_Payload P;
	return P.A == 96 && Math::IsNearlyEqual(P.B, 96.25);
}
/** @end */
