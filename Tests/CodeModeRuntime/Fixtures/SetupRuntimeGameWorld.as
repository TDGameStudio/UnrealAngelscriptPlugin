// Entrypoint fixture script: provisions standard valid and anomalous actors in the active Runtime game world.

void Main()
{
	UWorld World = CodeMode::GetWorld();
	FString WorldJson = CodeMode::Fixtures::ProvisionStandardSceneActors(World);
	FString SummaryJson = "{"
		+ CodeMode::Json::FieldStr("profile", "RuntimeGameWorld") + ","
		+ CodeMode::Json::FieldRaw("world", WorldJson)
		+ "}";
	CodeMode::SetResultJson(SummaryJson);
}
