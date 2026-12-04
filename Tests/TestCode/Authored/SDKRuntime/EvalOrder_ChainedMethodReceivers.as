/**
 * @version v1
 * @summary SDK runtime semantics: Chained receiver evaluation sequence.
 * @topic SDKRuntime
 * @topic EvalOrder
 */
/**
 * @begin primary
 * @summary Primary runtime check: Chained receiver evaluation sequence.
 * @topic SDKRuntime
 */
class FSDK_9_EvalOrder_ChainedMethodReceivers_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_9_EvalOrder_ChainedMethodReceivers_Primary()
{
	FSDK_9_EvalOrder_ChainedMethodReceivers_Tracker T;
	int32 A = T.Record(9);
	int32 B = T.Record(10);
	return T.Log.Num() == 2 && A == 9 && B == 10;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for EvalOrder_ChainedMethodReceivers.
 * @topic SDKRuntime
 */
struct FSDK_9_EvalOrder_ChainedMethodReceivers_State
{
	int32 Count = 9;
	float64 Total = 9.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_9_EvalOrder_ChainedMethodReceivers_Invariant()
{
	FSDK_9_EvalOrder_ChainedMethodReceivers_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 16 && Math::IsNearlyEqual(S.Total, 16.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for EvalOrder_ChainedMethodReceivers.
 * @topic SDKRuntime
 */
class CSDK_9_EvalOrder_ChainedMethodReceivers_Node
{
	int32 Id = 9;
	CSDK_9_EvalOrder_ChainedMethodReceivers_Node Next = nullptr;
}
bool Run_SDK_9_EvalOrder_ChainedMethodReceivers_Graph()
{
	CSDK_9_EvalOrder_ChainedMethodReceivers_Node Head = CSDK_9_EvalOrder_ChainedMethodReceivers_Node();
	CSDK_9_EvalOrder_ChainedMethodReceivers_Node Tail = CSDK_9_EvalOrder_ChainedMethodReceivers_Node();
	Tail.Id = 109;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 109;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
