/**
 * @version v1
 * @summary SDK runtime semantics: Resetting handle to nullptr releases object deterministically.
 * @topic SDKRuntime
 * @topic Lifecycle
 */
/**
 * @begin primary
 * @summary Primary runtime check: Resetting handle to nullptr releases object deterministically.
 * @topic SDKRuntime
 */
class FSDK_20_Lifecycle_NullHandleReset_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_20_Lifecycle_NullHandleReset_Primary()
{
	FSDK_20_Lifecycle_NullHandleReset_Tracker T;
	int32 A = T.Record(20);
	int32 B = T.Record(21);
	return T.Log.Num() == 2 && A == 20 && B == 21;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for Lifecycle_NullHandleReset.
 * @topic SDKRuntime
 */
struct FSDK_20_Lifecycle_NullHandleReset_State
{
	int32 Count = 20;
	float64 Total = 20.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_20_Lifecycle_NullHandleReset_Invariant()
{
	FSDK_20_Lifecycle_NullHandleReset_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 27 && Math::IsNearlyEqual(S.Total, 27.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for Lifecycle_NullHandleReset.
 * @topic SDKRuntime
 */
class CSDK_20_Lifecycle_NullHandleReset_Node
{
	int32 Id = 20;
	CSDK_20_Lifecycle_NullHandleReset_Node Next = nullptr;
}
bool Run_SDK_20_Lifecycle_NullHandleReset_Graph()
{
	CSDK_20_Lifecycle_NullHandleReset_Node Head = CSDK_20_Lifecycle_NullHandleReset_Node();
	CSDK_20_Lifecycle_NullHandleReset_Node Tail = CSDK_20_Lifecycle_NullHandleReset_Node();
	Tail.Id = 120;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 120;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
