/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 04.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_04.
 * @topic CrossCutting
 */
class UCC_84_Reflection_04_Node : UObject
{
	UPROPERTY()
	int32 Factor = 84;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_84_Reflection_04_V1() { return UCC_84_Reflection_04_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_04.
 * @topic CrossCutting
 */
int32 Run_CC_84_Reflection_04_Parity(int32 Input)
{
	int32 Acc = 84;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_04.
 * @topic CrossCutting
 */
struct FCC_84_Reflection_04_Payload { int32 A = 84; float64 B = 84.25; }
bool Run_CC_84_Reflection_04_Struct()
{
	FCC_84_Reflection_04_Payload P;
	return P.A == 84 && Math::IsNearlyEqual(P.B, 84.25);
}
/** @end */
