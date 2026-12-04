/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 01.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_01.
 * @topic CrossCutting
 */
class UCC_81_Reflection_01_Node : UObject
{
	UPROPERTY()
	int32 Factor = 81;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_81_Reflection_01_V1() { return UCC_81_Reflection_01_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_01.
 * @topic CrossCutting
 */
int32 Run_CC_81_Reflection_01_Parity(int32 Input)
{
	int32 Acc = 81;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_01.
 * @topic CrossCutting
 */
struct FCC_81_Reflection_01_Payload { int32 A = 81; float64 B = 81.25; }
bool Run_CC_81_Reflection_01_Struct()
{
	FCC_81_Reflection_01_Payload P;
	return P.A == 81 && Math::IsNearlyEqual(P.B, 81.25);
}
/** @end */
