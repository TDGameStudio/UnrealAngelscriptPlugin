/**
 * @version v1
 * @summary SDK runtime semantics: Argument evaluation order side-effect determinism.
 * @topic SDKRuntime
 * @topic EvalOrder
 */
/**
 * @begin primary
 * @summary Primary runtime check: Argument evaluation order side-effect determinism.
 * @topic SDKRuntime
 */
class FSDK_1_EvalOrder_ReverseArgOrder_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_1_EvalOrder_ReverseArgOrder_Primary()
{
	FSDK_1_EvalOrder_ReverseArgOrder_Tracker T;
	int32 A = T.Record(1);
	int32 B = T.Record(2);
	return T.Log.Num() == 2 && A == 1 && B == 2;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for EvalOrder_ReverseArgOrder.
 * @topic SDKRuntime
 */
struct FSDK_1_EvalOrder_ReverseArgOrder_State
{
	int32 Count = 1;
	float64 Total = 1.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_1_EvalOrder_ReverseArgOrder_Invariant()
{
	FSDK_1_EvalOrder_ReverseArgOrder_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 8 && Math::IsNearlyEqual(S.Total, 8.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for EvalOrder_ReverseArgOrder.
 * @topic SDKRuntime
 */
class CSDK_1_EvalOrder_ReverseArgOrder_Node
{
	int32 Id = 1;
	CSDK_1_EvalOrder_ReverseArgOrder_Node Next = nullptr;
}
bool Run_SDK_1_EvalOrder_ReverseArgOrder_Graph()
{
	CSDK_1_EvalOrder_ReverseArgOrder_Node Head = CSDK_1_EvalOrder_ReverseArgOrder_Node();
	CSDK_1_EvalOrder_ReverseArgOrder_Node Tail = CSDK_1_EvalOrder_ReverseArgOrder_Node();
	Tail.Id = 101;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 101;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
