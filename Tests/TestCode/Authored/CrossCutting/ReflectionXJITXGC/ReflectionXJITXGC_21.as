/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 21.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_21.
 * @topic CrossCutting
 */
class UCC_101_Reflection_21_Node : UObject
{
	UPROPERTY()
	int32 Factor = 101;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_101_Reflection_21_V1() { return UCC_101_Reflection_21_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_21.
 * @topic CrossCutting
 */
int32 Run_CC_101_Reflection_21_Parity(int32 Input)
{
	int32 Acc = 101;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_21.
 * @topic CrossCutting
 */
struct FCC_101_Reflection_21_Payload { int32 A = 101; float64 B = 101.25; }
bool Run_CC_101_Reflection_21_Struct()
{
	FCC_101_Reflection_21_Payload P;
	return P.A == 101 && Math::IsNearlyEqual(P.B, 101.25);
}
/** @end */
