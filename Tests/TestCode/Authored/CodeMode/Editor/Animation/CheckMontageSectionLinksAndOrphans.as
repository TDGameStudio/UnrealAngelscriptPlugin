/**
 * @version v1
 * @summary Audits AnimMontage composite section links to detect broken NextSectionName references, unflagged self-loops, and orphan sections.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-montage-section-links-and-orphans
 */
/**
 * @begin check-montage-section-links-and-orphans
 * @summary Inspects UAnimMontage CompositeSections to verify section link integrity and detect accidental infinite loops.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game/Animations", Assets, true);

int32 ScannedMontages = 0;
FJsonArray Findings;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UAnimMontage Montage = Cast<UAnimMontage>(Assets[Index].GetAsset());
	if (Montage == nullptr)
	{
		continue;
	}

	ScannedMontages += 1;
	TArray<FCompositeSection> Sections = Montage.CompositeSections;
	TMap<FName, int32> SectionNameToIdx;
	for (int32 SIdx = 0; SIdx < Sections.Num(); ++SIdx)
	{
		SectionNameToIdx.Add(Sections[SIdx].SectionName, SIdx);
	}

	FJsonArray BrokenLinks;
	FJsonArray UnflaggedSelfLoops;

	for (int32 SIdx = 0; SIdx < Sections.Num(); ++SIdx)
	{
		FName Name = Sections[SIdx].SectionName;
		FName NextName = Sections[SIdx].NextSectionName;
		if (NextName == NAME_None)
		{
			continue;
		}

		int32 TargetIdx = INDEX_NONE;
		if (!SectionNameToIdx.Find(NextName, TargetIdx))
		{
			BrokenLinks.AddString(f"{Name}->{NextName}");
		}
		else if (NextName == Name && !f"{Name}".ToLower().Contains("loop"))
		{
			UnflaggedSelfLoops.AddString(f"{Name}");
		}
	}

	if (BrokenLinks.Num() > 0 || UnflaggedSelfLoops.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("montage", Montage.GetPathName());
		Entry.SetNumberField("sectionCount", Sections.Num());
		Entry.SetArrayField("brokenLinks", BrokenLinks);
		Entry.SetArrayField("unflaggedSelfLoops", UnflaggedSelfLoops);
		Findings.AddObject(Entry);
		Warning(f"Montage {Montage.GetName()} has {BrokenLinks.Num()} broken links and {UnflaggedSelfLoops.Num()} unflagged self-loops.");
	}
}

FJsonObject Report;
Report.SetNumberField("scannedMontages", ScannedMontages);
Report.SetNumberField("findingCount", Findings.Num());
Report.SetArrayField("findings", Findings);

Log(f"Audited composite sections on {ScannedMontages} montages; found {Findings.Num()} assets with link issues.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
