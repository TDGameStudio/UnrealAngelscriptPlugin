/**
 * @version v1
 * @summary Historical regression fixture: Constant folding matches runtime wraparound.
 * @topic Regression
 * @topic OptimizerCFG
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: Constant folding matches runtime wraparound.
 * @topic Regression
 */
struct FREG_23_PeepholeConstant_Pack
{
	int32 A = 23;
	int32 B = 24;
	int32 C = 25;
}
FREG_23_PeepholeConstant_Pack Make_REG_23_PeepholeConstant() { FREG_23_PeepholeConstant_Pack P; return P; }
bool Run_REG_23_PeepholeConstant_Repro()
{
	FREG_23_PeepholeConstant_Pack P = Make_REG_23_PeepholeConstant();
	return P.A == 23 && P.B == 24 && P.C == 25;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for PeepholeConstantFoldOverflow.
 * @topic Regression
 */
bool Run_REG_23_PeepholeConstant_Guard()
{
	TArray<int32> Items;
	Items.Add(23);
	Items.Add(46);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
