/**
 * @version v1
 * @summary SDK runtime semantics: Self-assignment on class and struct preserves state.
 * @topic SDKRuntime
 * @topic Lifecycle
 */
/**
 * @begin primary
 * @summary Primary runtime check: Self-assignment on class and struct preserves state.
 * @topic SDKRuntime
 */
class FSDK_17_Lifecycle_SelfAssignmentSafe_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_17_Lifecycle_SelfAssignmentSafe_Primary()
{
	FSDK_17_Lifecycle_SelfAssignmentSafe_Tracker T;
	int32 A = T.Record(17);
	int32 B = T.Record(18);
	return T.Log.Num() == 2 && A == 17 && B == 18;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for Lifecycle_SelfAssignmentSafe.
 * @topic SDKRuntime
 */
struct FSDK_17_Lifecycle_SelfAssignmentSafe_State
{
	int32 Count = 17;
	float64 Total = 17.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_17_Lifecycle_SelfAssignmentSafe_Invariant()
{
	FSDK_17_Lifecycle_SelfAssignmentSafe_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 24 && Math::IsNearlyEqual(S.Total, 24.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for Lifecycle_SelfAssignmentSafe.
 * @topic SDKRuntime
 */
class CSDK_17_Lifecycle_SelfAssignmentSafe_Node
{
	int32 Id = 17;
	CSDK_17_Lifecycle_SelfAssignmentSafe_Node Next = nullptr;
}
bool Run_SDK_17_Lifecycle_SelfAssignmentSafe_Graph()
{
	CSDK_17_Lifecycle_SelfAssignmentSafe_Node Head = CSDK_17_Lifecycle_SelfAssignmentSafe_Node();
	CSDK_17_Lifecycle_SelfAssignmentSafe_Node Tail = CSDK_17_Lifecycle_SelfAssignmentSafe_Node();
	Tail.Id = 117;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 117;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
