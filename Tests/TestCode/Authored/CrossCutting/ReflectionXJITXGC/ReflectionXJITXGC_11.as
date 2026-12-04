/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 11.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_11.
 * @topic CrossCutting
 */
class UCC_91_Reflection_11_Node : UObject
{
	UPROPERTY()
	int32 Factor = 91;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_91_Reflection_11_V1() { return UCC_91_Reflection_11_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_11.
 * @topic CrossCutting
 */
int32 Run_CC_91_Reflection_11_Parity(int32 Input)
{
	int32 Acc = 91;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_11.
 * @topic CrossCutting
 */
struct FCC_91_Reflection_11_Payload { int32 A = 91; float64 B = 91.25; }
bool Run_CC_91_Reflection_11_Struct()
{
	FCC_91_Reflection_11_Payload P;
	return P.A == 91 && Math::IsNearlyEqual(P.B, 91.25);
}
/** @end */
