/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 24.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_24.
 * @topic CrossCutting
 */
class UCC_104_Reflection_24_Node : UObject
{
	UPROPERTY()
	int32 Factor = 104;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_104_Reflection_24_V1() { return UCC_104_Reflection_24_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_24.
 * @topic CrossCutting
 */
int32 Run_CC_104_Reflection_24_Parity(int32 Input)
{
	int32 Acc = 104;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_24.
 * @topic CrossCutting
 */
struct FCC_104_Reflection_24_Payload { int32 A = 104; float64 B = 104.25; }
bool Run_CC_104_Reflection_24_Struct()
{
	FCC_104_Reflection_24_Payload P;
	return P.A == 104 && Math::IsNearlyEqual(P.B, 104.25);
}
/** @end */
