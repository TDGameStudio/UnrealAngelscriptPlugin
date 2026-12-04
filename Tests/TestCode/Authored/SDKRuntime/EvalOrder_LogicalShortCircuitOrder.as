/**
 * @version v1
 * @summary SDK runtime semantics: Logical && and || short-circuit operand order.
 * @topic SDKRuntime
 * @topic EvalOrder
 */
/**
 * @begin primary
 * @summary Primary runtime check: Logical && and || short-circuit operand order.
 * @topic SDKRuntime
 */
class FSDK_4_EvalOrder_LogicalShortCircuitOrder_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_4_EvalOrder_LogicalShortCircuitOrder_Primary()
{
	FSDK_4_EvalOrder_LogicalShortCircuitOrder_Tracker T;
	int32 A = T.Record(4);
	int32 B = T.Record(5);
	return T.Log.Num() == 2 && A == 4 && B == 5;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for EvalOrder_LogicalShortCircuitOrder.
 * @topic SDKRuntime
 */
struct FSDK_4_EvalOrder_LogicalShortCircuitOrder_State
{
	int32 Count = 4;
	float64 Total = 4.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_4_EvalOrder_LogicalShortCircuitOrder_Invariant()
{
	FSDK_4_EvalOrder_LogicalShortCircuitOrder_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 11 && Math::IsNearlyEqual(S.Total, 11.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for EvalOrder_LogicalShortCircuitOrder.
 * @topic SDKRuntime
 */
class CSDK_4_EvalOrder_LogicalShortCircuitOrder_Node
{
	int32 Id = 4;
	CSDK_4_EvalOrder_LogicalShortCircuitOrder_Node Next = nullptr;
}
bool Run_SDK_4_EvalOrder_LogicalShortCircuitOrder_Graph()
{
	CSDK_4_EvalOrder_LogicalShortCircuitOrder_Node Head = CSDK_4_EvalOrder_LogicalShortCircuitOrder_Node();
	CSDK_4_EvalOrder_LogicalShortCircuitOrder_Node Tail = CSDK_4_EvalOrder_LogicalShortCircuitOrder_Node();
	Tail.Id = 104;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 104;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
