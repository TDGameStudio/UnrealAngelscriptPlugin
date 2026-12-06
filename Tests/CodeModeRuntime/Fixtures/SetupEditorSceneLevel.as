// Entrypoint fixture script: provisions a clean transient Editor scene level with standard valid and anomalous actors.

void Main()
{
#if EDITOR
	FString SummaryJson = CodeMode::Fixtures::SetupEditorSceneEnvironment();
	CodeMode::SetResultJson(SummaryJson);
#else
	CodeMode::SetResultJson("{\"profile\":\"EditorSceneLevel\",\"skipped\":true,\"reason\":\"EditorOnly\"}");
#endif
}
