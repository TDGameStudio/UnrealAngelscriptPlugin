/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 07.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_07.
 * @topic CrossCutting
 */
class UCC_87_Reflection_07_Node : UObject
{
	UPROPERTY()
	int32 Factor = 87;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_87_Reflection_07_V1() { return UCC_87_Reflection_07_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_07.
 * @topic CrossCutting
 */
int32 Run_CC_87_Reflection_07_Parity(int32 Input)
{
	int32 Acc = 87;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_07.
 * @topic CrossCutting
 */
struct FCC_87_Reflection_07_Payload { int32 A = 87; float64 B = 87.25; }
bool Run_CC_87_Reflection_07_Struct()
{
	FCC_87_Reflection_07_Payload P;
	return P.A == 87 && Math::IsNearlyEqual(P.B, 87.25);
}
/** @end */
