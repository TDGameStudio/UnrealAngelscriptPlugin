/**
 * @version v1
 * @summary Cross-cutting GcXUnwindXJIT orthogonal plane fixture 05.
 * @topic CrossCutting
 * @topic GcXUnwindXJIT
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for GcXUnwindXJIT_05.
 * @topic CrossCutting
 */
class UCC_150_GcXUnwindX_05_Node : UObject
{
	UPROPERTY()
	int32 Factor = 150;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_150_GcXUnwindX_05_V1() { return UCC_150_GcXUnwindX_05_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for GcXUnwindXJIT_05.
 * @topic CrossCutting
 */
int32 Run_CC_150_GcXUnwindX_05_Parity(int32 Input)
{
	int32 Acc = 150;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for GcXUnwindXJIT_05.
 * @topic CrossCutting
 */
struct FCC_150_GcXUnwindX_05_Payload { int32 A = 150; float64 B = 150.25; }
bool Run_CC_150_GcXUnwindX_05_Struct()
{
	FCC_150_GcXUnwindX_05_Payload P;
	return P.A == 150 && Math::IsNearlyEqual(P.B, 150.25);
}
/** @end */
