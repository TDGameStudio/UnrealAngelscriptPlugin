/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 14.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_14.
 * @topic CrossCutting
 */
class UCC_94_Reflection_14_Node : UObject
{
	UPROPERTY()
	int32 Factor = 94;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_94_Reflection_14_V1() { return UCC_94_Reflection_14_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_14.
 * @topic CrossCutting
 */
int32 Run_CC_94_Reflection_14_Parity(int32 Input)
{
	int32 Acc = 94;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_14.
 * @topic CrossCutting
 */
struct FCC_94_Reflection_14_Payload { int32 A = 94; float64 B = 94.25; }
bool Run_CC_94_Reflection_14_Struct()
{
	FCC_94_Reflection_14_Payload P;
	return P.A == 94 && Math::IsNearlyEqual(P.B, 94.25);
}
/** @end */
