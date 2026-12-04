/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 18.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_18.
 * @topic CrossCutting
 */
class UCC_98_Reflection_18_Node : UObject
{
	UPROPERTY()
	int32 Factor = 98;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_98_Reflection_18_V1() { return UCC_98_Reflection_18_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_18.
 * @topic CrossCutting
 */
int32 Run_CC_98_Reflection_18_Parity(int32 Input)
{
	int32 Acc = 98;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_18.
 * @topic CrossCutting
 */
struct FCC_98_Reflection_18_Payload { int32 A = 98; float64 B = 98.25; }
bool Run_CC_98_Reflection_18_Struct()
{
	FCC_98_Reflection_18_Payload P;
	return P.A == 98 && Math::IsNearlyEqual(P.B, 98.25);
}
/** @end */
