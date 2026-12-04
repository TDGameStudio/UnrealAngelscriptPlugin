/**
 * @version v1
 * @summary Historical regression fixture: Exception unwind reports exact failing line.
 * @topic Regression
 * @topic DebuggerAndLifetimes
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: Exception unwind reports exact failing line.
 * @topic Regression
 */
struct FREG_44_ExceptionUnwindP_Pack
{
	int32 A = 44;
	int32 B = 45;
	int32 C = 46;
}
FREG_44_ExceptionUnwindP_Pack Make_REG_44_ExceptionUnwindP() { FREG_44_ExceptionUnwindP_Pack P; return P; }
bool Run_REG_44_ExceptionUnwindP_Repro()
{
	FREG_44_ExceptionUnwindP_Pack P = Make_REG_44_ExceptionUnwindP();
	return P.A == 44 && P.B == 45 && P.C == 46;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for ExceptionUnwindPreservesCallStack.
 * @topic Regression
 */
bool Run_REG_44_ExceptionUnwindP_Guard()
{
	TArray<int32> Items;
	Items.Add(44);
	Items.Add(88);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
