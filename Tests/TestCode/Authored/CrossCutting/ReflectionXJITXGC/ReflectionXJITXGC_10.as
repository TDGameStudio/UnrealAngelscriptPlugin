/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 10.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_10.
 * @topic CrossCutting
 */
class UCC_90_Reflection_10_Node : UObject
{
	UPROPERTY()
	int32 Factor = 90;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_90_Reflection_10_V1() { return UCC_90_Reflection_10_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_10.
 * @topic CrossCutting
 */
int32 Run_CC_90_Reflection_10_Parity(int32 Input)
{
	int32 Acc = 90;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_10.
 * @topic CrossCutting
 */
struct FCC_90_Reflection_10_Payload { int32 A = 90; float64 B = 90.25; }
bool Run_CC_90_Reflection_10_Struct()
{
	FCC_90_Reflection_10_Payload P;
	return P.A == 90 && Math::IsNearlyEqual(P.B, 90.25);
}
/** @end */
