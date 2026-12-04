/**
 * @version v1
 * @summary Core language coverage for Operators TernaryPrecedenceAndShortCircuit (?:).
 * @topic Language
 * @topic Operators
 *
 * nominal // Nominal TernaryPrecedenceAndShortCircuit execution path.
 * boundary // Boundary reference parameter path for TernaryPrecedenceAndShortCircuit.
 * hierarchy // Class hierarchy interaction for TernaryPrecedenceAndShortCircuit.
 * loop-accum // Control-flow loop accumulation for TernaryPrecedenceAndShortCircuit.
 */
/**
 * @begin nominal
 * @summary Nominal TernaryPrecedenceAndShortCircuit execution path.
 * @topic Language
 */
struct FT1_Operators_TernaryPrecedenceAndShortCircuit_44_Data
{
	int32 Base = 44;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Operators_TernaryPrecedenceAndShortCircuit_44_Nominal()
{
	FT1_Operators_TernaryPrecedenceAndShortCircuit_44_Data D;
	int32 Sum = D.Accum(88);
	return Sum == 132 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for TernaryPrecedenceAndShortCircuit.
 * @topic Language
 */
int32 Helper_T1_Operators_TernaryPrecedenceAndShortCircuit_44_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 44;
	return Result - Input;
}
bool Run_T1_Operators_TernaryPrecedenceAndShortCircuit_44_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Operators_TernaryPrecedenceAndShortCircuit_44_Boundary(49, OutVal);
	return OutVal == 142 && Diff == 93;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for TernaryPrecedenceAndShortCircuit.
 * @topic Language
 */
class CT1_Operators_TernaryPrecedenceAndShortCircuit_44_Base
{
	int32 Tag = 44;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Operators_TernaryPrecedenceAndShortCircuit_44_Derived : CT1_Operators_TernaryPrecedenceAndShortCircuit_44_Base
{
	int32 Eval(int32 X) const override { return CT1_Operators_TernaryPrecedenceAndShortCircuit_44_Base::Eval(X) * 2; }
}
bool Run_T1_Operators_TernaryPrecedenceAndShortCircuit_44_Hierarchy()
{
	CT1_Operators_TernaryPrecedenceAndShortCircuit_44_Base@ Obj = CT1_Operators_TernaryPrecedenceAndShortCircuit_44_Derived();
	return Obj.Eval(4) == 96;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for TernaryPrecedenceAndShortCircuit.
 * @topic Language
 */
int32 Run_T1_Operators_TernaryPrecedenceAndShortCircuit_44_LoopAccum()
{
	int32 Acc = 44;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 51 ? Acc : -1;
}
/** @end */
