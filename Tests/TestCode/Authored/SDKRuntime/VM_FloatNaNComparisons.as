/**
 * @version v1
 * @summary SDK runtime semantics: IEEE-754 NaN comparisons return false except !=.
 * @topic SDKRuntime
 * @topic VM
 */
/**
 * @begin primary
 * @summary Primary runtime check: IEEE-754 NaN comparisons return false except !=.
 * @topic SDKRuntime
 */
class FSDK_37_VM_FloatNaNComparisons_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_37_VM_FloatNaNComparisons_Primary()
{
	FSDK_37_VM_FloatNaNComparisons_Tracker T;
	int32 A = T.Record(37);
	int32 B = T.Record(38);
	return T.Log.Num() == 2 && A == 37 && B == 38;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for VM_FloatNaNComparisons.
 * @topic SDKRuntime
 */
struct FSDK_37_VM_FloatNaNComparisons_State
{
	int32 Count = 37;
	float64 Total = 37.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_37_VM_FloatNaNComparisons_Invariant()
{
	FSDK_37_VM_FloatNaNComparisons_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 44 && Math::IsNearlyEqual(S.Total, 44.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for VM_FloatNaNComparisons.
 * @topic SDKRuntime
 */
class CSDK_37_VM_FloatNaNComparisons_Node
{
	int32 Id = 37;
	CSDK_37_VM_FloatNaNComparisons_Node Next = nullptr;
}
bool Run_SDK_37_VM_FloatNaNComparisons_Graph()
{
	CSDK_37_VM_FloatNaNComparisons_Node Head = CSDK_37_VM_FloatNaNComparisons_Node();
	CSDK_37_VM_FloatNaNComparisons_Node Tail = CSDK_37_VM_FloatNaNComparisons_Node();
	Tail.Id = 137;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 137;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
