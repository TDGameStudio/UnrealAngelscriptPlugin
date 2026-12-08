/**
 * @version v1
 * @summary Audits the project SoundClass hierarchy for orphan roots, parent-child inconsistencies, and cyclic links.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioPipeline
 * @topic Cap:ClangAutoBind
 *
 * check-sound-class-hierarchy-and-orphan-classes
 */
/**
 * @begin check-sound-class-hierarchy-and-orphan-classes
 * @summary Scans all USoundClass assets under /Game/Audio to verify attachment to SC_Master and acyclic parent links.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), Assets, true);

FJsonArray HierarchyIssues;
int32 ScannedClasses = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundClass SoundClass = Cast<USoundClass>(Assets[Index].GetAsset());
	if (SoundClass == nullptr)
	{
		continue;
	}

	ScannedClasses += 1;
	FString ClassName = SoundClass.GetName();
	bool bIsMasterRoot = ClassName == "SC_Master";

	if (SoundClass.ParentClass == nullptr && !bIsMasterRoot)
	{
		FJsonObject Entry;
		Entry.SetStringField("soundClass", SoundClass.GetPathName());
		Entry.SetStringField("issue", "OrphanSoundClassOutsideMaster");
		HierarchyIssues.AddObject(Entry);
		continue;
	}

	TSet<USoundClass> Ancestors;
	USoundClass Cursor = SoundClass;
	bool bCycle = false;
	int32 Depth = 0;

	while (Cursor != nullptr && Depth < 32)
	{
		if (Ancestors.Contains(Cursor))
		{
			bCycle = true;
			break;
		}
		Ancestors.Add(Cursor);
		Cursor = Cursor.ParentClass;
		Depth += 1;
	}

	if (bCycle)
	{
		FJsonObject Entry;
		Entry.SetStringField("soundClass", SoundClass.GetPathName());
		Entry.SetStringField("issue", "CyclicParentChain");
		HierarchyIssues.AddObject(Entry);
	}

	for (int32 ChildIdx = 0; ChildIdx < SoundClass.ChildClasses.Num(); ++ChildIdx)
	{
		USoundClass Child = SoundClass.ChildClasses[ChildIdx];
		if (Child == nullptr)
		{
			FJsonObject Entry;
			Entry.SetStringField("soundClass", SoundClass.GetPathName());
			Entry.SetStringField("issue", "NullChildClassSlot");
			HierarchyIssues.AddObject(Entry);
		}
		else if (Child.ParentClass != SoundClass)
		{
			FJsonObject Entry;
			Entry.SetStringField("soundClass", SoundClass.GetPathName());
			Entry.SetStringField("child", Child.GetPathName());
			Entry.SetStringField("issue", "MismatchedParentBackPointer");
			HierarchyIssues.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSoundClasses", ScannedClasses);
Report.SetNumberField("issueCount", HierarchyIssues.Num());
Report.SetArrayField("issues", HierarchyIssues);

UE_LOGFMT(LogAngelscript, Log, "Audited {} SoundClass assets; detected {} hierarchy defects.", ScannedClasses, HierarchyIssues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
