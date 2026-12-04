/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 23.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_23.
 * @topic CrossCutting
 */
class UCC_103_Reflection_23_Node : UObject
{
	UPROPERTY()
	int32 Factor = 103;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_103_Reflection_23_V1() { return UCC_103_Reflection_23_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_23.
 * @topic CrossCutting
 */
int32 Run_CC_103_Reflection_23_Parity(int32 Input)
{
	int32 Acc = 103;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_23.
 * @topic CrossCutting
 */
struct FCC_103_Reflection_23_Payload { int32 A = 103; float64 B = 103.25; }
bool Run_CC_103_Reflection_23_Struct()
{
	FCC_103_Reflection_23_Payload P;
	return P.A == 103 && Math::IsNearlyEqual(P.B, 103.25);
}
/** @end */
