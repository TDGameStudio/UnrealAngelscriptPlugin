/**
 * @version v1
 * @summary Cross-cutting GcXUnwindXJIT orthogonal plane fixture 01.
 * @topic CrossCutting
 * @topic GcXUnwindXJIT
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for GcXUnwindXJIT_01.
 * @topic CrossCutting
 */
class UCC_146_GcXUnwindX_01_Node : UObject
{
	UPROPERTY()
	int32 Factor = 146;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_146_GcXUnwindX_01_V1() { return UCC_146_GcXUnwindX_01_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for GcXUnwindXJIT_01.
 * @topic CrossCutting
 */
int32 Run_CC_146_GcXUnwindX_01_Parity(int32 Input)
{
	int32 Acc = 146;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for GcXUnwindXJIT_01.
 * @topic CrossCutting
 */
struct FCC_146_GcXUnwindX_01_Payload { int32 A = 146; float64 B = 146.25; }
bool Run_CC_146_GcXUnwindX_01_Struct()
{
	FCC_146_GcXUnwindX_01_Payload P;
	return P.A == 146 && Math::IsNearlyEqual(P.B, 146.25);
}
/** @end */
