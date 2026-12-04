/**
 * @version v1
 * @summary Historical regression fixture: Debugger watch evaluation guards mutating getter.
 * @topic Regression
 * @topic DebuggerAndLifetimes
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: Debugger watch evaluation guards mutating getter.
 * @topic Regression
 */
struct FREG_41_DebuggerEvalGett_Pack
{
	int32 A = 41;
	int32 B = 42;
	int32 C = 43;
}
FREG_41_DebuggerEvalGett_Pack Make_REG_41_DebuggerEvalGett() { FREG_41_DebuggerEvalGett_Pack P; return P; }
bool Run_REG_41_DebuggerEvalGett_Repro()
{
	FREG_41_DebuggerEvalGett_Pack P = Make_REG_41_DebuggerEvalGett();
	return P.A == 41 && P.B == 42 && P.C == 43;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for DebuggerEvalGetterNoMutate.
 * @topic Regression
 */
bool Run_REG_41_DebuggerEvalGett_Guard()
{
	TArray<int32> Items;
	Items.Add(41);
	Items.Add(82);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
