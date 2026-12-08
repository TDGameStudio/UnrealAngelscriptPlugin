/**
 * @version v1
 * @summary Detects static meshes carrying uniform all-white vertex color buffers in FMeshDescription and strips the redundant vertex color attribute to save GPU memory.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * strip-unused-vertex-colors-from-source-models
 */
/**
 * @begin strip-unused-vertex-colors-from-source-models
 * @summary Reads FStaticMeshAttributes::GetVertexInstanceColors() from LOD0 FMeshDescription and clears uniform vertex color buffers when all instances match white.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment/Props"), Assets, true);

FJsonArray StrippedMeshes;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	FMeshDescription MeshDesc = StaticMesh.GetMeshDescription(0);
	if (!MeshDesc.IsValid())
	{
		continue;
	}

	AuditedCount += 1;
	FStaticMeshConstAttributes Attrs(MeshDesc);
	auto Colors = Attrs.GetVertexInstanceColors();
	if (!Colors.IsValid() || Colors.GetNumElements() == 0)
	{
		continue;
	}

	bool bAllUniformWhite = true;
	for (FVertexInstanceID InstId : MeshDesc.VertexInstances().GetElementIDs())
	{
		FVector4f Color = Colors[InstId];
		if (FMath::Abs(Color.X - 1.0) > 0.005 || FMath::Abs(Color.Y - 1.0) > 0.005 || FMath::Abs(Color.Z - 1.0) > 0.005 || FMath::Abs(Color.W - 1.0) > 0.005)
		{
			bAllUniformWhite = false;
			break;
		}
	}

	if (bAllUniformWhite)
	{
		StaticMesh.Modify();
		MeshDesc.VertexInstanceAttributes().UnregisterAttribute(MeshAttribute::VertexInstance::Color);
		StaticMesh.CommitMeshDescription(0);
		StaticMesh.Build(false);

		FJsonObject Item;
		Item.SetStringField("asset", StaticMesh.GetPathName());
		Item.SetNumberField("strippedVertexInstances", Colors.GetNumElements());
		StrippedMeshes.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedCount);
Report.SetNumberField("strippedCount", StrippedMeshes.Num());
Report.SetArrayField("strippedMeshes", StrippedMeshes);

UE_LOGFMT(LogAngelscript, Log, "Stripped redundant all-white vertex color attributes from {} of {} static meshes.", StrippedMeshes.Num(), AuditedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
