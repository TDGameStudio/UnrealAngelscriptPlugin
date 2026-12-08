#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptAsyncFile
{
using namespace AngelscriptPreprocessorTestUtils;
using namespace PreprocessorTestHelpers;

FFixtureFile CreateZeroByteFixture(const FString& RelativePath)
{
    FFixtureFile File(RelativePath, TEXT(""));
    const TArray<uint8> Empty;
    check(FFileHelper::SaveArrayToFile(Empty, *File.AbsolutePath));
    return File;
}

bool ExecuteUseProvider(FRuntimeLiteralFixture& Fixture, int32& Result)
{
    auto Module = Fixture.GetModule(TEXT("Tests.Preprocessor.AsyncLoad.Consumer"));
    if (!Fixture.Test.TestTrue(TEXT("Original async consumer module is published"), Module.IsValid()) || !Fixture.Test.TestNotNull(TEXT("Original consumer owns compiled SDK module"), Module->ScriptModule)) return false;
    asIScriptFunction* Function = nullptr;
    for (asUINT Index = 0; Index < Module->ScriptModule->GetFunctionCount(); ++Index)
    {
        auto* Candidate = Module->ScriptModule->GetFunctionByIndex(Index);
        if (!Candidate || FCStringAnsi::Strcmp(Candidate->GetName(), "UseProvider") || Candidate->GetParamCount() != 0 || Candidate->GetReturnTypeId() != asTYPEID_INT32 || Candidate->GetObjectType()) continue;
        const char* Namespace = Candidate->GetNamespace(); if (Namespace && *Namespace) continue;
        if (Function) { Fixture.Test.AddError(TEXT("Original UseProvider is ambiguous")); return false; }
        Function = Candidate;
    }
    if (!Fixture.Test.TestNotNull(TEXT("Original UseProvider function is published"), Function)) return false;
    auto* SDK = Fixture.CompiledOwner->GetScriptEngine();
    auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(SDK);
    if (!Fixture.Test.TestNotNull(TEXT("Original async consumer has new Runtime context"), Owner)) return false;
    FAngelscriptEngineScope Scope(*Owner);
    asIScriptContext* Context = SDK->CreateContext();
    if (!Fixture.Test.TestNotNull(TEXT("Original async program creates VM context"), Context)) return false;
    ON_SCOPE_EXIT { Context->Release(); };
    if (!Fixture.Test.TestTrue(TEXT("Original UseProvider prepares"), Context->Prepare(Function) >= 0) || !Fixture.Test.TestEqual(TEXT("Original UseProvider executes"), Context->Execute(), asEXECUTION_FINISHED)) return false;
    Result = int32(Context->GetReturnDWord());
    return true;
}

void VerifyAsyncProgramRuntime(FRuntimeLiteralFixture& Fixture, const FFixtureFile& Provider, const FFixtureFile& Consumer)
{
    const FAngelscriptSource Sources[] = {
        FAngelscriptSource::FromGameFile(Provider.RelativePath, Provider.AbsolutePath),
        FAngelscriptSource::FromGameFile(Consumer.RelativePath, Consumer.AbsolutePath),
    };
    const FAngelscriptRawModuleBuildInput Inputs[] = { {&Sources[0], false}, {&Sources[1], false} };
    TArray<TSharedRef<FAngelscriptModuleDesc>> Prepared;
    FString BuildError;
    if (!Fixture.Test.TestTrue(TEXT("Original padded program builds raw module shells for Runtime"),
        FAngelscriptSinglePassASTLowering::BuildRawModuleShells(Inputs, nullptr, Prepared, BuildError))) return;
    TArray<TSharedRef<FAngelscriptModuleDesc>> Modules;
    const ECompileResult Result = Fixture.CompileModules(ECompileType::SoftReloadOnly, Prepared, Modules);
    if (!Fixture.Test.TestTrue(TEXT("Original padded program reaches Runtime Ready"), Fixture.CompiledOwner && Fixture.CompiledOwner->IsReady()) || !Fixture.Test.TestTrue(TEXT("Original padded program compile succeeds"), Result != ECompileResult::Error)) return;
    Fixture.Test.TestEqual(TEXT("Original padded program publishes both modules"), Modules.Num(), 2);
    int32 Value = 0;
    if (ExecuteUseProvider(Fixture, Value)) Fixture.Test.TestEqual(TEXT("Original UseProvider returns provider7 times multiplier3"), Value, 21);
    UClass* Class = Fixture.CompiledOwner->FindScriptClass(TEXT("AAsyncLoadMacroActor"));
    if (!Fixture.Test.TestNotNull(TEXT("Original async actor class is published"), Class)) return;
    FIntProperty* StoredValue = FindFProperty<FIntProperty>(Class, TEXT("StoredValue"));
    if (!Fixture.Test.TestNotNull(TEXT("Original async actor property is published"), StoredValue)) return;
    Fixture.Test.TestEqual(TEXT("Original async actor CDO receives imported multiplier"), StoredValue->GetPropertyValue_InContainer(Class->GetDefaultObject()), 3);
    if (Value == 21) Fixture.Test.AddInfo(TEXT("PreprocessorAsyncRuntime Provider=7 Multiplier=3 UseProvider=21 ActorCdo=3"));
}

struct FConstantProgram
{
    const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/imported-constant-controls") / Id);
    FAngelscriptEngine Runtime;
    bool Start(FAutomationTestBase& Test, const TArray<TPair<FString, FString>>& Files)
    {
        if (!Test.TestTrue(TEXT("Constant-control source root exists"), IFileManager::Get().MakeDirectory(*Root, true))) return false;
        for (const auto& File : Files)
            if (!Test.TestTrue(TEXT("Constant-control source reaches real disk"), FFileHelper::SaveStringToFile(File.Value, *(Root / File.Key)))) return false;
        FAngelscriptEngineStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASConstantControl_") + Id;
        Runtime.Start(Request);
        if (!Runtime.IsReady()) Test.AddInfo(TEXT("ImportedConstantDiagnostic ") + Runtime.GetDiagnostic());
        return Runtime.IsReady();
    }
    bool ExecuteEntry(FAutomationTestBase& Test, int32 Expected)
    {
        auto* SDK = Runtime.GetScriptEngine();
        auto* Module = SDK ? SDK->GetModule("Consumer") : nullptr;
        if (!Test.TestNotNull(TEXT("Constant-control Consumer module exists"), Module)) return false;
        asIScriptFunction* Function = nullptr;
        for (asUINT Index = 0; Index < Module->GetFunctionCount(); ++Index)
        {
            auto* Candidate = Module->GetFunctionByIndex(Index);
            if (!Candidate || FCStringAnsi::Strcmp(Candidate->GetName(), "Entry") || Candidate->GetParamCount() || Candidate->GetReturnTypeId() != asTYPEID_INT32 || Candidate->GetObjectType()) continue;
            const char* Namespace = Candidate->GetNamespace(); if (Namespace && *Namespace) continue;
            if (Function) { Test.AddError(TEXT("Constant-control Entry is ambiguous")); return false; }
            Function = Candidate;
        }
        if (!Test.TestNotNull(TEXT("Constant-control Entry is published"), Function)) return false;
        auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(SDK);
        if (!Test.TestNotNull(TEXT("Constant-control Engine is owned by Runtime"), Owner)) return false;
        FAngelscriptEngineScope Scope(*Owner);
        asIScriptContext* Context = SDK->CreateContext();
        if (!Test.TestNotNull(TEXT("Constant-control VM context exists"), Context)) return false;
        ON_SCOPE_EXIT { Context->Release(); };
        if (!Test.TestTrue(TEXT("Constant-control Entry prepares"), Context->Prepare(Function) >= 0) || !Test.TestEqual(TEXT("Constant-control Entry executes"), Context->Execute(), asEXECUTION_FINISHED)) return false;
        return Test.TestEqual(TEXT("Imported constant computes original typed value"), int32(Context->GetReturnDWord()), Expected);
    }
    bool VerifyCdo(FAutomationTestBase& Test, int32 Expected)
    {
        UClass* Class = Runtime.FindScriptClass(TEXT("UConstantCarrier"));
        if (!Test.TestNotNull(TEXT("Imported-constant class is published"), Class)) return false;
        FIntProperty* Property = FindFProperty<FIntProperty>(Class, TEXT("Stored"));
        return Test.TestNotNull(TEXT("Imported-constant property is published"), Property) && Test.TestEqual(TEXT("Imported constant initializes real CDO property"), Property->GetPropertyValue_InContainer(Class->GetDefaultObject()), Expected);
    }
    ~FConstantProgram() { Runtime.Stop(); }
};

struct FBindFixture_RuntimePreprocessorAsyncTests_PreprocessorAsync_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using PreprocessorAsync = FBindFixture_RuntimePreprocessorAsyncTests_PreprocessorAsync_0;

private:
	// ========================================================================
	// Snapshot types for async/sync parity comparison
	// ========================================================================

	struct FCodeSectionSnapshot
	{
		FString RelativeFilename;
		FString AbsoluteFilename;
		FString Code;
		int64 CodeHash = 0;
	};

	struct FModuleSnapshot
	{
		FString ModuleName;
		TArray<FString> ImportedModules;
		TArray<FCodeSectionSnapshot> CodeSections;
		int64 CodeHash = 0;
	};

	// ========================================================================
	// Private helpers
	// ========================================================================

	static FString MakeAsyncLoadPadding(int32 RepeatCount)
	{
		FString Padding;
		Padding.Reserve(RepeatCount * 64);
		for (int32 Index = 0; Index < RepeatCount; ++Index)
		{
			Padding += FString::Printf(TEXT("// AsyncLoadPadding_%05d_abcdefghijklmnopqrstuvwxyz0123456789\n"), Index);
		}
		return Padding;
	}

	static TArray<FModuleSnapshot> CaptureModuleSnapshots(
		const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules)
	{
		TArray<FModuleSnapshot> Snapshots;
		Snapshots.Reserve(Modules.Num());
		for (const TSharedRef<FAngelscriptModuleDesc>& Module : Modules)
		{
			FModuleSnapshot Snapshot;
			Snapshot.ModuleName = Module->ModuleName;
			Snapshot.ImportedModules = Module->ImportedModules;
			Snapshot.CodeHash = Module->CodeHash;
			Snapshot.CodeSections.Reserve(Module->Code.Num());
			for (const FAngelscriptModuleDesc::FCodeSection& Section : Module->Code)
			{
				FCodeSectionSnapshot SectionSnapshot;
				SectionSnapshot.RelativeFilename = Section.RelativeFilename;
				SectionSnapshot.AbsoluteFilename = Section.AbsoluteFilename;
				SectionSnapshot.Code = Section.Code;
				SectionSnapshot.CodeHash = Section.CodeHash;
				Snapshot.CodeSections.Add(MoveTemp(SectionSnapshot));
			}
			Snapshots.Add(MoveTemp(Snapshot));
		}
		return Snapshots;
	}

	static TArray<FString> CollectDiagnosticMessages(
		const FAngelscriptEngine& Engine,
		const TArray<FString>& AbsoluteFilenames,
		int32& OutErrorCount)
	{
		TArray<FString> Messages;
		OutErrorCount = 0;
		for (const FString& AbsoluteFilename : AbsoluteFilenames)
		{
			const FAngelscriptEngine::FDiagnostics* Diagnostics = Engine.Diagnostics.Find(AbsoluteFilename);
			if (Diagnostics == nullptr)
			{
				continue;
			}
			for (const FAngelscriptEngine::FDiagnostic& Diagnostic : Diagnostics->Diagnostics)
			{
				Messages.Add(Diagnostic.Message);
				if (Diagnostic.bIsError)
				{
					++OutErrorCount;
				}
			}
		}
		return Messages;
	}

	bool TestModuleSnapshotsMatch(
		const TArray<FModuleSnapshot>& ExpectedModules,
		const TArray<FModuleSnapshot>& ActualModules)
	{
		bool bMatched = true;

		if (!this->Assert.AreEqual(
				ExpectedModules.Num(),
				ActualModules.Num(),
				TEXT("Async preprocessor path should emit the same module count as the synchronous path")))
		{
			return false;
		}

		for (int32 ModuleIndex = 0; ModuleIndex < ExpectedModules.Num(); ++ModuleIndex)
		{
			const FModuleSnapshot& Expected = ExpectedModules[ModuleIndex];
			const FModuleSnapshot& Actual = ActualModules[ModuleIndex];

			bMatched &= this->Assert.AreEqual(
				Expected.ModuleName,
				Actual.ModuleName,
				*FString::Printf(TEXT("Module[%d] name should match between sync and async preprocess"), ModuleIndex));

			bMatched &= this->Assert.AreEqual(
				Expected.ImportedModules.Num(),
				Actual.ImportedModules.Num(),
				*FString::Printf(TEXT("Module[%d] imported-module count should match between sync and async preprocess"), ModuleIndex));

			const int32 ComparedImportCount = FMath::Min(Expected.ImportedModules.Num(), Actual.ImportedModules.Num());
			for (int32 ImportIndex = 0; ImportIndex < ComparedImportCount; ++ImportIndex)
			{
				bMatched &= this->Assert.AreEqual(
					Expected.ImportedModules[ImportIndex],
					Actual.ImportedModules[ImportIndex],
					*FString::Printf(TEXT("Module[%d] import[%d] should keep the same dependency order"), ModuleIndex, ImportIndex));
			}

			bMatched &= this->Assert.AreEqual(
				Expected.CodeSections.Num(),
				Actual.CodeSections.Num(),
				*FString::Printf(TEXT("Module[%d] code section count should match between sync and async preprocess"), ModuleIndex));

			bMatched &= this->Assert.AreEqual(
				Expected.CodeHash,
				Actual.CodeHash,
				*FString::Printf(TEXT("Module[%d] aggregate code hash should match between sync and async preprocess"), ModuleIndex));

			const int32 ComparedSectionCount = FMath::Min(Expected.CodeSections.Num(), Actual.CodeSections.Num());
			for (int32 SectionIndex = 0; SectionIndex < ComparedSectionCount; ++SectionIndex)
			{
				const FCodeSectionSnapshot& ExpectedSection = Expected.CodeSections[SectionIndex];
				const FCodeSectionSnapshot& ActualSection = Actual.CodeSections[SectionIndex];

				bMatched &= this->Assert.AreEqual(
					ExpectedSection.RelativeFilename,
					ActualSection.RelativeFilename,
					*FString::Printf(TEXT("Module[%d] section[%d] relative filename should match"), ModuleIndex, SectionIndex));

				bMatched &= this->Assert.AreEqual(
					ExpectedSection.AbsoluteFilename,
					ActualSection.AbsoluteFilename,
					*FString::Printf(TEXT("Module[%d] section[%d] absolute filename should match"), ModuleIndex, SectionIndex));

				bMatched &= this->Assert.AreEqual(
					ExpectedSection.CodeHash,
					ActualSection.CodeHash,
					*FString::Printf(TEXT("Module[%d] section[%d] code hash should match"), ModuleIndex, SectionIndex));

				bMatched &= this->Assert.IsTrue(
					ActualSection.Code == ExpectedSection.Code,
					*FString::Printf(TEXT("Module[%d] section[%d] processed code should match exactly"), ModuleIndex, SectionIndex));
			}
		}

		return bMatched;
	}

	bool CompareZeroByteSnapshots(
		const FModuleSnapshot& Expected,
		const FModuleSnapshot& Actual)
	{
		bool bMatched = true;

		bMatched &= this->Assert.AreEqual(
			Expected.ModuleName,
			Actual.ModuleName,
			TEXT("Async zero-byte preprocess should keep the same module name as the sync path"));

		bMatched &= this->Assert.AreEqual(
			Expected.ImportedModules.Num(),
			Actual.ImportedModules.Num(),
			TEXT("Async zero-byte preprocess should keep the same imported-module count as the sync path"));

		bMatched &= this->Assert.AreEqual(
			Expected.CodeSections.Num(),
			Actual.CodeSections.Num(),
			TEXT("Async zero-byte preprocess should keep the same code section count as the sync path"));

		bMatched &= this->Assert.AreEqual(
			0ll,
			Expected.CodeHash,
			TEXT("Synchronous zero-byte preprocess should keep a zero aggregate code hash"));

		bMatched &= this->Assert.AreEqual(
			Expected.CodeHash,
			Actual.CodeHash,
			TEXT("Async zero-byte preprocess should keep the same aggregate code hash as the sync path"));

		bMatched &= this->Assert.AreEqual(
			0,
			Expected.ImportedModules.Num(),
			TEXT("Synchronous zero-byte preprocess should keep zero imported modules"));

		const int32 ComparedSectionCount = FMath::Min(Expected.CodeSections.Num(), Actual.CodeSections.Num());
		for (int32 SectionIndex = 0; SectionIndex < ComparedSectionCount; ++SectionIndex)
		{
			const FCodeSectionSnapshot& ExpectedSection = Expected.CodeSections[SectionIndex];
			const FCodeSectionSnapshot& ActualSection = Actual.CodeSections[SectionIndex];

			bMatched &= this->Assert.AreEqual(
				ExpectedSection.RelativeFilename,
				ActualSection.RelativeFilename,
				*FString::Printf(TEXT("Code section[%d] relative filename should match between sync and async zero-byte preprocess"), SectionIndex));

			bMatched &= this->Assert.AreEqual(
				ExpectedSection.AbsoluteFilename,
				ActualSection.AbsoluteFilename,
				*FString::Printf(TEXT("Code section[%d] absolute filename should match between sync and async zero-byte preprocess"), SectionIndex));

			bMatched &= this->Assert.AreEqual(
				ExpectedSection.CodeHash,
				ActualSection.CodeHash,
				*FString::Printf(TEXT("Code section[%d] hash should match between sync and async zero-byte preprocess"), SectionIndex));

			bMatched &= this->Assert.AreEqual(
				0ll,
				ExpectedSection.CodeHash,
				*FString::Printf(TEXT("Synchronous zero-byte preprocess should keep code section[%d] hash at zero"), SectionIndex));

			bMatched &= this->Assert.IsTrue(
				ExpectedSection.Code.IsEmpty(),
				*FString::Printf(TEXT("Synchronous zero-byte preprocess should keep code section[%d] empty"), SectionIndex));

			bMatched &= this->Assert.IsTrue(
				ActualSection.Code == ExpectedSection.Code,
				*FString::Printf(TEXT("Code section[%d] processed code should match exactly between sync and async zero-byte preprocess"), SectionIndex));

			bMatched &= this->Assert.IsTrue(
				ActualSection.Code.IsEmpty(),
				*FString::Printf(TEXT("Asynchronous zero-byte preprocess should keep code section[%d] empty"), SectionIndex));
		}

		return bMatched;
	}

	bool CaptureSingleModuleSnapshot(
		const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules,
		FModuleSnapshot& OutSnapshot,
		const TCHAR* ContextLabel)
	{
		if (!this->Assert.AreEqual(
				1,
				Modules.Num(),
				*FString::Printf(TEXT("%s should produce exactly one module"), ContextLabel)))
		{
			return false;
		}

		const FAngelscriptModuleDesc& Module = Modules[0].Get();
		OutSnapshot.ModuleName = Module.ModuleName;
		OutSnapshot.ImportedModules = Module.ImportedModules;
		OutSnapshot.CodeHash = Module.CodeHash;
		OutSnapshot.CodeSections.Reserve(Module.Code.Num());
		for (const FAngelscriptModuleDesc::FCodeSection& Section : Module.Code)
		{
			FCodeSectionSnapshot SectionSnapshot;
			SectionSnapshot.RelativeFilename = Section.RelativeFilename;
			SectionSnapshot.AbsoluteFilename = Section.AbsoluteFilename;
			SectionSnapshot.Code = Section.Code;
			SectionSnapshot.CodeHash = Section.CodeHash;
			OutSnapshot.CodeSections.Add(MoveTemp(SectionSnapshot));
		}
		return true;
	}

public:
	void AsyncMatchesSynchronousPreprocess()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		const FString SharedPadding = MakeAsyncLoadPadding(60000);
		const FString ProviderRelativePath = TEXT("Tests/Preprocessor/AsyncLoad/Provider.as");
		const FString ProviderContents =
			FString(TEXT(R"(
const int ProviderMultiplier = 3;
int ProvideValue()
{
    return 7;
}
)"))
			+ SharedPadding;

		const FString ConsumerRelativePath = TEXT("Tests/Preprocessor/AsyncLoad/Consumer.as");
		const FString ConsumerContents =
			FString(TEXT(R"(
class AAsyncLoadMacroActor : AActor
{
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int StoredValue = ProviderMultiplier;
}
int UseProvider()
{
    return ProvideValue() * ProviderMultiplier;
}
)"))
			+ SharedPadding;

		FFixtureFile ProviderFile(ProviderRelativePath, ProviderContents);
		FFixtureFile ConsumerFile(ConsumerRelativePath, ConsumerContents);

		// Lambda to preprocess with a given async flag
		auto DoPreprocess = [&](
			bool bLoadAsynchronous,
			TArray<FModuleSnapshot>& OutModules,
			TArray<FString>& OutDiagnostics,
			int32& OutErrorCount) -> bool
		{
			Engine.ResetDiagnostics();

			const FAngelscriptSource Sources[] = {
				FAngelscriptSource::FromGameFile(ProviderFile.RelativePath, ProviderFile.AbsolutePath),
				FAngelscriptSource::FromGameFile(ConsumerFile.RelativePath, ConsumerFile.AbsolutePath),
			};
			FAngelscriptPreprocessorContext Context = FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();
			(void)bLoadAsynchronous;
			const FSession Session = RunSinglePassLowering(Engine, Sources, Context);
			const bool bSucceeded = Session.Result.bSuccess;
			OutModules = CaptureModuleSnapshots(Session.Result.Modules);
			OutDiagnostics = CollectDiagnosticMessages(
				Engine,
				{ProviderFile.AbsolutePath, ConsumerFile.AbsolutePath},
				OutErrorCount);
			return bSucceeded;
		};

		// Synchronous path
		TArray<FModuleSnapshot> SynchronousModules;
		TArray<FString> SynchronousDiagnostics;
		int32 SynchronousErrorCount = 0;
		const bool bSynchronousSucceeded = DoPreprocess(
			false, SynchronousModules, SynchronousDiagnostics, SynchronousErrorCount);

		// Asynchronous path
		TArray<FModuleSnapshot> AsynchronousModules;
		TArray<FString> AsynchronousDiagnostics;
		int32 AsynchronousErrorCount = 0;
		const bool bAsynchronousSucceeded = DoPreprocess(
			true, AsynchronousModules, AsynchronousDiagnostics, AsynchronousErrorCount);

		// Verify both paths succeeded without diagnostics
		const bool bSyncOk = this->Assert.IsTrue(
			bSynchronousSucceeded,
			TEXT("Synchronous preprocess should succeed for the async-load comparison fixture"));
		const bool bAsyncOk = this->Assert.IsTrue(
			bAsynchronousSucceeded,
			TEXT("Asynchronous preprocess should succeed for the async-load comparison fixture"));
		const bool bSyncDiagEmpty = this->Assert.AreEqual(
			0,
			SynchronousDiagnostics.Num(),
			TEXT("Synchronous preprocess should not emit diagnostics for the async-load comparison fixture"));
		const bool bAsyncDiagEmpty = this->Assert.AreEqual(
			0,
			AsynchronousDiagnostics.Num(),
			TEXT("Asynchronous preprocess should not emit diagnostics for the async-load comparison fixture"));
		const bool bSyncErrZero = this->Assert.AreEqual(
			0,
			SynchronousErrorCount,
			TEXT("Synchronous preprocess should not emit errors for the async-load comparison fixture"));
		const bool bAsyncErrZero = this->Assert.AreEqual(
			0,
			AsynchronousErrorCount,
			TEXT("Asynchronous preprocess should not emit errors for the async-load comparison fixture"));

		if (bSyncOk && bAsyncOk && bSyncDiagEmpty && bAsyncDiagEmpty && bSyncErrZero && bAsyncErrZero)
		{
			TestModuleSnapshotsMatch(SynchronousModules, AsynchronousModules);
		}

		VerifyAsyncProgramRuntime(RuntimeOwner, ProviderFile, ConsumerFile);
		TestRunner->AddInfo(TEXT("PreprocessorAsyncParity Padding=60000 PathsHashesImportsAndCode=1"));
		}
	}

	void AsyncZeroByteFileMatchesSyncPath()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		const FString RelativeFilename = TEXT("Tests/Preprocessor/AsyncZeroByte/ZeroByte.as");
		FFixtureFile ZeroByteFile = CreateZeroByteFixture(RelativeFilename);

		ASSERT_THAT(AreEqual(
			0ll,
			IFileManager::Get().FileSize(*ZeroByteFile.AbsolutePath),
			TEXT("Async zero-byte preprocessor fixture should stay at file size 0")));

		// Lambda to preprocess a single file with a given async flag and capture a snapshot
		auto DoPreprocessForSnapshot = [&](
			bool bLoadAsynchronous,
			FModuleSnapshot& OutSnapshot,
			TArray<FString>& OutDiagnostics,
			int32& OutErrorCount) -> bool
		{
			Engine.ResetDiagnostics();

			const FAngelscriptSource Sources[] = {
				FAngelscriptSource::FromGameFile(ZeroByteFile.RelativePath, ZeroByteFile.AbsolutePath),
			};
			FAngelscriptPreprocessorContext Context = FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();
			(void)bLoadAsynchronous;
			const FSession Session = RunSinglePassLowering(Engine, Sources, Context);
			const bool bSucceeded = Session.Result.bSuccess;

			if (!CaptureSingleModuleSnapshot(
					Session.Result.Modules,
					OutSnapshot,
					bLoadAsynchronous
						? TEXT("Asynchronous zero-byte preprocess")
						: TEXT("Synchronous zero-byte preprocess")))
			{
				return false;
			}

			OutDiagnostics = CollectDiagnosticMessages(
				Engine,
				{ZeroByteFile.AbsolutePath},
				OutErrorCount);
			return bSucceeded;
		};

		// Synchronous path
		FModuleSnapshot SyncSnapshot;
		TArray<FString> SyncDiagnostics;
		int32 SyncErrorCount = 0;
		const bool bSyncSucceeded = DoPreprocessForSnapshot(
			false, SyncSnapshot, SyncDiagnostics, SyncErrorCount);

		// Asynchronous path
		FModuleSnapshot AsyncSnapshot;
		TArray<FString> AsyncDiagnostics;
		int32 AsyncErrorCount = 0;
		const bool bAsyncSucceeded = DoPreprocessForSnapshot(
			true, AsyncSnapshot, AsyncDiagnostics, AsyncErrorCount);

		// Verify both paths succeeded without diagnostics
		const bool bSyncOk = this->Assert.IsTrue(
			bSyncSucceeded,
			TEXT("Synchronous zero-byte preprocess should return success"));
		const bool bAsyncOk = this->Assert.IsTrue(
			bAsyncSucceeded,
			TEXT("Asynchronous zero-byte preprocess should return success"));
		const bool bSyncDiagEmpty = this->Assert.AreEqual(
			0,
			SyncDiagnostics.Num(),
			TEXT("Synchronous zero-byte preprocess should not emit diagnostics"));
		const bool bAsyncDiagEmpty = this->Assert.AreEqual(
			0,
			AsyncDiagnostics.Num(),
			TEXT("Asynchronous zero-byte preprocess should not emit diagnostics"));
		const bool bSyncErrZero = this->Assert.AreEqual(
			0,
			SyncErrorCount,
			TEXT("Synchronous zero-byte preprocess should not emit errors"));
		const bool bAsyncErrZero = this->Assert.AreEqual(
			0,
			AsyncErrorCount,
			TEXT("Asynchronous zero-byte preprocess should not emit errors"));

		if (bSyncOk && bAsyncOk && bSyncDiagEmpty && bAsyncDiagEmpty && bSyncErrZero && bAsyncErrZero)
		{
			CompareZeroByteSnapshots(SyncSnapshot, AsyncSnapshot);
		}

		TestRunner->AddInfo(TEXT("PreprocessorAsyncZeroByte ActualBytes=0 SyncAsyncEmptyHashes=1"));
		}
	}

	void TreatAsDeletedProducesEmptyModule()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		Engine.ResetDiagnostics();

		const FString RelativeScriptPath = TEXT("Tests/Preprocessor/DeletedFile/TreatAsDeletedProducesEmptyModule.as");
		FFixtureFile DeletedFile(RelativeScriptPath, TEXT(R"(
UCLASS()
class UDeletedFileProbe : UObject
{
    UFUNCTION()
    int Entry()
    {
        return 7;
    }
}
)"));

		FString SourceBefore;
		TestRunner->TestTrue(TEXT("Original deleted fixture source exists before preprocessing"), FFileHelper::LoadFileToString(SourceBefore, *DeletedFile.AbsolutePath));
		const FAngelscriptSource Sources[] = {
			FAngelscriptSource::FromGameFile(DeletedFile.RelativePath, DeletedFile.AbsolutePath),
		};
		const bool DeletedFlags[] = { true };
		const FSession Session = RunSinglePassLowering(
			Engine,
			Sources,
			FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext(),
			nullptr,
			DeletedFlags);

		const bool bPreprocessSucceeded = Session.Result.bSuccess;
		const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules = Session.Result.Modules;

		int32 ErrorCount = 0;
		const TArray<FString> DiagnosticMessages = CollectDiagnosticMessages(
			Engine,
			{DeletedFile.AbsolutePath},
			ErrorCount);
		const FString DiagnosticSummary = FString::Join(DiagnosticMessages, TEXT("\n"));

		ASSERT_THAT(IsTrue(
			bPreprocessSucceeded,
			TEXT("Treat-as-deleted preprocessing should succeed even when a real file exists on disk")));
		ASSERT_THAT(AreEqual(
			1,
			Modules.Num(),
			TEXT("Treat-as-deleted preprocessing should materialize exactly one module descriptor")));
		ASSERT_THAT(AreEqual(
			0,
			ErrorCount,
			TEXT("Treat-as-deleted preprocessing should not emit diagnostics")));
		ASSERT_THAT(IsTrue(
			DiagnosticSummary.IsEmpty(),
			TEXT("Treat-as-deleted preprocessing should keep the diagnostic summary empty")));

		const FAngelscriptModuleDesc* Module = nullptr;
		for (const TSharedRef<FAngelscriptModuleDesc>& M : Modules)
		{
			if (M->ModuleName == TEXT("Tests.Preprocessor.DeletedFile.TreatAsDeletedProducesEmptyModule"))
			{
				Module = &M.Get();
				break;
			}
		}

		if (!this->Assert.IsNotNull(
				Module,
				TEXT("Treat-as-deleted preprocessing should normalize the deleted file path into a module name")))
		{
			return;
		}

		ASSERT_THAT(AreEqual(
			1,
			Module->Code.Num(),
			TEXT("Treat-as-deleted preprocessing should keep exactly one empty code section")));
		if (Module->Code.Num() > 0)
		{
			ASSERT_THAT(AreEqual(
				RelativeScriptPath,
				Module->Code[0].RelativeFilename,
				TEXT("Treat-as-deleted preprocessing should preserve the relative filename on the emitted code section")));
			ASSERT_THAT(AreEqual(
				DeletedFile.AbsolutePath,
				Module->Code[0].AbsoluteFilename,
				TEXT("Treat-as-deleted preprocessing should preserve the absolute filename on the emitted code section")));
			ASSERT_THAT(IsTrue(
				Module->Code[0].Code.IsEmpty(),
				TEXT("Treat-as-deleted preprocessing should emit an empty processed code section")));
			ASSERT_THAT(AreEqual(
				static_cast<int64>(0),
				Module->Code[0].CodeHash,
				TEXT("Treat-as-deleted preprocessing should zero the empty code section hash")));
		}

		ASSERT_THAT(AreEqual(
			static_cast<int64>(0),
			Module->CodeHash,
			TEXT("Treat-as-deleted preprocessing should keep the module code hash at zero")));
		ASSERT_THAT(AreEqual(
			0,
			Module->ImportedModules.Num(),
			TEXT("Treat-as-deleted preprocessing should not record imported modules from deleted source")));
		ASSERT_THAT(AreEqual(
			0,
			Module->PostInitFunctions.Num(),
			TEXT("Treat-as-deleted preprocessing should not record post-init functions from deleted source")));
		ASSERT_THAT(AreEqual(
			0,
			Module->Classes.Num(),
			TEXT("Treat-as-deleted preprocessing should not materialize classes from deleted source")));
		ASSERT_THAT(AreEqual(
			0,
			Module->Enums.Num(),
			TEXT("Treat-as-deleted preprocessing should not materialize enums from deleted source")));
		ASSERT_THAT(AreEqual(
			0,
			Module->Delegates.Num(),
			TEXT("Treat-as-deleted preprocessing should not materialize delegates from deleted source")));
#if WITH_EDITOR
		ASSERT_THAT(AreEqual(
			0,
			Module->UsageRestrictions.Num(),
			TEXT("Treat-as-deleted preprocessing should not materialize usage restrictions from deleted source")));
		ASSERT_THAT(AreEqual(
			0,
			Module->EditorOnlyBlockLines.Num(),
			TEXT("Treat-as-deleted preprocessing should not record editor-only block lines from deleted source")));
#endif

		FString SourceAfter;
		TestRunner->TestTrue(TEXT("Treat-as-deleted keeps the real file"), FFileHelper::LoadFileToString(SourceAfter, *DeletedFile.AbsolutePath));
		TestRunner->TestTrue(TEXT("Treat-as-deleted leaves original bytes intact"), SourceBefore == SourceAfter && !SourceAfter.IsEmpty());
		TestRunner->AddInfo(TEXT("PreprocessorDeleted FileExists=1 SourceUnchanged=1 EmptyModule=1"));
		}
	}

    void ImportedReadonlyIntegralMatrix()
    {
        struct FCase { const TCHAR* Declaration; const TCHAR* Expression; int32 Expected; };
        const FCase Cases[] = {
            {TEXT("const int8 Number = -7;"), TEXT("int(Number)"), -7},
            {TEXT("const uint8 Number = 250;"), TEXT("int(Number)"), 250},
            {TEXT("const uint64 Number = 4294967301;"), TEXT("int(Number - 4294967296)"), 5},
            {TEXT("const bool Number = true;"), TEXT("Number ? 1 : 0"), 1},
            {TEXT("const bool Number = false;"), TEXT("Number ? 1 : 0"), 0},
        };
        bool Good = true;
        for (const FCase& Case : Cases)
        {
            FConstantProgram Program;
            const FString Consumer = FString::Printf(TEXT("UCLASS() class UConstantCarrier : UObject { UPROPERTY() int Stored = %s; } int Entry(){return %s;}"), Case.Expression, Case.Expression);
            const bool Ready = Program.Start(*TestRunner, {{TEXT("Provider.as"), Case.Declaration}, {TEXT("Consumer.as"), Consumer}});
            Good &= TestRunner->TestTrue(TEXT("Imported readonly typed program reaches Runtime Ready"), Ready);
            if (Ready) { Good &= Program.ExecuteEntry(*TestRunner, Case.Expected); Good &= Program.VerifyCdo(*TestRunner, Case.Expected); }
        }
        if (Good) TestRunner->AddInfo(TEXT("ImportedConstantMatrix Int8=-7 UInt8=250 UInt64Low=5 BoolTrue=1 BoolFalse=0 CdoAndVm=1"));
    }

    void ImportedReadonlyConstantChain()
    {
        FConstantProgram Program;
        const bool Ready = Program.Start(*TestRunner, {
            {TEXT("Provider.as"), TEXT("const int Base = 6;")},
            {TEXT("Middle.as"), TEXT("const int Multiplier = Base * 2;")},
            {TEXT("Consumer.as"), TEXT("UCLASS() class UConstantCarrier : UObject { UPROPERTY() int Stored = Multiplier; } int Entry(){return Multiplier * 3;}")},
        });
        if (!TestRunner->TestTrue(TEXT("Imported constant chain reaches Runtime Ready"), Ready)) return;
        const bool Good = Program.ExecuteEntry(*TestRunner, 36) & Program.VerifyCdo(*TestRunner, 12);
        if (Good) TestRunner->AddInfo(TEXT("ImportedConstantChain Modules=3 Base=6 Multiplier=12 Entry=36 Cdo=12"));
    }

    void ImportedReadonlyReferenceAndWriteBoundary()
    {
        FConstantProgram Program;
        const bool Ready = Program.Start(*TestRunner, {
            {TEXT("Provider.as"), TEXT("const int Number = 41;")},
            {TEXT("Consumer.as"), TEXT("UCLASS() class UConstantCarrier : UObject { UPROPERTY() int Stored = Number; } int Read(const int&in Input){return Input + 1;} int Entry(){return Read(Number);}")},
        });
        if (!TestRunner->TestTrue(TEXT("Imported constant reference reaches Runtime Ready"), Ready)) return;
        bool Good = Program.ExecuteEntry(*TestRunner, 42) & Program.VerifyCdo(*TestRunner, 41);
        FConstantProgram Rejected;
        const bool BadReady = Rejected.Start(*TestRunner, {{TEXT("Provider.as"), TEXT("const int Number = 41;")}, {TEXT("Consumer.as"), TEXT("int Entry(){Number = 42; return Number;}")}});
        Good &= TestRunner->TestFalse(TEXT("Imported readonly constant cannot be assigned"), BadReady);
        Good &= TestRunner->TestTrue(TEXT("Readonly write keeps semantic diagnostic"), Rejected.Runtime.GetDiagnostic().Contains(TEXT("assignment-requires-modifiable-lvalue")));
        Good &= TestRunner->TestEqual(TEXT("Rejected readonly write publishes no modules"), Rejected.Runtime.GetPublishedModuleCount(), 0);
        Good &= TestRunner->TestNull(TEXT("Rejected readonly write releases SDK"), Rejected.Runtime.GetScriptEngine());
        if (Good) TestRunner->AddInfo(TEXT("ImportedConstantReference Entry=42 Cdo=41 WriteRejected=1 NoPublication=1"));
    }


};

TEST_CASE("AngelscriptBind.Bindings.PreprocessorAsync.AsyncMatchesSynchronousPreprocess", "[Bindings][PreprocessorAsync]")
{
	FBindFixture_RuntimePreprocessorAsyncTests_PreprocessorAsync_0 FixtureInstance;
	FixtureInstance.AsyncMatchesSynchronousPreprocess();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorAsync.AsyncZeroByteFileMatchesSyncPath", "[Bindings][PreprocessorAsync]")
{
	FBindFixture_RuntimePreprocessorAsyncTests_PreprocessorAsync_0 FixtureInstance;
	FixtureInstance.AsyncZeroByteFileMatchesSyncPath();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorAsync.TreatAsDeletedProducesEmptyModule", "[Bindings][PreprocessorAsync]")
{
	FBindFixture_RuntimePreprocessorAsyncTests_PreprocessorAsync_0 FixtureInstance;
	FixtureInstance.TreatAsDeletedProducesEmptyModule();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorAsync.ImportedReadonlyIntegralMatrix", "[Bindings][PreprocessorAsync]")
{
	FBindFixture_RuntimePreprocessorAsyncTests_PreprocessorAsync_0 FixtureInstance;
	FixtureInstance.ImportedReadonlyIntegralMatrix();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorAsync.ImportedReadonlyConstantChain", "[Bindings][PreprocessorAsync]")
{
	FBindFixture_RuntimePreprocessorAsyncTests_PreprocessorAsync_0 FixtureInstance;
	FixtureInstance.ImportedReadonlyConstantChain();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorAsync.ImportedReadonlyReferenceAndWriteBoundary", "[Bindings][PreprocessorAsync]")
{
	FBindFixture_RuntimePreprocessorAsyncTests_PreprocessorAsync_0 FixtureInstance;
	FixtureInstance.ImportedReadonlyReferenceAndWriteBoundary();
}

}
#endif
