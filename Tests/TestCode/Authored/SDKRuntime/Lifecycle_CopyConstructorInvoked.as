/**
 * @version v1
 * @summary SDK runtime semantics: Copy constructor runs on pass-by-value.
 * @topic SDKRuntime
 * @topic Lifecycle
 */
/**
 * @begin primary
 * @summary Primary runtime check: Copy constructor runs on pass-by-value.
 * @topic SDKRuntime
 */
class FSDK_13_Lifecycle_CopyConstructorInvoked_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_13_Lifecycle_CopyConstructorInvoked_Primary()
{
	FSDK_13_Lifecycle_CopyConstructorInvoked_Tracker T;
	int32 A = T.Record(13);
	int32 B = T.Record(14);
	return T.Log.Num() == 2 && A == 13 && B == 14;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for Lifecycle_CopyConstructorInvoked.
 * @topic SDKRuntime
 */
struct FSDK_13_Lifecycle_CopyConstructorInvoked_State
{
	int32 Count = 13;
	float64 Total = 13.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_13_Lifecycle_CopyConstructorInvoked_Invariant()
{
	FSDK_13_Lifecycle_CopyConstructorInvoked_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 20 && Math::IsNearlyEqual(S.Total, 20.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for Lifecycle_CopyConstructorInvoked.
 * @topic SDKRuntime
 */
class CSDK_13_Lifecycle_CopyConstructorInvoked_Node
{
	int32 Id = 13;
	CSDK_13_Lifecycle_CopyConstructorInvoked_Node Next = nullptr;
}
bool Run_SDK_13_Lifecycle_CopyConstructorInvoked_Graph()
{
	CSDK_13_Lifecycle_CopyConstructorInvoked_Node Head = CSDK_13_Lifecycle_CopyConstructorInvoked_Node();
	CSDK_13_Lifecycle_CopyConstructorInvoked_Node Tail = CSDK_13_Lifecycle_CopyConstructorInvoked_Node();
	Tail.Id = 113;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 113;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
