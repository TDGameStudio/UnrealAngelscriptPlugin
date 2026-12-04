/**
 * @version v1
 * @summary SDK runtime semantics: Member initialization order matches declaration order.
 * @topic SDKRuntime
 * @topic Lifecycle
 */
/**
 * @begin primary
 * @summary Primary runtime check: Member initialization order matches declaration order.
 * @topic SDKRuntime
 */
class FSDK_12_Lifecycle_AggregateListInitOrder_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_12_Lifecycle_AggregateListInitOrder_Primary()
{
	FSDK_12_Lifecycle_AggregateListInitOrder_Tracker T;
	int32 A = T.Record(12);
	int32 B = T.Record(13);
	return T.Log.Num() == 2 && A == 12 && B == 13;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for Lifecycle_AggregateListInitOrder.
 * @topic SDKRuntime
 */
struct FSDK_12_Lifecycle_AggregateListInitOrder_State
{
	int32 Count = 12;
	float64 Total = 12.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_12_Lifecycle_AggregateListInitOrder_Invariant()
{
	FSDK_12_Lifecycle_AggregateListInitOrder_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 19 && Math::IsNearlyEqual(S.Total, 19.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for Lifecycle_AggregateListInitOrder.
 * @topic SDKRuntime
 */
class CSDK_12_Lifecycle_AggregateListInitOrder_Node
{
	int32 Id = 12;
	CSDK_12_Lifecycle_AggregateListInitOrder_Node Next = nullptr;
}
bool Run_SDK_12_Lifecycle_AggregateListInitOrder_Graph()
{
	CSDK_12_Lifecycle_AggregateListInitOrder_Node Head = CSDK_12_Lifecycle_AggregateListInitOrder_Node();
	CSDK_12_Lifecycle_AggregateListInitOrder_Node Tail = CSDK_12_Lifecycle_AggregateListInitOrder_Node();
	Tail.Id = 112;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 112;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
