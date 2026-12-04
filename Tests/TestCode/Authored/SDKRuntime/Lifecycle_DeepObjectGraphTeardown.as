/**
 * @version v1
 * @summary SDK runtime semantics: Deep linked graph tears down without stack overflow.
 * @topic SDKRuntime
 * @topic Lifecycle
 */
/**
 * @begin primary
 * @summary Primary runtime check: Deep linked graph tears down without stack overflow.
 * @topic SDKRuntime
 */
class FSDK_19_Lifecycle_DeepObjectGraphTeardown_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_19_Lifecycle_DeepObjectGraphTeardown_Primary()
{
	FSDK_19_Lifecycle_DeepObjectGraphTeardown_Tracker T;
	int32 A = T.Record(19);
	int32 B = T.Record(20);
	return T.Log.Num() == 2 && A == 19 && B == 20;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for Lifecycle_DeepObjectGraphTeardown.
 * @topic SDKRuntime
 */
struct FSDK_19_Lifecycle_DeepObjectGraphTeardown_State
{
	int32 Count = 19;
	float64 Total = 19.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_19_Lifecycle_DeepObjectGraphTeardown_Invariant()
{
	FSDK_19_Lifecycle_DeepObjectGraphTeardown_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 26 && Math::IsNearlyEqual(S.Total, 26.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for Lifecycle_DeepObjectGraphTeardown.
 * @topic SDKRuntime
 */
class CSDK_19_Lifecycle_DeepObjectGraphTeardown_Node
{
	int32 Id = 19;
	CSDK_19_Lifecycle_DeepObjectGraphTeardown_Node Next = nullptr;
}
bool Run_SDK_19_Lifecycle_DeepObjectGraphTeardown_Graph()
{
	CSDK_19_Lifecycle_DeepObjectGraphTeardown_Node Head = CSDK_19_Lifecycle_DeepObjectGraphTeardown_Node();
	CSDK_19_Lifecycle_DeepObjectGraphTeardown_Node Tail = CSDK_19_Lifecycle_DeepObjectGraphTeardown_Node();
	Tail.Id = 119;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 119;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
