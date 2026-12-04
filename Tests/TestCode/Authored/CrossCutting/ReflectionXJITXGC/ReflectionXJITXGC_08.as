/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 08.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_08.
 * @topic CrossCutting
 */
class UCC_88_Reflection_08_Node : UObject
{
	UPROPERTY()
	int32 Factor = 88;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_88_Reflection_08_V1() { return UCC_88_Reflection_08_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_08.
 * @topic CrossCutting
 */
int32 Run_CC_88_Reflection_08_Parity(int32 Input)
{
	int32 Acc = 88;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_08.
 * @topic CrossCutting
 */
struct FCC_88_Reflection_08_Payload { int32 A = 88; float64 B = 88.25; }
bool Run_CC_88_Reflection_08_Struct()
{
	FCC_88_Reflection_08_Payload P;
	return P.A == 88 && Math::IsNearlyEqual(P.B, 88.25);
}
/** @end */
