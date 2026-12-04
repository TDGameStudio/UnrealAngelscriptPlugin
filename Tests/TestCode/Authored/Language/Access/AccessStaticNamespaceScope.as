/**
 * @version v1
 * @summary Core language coverage for Access AccessStaticNamespaceScope (int32 Scoped = 19;).
 * @topic Language
 * @topic Access
 *
 * nominal // Nominal AccessStaticNamespaceScope execution path.
 * boundary // Boundary reference parameter path for AccessStaticNamespaceScope.
 * hierarchy // Class hierarchy interaction for AccessStaticNamespaceScope.
 * loop-accum // Control-flow loop accumulation for AccessStaticNamespaceScope.
 */
/**
 * @begin nominal
 * @summary Nominal AccessStaticNamespaceScope execution path.
 * @topic Language
 */
struct FT1_Access_AccessStaticNamespaceScope_13_Data
{
	int32 Base = 13;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Access_AccessStaticNamespaceScope_13_Nominal()
{
	FT1_Access_AccessStaticNamespaceScope_13_Data D;
	int32 Sum = D.Accum(26);
	return Sum == 39 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for AccessStaticNamespaceScope.
 * @topic Language
 */
int32 Helper_T1_Access_AccessStaticNamespaceScope_13_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 13;
	return Result - Input;
}
bool Run_T1_Access_AccessStaticNamespaceScope_13_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Access_AccessStaticNamespaceScope_13_Boundary(18, OutVal);
	return OutVal == 49 && Diff == 31;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for AccessStaticNamespaceScope.
 * @topic Language
 */
class CT1_Access_AccessStaticNamespaceScope_13_Base
{
	int32 Tag = 13;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Access_AccessStaticNamespaceScope_13_Derived : CT1_Access_AccessStaticNamespaceScope_13_Base
{
	int32 Eval(int32 X) const override { return CT1_Access_AccessStaticNamespaceScope_13_Base::Eval(X) * 2; }
}
bool Run_T1_Access_AccessStaticNamespaceScope_13_Hierarchy()
{
	CT1_Access_AccessStaticNamespaceScope_13_Base@ Obj = CT1_Access_AccessStaticNamespaceScope_13_Derived();
	return Obj.Eval(4) == 34;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for AccessStaticNamespaceScope.
 * @topic Language
 */
int32 Run_T1_Access_AccessStaticNamespaceScope_13_LoopAccum()
{
	int32 Acc = 13;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 20 ? Acc : -1;
}
/** @end */
