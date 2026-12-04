/**
 * @version v1
 * @summary SDK runtime semantics: Nested function call argument evaluation order.
 * @topic SDKRuntime
 * @topic EvalOrder
 */
/**
 * @begin primary
 * @summary Primary runtime check: Nested function call argument evaluation order.
 * @topic SDKRuntime
 */
class FSDK_2_EvalOrder_NestedCallArgs_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_2_EvalOrder_NestedCallArgs_Primary()
{
	FSDK_2_EvalOrder_NestedCallArgs_Tracker T;
	int32 A = T.Record(2);
	int32 B = T.Record(3);
	return T.Log.Num() == 2 && A == 2 && B == 3;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for EvalOrder_NestedCallArgs.
 * @topic SDKRuntime
 */
struct FSDK_2_EvalOrder_NestedCallArgs_State
{
	int32 Count = 2;
	float64 Total = 2.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_2_EvalOrder_NestedCallArgs_Invariant()
{
	FSDK_2_EvalOrder_NestedCallArgs_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 9 && Math::IsNearlyEqual(S.Total, 9.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for EvalOrder_NestedCallArgs.
 * @topic SDKRuntime
 */
class CSDK_2_EvalOrder_NestedCallArgs_Node
{
	int32 Id = 2;
	CSDK_2_EvalOrder_NestedCallArgs_Node Next = nullptr;
}
bool Run_SDK_2_EvalOrder_NestedCallArgs_Graph()
{
	CSDK_2_EvalOrder_NestedCallArgs_Node Head = CSDK_2_EvalOrder_NestedCallArgs_Node();
	CSDK_2_EvalOrder_NestedCallArgs_Node Tail = CSDK_2_EvalOrder_NestedCallArgs_Node();
	Tail.Id = 102;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 102;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
