// FullSource Code Mode shard runner executed inside long-lived workers
// (AngelscriptBindTests, AngelscriptGameTests, or UnrealEditor-Cmd AngelscriptCodeModeCommandlet).
//
// Reads shard config from CodeMode::GetInputJson() and emits phased JSONL checkpoints
// via CodeMode::AppendJsonlCheckpoint() so the external PowerShell orchestrator can
// attribute crashes/hangs to exact files and resume remaining shard items cleanly.

FString NormalizeCorpusRelPath(const FString& FileRelPath)
{
	FString Normalized = FileRelPath.Replace("\\", "/").TrimStartAndEnd();
	if (Normalized.StartsWith("Authored/CodeMode/", ESearchCase::IgnoreCase))
	{
		return Normalized;
	}
	return "Authored/CodeMode/" + Normalized;
}

FString SanitizeArtifactSlug(const FString& FileRelPath)
{
	FString Slug = FileRelPath.Replace("\\", "_").Replace("/", "_").Replace(".", "_").Replace(" ", "_");
	if (Slug.Len() > 96)
	{
		Slug = Slug.Right(96);
	}
	return Slug;
}

bool DetectFullSourceBody(const FString& Body)
{
	return Body.Contains("void Main(", ESearchCase::CaseSensitive)
		|| Body.Contains("void Main (", ESearchCase::CaseSensitive)
		|| Body.Contains("FString Main(", ESearchCase::CaseSensitive)
		|| Body.Contains("FString Main (", ESearchCase::CaseSensitive);
}

bool HasTopic(const CodeMode::Topics::FTopicInfo& Meta, const FString& Target)
{
	for (int32 Idx = 0; Idx < Meta.AllTopics.Num(); ++Idx)
	{
		if (Meta.AllTopics[Idx].Equals(Target, ESearchCase::IgnoreCase))
		{
			return true;
		}
	}
	return false;
}

FString ResolveFixtureProfile(const FString& Tier, const CodeMode::Topics::FTopicInfo& Meta, const FString& Body)
{
	if (!Meta.Fixture.IsEmpty())
	{
		return Meta.Fixture;
	}
	if (Tier.Equals("Shared", ESearchCase::IgnoreCase))
	{
		return "SharedOnly";
	}
	if (Tier.Equals("Game", ESearchCase::IgnoreCase))
	{
		return "RuntimeGameWorld";
	}

	bool bNeedsAssets = Body.Contains("AssetRegistry", ESearchCase::IgnoreCase)
		|| Body.Contains("/Game/", ESearchCase::CaseSensitive)
		|| Body.Contains("UDataTable", ESearchCase::CaseSensitive)
		|| Body.Contains("UMaterialInstanceConstant", ESearchCase::CaseSensitive)
		|| Body.Contains("UBlueprint", ESearchCase::CaseSensitive)
		|| Body.Contains("UObjectRedirector", ESearchCase::CaseSensitive);
	bool bNeedsScene = Body.Contains("GetAllActorsOfClass", ESearchCase::CaseSensitive)
		|| Body.Contains("SpawnActor", ESearchCase::CaseSensitive)
		|| Body.Contains("GetSelectedActors", ESearchCase::CaseSensitive)
		|| Body.Contains("ULightComponent", ESearchCase::CaseSensitive)
		|| Body.Contains("UStaticMeshComponent", ESearchCase::CaseSensitive);

	if (bNeedsAssets && bNeedsScene)
	{
		return "EditorHybrid";
	}
	if (bNeedsAssets)
	{
		return "EditorAssetSandbox";
	}
	return "EditorSceneLevel";
}

void SetupFixtureProfile(const FString& Tier, const FString& Profile)
{
	CodeMode::Session::Clear();

	if (Profile.Equals("SharedOnly", ESearchCase::IgnoreCase))
	{
		return;
	}

#if EDITOR
	if (Profile.Equals("EditorAssetSandbox", ESearchCase::IgnoreCase))
	{
		CodeMode::Fixtures::SetupEditorAssetSandbox();
		return;
	}
	if (Profile.Equals("EditorHybrid", ESearchCase::IgnoreCase))
	{
		CodeMode::Fixtures::SetupEditorHybrid();
		return;
	}
	if (Profile.Equals("EditorSceneLevel", ESearchCase::IgnoreCase) || Tier.Equals("Editor", ESearchCase::IgnoreCase))
	{
		CodeMode::Fixtures::SetupEditorSceneLevel();
		return;
	}
#else
	if (Profile.Equals("RuntimeGameWorld", ESearchCase::IgnoreCase) || Tier.Equals("Game", ESearchCase::IgnoreCase))
	{
		if (CodeMode::GetWorld() != nullptr)
		{
			CodeMode::Fixtures::SetupRuntimeGameWorld();
		}
		return;
	}
#endif
}

void TeardownFixtureProfile(const FString& Tier, const FString& Profile)
{
	CodeMode::Session::Clear();

#if EDITOR
	if (!Profile.Equals("SharedOnly", ESearchCase::IgnoreCase))
	{
		CodeMode::Fixtures::CleanupEditorEnvironment();
	}
#endif

	CodeMode::CollectGarbage();
}

bool MatchesNegativeOutcome(const FString& ExpectedOutcome, bool bHasCodeModeNegative, const FString& ResultCode)
{
	if (ExpectedOutcome.Equals("TimedOut", ESearchCase::IgnoreCase))
	{
		return ResultCode.Equals("TimedOut", ESearchCase::IgnoreCase);
	}
	if (ExpectedOutcome.Equals("CompileFailed", ESearchCase::IgnoreCase))
	{
		return ResultCode.Equals("CompileFailed", ESearchCase::IgnoreCase)
			|| ResultCode.Equals("PreprocessFailed", ESearchCase::IgnoreCase);
	}
	if (ExpectedOutcome.Equals("GuardReject", ESearchCase::IgnoreCase))
	{
		return ResultCode.Equals("DisallowedDeclaration", ESearchCase::IgnoreCase)
			|| ResultCode.Equals("DisallowedEscape", ESearchCase::IgnoreCase);
	}
	if (ExpectedOutcome.Equals("DisallowedDeclaration", ESearchCase::IgnoreCase))
	{
		return ResultCode.Equals("DisallowedDeclaration", ESearchCase::IgnoreCase);
	}
	if (ExpectedOutcome.Equals("DisallowedEscape", ESearchCase::IgnoreCase))
	{
		return ResultCode.Equals("DisallowedEscape", ESearchCase::IgnoreCase);
	}
	if (ExpectedOutcome.Equals("ExecutionException", ESearchCase::IgnoreCase))
	{
		return ResultCode.Equals("ExecutionException", ESearchCase::IgnoreCase);
	}
	if (ExpectedOutcome.Equals("AssertionFailed", ESearchCase::IgnoreCase))
	{
		return ResultCode.Equals("AssertionFailed", ESearchCase::IgnoreCase);
	}

	if (bHasCodeModeNegative)
	{
		return ResultCode.Equals("TimedOut", ESearchCase::IgnoreCase)
			|| ResultCode.Equals("DisallowedDeclaration", ESearchCase::IgnoreCase)
			|| ResultCode.Equals("DisallowedEscape", ESearchCase::IgnoreCase)
			|| ResultCode.Equals("ExecutionException", ESearchCase::IgnoreCase)
			|| ResultCode.Equals("CompileFailed", ESearchCase::IgnoreCase)
			|| ResultCode.Equals("AssertionFailed", ESearchCase::IgnoreCase);
	}
	return false;
}

FString BuildCompactWorldSnapshot()
{
	int32 ActorCount = 0;
	UWorld World = CodeMode::GetWorld();
	if (World != nullptr)
	{
		TArray<AActor> Actors;
		GetAllActorsOfClass(Actors);
		ActorCount = Actors.Num();
	}

	FString Snap = "{"
		+ CodeMode::Json::FieldStr("worldName", CodeMode::GetWorldName()) + ","
		+ CodeMode::Json::FieldStr("worldType", CodeMode::GetWorldType()) + ","
		+ CodeMode::Json::FieldInt("actorCount", ActorCount);
#if EDITOR
	Snap += ","
		+ CodeMode::Json::FieldStr("levelName", CodeMode::Editor::GetCurrentLevelName()) + ","
		+ CodeMode::Json::FieldInt("undoQueueLength", CodeMode::Editor::GetUndoQueueLength()) + ","
		+ CodeMode::Json::FieldInt("selectedActorCount", CodeMode::Editor::GetSelectedActors().Num()) + ","
		+ CodeMode::Json::FieldInt("dirtyPackageCount", CodeMode::Editor::GetDirtyPackageNames().Num());
#endif
	Snap += "}";
	return Snap;
}

void EmitCheckpoint(const FString& CheckpointPath, const FString& EventJson)
{
	if (!CheckpointPath.IsEmpty())
	{
		CodeMode::AppendJsonlCheckpoint(CheckpointPath, EventJson);
	}
}

FString Main()
{
	FString InputRaw = CodeMode::GetInputJson();
	if (InputRaw.TrimStartAndEnd().IsEmpty())
	{
		Throw("RunCodeModeSuite: Empty shard InputJson.");
	}

	FString ShardId = CodeMode::Json::GetString(InputRaw, "shardId", "shard-0");
	FString Tier = CodeMode::Json::GetString(InputRaw, "tier", "Shared");
	FString CheckpointPath = CodeMode::Json::GetString(InputRaw, "checkpointPath", "checkpoints/" + ShardId + ".jsonl");
	FString ChecksPath = CodeMode::Json::GetString(InputRaw, "checksPath", "checks/checks_" + ShardId + ".jsonl");
	bool bBaseline = CodeMode::Json::GetBool(InputRaw, "baseline", false);
	bool bWithScreenshots = CodeMode::Json::GetBool(InputRaw, "withScreenshots", false);
	bool bReuseFixture = CodeMode::Json::GetBool(InputRaw, "reuseFixture", true);
	FString SmokeCrashFile = CodeMode::Json::GetString(InputRaw, "smokeCrashFile", "");
	FString SmokeHangFile = CodeMode::Json::GetString(InputRaw, "smokeHangFile", "");

	TArray<FString> Files = CodeMode::Json::GetStringArray(InputRaw, "files");
	if (Files.Num() == 0)
	{
		Throw("RunCodeModeSuite: Missing or empty 'files' array in shard InputJson.");
	}

	// Emit worker_ready sentinel immediately
	EmitCheckpoint(CheckpointPath, "{"
		+ CodeMode::Json::FieldStr("event", "worker_ready") + ","
		+ CodeMode::Json::FieldStr("shardId", ShardId) + ","
		+ CodeMode::Json::FieldStr("tier", Tier) + ","
		+ CodeMode::Json::FieldInt("fileCount", Files.Num()) + ","
		+ CodeMode::Json::FieldStr("worldName", CodeMode::GetWorldName()) + ","
		+ CodeMode::Json::FieldStr("worldType", CodeMode::GetWorldType())
		+ "}");

	int32 ProcessedCount = 0;
	int32 PassedCount = 0;
	int32 FailedCount = 0;
	FString ActiveProfile = "";
	bool bActiveEnvDirty = true;
	int32 ScenariosSinceGc = 0;

	for (int32 FileIdx = 0; FileIdx < Files.Num(); ++FileIdx)
	{
		FString FileRelPath = Files[FileIdx];
		if (FileRelPath.IsEmpty())
		{
			continue;
		}

		FString CorpusPath = NormalizeCorpusRelPath(FileRelPath);
		FString SourceText = CodeMode::ReadCorpusFile(CorpusPath);
		CodeMode::Topics::FTopicInfo Meta = CodeMode::Topics::ParseHeader(SourceText);
		FString Status = Meta.Status.IsEmpty() ? "Unknown" : Meta.Status;
		FString Access = Meta.Access.IsEmpty() ? "ReadOnly" : Meta.Access;
		FString ExpectedOutcome = Meta.ExpectedOutcome.IsEmpty() ? "ExecPassed" : Meta.ExpectedOutcome;
		bool bEmptyResultAllowed = HasTopic(Meta, "EmptyResultAllowed");
		FString Body = CodeMode::Topics::ExtractActiveBody(SourceText, 0);
		bool bFullSource = DetectFullSourceBody(Body);
		FString Profile = ResolveFixtureProfile(Tier, Meta, Body);
		bool bMutate = Access.Equals("Mutate", ESearchCase::IgnoreCase);
		bool bIsNegative = Meta.bIsNegative
			|| (!ExpectedOutcome.IsEmpty() && !ExpectedOutcome.Equals("ExecPassed", ESearchCase::IgnoreCase));
		bool bUseCompileOnly = bBaseline && Status.Equals("PendingBind", ESearchCase::IgnoreCase);

		// 1. fixture_start
		EmitCheckpoint(CheckpointPath, "{"
			+ CodeMode::Json::FieldStr("event", "fixture_start") + ","
			+ CodeMode::Json::FieldStr("shardId", ShardId) + ","
			+ CodeMode::Json::FieldStr("file", FileRelPath) + ","
			+ CodeMode::Json::FieldStr("profile", Profile) + ","
			+ CodeMode::Json::FieldStr("status", Status)
			+ "}");

		bool bCanReuseFixture = bReuseFixture
			&& !bMutate
			&& !bIsNegative
			&& !bActiveEnvDirty
			&& !ActiveProfile.IsEmpty()
			&& ActiveProfile.Equals(Profile, ESearchCase::IgnoreCase);
		if (bCanReuseFixture)
		{
			CodeMode::Session::Clear();
		}
		else
		{
			if (!ActiveProfile.IsEmpty())
			{
				TeardownFixtureProfile(Tier, ActiveProfile);
				ActiveProfile = "";
				bActiveEnvDirty = true;
				ScenariosSinceGc = 0;
			}
			SetupFixtureProfile(Tier, Profile);
			ActiveProfile = Profile;
			bActiveEnvDirty = false;
		}

		int32 UndoBefore = 0;
		FString PreSnapJson = "";
#if EDITOR
		if (bMutate)
		{
			CodeMode::Editor::ResetTransactions();
			UndoBefore = CodeMode::Editor::GetUndoQueueLength();
			PreSnapJson = BuildCompactWorldSnapshot();
		}
#endif

		// 2. fixture_ready
		EmitCheckpoint(CheckpointPath, "{"
			+ CodeMode::Json::FieldStr("event", "fixture_ready") + ","
			+ CodeMode::Json::FieldStr("shardId", ShardId) + ","
			+ CodeMode::Json::FieldStr("file", FileRelPath) + ","
			+ CodeMode::Json::FieldStr("profile", Profile) + ","
			+ CodeMode::Json::FieldBool("reused", bCanReuseFixture)
			+ "}");

		// 3. scenario_start
		EmitCheckpoint(CheckpointPath, "{"
			+ CodeMode::Json::FieldStr("event", "scenario_start") + ","
			+ CodeMode::Json::FieldStr("shardId", ShardId) + ","
			+ CodeMode::Json::FieldStr("file", FileRelPath) + ","
			+ CodeMode::Json::FieldStr("status", Status) + ","
			+ CodeMode::Json::FieldStr("access", Access) + ","
			+ CodeMode::Json::FieldStr("expectedOutcome", ExpectedOutcome) + ","
			+ CodeMode::Json::FieldBool("compileOnly", bUseCompileOnly)
			+ "}");

		// Controlled smoke hooks for crash/hang recovery verification
		if (!SmokeCrashFile.IsEmpty() && FileRelPath.Equals(SmokeCrashFile, ESearchCase::IgnoreCase))
		{
			Throw("CodeModeSmokeCrashHook: intentional fatal crash for " + FileRelPath);
		}
		if (!SmokeHangFile.IsEmpty() && FileRelPath.Equals(SmokeHangFile, ESearchCase::IgnoreCase))
		{
			int64 HangSpin = 0;
			while (true)
			{
				HangSpin += 1;
			}
		}

		// 4. Execute scenario (NEVER bCompileOnly for SupportedNow!)
		FString ChildResultRaw;
		if (SourceText.IsEmpty())
		{
			ChildResultRaw = "{"
				+ CodeMode::Json::FieldBool("bSucceeded", false) + ","
				+ CodeMode::Json::FieldStr("resultCode", "InvalidRequest") + ","
				+ CodeMode::Json::FieldStr("errorMessage", "Corpus file could not be read: " + CorpusPath) + ","
				+ CodeMode::Json::FieldInt("failedCheckCount", 0) + ","
				+ CodeMode::Json::FieldInt("lingeringExternalRefCount", 0)
				+ "}";
		}
		else if (bUseCompileOnly)
		{
			ChildResultRaw = CodeMode::EvalCompileOnly(Body, bFullSource);
		}
		else
		{
			ChildResultRaw = CodeMode::EvalSnippet(Body, bFullSource, bMutate, "", 3000, 500000);
		}

		bool bChildSucceeded = CodeMode::Json::GetBool(ChildResultRaw, "bSucceeded", false);
		FString ResultCode = CodeMode::Json::GetString(ChildResultRaw, "resultCode", "InvalidResultJson");
		int32 FailedCheckCount = CodeMode::Json::GetInt(ChildResultRaw, "failedCheckCount", 0);
		int32 LingeringRefs = CodeMode::Json::GetInt(ChildResultRaw, "lingeringExternalRefCount", 0);
		FString ResultPayload = CodeMode::Json::GetString(ChildResultRaw, "resultPayload", "");
		float64 TotalMs = CodeMode::Json::GetFloat(ChildResultRaw, "totalMs", 0.0);
		bool bHasLogs = CodeMode::Json::HasNonEmptyArray(ChildResultRaw, "capturedLogs");
		bool bHasChecks = CodeMode::Json::HasNonEmptyArray(ChildResultRaw, "checks");

		// 5. Evaluate outcome honestly
		FString Outcome = "ExecFailed";
		bool bScenarioPassed = false;
		bool bUndoVerified = false;
		FString PostSnapJson = "";
		FString UndoSnapJson = "";
		FString ScreenshotInfoJson = "";

		if (bUseCompileOnly)
		{
			if (bChildSucceeded)
			{
				Outcome = "CompilePassed";
				bScenarioPassed = true;
			}
			else
			{
				Outcome = ResultCode;
				bScenarioPassed = false;
			}
		}
		else if (bIsNegative)
		{
			if (!bChildSucceeded && MatchesNegativeOutcome(ExpectedOutcome, Meta.bIsNegative, ResultCode))
			{
				Outcome = "NegativeMatched";
				bScenarioPassed = true;
			}
			else
			{
				Outcome = bChildSucceeded ? "NegativeUnexpectedPass" : "NegativeMismatch";
				bScenarioPassed = false;
			}
		}
		else
		{
			bool bNeedsObservableOutput = !bEmptyResultAllowed && !bMutate;
			bool bHasObservableOutput = !ResultPayload.TrimStartAndEnd().IsEmpty() || bHasLogs || bHasChecks;
			if (!bChildSucceeded)
			{
				Outcome = ResultCode;
				bScenarioPassed = false;
			}
			else if (FailedCheckCount > 0)
			{
				Outcome = "AssertionFailed";
				bScenarioPassed = false;
			}
			else if (LingeringRefs > 0)
			{
				Outcome = "LeakDetected";
				bScenarioPassed = false;
			}
			else if (bNeedsObservableOutput && !bHasObservableOutput)
			{
				Outcome = "EmptyResult";
				bScenarioPassed = false;
			}
			else
			{
				Outcome = "ExecPassed";
				bScenarioPassed = true;
			}

#if EDITOR
			if (bMutate)
			{
				PostSnapJson = BuildCompactWorldSnapshot();
				if (bScenarioPassed)
				{
					int32 UndoAfter = CodeMode::Editor::GetUndoQueueLength();
					if (UndoAfter > UndoBefore)
					{
						bUndoVerified = CodeMode::Editor::Undo();
						UndoSnapJson = BuildCompactWorldSnapshot();
						if (!bUndoVerified)
						{
							Outcome = "UndoFailed";
							bScenarioPassed = false;
						}
					}
					else
					{
						bUndoVerified = true;
					}
				}
			}

			if (bWithScreenshots && (!bScenarioPassed || bMutate))
			{
				FString ShotRelPath = "screenshots/" + SanitizeArtifactSlug(FileRelPath) + ".png";
				ScreenshotInfoJson = CodeMode::Editor::CaptureViewportScreenshot(ShotRelPath);
			}
#endif
		}

		// Save snapshot artifact for runtime failures and executed Mutate runs
		// (skip CompileFailed / PreprocessFailed since the script never touched the world)
		bool bCompileOrPreprocessOnly = bUseCompileOnly
			|| ResultCode.Equals("CompileFailed", ESearchCase::IgnoreCase)
			|| ResultCode.Equals("PreprocessFailed", ESearchCase::IgnoreCase);
		FString SnapshotRelPath = "";
		if ((!bScenarioPassed || bMutate) && !bCompileOrPreprocessOnly)
		{
			FString EffectivePost = PostSnapJson.IsEmpty() ? BuildCompactWorldSnapshot() : PostSnapJson;
			FString SnapArtifact = "{"
				+ CodeMode::Json::FieldStr("file", FileRelPath) + ","
				+ CodeMode::Json::FieldStr("outcome", Outcome) + ","
				+ CodeMode::Json::FieldStr("resultCode", ResultCode) + ","
				+ CodeMode::Json::FieldBool("undoVerified", bUndoVerified) + ","
				+ CodeMode::Json::FieldRaw("post", EffectivePost);
			if (!PreSnapJson.IsEmpty())
			{
				SnapArtifact += "," + CodeMode::Json::FieldRaw("pre", PreSnapJson);
			}
			if (!UndoSnapJson.IsEmpty())
			{
				SnapArtifact += "," + CodeMode::Json::FieldRaw("afterUndo", UndoSnapJson);
			}
			if (!ScreenshotInfoJson.IsEmpty())
			{
				SnapArtifact += "," + CodeMode::Json::FieldRaw("screenshot", ScreenshotInfoJson);
			}
			SnapArtifact += "}";
			SnapshotRelPath = "snapshots/" + SanitizeArtifactSlug(FileRelPath) + ".json";
			CodeMode::WriteArtifact(SnapshotRelPath, SnapArtifact);
		}

		ProcessedCount += 1;
		if (bScenarioPassed)
		{
			PassedCount += 1;
		}
		else
		{
			FailedCount += 1;
		}

		// 6. scenario_end
		FString EndEv = "{"
			+ CodeMode::Json::FieldStr("event", "scenario_end") + ","
			+ CodeMode::Json::FieldStr("shardId", ShardId) + ","
			+ CodeMode::Json::FieldStr("file", FileRelPath) + ","
			+ CodeMode::Json::FieldStr("status", Status) + ","
			+ CodeMode::Json::FieldStr("profile", Profile) + ","
			+ CodeMode::Json::FieldStr("access", Access) + ","
			+ CodeMode::Json::FieldStr("expectedOutcome", ExpectedOutcome) + ","
			+ CodeMode::Json::FieldBool("compileOnly", bUseCompileOnly) + ","
			+ CodeMode::Json::FieldStr("outcome", Outcome) + ","
			+ CodeMode::Json::FieldBool("passed", bScenarioPassed) + ","
			+ CodeMode::Json::FieldStr("resultCode", ResultCode) + ","
			+ CodeMode::Json::FieldFloat("totalMs", TotalMs) + ","
			+ CodeMode::Json::FieldBool("undoVerified", bUndoVerified) + ","
			+ CodeMode::Json::FieldRaw("caps", CodeMode::Json::StringArray(Meta.CapTags));
		if (!SnapshotRelPath.IsEmpty())
		{
			EndEv += "," + CodeMode::Json::FieldStr("snapshotArtifact", SnapshotRelPath);
		}
		if (!ScreenshotInfoJson.IsEmpty())
		{
			EndEv += "," + CodeMode::Json::FieldRaw("screenshotInfo", ScreenshotInfoJson);
		}
		if (!ChildResultRaw.IsEmpty() && ChildResultRaw.StartsWith("{", ESearchCase::CaseSensitive))
		{
			// Keep checkpoint JSONL compact (~1KB/scenario instead of 500KB Stage-5 dumps)
			// so multi-thousand-scenario runs stay under ~5MB on disk and aggregate in <1s.
			FString ErrMsg = CodeMode::Json::GetString(ChildResultRaw, "errorMessage", "");
			FString ExcMsg = CodeMode::Json::GetString(ChildResultRaw, "exceptionMessage", "");
			FString FirstDiag = CodeMode::Json::GetString(ChildResultRaw, "message", "");
			if (FirstDiag.Len() > 260)
			{
				FirstDiag = FirstDiag.Left(260);
			}
			int32 NewLinePos = FirstDiag.Find("\n", ESearchCase::CaseSensitive);
			if (NewLinePos >= 0)
			{
				FirstDiag = FirstDiag.Left(NewLinePos);
			}
			FString CompactRes = "{"
				+ CodeMode::Json::FieldBool("bSucceeded", bChildSucceeded) + ","
				+ CodeMode::Json::FieldStr("resultCode", ResultCode) + ","
				+ CodeMode::Json::FieldStr("errorMessage", ErrMsg.Len() > 240 ? ErrMsg.Left(240) : ErrMsg) + ","
				+ CodeMode::Json::FieldStr("exceptionMessage", ExcMsg.Len() > 240 ? ExcMsg.Left(240) : ExcMsg) + ","
				+ CodeMode::Json::FieldInt("failedCheckCount", FailedCheckCount) + ","
				+ CodeMode::Json::FieldInt("lingeringExternalRefCount", LingeringRefs) + ","
				+ CodeMode::Json::FieldRaw("diagnostics", FirstDiag.IsEmpty() ? "[]" : ("[{" + CodeMode::Json::FieldStr("message", FirstDiag) + "}]"))
				+ "}";
			EndEv += "," + CodeMode::Json::FieldRaw("result", CompactRes);
		}
		EndEv += "}";
		EmitCheckpoint(CheckpointPath, EndEv);

		// 7. Append check record to shard checks JSONL
		if (!ChecksPath.IsEmpty())
		{
			FString CheckRec = "{"
				+ CodeMode::Json::FieldStr("shardId", ShardId) + ","
				+ CodeMode::Json::FieldStr("tier", Tier) + ","
				+ CodeMode::Json::FieldStr("file", FileRelPath) + ","
				+ CodeMode::Json::FieldStr("status", Status) + ","
				+ CodeMode::Json::FieldStr("profile", Profile) + ","
				+ CodeMode::Json::FieldStr("outcome", Outcome) + ","
				+ CodeMode::Json::FieldBool("passed", bScenarioPassed) + ","
				+ CodeMode::Json::FieldStr("resultCode", ResultCode) + ","
				+ CodeMode::Json::FieldFloat("totalMs", TotalMs) + ","
				+ CodeMode::Json::FieldInt("failedCheckCount", FailedCheckCount) + ","
				+ CodeMode::Json::FieldInt("lingeringExternalRefCount", LingeringRefs)
				+ "}";
			CodeMode::AppendJsonlCheckpoint(ChecksPath, CheckRec);
		}

		// 8. Smart teardown & emit teardown_end
		CodeMode::Session::Clear();
		bool bNeedsFullTeardown = !bReuseFixture
			|| (!bCompileOrPreprocessOnly && (bMutate || bIsNegative || !bScenarioPassed));
		if (bNeedsFullTeardown)
		{
			TeardownFixtureProfile(Tier, Profile);
			ActiveProfile = "";
			bActiveEnvDirty = true;
			ScenariosSinceGc = 0;
		}
		else
		{
			ScenariosSinceGc += 1;
			if (ScenariosSinceGc >= 40)
			{
				CodeMode::CollectGarbage();
				ScenariosSinceGc = 0;
			}
		}
		EmitCheckpoint(CheckpointPath, "{"
			+ CodeMode::Json::FieldStr("event", "teardown_end") + ","
			+ CodeMode::Json::FieldStr("shardId", ShardId) + ","
			+ CodeMode::Json::FieldStr("file", FileRelPath)
			+ "}");
	}

	// Ensure every shard ends with zero dirty packages and clean GC
	if (!ActiveProfile.IsEmpty())
	{
		TeardownFixtureProfile(Tier, ActiveProfile);
		ActiveProfile = "";
		bActiveEnvDirty = true;
	}

	// Emit shard_complete sentinel
	FString CompleteEv = "{"
		+ CodeMode::Json::FieldStr("event", "shard_complete") + ","
		+ CodeMode::Json::FieldStr("shardId", ShardId) + ","
		+ CodeMode::Json::FieldStr("tier", Tier) + ","
		+ CodeMode::Json::FieldInt("processed", ProcessedCount) + ","
		+ CodeMode::Json::FieldInt("passed", PassedCount) + ","
		+ CodeMode::Json::FieldInt("failed", FailedCount) + ","
		+ CodeMode::Json::FieldFloat("elapsedMs", CodeMode::GetElapsedMs())
		+ "}";
	EmitCheckpoint(CheckpointPath, CompleteEv);

	return CompleteEv;
}
