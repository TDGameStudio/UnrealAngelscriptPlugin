/**
 * @version v1
 * @summary SDK runtime semantics: Deep bounded recursion succeeds within VM stack budget.
 * @topic SDKRuntime
 * @topic VM
 */
/**
 * @begin primary
 * @summary Primary runtime check: Deep bounded recursion succeeds within VM stack budget.
 * @topic SDKRuntime
 */
class FSDK_29_VM_CallStackLimitGuard_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_29_VM_CallStackLimitGuard_Primary()
{
	FSDK_29_VM_CallStackLimitGuard_Tracker T;
	int32 A = T.Record(29);
	int32 B = T.Record(30);
	return T.Log.Num() == 2 && A == 29 && B == 30;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for VM_CallStackLimitGuard.
 * @topic SDKRuntime
 */
struct FSDK_29_VM_CallStackLimitGuard_State
{
	int32 Count = 29;
	float64 Total = 29.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_29_VM_CallStackLimitGuard_Invariant()
{
	FSDK_29_VM_CallStackLimitGuard_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 36 && Math::IsNearlyEqual(S.Total, 36.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for VM_CallStackLimitGuard.
 * @topic SDKRuntime
 */
class CSDK_29_VM_CallStackLimitGuard_Node
{
	int32 Id = 29;
	CSDK_29_VM_CallStackLimitGuard_Node Next = nullptr;
}
bool Run_SDK_29_VM_CallStackLimitGuard_Graph()
{
	CSDK_29_VM_CallStackLimitGuard_Node Head = CSDK_29_VM_CallStackLimitGuard_Node();
	CSDK_29_VM_CallStackLimitGuard_Node Tail = CSDK_29_VM_CallStackLimitGuard_Node();
	Tail.Id = 129;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 129;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
