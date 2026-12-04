/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 06.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_06.
 * @topic CrossCutting
 */
class UCC_86_Reflection_06_Node : UObject
{
	UPROPERTY()
	int32 Factor = 86;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_86_Reflection_06_V1() { return UCC_86_Reflection_06_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_06.
 * @topic CrossCutting
 */
int32 Run_CC_86_Reflection_06_Parity(int32 Input)
{
	int32 Acc = 86;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_06.
 * @topic CrossCutting
 */
struct FCC_86_Reflection_06_Payload { int32 A = 86; float64 B = 86.25; }
bool Run_CC_86_Reflection_06_Struct()
{
	FCC_86_Reflection_06_Payload P;
	return P.A == 86 && Math::IsNearlyEqual(P.B, 86.25);
}
/** @end */
