/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 15.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_15.
 * @topic CrossCutting
 */
class UCC_95_Reflection_15_Node : UObject
{
	UPROPERTY()
	int32 Factor = 95;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_95_Reflection_15_V1() { return UCC_95_Reflection_15_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_15.
 * @topic CrossCutting
 */
int32 Run_CC_95_Reflection_15_Parity(int32 Input)
{
	int32 Acc = 95;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_15.
 * @topic CrossCutting
 */
struct FCC_95_Reflection_15_Payload { int32 A = 95; float64 B = 95.25; }
bool Run_CC_95_Reflection_15_Struct()
{
	FCC_95_Reflection_15_Payload P;
	return P.A == 95 && Math::IsNearlyEqual(P.B, 95.25);
}
/** @end */
