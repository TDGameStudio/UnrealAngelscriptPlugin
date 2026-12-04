/**
 * @version v1
 * @summary Core language coverage for Syntax ForwardDeclaredMutualClasses (fwd).
 * @topic Language
 * @topic Syntax
 *
 * nominal // Nominal ForwardDeclaredMutualClasses execution path.
 * boundary // Boundary reference parameter path for ForwardDeclaredMutualClasses.
 * hierarchy // Class hierarchy interaction for ForwardDeclaredMutualClasses.
 * loop-accum // Control-flow loop accumulation for ForwardDeclaredMutualClasses.
 */
/**
 * @begin nominal
 * @summary Nominal ForwardDeclaredMutualClasses execution path.
 * @topic Language
 */
struct FT1_Syntax_ForwardDeclaredMutualClasses_112_Data
{
	int32 Base = 112;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Syntax_ForwardDeclaredMutualClasses_112_Nominal()
{
	FT1_Syntax_ForwardDeclaredMutualClasses_112_Data D;
	int32 Sum = D.Accum(224);
	return Sum == 336 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for ForwardDeclaredMutualClasses.
 * @topic Language
 */
int32 Helper_T1_Syntax_ForwardDeclaredMutualClasses_112_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 112;
	return Result - Input;
}
bool Run_T1_Syntax_ForwardDeclaredMutualClasses_112_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Syntax_ForwardDeclaredMutualClasses_112_Boundary(117, OutVal);
	return OutVal == 346 && Diff == 229;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for ForwardDeclaredMutualClasses.
 * @topic Language
 */
class CT1_Syntax_ForwardDeclaredMutualClasses_112_Base
{
	int32 Tag = 112;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Syntax_ForwardDeclaredMutualClasses_112_Derived : CT1_Syntax_ForwardDeclaredMutualClasses_112_Base
{
	int32 Eval(int32 X) const override { return CT1_Syntax_ForwardDeclaredMutualClasses_112_Base::Eval(X) * 2; }
}
bool Run_T1_Syntax_ForwardDeclaredMutualClasses_112_Hierarchy()
{
	CT1_Syntax_ForwardDeclaredMutualClasses_112_Base@ Obj = CT1_Syntax_ForwardDeclaredMutualClasses_112_Derived();
	return Obj.Eval(4) == 232;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for ForwardDeclaredMutualClasses.
 * @topic Language
 */
int32 Run_T1_Syntax_ForwardDeclaredMutualClasses_112_LoopAccum()
{
	int32 Acc = 112;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 119 ? Acc : -1;
}
/** @end */
