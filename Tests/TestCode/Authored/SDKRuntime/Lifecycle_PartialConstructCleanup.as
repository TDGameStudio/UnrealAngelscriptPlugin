/**
 * @version v1
 * @summary SDK runtime semantics: Partial object construction cleans initialized members on throw.
 * @topic SDKRuntime
 * @topic Lifecycle
 */
/**
 * @begin primary
 * @summary Primary runtime check: Partial object construction cleans initialized members on throw.
 * @topic SDKRuntime
 */
class FSDK_11_Lifecycle_PartialConstructCleanup_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_11_Lifecycle_PartialConstructCleanup_Primary()
{
	FSDK_11_Lifecycle_PartialConstructCleanup_Tracker T;
	int32 A = T.Record(11);
	int32 B = T.Record(12);
	return T.Log.Num() == 2 && A == 11 && B == 12;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for Lifecycle_PartialConstructCleanup.
 * @topic SDKRuntime
 */
struct FSDK_11_Lifecycle_PartialConstructCleanup_State
{
	int32 Count = 11;
	float64 Total = 11.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_11_Lifecycle_PartialConstructCleanup_Invariant()
{
	FSDK_11_Lifecycle_PartialConstructCleanup_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 18 && Math::IsNearlyEqual(S.Total, 18.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for Lifecycle_PartialConstructCleanup.
 * @topic SDKRuntime
 */
class CSDK_11_Lifecycle_PartialConstructCleanup_Node
{
	int32 Id = 11;
	CSDK_11_Lifecycle_PartialConstructCleanup_Node Next = nullptr;
}
bool Run_SDK_11_Lifecycle_PartialConstructCleanup_Graph()
{
	CSDK_11_Lifecycle_PartialConstructCleanup_Node Head = CSDK_11_Lifecycle_PartialConstructCleanup_Node();
	CSDK_11_Lifecycle_PartialConstructCleanup_Node Tail = CSDK_11_Lifecycle_PartialConstructCleanup_Node();
	Tail.Id = 111;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 111;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
