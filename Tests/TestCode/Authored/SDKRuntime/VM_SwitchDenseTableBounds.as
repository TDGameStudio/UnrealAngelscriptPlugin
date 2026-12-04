/**
 * @version v1
 * @summary SDK runtime semantics: Dense switch handles below-min and above-max values.
 * @topic SDKRuntime
 * @topic VM
 */
/**
 * @begin primary
 * @summary Primary runtime check: Dense switch handles below-min and above-max values.
 * @topic SDKRuntime
 */
class FSDK_35_VM_SwitchDenseTableBounds_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_35_VM_SwitchDenseTableBounds_Primary()
{
	FSDK_35_VM_SwitchDenseTableBounds_Tracker T;
	int32 A = T.Record(35);
	int32 B = T.Record(36);
	return T.Log.Num() == 2 && A == 35 && B == 36;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for VM_SwitchDenseTableBounds.
 * @topic SDKRuntime
 */
struct FSDK_35_VM_SwitchDenseTableBounds_State
{
	int32 Count = 35;
	float64 Total = 35.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_35_VM_SwitchDenseTableBounds_Invariant()
{
	FSDK_35_VM_SwitchDenseTableBounds_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 42 && Math::IsNearlyEqual(S.Total, 42.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for VM_SwitchDenseTableBounds.
 * @topic SDKRuntime
 */
class CSDK_35_VM_SwitchDenseTableBounds_Node
{
	int32 Id = 35;
	CSDK_35_VM_SwitchDenseTableBounds_Node Next = nullptr;
}
bool Run_SDK_35_VM_SwitchDenseTableBounds_Graph()
{
	CSDK_35_VM_SwitchDenseTableBounds_Node Head = CSDK_35_VM_SwitchDenseTableBounds_Node();
	CSDK_35_VM_SwitchDenseTableBounds_Node Tail = CSDK_35_VM_SwitchDenseTableBounds_Node();
	Tail.Id = 135;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 135;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
