/**
 * @version v1
 * @summary Audits One File Per Actor external package consistency and runtime grid metadata across World Partition cells.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:WorldPartitionStreaming
 * @topic Cap:FPropertyBridge
 *
 * check-wp-external-actor-packages-ofpa
 */
/**
 * @begin check-wp-external-actor-packages-ofpa
 * @summary Iterates cell actors via WorldPartitionAudit::ForEachCellActor and inspects OFPA package paths and Reflection::GetEditorPropertyText metadata for packaging anomalies.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for OFPA external actor audit.");
}

TArray<FJsonObject> CellSnapshots;
int32 AuditedActors = 0;
int32 NonExternalActors = 0;
int32 EmptyRuntimeGridActors = 0;
FJsonArray Anomalies;

WorldPartitionAudit::ForEachCellActor(World, CellSnapshots);

for (int32 Index = 0; Index < CellSnapshots.Num(); ++Index)
{
	FJsonObject Snapshot = CellSnapshots[Index];
	FString ActorPath = Snapshot.GetStringField("actorPath");
	FString PackagePath = Snapshot.GetStringField("packagePath");
	AuditedActors += 1;

	bool bIsExternalPackage = PackagePath.Contains("__ExternalActors__");
	if (!bIsExternalPackage)
	{
		NonExternalActors += 1;
	}

	FString RuntimeGridText;
	bool bHasGrid = CodeMode::Reflection::GetPropertyText(ActorPath, "RuntimeGrid", RuntimeGridText);
	if (!bHasGrid || RuntimeGridText.IsEmpty() || RuntimeGridText == "None")
	{
		EmptyRuntimeGridActors += 1;
	}

	if (!bIsExternalPackage || RuntimeGridText.IsEmpty())
	{
		FJsonObject Anomaly;
		Anomaly.SetStringField("actorPath", ActorPath);
		Anomaly.SetStringField("packagePath", PackagePath);
		Anomaly.SetBoolField("isExternalPackage", bIsExternalPackage);
		Anomaly.SetStringField("runtimeGrid", RuntimeGridText);
		Anomalies.AddObject(Anomaly);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedActors", AuditedActors);
Report.SetNumberField("nonExternalActors", NonExternalActors);
Report.SetNumberField("emptyRuntimeGridActors", EmptyRuntimeGridActors);
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Audited {} World Partition actors for OFPA hygiene: {} non-external, {} default/empty runtime grid.", AuditedActors, NonExternalActors, EmptyRuntimeGridActors);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
