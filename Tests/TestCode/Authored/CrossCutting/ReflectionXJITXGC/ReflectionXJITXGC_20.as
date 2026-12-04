/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 20.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_20.
 * @topic CrossCutting
 */
class UCC_100_Reflection_20_Node : UObject
{
	UPROPERTY()
	int32 Factor = 100;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_100_Reflection_20_V1() { return UCC_100_Reflection_20_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_20.
 * @topic CrossCutting
 */
int32 Run_CC_100_Reflection_20_Parity(int32 Input)
{
	int32 Acc = 100;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_20.
 * @topic CrossCutting
 */
struct FCC_100_Reflection_20_Payload { int32 A = 100; float64 B = 100.25; }
bool Run_CC_100_Reflection_20_Struct()
{
	FCC_100_Reflection_20_Payload P;
	return P.A == 100 && Math::IsNearlyEqual(P.B, 100.25);
}
/** @end */
