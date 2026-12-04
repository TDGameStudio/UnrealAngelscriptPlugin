/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 13.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_13.
 * @topic CrossCutting
 */
class UCC_93_Reflection_13_Node : UObject
{
	UPROPERTY()
	int32 Factor = 93;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_93_Reflection_13_V1() { return UCC_93_Reflection_13_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_13.
 * @topic CrossCutting
 */
int32 Run_CC_93_Reflection_13_Parity(int32 Input)
{
	int32 Acc = 93;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_13.
 * @topic CrossCutting
 */
struct FCC_93_Reflection_13_Payload { int32 A = 93; float64 B = 93.25; }
bool Run_CC_93_Reflection_13_Struct()
{
	FCC_93_Reflection_13_Payload P;
	return P.A == 93 && Math::IsNearlyEqual(P.B, 93.25);
}
/** @end */
