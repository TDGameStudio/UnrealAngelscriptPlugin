/**
 * @version v1
 * @summary Core language coverage for Execution ValueStructPassByValueCopy (copy).
 * @topic Language
 * @topic Execution
 *
 * nominal // Nominal ValueStructPassByValueCopy execution path.
 * boundary // Boundary reference parameter path for ValueStructPassByValueCopy.
 * hierarchy // Class hierarchy interaction for ValueStructPassByValueCopy.
 * loop-accum // Control-flow loop accumulation for ValueStructPassByValueCopy.
 */
/**
 * @begin nominal
 * @summary Nominal ValueStructPassByValueCopy execution path.
 * @topic Language
 */
struct FT1_Execution_ValueStructPassByValueCopy_121_Data
{
	int32 Base = 121;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Execution_ValueStructPassByValueCopy_121_Nominal()
{
	FT1_Execution_ValueStructPassByValueCopy_121_Data D;
	int32 Sum = D.Accum(242);
	return Sum == 363 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for ValueStructPassByValueCopy.
 * @topic Language
 */
int32 Helper_T1_Execution_ValueStructPassByValueCopy_121_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 121;
	return Result - Input;
}
bool Run_T1_Execution_ValueStructPassByValueCopy_121_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Execution_ValueStructPassByValueCopy_121_Boundary(126, OutVal);
	return OutVal == 373 && Diff == 247;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for ValueStructPassByValueCopy.
 * @topic Language
 */
class CT1_Execution_ValueStructPassByValueCopy_121_Base
{
	int32 Tag = 121;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Execution_ValueStructPassByValueCopy_121_Derived : CT1_Execution_ValueStructPassByValueCopy_121_Base
{
	int32 Eval(int32 X) const override { return CT1_Execution_ValueStructPassByValueCopy_121_Base::Eval(X) * 2; }
}
bool Run_T1_Execution_ValueStructPassByValueCopy_121_Hierarchy()
{
	CT1_Execution_ValueStructPassByValueCopy_121_Base@ Obj = CT1_Execution_ValueStructPassByValueCopy_121_Derived();
	return Obj.Eval(4) == 250;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for ValueStructPassByValueCopy.
 * @topic Language
 */
int32 Run_T1_Execution_ValueStructPassByValueCopy_121_LoopAccum()
{
	int32 Acc = 121;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 128 ? Acc : -1;
}
/** @end */
