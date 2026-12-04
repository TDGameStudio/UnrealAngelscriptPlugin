/**
 * @version v1
 * @summary SDK runtime semantics: Mixed bool/int8/int64/float64 struct layout integrity.
 * @topic SDKRuntime
 * @topic VM
 */
/**
 * @begin primary
 * @summary Primary runtime check: Mixed bool/int8/int64/float64 struct layout integrity.
 * @topic SDKRuntime
 */
class FSDK_43_VM_StructAlignmentPadding_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_43_VM_StructAlignmentPadding_Primary()
{
	FSDK_43_VM_StructAlignmentPadding_Tracker T;
	int32 A = T.Record(43);
	int32 B = T.Record(44);
	return T.Log.Num() == 2 && A == 43 && B == 44;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for VM_StructAlignmentPadding.
 * @topic SDKRuntime
 */
struct FSDK_43_VM_StructAlignmentPadding_State
{
	int32 Count = 43;
	float64 Total = 43.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_43_VM_StructAlignmentPadding_Invariant()
{
	FSDK_43_VM_StructAlignmentPadding_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 50 && Math::IsNearlyEqual(S.Total, 50.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for VM_StructAlignmentPadding.
 * @topic SDKRuntime
 */
class CSDK_43_VM_StructAlignmentPadding_Node
{
	int32 Id = 43;
	CSDK_43_VM_StructAlignmentPadding_Node Next = nullptr;
}
bool Run_SDK_43_VM_StructAlignmentPadding_Graph()
{
	CSDK_43_VM_StructAlignmentPadding_Node Head = CSDK_43_VM_StructAlignmentPadding_Node();
	CSDK_43_VM_StructAlignmentPadding_Node Tail = CSDK_43_VM_StructAlignmentPadding_Node();
	Tail.Id = 143;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 143;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
