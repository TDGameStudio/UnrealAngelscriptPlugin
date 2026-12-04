/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 22.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_22.
 * @topic CrossCutting
 */
class UCC_102_Reflection_22_Node : UObject
{
	UPROPERTY()
	int32 Factor = 102;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_102_Reflection_22_V1() { return UCC_102_Reflection_22_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_22.
 * @topic CrossCutting
 */
int32 Run_CC_102_Reflection_22_Parity(int32 Input)
{
	int32 Acc = 102;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_22.
 * @topic CrossCutting
 */
struct FCC_102_Reflection_22_Payload { int32 A = 102; float64 B = 102.25; }
bool Run_CC_102_Reflection_22_Struct()
{
	FCC_102_Reflection_22_Payload P;
	return P.A == 102 && Math::IsNearlyEqual(P.B, 102.25);
}
/** @end */
