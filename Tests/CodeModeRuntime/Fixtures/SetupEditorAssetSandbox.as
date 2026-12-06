// Entrypoint fixture script: provisions deterministic /Game/__CodeModeFixtures/ Editor sandbox assets.

void Main()
{
#if EDITOR
	FString SummaryJson = CodeMode::Fixtures::SetupEditorAssetSandboxEnvironment();
	CodeMode::SetResultJson(SummaryJson);
#else
	CodeMode::SetResultJson("{\"profile\":\"EditorAssetSandbox\",\"skipped\":true,\"reason\":\"EditorOnly\"}");
#endif
}
