/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 12.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_12.
 * @topic CrossCutting
 */
class UCC_92_Reflection_12_Node : UObject
{
	UPROPERTY()
	int32 Factor = 92;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_92_Reflection_12_V1() { return UCC_92_Reflection_12_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_12.
 * @topic CrossCutting
 */
int32 Run_CC_92_Reflection_12_Parity(int32 Input)
{
	int32 Acc = 92;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_12.
 * @topic CrossCutting
 */
struct FCC_92_Reflection_12_Payload { int32 A = 92; float64 B = 92.25; }
bool Run_CC_92_Reflection_12_Struct()
{
	FCC_92_Reflection_12_Payload P;
	return P.A == 92 && Math::IsNearlyEqual(P.B, 92.25);
}
/** @end */
