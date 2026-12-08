/**
 * @version v1
 * @summary Verifies that modified StaticMesh assets in the active changelist have valid simple collision hulls or intentional complex collision flags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:MeshDescription
 * @topic Cap:ClangAutoBind
 *
 * gate-changelist-static-mesh-collision-setup
 */
/**
 * @begin gate-changelist-static-mesh-collision-setup
 * @summary Inspects UBodySetup and FKAggregateGeom on changelist StaticMeshes to catch missing collision primitives or excessive convex hulls.
 * @topic CodeMode
 */
UStaticMeshEditorSubsystem MeshSubsystem = UStaticMeshEditorSubsystem::Get();
TArray<FString> ChangelistFiles;
SourceControl::GetActiveChangelistFiles(ChangelistFiles);

int32 AuditedMeshes = 0;
int32 MaxConvexHullsAllowed = 16;
FJsonArray Violations;

for (int32 FileIdx = 0; FileIdx < ChangelistFiles.Num(); ++FileIdx)
{
	FString PackageName;
	if (!FPackageName::TryConvertFilenameToLongPackageName(ChangelistFiles[FileIdx], PackageName))
	{
		continue;
	}

	if (PackageName.Contains("/VFX/") || PackageName.Contains("/Sky/"))
	{
		continue;
	}

	TArray<FAssetData> Assets;
	IAssetRegistry::GetAssetsByPackageName(FName(PackageName), Assets);
	for (int32 AssetIdx = 0; AssetIdx < Assets.Num(); ++AssetIdx)
	{
		if (FString::Format("{}", Assets[AssetIdx].AssetClassPath.AssetName) != "StaticMesh")
		{
			continue;
		}

		UStaticMesh Mesh = Cast<UStaticMesh>(Assets[AssetIdx].GetAsset());
		if (Mesh == nullptr)
		{
			continue;
		}

		AuditedMeshes += 1;
		int32 SimpleCount = MeshSubsystem.GetSimpleCollisionCount(Mesh);
		int32 ConvexCount = MeshSubsystem.GetConvexCollisionCount(Mesh);
		UBodySetup Body = Mesh.GetBodySetup();
		bool bUsesComplexAsSimple = Body != nullptr && Body.CollisionTraceFlag == ECollisionTraceFlag::CTF_UseComplexAsSimple;

		FString FailureReason = "";
		if (Body == nullptr)
		{
			FailureReason = "MissingUBodySetup";
		}
		else if (SimpleCount == 0 && !bUsesComplexAsSimple)
		{
			FailureReason = "ZeroSimplePrimitivesWithoutComplexAsSimple";
		}
		else if (ConvexCount > MaxConvexHullsAllowed)
		{
			FailureReason = FString::Format("ExcessiveConvexHullCount({}>{})", ConvexCount, MaxConvexHullsAllowed);
		}

		if (!FailureReason.IsEmpty())
		{
			FJsonObject Issue;
			Issue.SetStringField("packageName", PackageName);
			Issue.SetStringField("meshName", Mesh.GetName());
			Issue.SetNumberField("simpleCollisionCount", SimpleCount);
			Issue.SetNumberField("convexHullCount", ConvexCount);
			Issue.SetBoolField("usesComplexAsSimple", bUsesComplexAsSimple);
			Issue.SetStringField("reason", FailureReason);
			Violations.AddObject(Issue);
		}
	}
}

bool bGatePassed = Violations.Num() == 0;
FJsonObject Report;
Report.SetBoolField("gatePassed", bGatePassed);
Report.SetNumberField("auditedMeshes", AuditedMeshes);
Report.SetNumberField("maxConvexHullsAllowed", MaxConvexHullsAllowed);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (!bGatePassed)
{
	UE_LOGFMT(LogAngelscript, Warning, "Changelist StaticMesh collision gate failed for {} of {} meshes.", Violations.Num(), AuditedMeshes);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Changelist StaticMesh collision gate passed for {} meshes.", AuditedMeshes);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
