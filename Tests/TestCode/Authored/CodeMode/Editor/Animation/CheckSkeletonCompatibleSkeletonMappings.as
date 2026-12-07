/**
 * @version v1
 * @summary Audits USkeleton compatible skeleton mappings for broken soft references, self-references, and root bone mismatches.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-skeleton-compatible-skeleton-mappings
 */
/**
 * @begin check-skeleton-compatible-skeleton-mappings
 * @summary Inspects GetCompatibleSkeletons on every USkeleton to ensure shared animation rigs reference valid targets with matching root bones.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game", Assets, true);

int32 ScannedSkeletons = 0;
FJsonArray Issues;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USkeleton SourceSkel = Cast<USkeleton>(Assets[Index].GetAsset());
	if (SourceSkel == nullptr)
	{
		continue;
	}

	ScannedSkeletons += 1;
	FReferenceSkeleton SourceRef = SourceSkel.GetReferenceSkeleton();
	FName SourceRoot = SourceRef.GetRawBoneNum() > 0 ? SourceRef.GetBoneName(0) : NAME_None;

	TArray<TSoftObjectPtr<USkeleton>> CompatibleList = SourceSkel.GetCompatibleSkeletons();
	for (int32 CompIdx = 0; CompIdx < CompatibleList.Num(); ++CompIdx)
	{
		USkeleton TargetSkel = CompatibleList[CompIdx].LoadSynchronous();
		if (TargetSkel == nullptr)
		{
			FJsonObject Issue;
			Issue.SetStringField("skeleton", SourceSkel.GetPathName());
			Issue.SetStringField("reason", "BrokenCompatibleSkeletonRef");
			Issue.SetStringField("targetPath", CompatibleList[CompIdx].ToString());
			Issues.AddObject(Issue);
			continue;
		}

		if (TargetSkel == SourceSkel)
		{
			FJsonObject Issue;
			Issue.SetStringField("skeleton", SourceSkel.GetPathName());
			Issue.SetStringField("reason", "SelfCompatibleReference");
			Issue.SetStringField("targetPath", TargetSkel.GetPathName());
			Issues.AddObject(Issue);
			continue;
		}

		FReferenceSkeleton TargetRef = TargetSkel.GetReferenceSkeleton();
		FName TargetRoot = TargetRef.GetRawBoneNum() > 0 ? TargetRef.GetBoneName(0) : NAME_None;
		if (SourceRoot != TargetRoot)
		{
			FJsonObject Issue;
			Issue.SetStringField("skeleton", SourceSkel.GetPathName());
			Issue.SetStringField("reason", "RootBoneNameMismatch");
			Issue.SetStringField("targetPath", TargetSkel.GetPathName());
			Issue.SetStringField("sourceRoot", f"{SourceRoot}");
			Issue.SetStringField("targetRoot", f"{TargetRoot}");
			Issues.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSkeletons", ScannedSkeletons);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

Log(f"Audited compatible skeleton lists across {ScannedSkeletons} skeletons; found {Issues.Num()} issues.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
