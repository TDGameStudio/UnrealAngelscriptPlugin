/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 02.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_02.
 * @topic CrossCutting
 */
class UCC_82_Reflection_02_Node : UObject
{
	UPROPERTY()
	int32 Factor = 82;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_82_Reflection_02_V1() { return UCC_82_Reflection_02_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_02.
 * @topic CrossCutting
 */
int32 Run_CC_82_Reflection_02_Parity(int32 Input)
{
	int32 Acc = 82;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_02.
 * @topic CrossCutting
 */
struct FCC_82_Reflection_02_Payload { int32 A = 82; float64 B = 82.25; }
bool Run_CC_82_Reflection_02_Struct()
{
	FCC_82_Reflection_02_Payload P;
	return P.A == 82 && Math::IsNearlyEqual(P.B, 82.25);
}
/** @end */
