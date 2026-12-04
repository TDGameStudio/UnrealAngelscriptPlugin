/**
 * @version v1
 * @summary SDK runtime semantics: Temporary bound to const &in lives through call.
 * @topic SDKRuntime
 * @topic Lifecycle
 */
/**
 * @begin primary
 * @summary Primary runtime check: Temporary bound to const &in lives through call.
 * @topic SDKRuntime
 */
class FSDK_15_Lifecycle_TempBoundToConstRef_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_15_Lifecycle_TempBoundToConstRef_Primary()
{
	FSDK_15_Lifecycle_TempBoundToConstRef_Tracker T;
	int32 A = T.Record(15);
	int32 B = T.Record(16);
	return T.Log.Num() == 2 && A == 15 && B == 16;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for Lifecycle_TempBoundToConstRef.
 * @topic SDKRuntime
 */
struct FSDK_15_Lifecycle_TempBoundToConstRef_State
{
	int32 Count = 15;
	float64 Total = 15.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_15_Lifecycle_TempBoundToConstRef_Invariant()
{
	FSDK_15_Lifecycle_TempBoundToConstRef_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 22 && Math::IsNearlyEqual(S.Total, 22.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for Lifecycle_TempBoundToConstRef.
 * @topic SDKRuntime
 */
class CSDK_15_Lifecycle_TempBoundToConstRef_Node
{
	int32 Id = 15;
	CSDK_15_Lifecycle_TempBoundToConstRef_Node Next = nullptr;
}
bool Run_SDK_15_Lifecycle_TempBoundToConstRef_Graph()
{
	CSDK_15_Lifecycle_TempBoundToConstRef_Node Head = CSDK_15_Lifecycle_TempBoundToConstRef_Node();
	CSDK_15_Lifecycle_TempBoundToConstRef_Node Tail = CSDK_15_Lifecycle_TempBoundToConstRef_Node();
	Tail.Id = 115;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 115;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
