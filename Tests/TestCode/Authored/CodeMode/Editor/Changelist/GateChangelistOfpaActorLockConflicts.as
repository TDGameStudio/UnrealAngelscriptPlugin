/**
 * @version v1
 * @summary Detects Perforce exclusive-checkout conflicts and out-of-date OFPA __ExternalActors__ files in the active changelist.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:WorldPartitionStreaming
 * @topic Cap:ClangAutoBind
 *
 * gate-changelist-ofpa-actor-lock-conflicts
 */
/**
 * @begin gate-changelist-ofpa-actor-lock-conflicts
 * @summary Queries source control state for every __ExternalActors__ and __ExternalObjects__ file in the active CL to catch lock conflicts.
 * @topic CodeMode
 */
TArray<FString> ChangelistFiles;
SourceControl::GetActiveChangelistFiles(ChangelistFiles);

int32 ExternalActorFiles = 0;
int32 OutOfDateCount = 0;
int32 LockedByOtherCount = 0;
FJsonArray Conflicts;
TMap<FString, int32> LockCountByOwner;

for (int32 Idx = 0; Idx < ChangelistFiles.Num(); ++Idx)
{
	FString FilePath = ChangelistFiles[Idx];
	if (!FilePath.Contains("__ExternalActors__") && !FilePath.Contains("__ExternalObjects__"))
	{
		continue;
	}

	ExternalActorFiles += 1;
	FSourceControlFileStatus State = SourceControl::GetFileState(FilePath);

	bool bConflict = false;
	FJsonArray Flags;

	if (State.bIsCheckedOutOther)
	{
		bConflict = true;
		LockedByOtherCount += 1;
		Flags.AddString("CheckedOutByOtherUser");
		int32 Prev = 0;
		LockCountByOwner.Find(State.OtherUserName, Prev);
		LockCountByOwner.Add(State.OtherUserName, Prev + 1);
	}
	if (!State.bIsCurrent)
	{
		bConflict = true;
		OutOfDateCount += 1;
		Flags.AddString("NotAtHeadRevision");
	}
	if (State.bIsConflicted)
	{
		bConflict = true;
		Flags.AddString("UnresolvedMergeConflict");
	}

	if (bConflict)
	{
		FJsonObject Entry;
		Entry.SetStringField("filePath", FilePath);
		Entry.SetStringField("otherUser", State.OtherUserName);
		Entry.SetBoolField("isCurrent", State.bIsCurrent);
		Entry.SetBoolField("isConflicted", State.bIsConflicted);
		Entry.SetArrayField("conflictFlags", Flags);
		Conflicts.AddObject(Entry);
	}
}

FJsonObject OwnerSummary;
for (auto& __Pair : LockCountByOwner)
{
	auto OwnerName = __Pair.Key;
	auto Count = __Pair.Value;
	OwnerSummary.SetNumberField(OwnerName, Count);
}

bool bGatePassed = Conflicts.Num() == 0;
FJsonObject Report;
Report.SetBoolField("gatePassed", bGatePassed);
Report.SetNumberField("externalActorFilesInCl", ExternalActorFiles);
Report.SetNumberField("lockedByOtherCount", LockedByOtherCount);
Report.SetNumberField("outOfDateCount", OutOfDateCount);
Report.SetObjectField("locksByOtherUser", OwnerSummary);
Report.SetArrayField("conflicts", Conflicts);

if (!bGatePassed)
{
	UE_LOGFMT(LogAngelscript, Warning, "OFPA changelist lock gate failed: {} external actor packages have lock or revision conflicts.", Conflicts.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "OFPA changelist lock gate passed for all {} external actor packages.", ExternalActorFiles);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
