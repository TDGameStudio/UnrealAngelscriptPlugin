/**
 * @version v1
 * @summary Cross-cutting ReflectionXJITXGC orthogonal plane fixture 17.
 * @topic CrossCutting
 * @topic ReflectionXJITXGC
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReflectionXJITXGC_17.
 * @topic CrossCutting
 */
class UCC_97_Reflection_17_Node : UObject
{
	UPROPERTY()
	int32 Factor = 97;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_97_Reflection_17_V1() { return UCC_97_Reflection_17_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for ReflectionXJITXGC_17.
 * @topic CrossCutting
 */
int32 Run_CC_97_Reflection_17_Parity(int32 Input)
{
	int32 Acc = 97;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for ReflectionXJITXGC_17.
 * @topic CrossCutting
 */
struct FCC_97_Reflection_17_Payload { int32 A = 97; float64 B = 97.25; }
bool Run_CC_97_Reflection_17_Struct()
{
	FCC_97_Reflection_17_Payload P;
	return P.A == 97 && Math::IsNearlyEqual(P.B, 97.25);
}
/** @end */
