/**
 * @version v1
 * @summary Core language coverage for Execution SignedUnsignedConversions (sign).
 * @topic Language
 * @topic Execution
 *
 * nominal // Nominal SignedUnsignedConversions execution path.
 * boundary // Boundary reference parameter path for SignedUnsignedConversions.
 * hierarchy // Class hierarchy interaction for SignedUnsignedConversions.
 * loop-accum // Control-flow loop accumulation for SignedUnsignedConversions.
 */
/**
 * @begin nominal
 * @summary Nominal SignedUnsignedConversions execution path.
 * @topic Language
 */
struct FT1_Execution_SignedUnsignedConversions_117_Data
{
	int32 Base = 117;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Execution_SignedUnsignedConversions_117_Nominal()
{
	FT1_Execution_SignedUnsignedConversions_117_Data D;
	int32 Sum = D.Accum(234);
	return Sum == 351 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for SignedUnsignedConversions.
 * @topic Language
 */
int32 Helper_T1_Execution_SignedUnsignedConversions_117_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 117;
	return Result - Input;
}
bool Run_T1_Execution_SignedUnsignedConversions_117_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Execution_SignedUnsignedConversions_117_Boundary(122, OutVal);
	return OutVal == 361 && Diff == 239;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for SignedUnsignedConversions.
 * @topic Language
 */
class CT1_Execution_SignedUnsignedConversions_117_Base
{
	int32 Tag = 117;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Execution_SignedUnsignedConversions_117_Derived : CT1_Execution_SignedUnsignedConversions_117_Base
{
	int32 Eval(int32 X) const override { return CT1_Execution_SignedUnsignedConversions_117_Base::Eval(X) * 2; }
}
bool Run_T1_Execution_SignedUnsignedConversions_117_Hierarchy()
{
	CT1_Execution_SignedUnsignedConversions_117_Base@ Obj = CT1_Execution_SignedUnsignedConversions_117_Derived();
	return Obj.Eval(4) == 242;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for SignedUnsignedConversions.
 * @topic Language
 */
int32 Run_T1_Execution_SignedUnsignedConversions_117_LoopAccum()
{
	int32 Acc = 117;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 124 ? Acc : -1;
}
/** @end */
