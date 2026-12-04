/**
 * @version v1
 * @summary Cross-cutting GcXUnwindXJIT orthogonal plane fixture 02.
 * @topic CrossCutting
 * @topic GcXUnwindXJIT
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for GcXUnwindXJIT_02.
 * @topic CrossCutting
 */
class UCC_147_GcXUnwindX_02_Node : UObject
{
	UPROPERTY()
	int32 Factor = 147;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_147_GcXUnwindX_02_V1() { return UCC_147_GcXUnwindX_02_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin parity-loop
 * @summary Parity loop check for GcXUnwindXJIT_02.
 * @topic CrossCutting
 */
int32 Run_CC_147_GcXUnwindX_02_Parity(int32 Input)
{
	int32 Acc = 147;
	for (int32 K = 0; K < 4; ++K)
	{
		Acc += (Input + K);
	}
	return Acc;
}
/** @end */
/**
 * @begin struct-payload
 * @summary Struct payload check for GcXUnwindXJIT_02.
 * @topic CrossCutting
 */
struct FCC_147_GcXUnwindX_02_Payload { int32 A = 147; float64 B = 147.25; }
bool Run_CC_147_GcXUnwindX_02_Struct()
{
	FCC_147_GcXUnwindX_02_Payload P;
	return P.A == 147 && Math::IsNearlyEqual(P.B, 147.25);
}
/** @end */
