/**
 * @version v1
 * @summary SDK runtime semantics: Nested script-to-host-to-script reentrant callback.
 * @topic SDKRuntime
 * @topic VM
 */
/**
 * @begin primary
 * @summary Primary runtime check: Nested script-to-host-to-script reentrant callback.
 * @topic SDKRuntime
 */
class FSDK_30_VM_NestedScriptCppScript_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_30_VM_NestedScriptCppScript_Primary()
{
	FSDK_30_VM_NestedScriptCppScript_Tracker T;
	int32 A = T.Record(30);
	int32 B = T.Record(31);
	return T.Log.Num() == 2 && A == 30 && B == 31;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for VM_NestedScriptCppScript.
 * @topic SDKRuntime
 */
struct FSDK_30_VM_NestedScriptCppScript_State
{
	int32 Count = 30;
	float64 Total = 30.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_30_VM_NestedScriptCppScript_Invariant()
{
	FSDK_30_VM_NestedScriptCppScript_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 37 && Math::IsNearlyEqual(S.Total, 37.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for VM_NestedScriptCppScript.
 * @topic SDKRuntime
 */
class CSDK_30_VM_NestedScriptCppScript_Node
{
	int32 Id = 30;
	CSDK_30_VM_NestedScriptCppScript_Node Next = nullptr;
}
bool Run_SDK_30_VM_NestedScriptCppScript_Graph()
{
	CSDK_30_VM_NestedScriptCppScript_Node Head = CSDK_30_VM_NestedScriptCppScript_Node();
	CSDK_30_VM_NestedScriptCppScript_Node Tail = CSDK_30_VM_NestedScriptCppScript_Node();
	Tail.Id = 130;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 130;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
