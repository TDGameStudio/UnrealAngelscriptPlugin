/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 05.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_05.
 * @topic CrossCutting
 */
class UCC_85_Reflection_05_Node : UObject
{
	UPROPERTY()
	int32 Factor = 85;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_85_Reflection_05_V1() { return UCC_85_Reflection_05_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_05.
 * @topic CrossCutting
 */
int32 Run_CC_85_Reflection_05_Parity(int32 Input)
{
	int32 Acc = 85;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_05.
 * @topic CrossCutting
 */
struct FCC_85_Reflection_05_Payload { int32 A = 85; float64 B = 85.25; }
bool Run_CC_85_Reflection_05_Struct()
{
	FCC_85_Reflection_05_Payload P;
	return P.A == 85 && Math::IsNearlyEqual(P.B, 85.25);
}
/** @end */
