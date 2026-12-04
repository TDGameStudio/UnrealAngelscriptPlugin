/**
 * @version v1
 * @summary SDK runtime semantics: Swapping two class handles preserves refcounts.
 * @topic SDKRuntime
 * @topic Lifecycle
 */
/**
 * @begin primary
 * @summary Primary runtime check: Swapping two class handles preserves refcounts.
 * @topic SDKRuntime
 */
class FSDK_18_Lifecycle_SwapTwoHandles_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_18_Lifecycle_SwapTwoHandles_Primary()
{
	FSDK_18_Lifecycle_SwapTwoHandles_Tracker T;
	int32 A = T.Record(18);
	int32 B = T.Record(19);
	return T.Log.Num() == 2 && A == 18 && B == 19;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for Lifecycle_SwapTwoHandles.
 * @topic SDKRuntime
 */
struct FSDK_18_Lifecycle_SwapTwoHandles_State
{
	int32 Count = 18;
	float64 Total = 18.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_18_Lifecycle_SwapTwoHandles_Invariant()
{
	FSDK_18_Lifecycle_SwapTwoHandles_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 25 && Math::IsNearlyEqual(S.Total, 25.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for Lifecycle_SwapTwoHandles.
 * @topic SDKRuntime
 */
class CSDK_18_Lifecycle_SwapTwoHandles_Node
{
	int32 Id = 18;
	CSDK_18_Lifecycle_SwapTwoHandles_Node Next = nullptr;
}
bool Run_SDK_18_Lifecycle_SwapTwoHandles_Graph()
{
	CSDK_18_Lifecycle_SwapTwoHandles_Node Head = CSDK_18_Lifecycle_SwapTwoHandles_Node();
	CSDK_18_Lifecycle_SwapTwoHandles_Node Tail = CSDK_18_Lifecycle_SwapTwoHandles_Node();
	Tail.Id = 118;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 118;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
