/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 03.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_03.
 * @topic CrossCutting
 */
class UCC_83_Reflection_03_Node : UObject
{
	UPROPERTY()
	int32 Factor = 83;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_83_Reflection_03_V1() { return UCC_83_Reflection_03_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_03.
 * @topic CrossCutting
 */
int32 Run_CC_83_Reflection_03_Parity(int32 Input)
{
	int32 Acc = 83;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_03.
 * @topic CrossCutting
 */
struct FCC_83_Reflection_03_Payload { int32 A = 83; float64 B = 83.25; }
bool Run_CC_83_Reflection_03_Struct()
{
	FCC_83_Reflection_03_Payload P;
	return P.A == 83 && Math::IsNearlyEqual(P.B, 83.25);
}
/** @end */
