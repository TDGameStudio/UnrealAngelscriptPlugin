/**
 * @version v1
 * @summary Core language coverage for Access AccessNestedStructFields (int32 Inner = 33;).
 * @topic Language
 * @topic Access
 *
 * nominal // Nominal AccessNestedStructFields execution path.
 * boundary // Boundary reference parameter path for AccessNestedStructFields.
 * hierarchy // Class hierarchy interaction for AccessNestedStructFields.
 * loop-accum // Control-flow loop accumulation for AccessNestedStructFields.
 */
/**
 * @begin nominal
 * @summary Nominal AccessNestedStructFields execution path.
 * @topic Language
 */
struct FT1_Access_AccessNestedStructFields_11_Data
{
	int32 Base = 11;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Access_AccessNestedStructFields_11_Nominal()
{
	FT1_Access_AccessNestedStructFields_11_Data D;
	int32 Sum = D.Accum(22);
	return Sum == 33 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for AccessNestedStructFields.
 * @topic Language
 */
int32 Helper_T1_Access_AccessNestedStructFields_11_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 11;
	return Result - Input;
}
bool Run_T1_Access_AccessNestedStructFields_11_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Access_AccessNestedStructFields_11_Boundary(16, OutVal);
	return OutVal == 43 && Diff == 27;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for AccessNestedStructFields.
 * @topic Language
 */
class CT1_Access_AccessNestedStructFields_11_Base
{
	int32 Tag = 11;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Access_AccessNestedStructFields_11_Derived : CT1_Access_AccessNestedStructFields_11_Base
{
	int32 Eval(int32 X) const override { return CT1_Access_AccessNestedStructFields_11_Base::Eval(X) * 2; }
}
bool Run_T1_Access_AccessNestedStructFields_11_Hierarchy()
{
	CT1_Access_AccessNestedStructFields_11_Base@ Obj = CT1_Access_AccessNestedStructFields_11_Derived();
	return Obj.Eval(4) == 30;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for AccessNestedStructFields.
 * @topic Language
 */
int32 Run_T1_Access_AccessNestedStructFields_11_LoopAccum()
{
	int32 Acc = 11;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 18 ? Acc : -1;
}
/** @end */
