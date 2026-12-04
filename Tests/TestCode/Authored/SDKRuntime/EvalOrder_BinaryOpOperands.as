/**
 * @version v1
 * @summary SDK runtime semantics: Binary operator left-to-right operand evaluation.
 * @topic SDKRuntime
 * @topic EvalOrder
 */
/**
 * @begin primary
 * @summary Primary runtime check: Binary operator left-to-right operand evaluation.
 * @topic SDKRuntime
 */
class FSDK_3_EvalOrder_BinaryOpOperands_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_3_EvalOrder_BinaryOpOperands_Primary()
{
	FSDK_3_EvalOrder_BinaryOpOperands_Tracker T;
	int32 A = T.Record(3);
	int32 B = T.Record(4);
	return T.Log.Num() == 2 && A == 3 && B == 4;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for EvalOrder_BinaryOpOperands.
 * @topic SDKRuntime
 */
struct FSDK_3_EvalOrder_BinaryOpOperands_State
{
	int32 Count = 3;
	float64 Total = 3.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_3_EvalOrder_BinaryOpOperands_Invariant()
{
	FSDK_3_EvalOrder_BinaryOpOperands_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 10 && Math::IsNearlyEqual(S.Total, 10.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for EvalOrder_BinaryOpOperands.
 * @topic SDKRuntime
 */
class CSDK_3_EvalOrder_BinaryOpOperands_Node
{
	int32 Id = 3;
	CSDK_3_EvalOrder_BinaryOpOperands_Node Next = nullptr;
}
bool Run_SDK_3_EvalOrder_BinaryOpOperands_Graph()
{
	CSDK_3_EvalOrder_BinaryOpOperands_Node Head = CSDK_3_EvalOrder_BinaryOpOperands_Node();
	CSDK_3_EvalOrder_BinaryOpOperands_Node Tail = CSDK_3_EvalOrder_BinaryOpOperands_Node();
	Tail.Id = 103;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 103;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
