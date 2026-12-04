/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 19.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_19.
 * @topic CrossCutting
 */
class UCC_99_Reflection_19_Node : UObject
{
	UPROPERTY()
	int32 Factor = 99;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_99_Reflection_19_V1() { return UCC_99_Reflection_19_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_19.
 * @topic CrossCutting
 */
int32 Run_CC_99_Reflection_19_Parity(int32 Input)
{
	int32 Acc = 99;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_19.
 * @topic CrossCutting
 */
struct FCC_99_Reflection_19_Payload { int32 A = 99; float64 B = 99.25; }
bool Run_CC_99_Reflection_19_Struct()
{
	FCC_99_Reflection_19_Payload P;
	return P.A == 99 && Math::IsNearlyEqual(P.B, 99.25);
}
/** @end */
