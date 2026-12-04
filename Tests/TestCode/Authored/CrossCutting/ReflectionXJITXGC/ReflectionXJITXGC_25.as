/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 25.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_25.
 * @topic CrossCutting
 */
class UCC_105_Reflection_25_Node : UObject
{
	UPROPERTY()
	int32 Factor = 105;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_105_Reflection_25_V1() { return UCC_105_Reflection_25_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_25.
 * @topic CrossCutting
 */
int32 Run_CC_105_Reflection_25_Parity(int32 Input)
{
	int32 Acc = 105;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_25.
 * @topic CrossCutting
 */
struct FCC_105_Reflection_25_Payload { int32 A = 105; float64 B = 105.25; }
bool Run_CC_105_Reflection_25_Struct()
{
	FCC_105_Reflection_25_Payload P;
	return P.A == 105 && Math::IsNearlyEqual(P.B, 105.25);
}
/** @end */
