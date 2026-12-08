/**
 * @version v1
 * @summary Trace native FGCObject and TStrongObjectPtr reference chains pinning gameplay UObjects alive past level teardown.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * trace-strong-object-ptr-holder-leaks
 */
/**
 * @begin trace-strong-object-ptr-holder-leaks
 * @summary Queries GCDebug::FindReferenceChains with external-only filtering on transient gameplay objects to isolate FGCObject and TStrongObjectPtr roots.
 * @topic CodeMode
 */
GCDebug::CollectGarbage(true);

int32 ArrayNum = GUObjectArray::GetObjectArrayNum();
int32 NativePinnedCount = 0;
FJsonArray NativePinnedEntries;

for (int32 Idx = 0; Idx < ArrayNum; ++Idx)
{
	UObject Obj = GUObjectArray::IndexToObject(Idx);
	if (Obj == nullptr || GUObjectArray::IsUnreachable(Idx))
	{
		continue;
	}

	if (!Obj.IsTransient() || Obj.HasAnyFlags(EObjectFlags::RF_ClassDefaultObject))
	{
		continue;
	}

	TArray<FString> ExternalChains;
	GCDebug::FindReferenceChains(Obj, EReferenceChainSearchMode::ExternalOnly, ExternalChains);

	for (int32 c = 0; c < ExternalChains.Num(); ++c)
	{
		FString ChainText = ExternalChains[c];
		if (ChainText.Contains("FGCObject") || ChainText.Contains("TStrongObjectPtr") || ChainText.Contains("AddReferencedObjects"))
		{
			NativePinnedCount += 1;
			if (NativePinnedEntries.Num() < 25)
			{
				FJsonObject Row;
				Row.SetStringField("objectName", Obj.GetName());
				Row.SetStringField("className", Obj.GetClass().GetName());
				Row.SetStringField("chain", ChainText);
				NativePinnedEntries.AddObject(Row);
			}
			break;
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSlots", ArrayNum);
Report.SetNumberField("nativeStrongPtrPinnedCount", NativePinnedCount);
Report.SetArrayField("pinnedSamples", NativePinnedEntries);

if (NativePinnedCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "StrongObjectPtr/FGCObject audit found {} transient objects pinned by native AddReferencedObjects roots.", NativePinnedCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "StrongObjectPtr/FGCObject audit clean: no transient objects pinned by native AddReferencedObjects chains.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
