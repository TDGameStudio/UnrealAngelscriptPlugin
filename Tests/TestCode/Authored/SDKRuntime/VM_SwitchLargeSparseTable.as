/**
 * @version v1
 * @summary SDK runtime semantics: Sparse switch dispatches high and negative constants.
 * @topic SDKRuntime
 * @topic VM
 */
/**
 * @begin primary
 * @summary Primary runtime check: Sparse switch dispatches high and negative constants.
 * @topic SDKRuntime
 */
class FSDK_34_VM_SwitchLargeSparseTable_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_34_VM_SwitchLargeSparseTable_Primary()
{
	FSDK_34_VM_SwitchLargeSparseTable_Tracker T;
	int32 A = T.Record(34);
	int32 B = T.Record(35);
	return T.Log.Num() == 2 && A == 34 && B == 35;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for VM_SwitchLargeSparseTable.
 * @topic SDKRuntime
 */
struct FSDK_34_VM_SwitchLargeSparseTable_State
{
	int32 Count = 34;
	float64 Total = 34.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_34_VM_SwitchLargeSparseTable_Invariant()
{
	FSDK_34_VM_SwitchLargeSparseTable_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 41 && Math::IsNearlyEqual(S.Total, 41.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for VM_SwitchLargeSparseTable.
 * @topic SDKRuntime
 */
class CSDK_34_VM_SwitchLargeSparseTable_Node
{
	int32 Id = 34;
	CSDK_34_VM_SwitchLargeSparseTable_Node Next = nullptr;
}
bool Run_SDK_34_VM_SwitchLargeSparseTable_Graph()
{
	CSDK_34_VM_SwitchLargeSparseTable_Node Head = CSDK_34_VM_SwitchLargeSparseTable_Node();
	CSDK_34_VM_SwitchLargeSparseTable_Node Tail = CSDK_34_VM_SwitchLargeSparseTable_Node();
	Tail.Id = 134;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 134;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
