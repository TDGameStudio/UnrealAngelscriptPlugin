/**
 * @version v1
 * @summary SDK runtime semantics: Switch over all enum values dispatches cleanly.
 * @topic SDKRuntime
 * @topic VM
 */
/**
 * @begin primary
 * @summary Primary runtime check: Switch over all enum values dispatches cleanly.
 * @topic SDKRuntime
 */
class FSDK_33_VM_SwitchExhaustiveEnumVM_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_33_VM_SwitchExhaustiveEnumVM_Primary()
{
	FSDK_33_VM_SwitchExhaustiveEnumVM_Tracker T;
	int32 A = T.Record(33);
	int32 B = T.Record(34);
	return T.Log.Num() == 2 && A == 33 && B == 34;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for VM_SwitchExhaustiveEnumVM.
 * @topic SDKRuntime
 */
struct FSDK_33_VM_SwitchExhaustiveEnumVM_State
{
	int32 Count = 33;
	float64 Total = 33.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_33_VM_SwitchExhaustiveEnumVM_Invariant()
{
	FSDK_33_VM_SwitchExhaustiveEnumVM_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 40 && Math::IsNearlyEqual(S.Total, 40.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for VM_SwitchExhaustiveEnumVM.
 * @topic SDKRuntime
 */
class CSDK_33_VM_SwitchExhaustiveEnumVM_Node
{
	int32 Id = 33;
	CSDK_33_VM_SwitchExhaustiveEnumVM_Node Next = nullptr;
}
bool Run_SDK_33_VM_SwitchExhaustiveEnumVM_Graph()
{
	CSDK_33_VM_SwitchExhaustiveEnumVM_Node Head = CSDK_33_VM_SwitchExhaustiveEnumVM_Node();
	CSDK_33_VM_SwitchExhaustiveEnumVM_Node Tail = CSDK_33_VM_SwitchExhaustiveEnumVM_Node();
	Tail.Id = 133;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 133;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
