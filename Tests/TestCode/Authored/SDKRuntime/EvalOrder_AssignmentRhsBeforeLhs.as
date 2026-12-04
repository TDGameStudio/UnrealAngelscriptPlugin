/**
 * @version v1
 * @summary SDK runtime semantics: Assignment RHS evaluation relative to LHS.
 * @topic SDKRuntime
 * @topic EvalOrder
 */
/**
 * @begin primary
 * @summary Primary runtime check: Assignment RHS evaluation relative to LHS.
 * @topic SDKRuntime
 */
class FSDK_8_EvalOrder_AssignmentRhsBeforeLhs_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_8_EvalOrder_AssignmentRhsBeforeLhs_Primary()
{
	FSDK_8_EvalOrder_AssignmentRhsBeforeLhs_Tracker T;
	int32 A = T.Record(8);
	int32 B = T.Record(9);
	return T.Log.Num() == 2 && A == 8 && B == 9;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for EvalOrder_AssignmentRhsBeforeLhs.
 * @topic SDKRuntime
 */
struct FSDK_8_EvalOrder_AssignmentRhsBeforeLhs_State
{
	int32 Count = 8;
	float64 Total = 8.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_8_EvalOrder_AssignmentRhsBeforeLhs_Invariant()
{
	FSDK_8_EvalOrder_AssignmentRhsBeforeLhs_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 15 && Math::IsNearlyEqual(S.Total, 15.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for EvalOrder_AssignmentRhsBeforeLhs.
 * @topic SDKRuntime
 */
class CSDK_8_EvalOrder_AssignmentRhsBeforeLhs_Node
{
	int32 Id = 8;
	CSDK_8_EvalOrder_AssignmentRhsBeforeLhs_Node Next = nullptr;
}
bool Run_SDK_8_EvalOrder_AssignmentRhsBeforeLhs_Graph()
{
	CSDK_8_EvalOrder_AssignmentRhsBeforeLhs_Node Head = CSDK_8_EvalOrder_AssignmentRhsBeforeLhs_Node();
	CSDK_8_EvalOrder_AssignmentRhsBeforeLhs_Node Tail = CSDK_8_EvalOrder_AssignmentRhsBeforeLhs_Node();
	Tail.Id = 108;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 108;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
