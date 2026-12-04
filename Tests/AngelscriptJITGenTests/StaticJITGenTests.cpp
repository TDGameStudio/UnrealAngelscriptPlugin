/*
   AngelscriptJITGenTests — isolated StaticJIT generation test module.
   Never compiles generated .jit.cpp files; generates dual-backend (Bytecode + TypedAST)
   artifacts from the unified AngelscriptTestCore corpus into AngelscriptJITRunTests/Generated/
   and writes JITGenManifest.json for handoff to AngelscriptJITRunTests.
*/

#include "TestHarness.h"
#include "JITTestSuiteCatalog.h"

#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptSettings.h"
#include "StaticJIT/AngelscriptJITGeneratedFileStore.h"
#include "StaticJIT/AngelscriptJITGeneration.h"
#include "StaticJIT/AngelscriptStaticJITGenerationProfile.h"
#include "StaticJIT/AngelscriptStaticJITGenerationSnapshot.h"
#include "StaticJIT/AngelscriptStaticJITGenerator.h"
#include "StaticJIT/TypedASTJIT/AngelscriptTypedASTJITExecutionProfile.h"

#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Policies/PrettyJsonPrintPolicy.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

#include "StartAngelscriptHeaders.h"
#include "as_scriptengine.h"
#include "as_module.h"
#include "EndAngelscriptHeaders.h"

namespace StaticJITGenTestsPrivate
{
	struct FCompiledSuiteOwner
	{
		TUniquePtr<FAngelscriptEngine> Engine;
		TArray<asIScriptModule*> Modules;
		TArray<FString> CaseIds;
		FString ScriptRoot;

		~FCompiledSuiteOwner()
		{
			if (Engine.IsValid())
			{
				Engine->Shutdown();
				Engine.Reset();
			}
		}

		bool CompileCuratedSuite(
			const TCHAR* PackageName,
			FString& OutError,
			FAngelscriptStaticJITBackendId BackendId = FAngelscriptStaticJITBackendId::Bytecode())
		{
			if (!AngelscriptJITTestCatalog::MaterializeSharedScriptsToDisk(ScriptRoot, CaseIds, OutError))
			{
				return false;
			}
			FAngelscriptStaticJITGenerationProfile GenProfile;
			if (!FAngelscriptStaticJITGenerationProfile::TryCreate(
				BackendId,
				EAngelscriptJITTargetProfile::GameDevelopment,
				GenProfile,
				&OutError))
			{
				return false;
			}
			FAngelscriptEngineConfig EngineConfig;
			GenProfile.ApplyToEngineConfig(EngineConfig);
			Engine = MakeUnique<FAngelscriptEngine>(EngineConfig, FAngelscriptEngineDependencies{});
			FAngelscriptEngineStartupRequest StartupReq{ true, true };
			StartupReq.SourceRoots.Add(ScriptRoot);
			StartupReq.ScriptPackageName = PackageName;
			Engine->Start(StartupReq);
			if (!Engine->IsReady())
			{
				OutError = Engine->GetDiagnostic();
				return false;
			}
			asIScriptEngine* RawEngine = Engine->GetScriptEngine();
			if (RawEngine == nullptr)
			{
				OutError = TEXT("GetScriptEngine returned null.");
				return false;
			}
			const asUINT Count = RawEngine->GetModuleCount();
			for (asUINT Idx = 0; Idx < Count; ++Idx)
			{
				if (asIScriptModule* Mod = RawEngine->GetModuleByIndex(Idx))
				{
					if (Mod->GetFunctionCount() > 0)
					{
						Modules.Add(Mod);
					}
				}
			}
			return !Modules.IsEmpty();
		}
	};

	static FAngelscriptJITProviderGenerationSettings MakeProviderSettings(
		const TCHAR* ProviderName,
		const TCHAR* CppNamespace,
		const TCHAR* SeedTag)
	{
		FAngelscriptJITProviderGenerationSettings Settings;
		Settings.TargetProfile = EAngelscriptJITTargetProfile::GameDevelopment;
		Settings.ProviderName = ProviderName;
		Settings.OwnerModuleName = TEXT("AngelscriptJITRunTests");
		Settings.CppNamespace = CppNamespace;
		Settings.bEmitDebugMetadata = true;

		const TArray<FString> IdInputs = { FString(ProviderName), FString(CppNamespace), FString(SeedTag) };
		Settings.ProviderId.Hash = FAngelscriptJITTargetProfiles::BuildNativeEnvironmentFingerprint(
			Settings.TargetProfile, IdInputs);
		Settings.ArtifactProfile.Hash = FAngelscriptJITTargetProfiles::BuildNativeEnvironmentFingerprint(
			Settings.TargetProfile, { TEXT("AngelscriptJITRunTests"), FString(CppNamespace) });
		Settings.NativeEnvironmentFingerprint =
			FAngelscriptJITTargetProfiles::BuildCurrentNativeEnvironmentFingerprint(Settings.TargetProfile);

		Settings.KnownNativeCallModules.Add(FName(TEXT("Core")));
		Settings.KnownNativeCallModules.Add(FName(TEXT("CoreUObject")));
		Settings.KnownNativeCallModules.Add(FName(TEXT("Engine")));
		Settings.KnownNativeCallModules.Add(FName(TEXT("AngelscriptCore")));
		Settings.KnownNativeCallModules.Add(FName(TEXT("AngelscriptRuntime")));
		Settings.KnownNativeCallModules.Add(FName(TEXT("AngelscriptTestCore")));
		Settings.PublicNativeCallDependencyModules = Settings.KnownNativeCallModules;
		return Settings;
	}

	static bool GenerateForBackend(
		const FCompiledSuiteOwner& Suite,
		const FAngelscriptStaticJITBackendId& BackendId,
		const FAngelscriptJITProviderGenerationSettings& Settings,
		FAngelscriptStaticJITGeneratorOutput& OutOutput,
		FString& OutError)
	{
		if (!RegisterAngelscriptBytecodeJITBackend(&OutError))
		{
			return false;
		}
		if (BackendId == FAngelscriptStaticJITBackendId::TypedAST()
			&& !RegisterAngelscriptTypedASTJITBackend(&OutError))
		{
			return false;
		}

		FAngelscriptStaticJITProviderGenerationRequest Req;
		Req.BackendId = BackendId;
		Req.Settings = Settings;
		Req.GenerationSnapshot = Suite.Engine->GetStaticJITGenerationSnapshot();
		if (Req.GenerationSnapshot.IsValid())
		{
			Req.Settings.ArtifactProfile = Req.GenerationSnapshot->ArtifactProfile;
		}
		if (BackendId == FAngelscriptStaticJITBackendId::TypedAST())
		{
			BuildAngelscriptTypedASTJITGenerationCapabilityProfile(
				EAngelscriptTypedASTJITDirectCapability::None,
				Req.TypedASTJITCapabilityProfile,
				&OutError);
			BuildAngelscriptTypedASTJITExecutionRequirementsSnapshot(
				EAngelscriptTypedASTJITDirectCapability::None,
				Req.TypedASTJITExecutionRequirements,
				&OutError);
			Req.CaptureProfile = Req.GenerationSnapshot.IsValid()
				? Req.GenerationSnapshot->CaptureProfile
				: EAngelscriptStaticJITCaptureProfile::VerifiedCanonicalAST;
		}
		else
		{
			Req.CaptureProfile = Req.GenerationSnapshot.IsValid()
				? Req.GenerationSnapshot->CaptureProfile
				: EAngelscriptStaticJITCaptureProfile::Bytecode;
		}
		Req.CompiledSourceGraph = MakeArrayView(Suite.Modules);
		Req.EmitModuleSet = MakeArrayView(Suite.Modules);
		return GenerateStaticJITProviderArtifacts(Req, OutOutput, &OutError);
	}

	static int32 CountTypedASTHits(const FAngelscriptStaticJITGeneratorOutput& Output)
	{
		int32 Hits = 0;
		for (const FAngelscriptStaticJITFunctionResult& Fn : Output.Functions)
		{
			if (Fn.Disposition == EAngelscriptStaticJITFunctionDisposition::Emitted
				&& Fn.ActualBackendId == FAngelscriptStaticJITBackendId::TypedAST())
			{
				++Hits;
			}
		}
		return Hits;
	}
}

TEST_CASE("AngelscriptJITGen.StaticJIT.GenerateDualBackendsAndWriteHandoffManifest", "[JITGen][StaticJIT]")
{
	StaticJITGenTestsPrivate::FCompiledSuiteOwner Suite;
	FString CompileError;
	const bool bCompiled = Suite.CompileCuratedSuite(TEXT("/Script/AngelscriptJITTestSuite"), CompileError);
	INFO(TCHAR_TO_UTF8(*CompileError));
	REQUIRE(bCompiled);
	REQUIRE(Suite.Modules.Num() >= 6);

	int32 TotalScriptFunctions = 0;
	for (asIScriptModule* Mod : Suite.Modules)
	{
		TotalScriptFunctions += static_cast<int32>(Mod->GetFunctionCount());
	}
	REQUIRE(TotalScriptFunctions > 0);

	// 1. Generate BytecodeJIT provider in namespace ASJIT_Bytecode
	const FAngelscriptJITProviderGenerationSettings BcSettings =
		StaticJITGenTestsPrivate::MakeProviderSettings(
			AngelscriptJITTestCatalog::GetBytecodeProviderName(),
			AngelscriptJITTestCatalog::GetBytecodeNamespace(),
			TEXT("Bytecode"));
	FAngelscriptStaticJITGeneratorOutput BcOutput;
	FString BcError;
	const bool bBcOk = StaticJITGenTestsPrivate::GenerateForBackend(
		Suite, FAngelscriptStaticJITBackendId::Bytecode(), BcSettings, BcOutput, BcError);
	INFO(TCHAR_TO_UTF8(*BcError));
	REQUIRE(bBcOk);
	REQUIRE(BcOutput.bHasProviderOutput);
	int32 BcFallbackToVMCount = 0;
	int32 BcFallbackWithDetailCount = 0;
	for (const FAngelscriptStaticJITFunctionResult& Rec : BcOutput.Functions)
	{
		if (Rec.Disposition == EAngelscriptStaticJITFunctionDisposition::Unsupported)
		{
			++BcFallbackToVMCount;
			if (!Rec.Detail.IsEmpty())
			{
				++BcFallbackWithDetailCount;
			}
		}
	}
	CHECK(BcFallbackToVMCount >= 1); // D6_DelegateAndEventDispatch exercises explicit FallbackToVM diagnostics
	CHECK(BcFallbackWithDetailCount >= 1);
	CHECK(BcOutput.ProviderOutput.Functions.Num() + BcFallbackToVMCount >= TotalScriptFunctions);

	// 2. Probe TypedASTJIT backend; generate & publish when active in the compile graph
	FString TypedASTProbeError;
	const bool bTypedASTAvailable = RegisterAngelscriptTypedASTJITBackend(&TypedASTProbeError);
	FAngelscriptStaticJITGeneratorOutput AstOutput;
	if (bTypedASTAvailable)
	{
		StaticJITGenTestsPrivate::FCompiledSuiteOwner AstSuite;
		FString AstCompileError;
		const bool bAstCompiled = AstSuite.CompileCuratedSuite(
			TEXT("/Script/AngelscriptJITGenTypedASTSuite"),
			AstCompileError,
			FAngelscriptStaticJITBackendId::TypedAST());
		INFO(TCHAR_TO_UTF8(*AstCompileError));
		REQUIRE(bAstCompiled);

		const FAngelscriptJITProviderGenerationSettings AstSettings =
			StaticJITGenTestsPrivate::MakeProviderSettings(
				AngelscriptJITTestCatalog::GetTypedASTProviderName(),
				AngelscriptJITTestCatalog::GetTypedASTNamespace(),
				TEXT("TypedAST"));
		FString AstError;
		const bool bAstOk = StaticJITGenTestsPrivate::GenerateForBackend(
			AstSuite, FAngelscriptStaticJITBackendId::TypedAST(), AstSettings, AstOutput, AstError);
		INFO(TCHAR_TO_UTF8(*AstError));
		REQUIRE(bAstOk);
		REQUIRE(AstOutput.bHasProviderOutput);
		CHECK(AstOutput.ProviderOutput.Functions.Num() == BcOutput.ProviderOutput.Functions.Num());
	}

	// 3. Verify namespace isolation & macro cleanup in generated C++ files
	auto VerifyNamespaceIsolation = [](const FAngelscriptJITGenerationOutput& Out, const TCHAR* ExpectedNs)
	{
		const FString OpenNs = FString::Printf(TEXT("namespace %s"), ExpectedNs);
		bool bCheckedHeader = false;
		bool bCheckedProvider = false;
		int32 ModuleSourceCount = 0;
		for (const FAngelscriptJITGeneratedFile& File : Out.Files)
		{
			if (File.Kind == EAngelscriptJITGeneratedFileKind::ProviderHeader)
			{
				bCheckedHeader = true;
				CHECK(File.Content.Contains(OpenNs));
				CHECK(File.Content.Contains(TEXT("GetGeneratedAngelscriptJITProviderView()")));
			}
			else if (File.Kind == EAngelscriptJITGeneratedFileKind::ProviderSource)
			{
				bCheckedProvider = true;
				CHECK(File.Content.Contains(OpenNs));
			}
			else if (File.Kind == EAngelscriptJITGeneratedFileKind::ModuleSource)
			{
				++ModuleSourceCount;
				CHECK(File.Content.Contains(OpenNs));
				CHECK(File.Content.Contains(TEXT("#undef SCRIPT_DEBUG_FILENAME")));
			}
		}
		CHECK(bCheckedHeader);
		CHECK(bCheckedProvider);
		CHECK(ModuleSourceCount >= 6);
	};
	VerifyNamespaceIsolation(BcOutput.ProviderOutput, AngelscriptJITTestCatalog::GetBytecodeNamespace());
	if (bTypedASTAvailable)
	{
		VerifyNamespaceIsolation(AstOutput.ProviderOutput, AngelscriptJITTestCatalog::GetTypedASTNamespace());
	}

	// 4. Publish providers incrementally to AngelscriptJITRunTests/Generated/{Bytecode,TypedAST}/
	const FString BcDir = AngelscriptJITTestCatalog::ResolveBytecodeGeneratedDir();
	const FString AstDir = AngelscriptJITTestCatalog::ResolveTypedASTGeneratedDir();
	IFileManager::Get().MakeDirectory(*BcDir, true);

	const FAngelscriptJITGeneratedFilePublication BcPub1 =
		FAngelscriptJITGeneratedFileStore::Publish(BcDir, BcOutput.ProviderOutput);
	INFO(TCHAR_TO_UTF8(*BcPub1.Error));
	REQUIRE(BcPub1.bSuccess);

	FAngelscriptJITGeneratedFilePublication AstPub1;
	bool bRemovedStaleTypedAST = false;
	if (bTypedASTAvailable)
	{
		IFileManager::Get().MakeDirectory(*AstDir, true);
		AstPub1 = FAngelscriptJITGeneratedFileStore::Publish(AstDir, AstOutput.ProviderOutput);
		INFO(TCHAR_TO_UTF8(*AstPub1.Error));
		REQUIRE(AstPub1.bSuccess);
	}
	else if (IFileManager::Get().DirectoryExists(*AstDir))
	{
		TArray<FString> StaleFiles;
		IFileManager::Get().FindFilesRecursive(StaleFiles, *AstDir, TEXT("*"), true, false);
		for (const FString& Stale : StaleFiles)
		{
			if (IFileManager::Get().Delete(*Stale, false, true, true))
			{
				bRemovedStaleTypedAST = true;
			}
		}
	}

	// 5. Verify idempotent second publish (0 files written, 100% unchanged -> zero UBT churn!)
	const FAngelscriptJITGeneratedFilePublication BcPub2 =
		FAngelscriptJITGeneratedFileStore::Publish(BcDir, BcOutput.ProviderOutput);
	REQUIRE(BcPub2.bSuccess);
	CHECK(BcPub2.WrittenFiles.IsEmpty());
	CHECK(BcPub2.RemovedFiles.IsEmpty());
	CHECK(BcPub2.UnchangedFiles.Num() == BcOutput.ProviderOutput.Files.Num());

	if (bTypedASTAvailable)
	{
		const FAngelscriptJITGeneratedFilePublication AstPub2 =
			FAngelscriptJITGeneratedFileStore::Publish(AstDir, AstOutput.ProviderOutput);
		REQUIRE(AstPub2.bSuccess);
		CHECK(AstPub2.WrittenFiles.IsEmpty());
		CHECK(AstPub2.RemovedFiles.IsEmpty());
		CHECK(AstPub2.UnchangedFiles.Num() == AstOutput.ProviderOutput.Files.Num());
	}

	// 6. Write handoff manifest JITGenManifest.json for RunJITTests.ps1 & AngelscriptJITRunTests
	const bool bAnyFileChanged = !BcPub1.WrittenFiles.IsEmpty()
		|| !BcPub1.RemovedFiles.IsEmpty()
		|| !AstPub1.WrittenFiles.IsEmpty()
		|| !AstPub1.RemovedFiles.IsEmpty()
		|| bRemovedStaleTypedAST;

	const int32 TypedASTHits = bTypedASTAvailable ? StaticJITGenTestsPrivate::CountTypedASTHits(AstOutput) : 0;
	if (bTypedASTAvailable)
	{
		// Final Wave 4 gate: >= 90% of functions in the expanded 11-dimension suite must hit TypedASTJIT natively.
		const double HitPct = AstOutput.ProviderOutput.Functions.Num() > 0
			? (100.0 * static_cast<double>(TypedASTHits) / static_cast<double>(AstOutput.ProviderOutput.Functions.Num()))
			: 0.0;
		INFO("TypedASTHits=" << TypedASTHits << "/" << AstOutput.ProviderOutput.Functions.Num() << " (" << HitPct << "%)");
		CHECK(TypedASTHits >= 60);
		CHECK(HitPct >= 90.0);
	}
	TSharedRef<FJsonObject> Manifest = MakeShared<FJsonObject>();
	Manifest->SetBoolField(TEXT("bAnyFileChanged"), bAnyFileChanged);
	Manifest->SetBoolField(TEXT("typedASTAvailable"), bTypedASTAvailable);
	if (!bTypedASTAvailable)
	{
		Manifest->SetStringField(TEXT("typedASTUnavailableReason"), TypedASTProbeError);
	}
	Manifest->SetStringField(TEXT("bytecodeProviderId"), BcOutput.ProviderOutput.ProviderId.Hash.ToHexString());
	Manifest->SetStringField(TEXT("typedASTProviderId"),
		bTypedASTAvailable ? AstOutput.ProviderOutput.ProviderId.Hash.ToHexString() : FString());
	Manifest->SetNumberField(TEXT("bytecodeFunctionCount"), BcOutput.ProviderOutput.Functions.Num());
	Manifest->SetNumberField(TEXT("typedASTFunctionCount"),
		bTypedASTAvailable ? AstOutput.ProviderOutput.Functions.Num() : 0);
	Manifest->SetNumberField(TEXT("typedASTHitCount"), TypedASTHits);
	Manifest->SetNumberField(TEXT("bytecodeWrittenCount"), BcPub1.WrittenFiles.Num());
	Manifest->SetNumberField(TEXT("typedASTWrittenCount"), AstPub1.WrittenFiles.Num());

	TArray<TSharedPtr<FJsonValue>> CaseArray;
	for (const FString& Id : Suite.CaseIds)
	{
		CaseArray.Add(MakeShared<FJsonValueString>(Id));
	}
	Manifest->SetArrayField(TEXT("cases"), CaseArray);

	FString ManifestJson;
	const TSharedRef<TJsonWriter<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>> Writer =
		TJsonWriterFactory<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>::Create(&ManifestJson);
	REQUIRE(FJsonSerializer::Serialize(Manifest, Writer));

	const FString ManifestPath = AngelscriptJITTestCatalog::ResolveManifestPath();
	REQUIRE(FFileHelper::SaveStringToFile(ManifestJson, *ManifestPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));

	// 7. Write machine-readable bytecode opcode & backend coverage report JITCoverageReport.json
	{
		TMap<int32, int32> OpcodeHistogram;
		int32 TotalBytecodeInstructions = 0;
		for (asIScriptModule* Mod : Suite.Modules)
		{
			if (Mod == nullptr) continue;
			auto ScanFunc = [&](asIScriptFunction* Fn)
			{
				asUINT BcLen = 0;
				const asDWORD* Bc = Fn != nullptr ? Fn->GetByteCode(&BcLen) : nullptr;
				for (asUINT Off = 0; Bc != nullptr && Off < BcLen;)
				{
					const asEBCInstr Op = static_cast<asEBCInstr>(*reinterpret_cast<const asBYTE*>(&Bc[Off]));
					if (static_cast<int32>(Op) >= static_cast<int32>(asBC_MAXBYTECODE)) break;
					const int32 Size = asBCTypeSize[asBCInfo[Op].type];
					if (Size <= 0) break;
					OpcodeHistogram.FindOrAdd(static_cast<int32>(Op))++;
					++TotalBytecodeInstructions;
					Off += static_cast<asUINT>(Size);
				}
			};
			for (asUINT i = 0; i < Mod->GetFunctionCount(); ++i)
			{
				ScanFunc(Mod->GetFunctionByIndex(i));
			}
			for (asUINT t = 0; t < Mod->GetObjectTypeCount(); ++t)
			{
				if (asITypeInfo* TypeInfo = Mod->GetObjectTypeByIndex(t))
				{
					for (asUINT m = 0; m < TypeInfo->GetMethodCount(); ++m)
					{
						ScanFunc(TypeInfo->GetMethodByIndex(m));
					}
					for (asUINT f = 0; f < TypeInfo->GetFactoryCount(); ++f)
					{
						ScanFunc(TypeInfo->GetFactoryByIndex(f));
					}
				}
			}
		}

		TArray<TSharedPtr<FJsonValue>> CoveredOpcodes;
		TArray<TSharedPtr<FJsonValue>> UncoveredOpcodes;
		int32 ValidOpcodeCount = 0;
		for (int32 OpIdx = 0; OpIdx < static_cast<int32>(asBC_MAXBYTECODE); ++OpIdx)
		{
			const char* OpName = asBCInfo[OpIdx].name;
			if (OpName == nullptr || OpName[0] == '\0') continue;
			++ValidOpcodeCount;
			if (OpcodeHistogram.Contains(OpIdx))
			{
				CoveredOpcodes.Add(MakeShared<FJsonValueString>(UTF8_TO_TCHAR(OpName)));
			}
			else
			{
				UncoveredOpcodes.Add(MakeShared<FJsonValueString>(UTF8_TO_TCHAR(OpName)));
			}
		}

		const int32 EmittedFnCount = BcOutput.ProviderOutput.Functions.Num();
		const double OpcodeCoveragePct = ValidOpcodeCount > 0
			? (100.0 * static_cast<double>(CoveredOpcodes.Num()) / static_cast<double>(ValidOpcodeCount))
			: 0.0;
		const double TypedASTHitPct = EmittedFnCount > 0
			? (100.0 * static_cast<double>(TypedASTHits) / static_cast<double>(EmittedFnCount))
			: 0.0;

		TSharedRef<FJsonObject> CovReport = MakeShared<FJsonObject>();
		CovReport->SetNumberField(TEXT("moduleCount"), Suite.Modules.Num());
		CovReport->SetNumberField(TEXT("caseCount"), Suite.CaseIds.Num());
		CovReport->SetNumberField(TEXT("totalFunctions"), EmittedFnCount);
		CovReport->SetNumberField(TEXT("bytecodeEmittedFunctions"), EmittedFnCount);
		CovReport->SetNumberField(TEXT("typedASTHitFunctions"), TypedASTHits);
		CovReport->SetNumberField(TEXT("typedASTHitPercent"), TypedASTHitPct);
		CovReport->SetNumberField(TEXT("totalBytecodeInstructions"), TotalBytecodeInstructions);
		CovReport->SetNumberField(TEXT("coveredOpcodeCount"), CoveredOpcodes.Num());
		CovReport->SetNumberField(TEXT("totalOpcodeCount"), ValidOpcodeCount);
		CovReport->SetNumberField(TEXT("opcodeCoveragePercent"), OpcodeCoveragePct);
		CovReport->SetArrayField(TEXT("coveredOpcodes"), CoveredOpcodes);
		CovReport->SetArrayField(TEXT("uncoveredOpcodes"), UncoveredOpcodes);

		FString CovJson;
		const TSharedRef<TJsonWriter<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>> CovWriter =
			TJsonWriterFactory<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>::Create(&CovJson);
		REQUIRE(FJsonSerializer::Serialize(CovReport, CovWriter));
		const FString CovPath = AngelscriptJITTestCatalog::ResolveCoverageReportPath();
		REQUIRE(FFileHelper::SaveStringToFile(CovJson, *CovPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));
	}
}

TEST_CASE("AngelscriptJITGen.StaticJIT.CompatibleWithOptimizedByteCodeImage", "[JITGen][StaticJIT]")
{
	UAngelscriptSettings& Settings = UAngelscriptSettings::Get();
	const bool bPrevOpt = Settings.bOptimizeByteCode;
	Settings.bOptimizeByteCode = true;
	ON_SCOPE_EXIT { Settings.bOptimizeByteCode = bPrevOpt; };

	StaticJITGenTestsPrivate::FCompiledSuiteOwner Suite;
	FString CompileError;
	const bool bCompiled = Suite.CompileCuratedSuite(TEXT("/Script/AngelscriptJITOptSuite"), CompileError);
	INFO(TCHAR_TO_UTF8(*CompileError));
	REQUIRE(bCompiled);

	const FAngelscriptJITProviderGenerationSettings BcSettings =
		StaticJITGenTestsPrivate::MakeProviderSettings(
			TEXT("AngelscriptJITTests.OptimizedBytecode"),
			TEXT("ASJIT_OptBytecode"),
			TEXT("OptBytecode"));
	FAngelscriptStaticJITGeneratorOutput OptOutput;
	FString OptError;
	const bool bOk = StaticJITGenTestsPrivate::GenerateForBackend(
		Suite, FAngelscriptStaticJITBackendId::Bytecode(), BcSettings, OptOutput, OptError);
	INFO(TCHAR_TO_UTF8(*OptError));
	REQUIRE(bOk);
	CHECK(OptOutput.bHasProviderOutput);
	CHECK(OptOutput.ProviderOutput.Functions.Num() > 0);
}

TEST_CASE("AngelscriptJITGen.StaticJIT.IncrementalSingleFileDirtyPublish", "[JITGen][StaticJIT]")
{
	StaticJITGenTestsPrivate::FCompiledSuiteOwner Suite;
	FString CompileError;
	REQUIRE(Suite.CompileCuratedSuite(TEXT("/Script/AngelscriptJITIncSuite"), CompileError));

	const FAngelscriptJITProviderGenerationSettings BcSettings =
		StaticJITGenTestsPrivate::MakeProviderSettings(
			TEXT("AngelscriptJITTests.Incremental"),
			TEXT("ASJIT_Incremental"),
			TEXT("Incremental"));
	FAngelscriptStaticJITGeneratorOutput Out;
	FString GenError;
	REQUIRE(StaticJITGenTestsPrivate::GenerateForBackend(
		Suite, FAngelscriptStaticJITBackendId::Bytecode(), BcSettings, Out, GenError));
	REQUIRE(Out.bHasProviderOutput);

	const FString TempDir = FPaths::ConvertRelativePathToFull(
		AngelscriptJITTestCatalog::ResolveSharedScriptStageDir() / TEXT("incremental-publish-proof"));
	IFileManager::Get().DeleteDirectory(*TempDir, false, true);
	IFileManager::Get().MakeDirectory(*TempDir, true);
	ON_SCOPE_EXIT { IFileManager::Get().DeleteDirectory(*TempDir, false, true); };

	// Pass 1: clean publish writes all files
	const FAngelscriptJITGeneratedFilePublication Pass1 =
		FAngelscriptJITGeneratedFileStore::Publish(TempDir, Out.ProviderOutput);
	INFO(TCHAR_TO_UTF8(*Pass1.Error));
	REQUIRE(Pass1.bSuccess);
	REQUIRE(Pass1.WrittenFiles.Num() >= 5);
	REQUIRE(Pass1.UnchangedFiles.Num() == 0);

	// Pass 2: unchanged publish writes 0 files
	const FAngelscriptJITGeneratedFilePublication Pass2 =
		FAngelscriptJITGeneratedFileStore::Publish(TempDir, Out.ProviderOutput);
	INFO(TCHAR_TO_UTF8(*Pass2.Error));
	REQUIRE(Pass2.bSuccess);
	CHECK(Pass2.WrittenFiles.Num() == 0);
	CHECK(Pass2.UnchangedFiles.Num() == Pass1.WrittenFiles.Num());

	// Pass 3: dirty exactly 1 generated .jit.cpp file (keeping its generated header) -> republish rewrites ONLY that 1 file
	TArray<FString> JitFiles;
	IFileManager::Get().FindFiles(JitFiles, *(TempDir / TEXT("*.jit.cpp")), true, false);
	REQUIRE(JitFiles.Num() >= 5);
	const FString DirtyFile = TempDir / JitFiles[0];
	FString ExistingContent;
	REQUIRE(FFileHelper::LoadFileToString(ExistingContent, *DirtyFile));
	ExistingContent += TEXT("\n// incremental-dirty-marker\n");
	REQUIRE(FFileHelper::SaveStringToFile(ExistingContent, *DirtyFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));

	const FAngelscriptJITGeneratedFilePublication Pass3 =
		FAngelscriptJITGeneratedFileStore::Publish(TempDir, Out.ProviderOutput);
	INFO(TCHAR_TO_UTF8(*Pass3.Error));
	REQUIRE(Pass3.bSuccess);
	CHECK(Pass3.WrittenFiles.Num() == 1);
	CHECK(Pass3.UnchangedFiles.Num() == Pass1.WrittenFiles.Num() - 1);
}
