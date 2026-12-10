/**
 * @summary Run GCDebug::CollectGarbage and FReferenceChainSearch on live instances of a target class to extract exact root-to-target GC chains.
 * @topic CodeMode, GameTest, Game, Memory, CodeModeGame, Status:PendingBind, Fixture:RuntimeGameWorld, Access:Mutate, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:RuntimeDeepDebug
 */

/**
 * @begin trace-root-reference-chain-for-target-class
 * @summary Forces GC, finds surviving instances of a specified target class in GUObjectArray, and dumps shortest GC root reference chains.
 * @topic CodeMode
 */
FString TargetClassName = CodeMode::SessionHas("GCHunt.TargetClass")
	? CodeMode::SessionGet("GCHunt.TargetClass")
	: "UserWidget";

GCDebug::CollectGarbage(true);

int32 ArrayNum = GUObjectArray::GetObjectArrayNum();
FJsonArray TracedObjects;
int32 MatchedCount = 0;

for (int32 Idx = 0; Idx < ArrayNum; ++Idx)
{
	UObject Obj = GUObjectArray::IndexToObject(Idx);
	if (Obj == nullptr || GUObjectArray::IsUnreachable(Idx))
	{
		continue;
	}

	if (Obj.HasAnyFlags(EObjectFlags::RF_ClassDefaultObject))
	{
		continue;
	}

	if (Obj.GetClass().GetName() != TargetClassName)
	{
		continue;
	}

	MatchedCount += 1;
	if (TracedObjects.Num() < 10)
	{
		TArray<FString> Chains;
		GCDebug::FindReferenceChains(Obj, EReferenceChainSearchMode::Shortest, Chains);

		FJsonArray ChainArray;
		for (int32 c = 0; c < Chains.Num(); ++c)
		{
			ChainArray.AddString(Chains[c]);
		}

		FJsonObject Entry;
		Entry.SetStringField("objectName", Obj.GetName());
		Entry.SetStringField("objectPath", Obj.GetPathName());
		Entry.SetBoolField("isRooted", Obj.GetIsRooted());
		Entry.SetNumberField("chainCount", Chains.Num());
		Entry.SetArrayField("referenceChains", ChainArray);
		TracedObjects.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("targetClass", TargetClassName);
Report.SetNumberField("survivingInstanceCount", MatchedCount);
Report.SetNumberField("tracedSampleCount", TracedObjects.Num());
Report.SetArrayField("tracedObjects", TracedObjects);

UE_LOGFMT(LogAngelscript, Log, "GC root chain trace for {}: {} surviving instances, extracted chains for {} samples.", TargetClassName, MatchedCount, TracedObjects.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
