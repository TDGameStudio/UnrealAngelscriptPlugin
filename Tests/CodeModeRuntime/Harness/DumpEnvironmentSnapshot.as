// FullSource Code Mode harness script that captures a structured snapshot of the
// current runtime or editor environment and emits it via CodeMode::SetResultPayload.

FString Main()
{
	FString WorldName = CodeMode::GetWorldName();
	FString WorldType = CodeMode::GetWorldType();
	bool bMutateAllowed = CodeMode::IsMutateAllowed();
	bool bHasNativeApi = CodeMode::HasEngineNativeApi();
	float64 ElapsedMs = CodeMode::GetElapsedMs();
	FString SessionStatsRaw = CodeMode::Session::GetStatsJson();
	if (SessionStatsRaw.IsEmpty())
	{
		SessionStatsRaw = "{}";
	}

	UWorld World = CodeMode::GetWorld();
	bool bHasWorld = World != nullptr;
	int32 ActorCount = 0;
	FString SampleActorsJson = "[";

	if (bHasWorld)
	{
		TArray<AActor> Actors;
		GetAllActorsOfClass(Actors);
		ActorCount = Actors.Num();

		int32 Limit = Actors.Num() < 32 ? Actors.Num() : 32;
		int32 Added = 0;
		for (int32 Idx = 0; Idx < Limit; ++Idx)
		{
			AActor Actor = Actors[Idx];
			if (Actor == nullptr)
			{
				continue;
			}
			if (Added > 0)
			{
				SampleActorsJson += ",";
			}
			FVector Loc = Actor.GetActorLocation();
			SampleActorsJson += "{"
				+ CodeMode::Json::FieldStr("name", f"{Actor.GetName()}") + ","
				+ CodeMode::Json::FieldStr("class", f"{Actor.GetClass().GetName()}") + ","
				+ CodeMode::Json::FieldStr("location", f"{Loc.X},{Loc.Y},{Loc.Z}")
				+ "}";
			++Added;
		}
	}
	SampleActorsJson += "]";

	FString Payload = "{"
		+ CodeMode::Json::FieldStr("worldName", WorldName) + ","
		+ CodeMode::Json::FieldStr("worldType", WorldType) + ","
		+ CodeMode::Json::FieldBool("isMutateAllowed", bMutateAllowed) + ","
		+ CodeMode::Json::FieldBool("hasEngineNativeApi", bHasNativeApi) + ","
		+ CodeMode::Json::FieldFloat("elapsedMs", ElapsedMs) + ","
		+ CodeMode::Json::FieldRaw("session", SessionStatsRaw) + ","
		+ CodeMode::Json::FieldBool("hasWorld", bHasWorld) + ","
		+ CodeMode::Json::FieldInt("actorCount", ActorCount) + ","
		+ CodeMode::Json::FieldRaw("sampleActors", SampleActorsJson);

#if EDITOR
	TArray<AActor> SelectedActors = CodeMode::Editor::GetSelectedActors();
	TArray<FString> SelectedAssets = CodeMode::Editor::GetSelectedAssets();
	TArray<FString> DirtyPackages = CodeMode::Editor::GetDirtyPackageNames();

	FString EditorJson = "{"
		+ CodeMode::Json::FieldStr("levelName", CodeMode::Editor::GetCurrentLevelName()) + ","
		+ CodeMode::Json::FieldInt("undoQueueLength", CodeMode::Editor::GetUndoQueueLength()) + ","
		+ CodeMode::Json::FieldBool("hasPieWorld", CodeMode::Editor::GetPieWorld() != nullptr) + ","
		+ CodeMode::Json::FieldInt("selectedActorCount", SelectedActors.Num()) + ","
		+ CodeMode::Json::FieldRaw("selectedAssets", CodeMode::Json::StringArray(SelectedAssets)) + ","
		+ CodeMode::Json::FieldInt("dirtyPackageCount", DirtyPackages.Num()) + ","
		+ CodeMode::Json::FieldRaw("dirtyPackages", CodeMode::Json::StringArray(DirtyPackages))
		+ "}";
	Payload += "," + CodeMode::Json::FieldRaw("editor", EditorJson);
#endif

	Payload += "}";
	return Payload;
}
