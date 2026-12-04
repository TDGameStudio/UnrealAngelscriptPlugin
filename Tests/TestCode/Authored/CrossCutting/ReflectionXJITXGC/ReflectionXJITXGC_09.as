/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 09.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_09.
 * @topic CrossCutting
 */
class UCC_89_Reflection_09_Node : UObject
{
	UPROPERTY()
	int32 Factor = 89;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_89_Reflection_09_V1() { return UCC_89_Reflection_09_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_09.
 * @topic CrossCutting
 */
int32 Run_CC_89_Reflection_09_Parity(int32 Input)
{
	int32 Acc = 89;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_09.
 * @topic CrossCutting
 */
struct FCC_89_Reflection_09_Payload { int32 A = 89; float64 B = 89.25; }
bool Run_CC_89_Reflection_09_Struct()
{
	FCC_89_Reflection_09_Payload P;
	return P.A == 89 && Math::IsNearlyEqual(P.B, 89.25);
}
/** @end */
