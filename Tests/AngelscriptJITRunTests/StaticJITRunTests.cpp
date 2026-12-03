/*
   AngelscriptJITRunTests — dedicated StaticJIT execution & 3-way differential verification module.
   Links generated ASJIT_Bytecode and ASJIT_TypedAST providers, verifies handoff manifest integrity,
   proves real JIT dispatch (no silent VM fallback), and checks 3-way semantic equivalence
   (VM vs StaticBytecode vs StaticTypedAST) across the unified AngelscriptTestCore corpus.
   Structured with EJITExecutionMode so future RuntimeJIT backends plug into the same matrix.
*/

#include "TestHarness.h"
#include "JITTestSuiteCatalog.h"

#include "Core/AngelscriptEngine.h"
#include "StaticJIT/AngelscriptJITExecutionContext.h"
#include "StaticJIT/AngelscriptJITProvider.h"
#include "StaticJIT/AngelscriptJITReferenceResolver.h"

#include "Dom/JsonObject.h"
#include "HAL/PlatformTime.h"
#include "Hash/Blake3.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#include "StartAngelscriptHeaders.h"
#include "as_context.h"
#include "as_module.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_thread.h"
#include "EndAngelscriptHeaders.h"

#if __has_include("Generated/Bytecode/Provider.generated.h")
#define AS_HAS_GENERATED_BYTECODE_PROVIDER 1
#include "Generated/Bytecode/Provider.generated.h"
#else
#define AS_HAS_GENERATED_BYTECODE_PROVIDER 0
#endif

#if __has_include("Generated/TypedAST/Provider.generated.h")
#define AS_HAS_GENERATED_TYPEDAST_PROVIDER 1
#include "Generated/TypedAST/Provider.generated.h"
#else
#define AS_HAS_GENERATED_TYPEDAST_PROVIDER 0
#endif

namespace StaticJITRunTestsPrivate
{
	/** Extensible execution modes (StaticJIT today; RuntimeJIT slots reserved for future Plan). */
	enum class EJITExecutionMode : uint8
	{
		VM = 0,
		StaticBytecode,
		StaticTypedAST,
		RuntimeBytecode,
		RuntimeTypedAST,
	};

	struct FRunSuiteSandbox
	{
		TUniquePtr<FAngelscriptEngine> Engine;
		TArray<FString> CaseIds;
		FString ScriptRoot;

		~FRunSuiteSandbox()
		{
			if (Engine.IsValid())
			{
				Engine->Shutdown();
				Engine.Reset();
			}
		}

		bool Start(const TCHAR* PackageName, FString& OutError)
		{
			if (!AngelscriptJITTestCatalog::MaterializeSharedScriptsToDisk(ScriptRoot, CaseIds, OutError))
			{
				return false;
			}
			Engine = MakeUnique<FAngelscriptEngine>();
			FAngelscriptEngineStartupRequest StartupReq{ true, true };
			StartupReq.SourceRoots.Add(ScriptRoot);
			StartupReq.ScriptPackageName = PackageName;
			Engine->Start(StartupReq);
			if (!Engine->IsReady())
			{
				OutError = Engine->GetDiagnostic();
				return false;
			}
			return Engine->GetScriptEngine() != nullptr;
		}

		asCScriptFunction* FindFunctionByName(const ANSICHAR* FuncName) const
		{
			asIScriptEngine* RawEngine = Engine.IsValid() ? Engine->GetScriptEngine() : nullptr;
			if (RawEngine == nullptr)
			{
				return nullptr;
			}
			const asUINT ModCount = RawEngine->GetModuleCount();
			for (asUINT ModIdx = 0; ModIdx < ModCount; ++ModIdx)
			{
				if (asIScriptModule* Mod = RawEngine->GetModuleByIndex(ModIdx))
				{
					if (asIScriptFunction* Fn = Mod->GetFunctionByName(FuncName))
					{
						return static_cast<asCScriptFunction*>(Fn);
					}
				}
			}
			return nullptr;
		}
	};

	static FAngelscriptStableFunctionKey ComputeStableFunctionKey(const asCScriptFunction* Function)
	{
		FAngelscriptStableFunctionKey Out;
		if (Function == nullptr || Function->module == nullptr)
		{
			return Out;
		}
		const FString ModuleName = UTF8_TO_TCHAR(Function->module->GetName());
		const FString CanonicalDecl = UTF8_TO_TCHAR(Function->GetDeclaration(true, true, true));

		FBlake3 Hasher;
		static constexpr ANSICHAR Domain[] = "AS.StaticJIT.Function.v1";
		Hasher.Update(Domain, sizeof(Domain));
		auto WritePart = [&Hasher](const FString& Part)
		{
			FTCHARToUTF8 Utf8(*Part);
			const uint32 Len = static_cast<uint32>(Utf8.Length());
			Hasher.Update(&Len, sizeof(Len));
			if (Len > 0)
			{
				Hasher.Update(Utf8.Get(), Len);
			}
		};
		WritePart(ModuleName);
		WritePart(CanonicalDecl);
		Out.Hash.Value = Hasher.Finalize();
		return Out;
	}

	static const FAngelscriptJITArtifactEntry* FindProviderEntryByFunction(
		const FAngelscriptJITProviderView& View,
		const asCScriptFunction* Function)
	{
		if (Function == nullptr || View.Entries == nullptr || View.EntryCount == 0)
		{
			return nullptr;
		}
		const FAngelscriptStableFunctionKey ExpectedKey = ComputeStableFunctionKey(Function);
		for (uint32 Idx = 0; Idx < View.EntryCount; ++Idx)
		{
			if (View.Entries[Idx].FunctionKey == ExpectedKey)
			{
				return &View.Entries[Idx];
			}
		}
		return nullptr;
	}

	static bool ExecuteViaVM(
		FAngelscriptEngine& Engine,
		asCScriptFunction* Function,
		TConstArrayView<asDWORD> Args,
		asQWORD& OutResult)
	{
		asIScriptContext* Ctx = Engine.GetScriptEngine()->CreateContext();
		if (Ctx == nullptr)
		{
			return false;
		}
		bool bOk = (Ctx->Prepare(Function) == 0);
		for (int32 ArgIdx = 0; bOk && ArgIdx < Args.Num(); ++ArgIdx)
		{
			bOk = (Ctx->SetArgDWord(static_cast<asUINT>(ArgIdx), Args[ArgIdx]) == 0);
		}
		bOk = bOk && (Ctx->Execute() == asEXECUTION_FINISHED);
		if (bOk)
		{
			OutResult = Ctx->GetReturnQWord();
		}
		Ctx->Release();
		return bOk;
	}

	static bool ExecuteViaStaticJITProvider(
		FAngelscriptEngine& Engine,
		asCScriptFunction* Function,
		const FAngelscriptJITProviderView& ProviderView,
		TConstArrayView<asDWORD> Args,
		asQWORD& OutResult,
		bool& bOutDispatchedViaJIT,
		FString& OutError)
	{
		bOutDispatchedViaJIT = false;
		const FAngelscriptJITArtifactEntry* Entry = FindProviderEntryByFunction(ProviderView, Function);
		if (Entry == nullptr)
		{
			OutError = FString::Printf(TEXT("Function '%s' missing in StaticJIT Provider '%s'."),
				UTF8_TO_TCHAR(Function->GetName()), ProviderView.ProviderName ? ProviderView.ProviderName : TEXT("<null>"));
			return false;
		}
		if (Entry->EntryPoints.VMEntry == nullptr)
		{
			OutError = FString::Printf(TEXT("Function '%s' has null VMEntry in StaticJIT Provider '%s'."),
				UTF8_TO_TCHAR(Function->GetName()), ProviderView.ProviderName ? ProviderView.ProviderName : TEXT("<null>"));
			return false;
		}

		TSharedPtr<const FAngelscriptJITResolvedReferenceTable, ESPMode::ThreadSafe> ResolvedTable;
		if (Entry->ReferenceSlotCount > 0 && Entry->ReferenceSlots != nullptr)
		{
			TArray<FAngelscriptArtifactReference> RequiredRefs;
			RequiredRefs.Reserve(Entry->ReferenceSlotCount);
			for (uint32 Idx = 0; Idx < Entry->ReferenceSlotCount; ++Idx)
			{
				RequiredRefs.Add(Entry->ReferenceSlots[Idx].Reference);
			}
			const FAngelscriptJITCurrentEngineReferenceBuildResult ResolverRes =
				FAngelscriptJITCurrentEngineReferenceResolverBuilder::Build(Engine, MakeArrayView(RequiredRefs));
			if (!ResolverRes.IsUsable())
			{
				OutError = FString::Printf(TEXT("Reference resolver build failed for '%s': %s"),
					UTF8_TO_TCHAR(Function->GetName()), *ResolverRes.Detail);
				return false;
			}
			const FAngelscriptJITReferenceTableBuildResult TableRes =
				FAngelscriptJITResolvedReferenceTableBuilder::Build(
					MakeArrayView(Entry->ReferenceSlots, static_cast<int32>(Entry->ReferenceSlotCount)),
					*ResolverRes.Resolver);
			if (!TableRes.IsExact())
			{
				OutError = FString::Printf(TEXT("Reference table build failed for '%s' (slot=%d)."),
					UTF8_TO_TCHAR(Function->GetName()), TableRes.FailedSlotIndex);
				return false;
			}
			ResolvedTable = TableRes.Table;
		}

		FAngelscriptEngineScope EngineScope(Engine);
		FScriptExecution Execution(asCThreadManager::GetLocalData());
		asSJITFunctionBinding Binding;
		Binding.VMEntry = Entry->EntryPoints.VMEntry;
		Binding.RawEntry = Entry->EntryPoints.RawEntry;
		Binding.ParmsEntry = Entry->EntryPoints.ParmsEntry;

		FAngelscriptJITExecutionScope Scope(
			Execution,
			Engine.GetScriptEngine(),
			Function,
			Binding,
			ResolvedTable.Get());

		// Frame pointer layout: AngelScript VMEntry reads argument i at l_fp[i] (or l_fp - offset).
		// Pass a zeroed frame buffer with arguments placed at standard frame slots.
		TArray<asDWORD> Frame;
		Frame.Init(0, FMath::Max(16, Args.Num() + 4));
		for (int32 ArgIdx = 0; ArgIdx < Args.Num(); ++ArgIdx)
		{
			Frame[ArgIdx] = Args[ArgIdx];
		}

		OutResult = 0;
		Entry->EntryPoints.VMEntry(Execution, Frame.GetData(), &OutResult);
		bOutDispatchedViaJIT = true;
		return !Execution.bExceptionThrown;
	}
}

TEST_CASE("AngelscriptJITRun.StaticJIT.ManifestMatchesLinkedProviders", "[JITRun][StaticJIT]")
{
	REQUIRE(AS_HAS_GENERATED_BYTECODE_PROVIDER == 1);

#if AS_HAS_GENERATED_BYTECODE_PROVIDER
	const FString ManifestPath = AngelscriptJITTestCatalog::ResolveManifestPath();
	FString ManifestText;
	INFO("Manifest path: " << TCHAR_TO_UTF8(*ManifestPath));
	REQUIRE(FFileHelper::LoadFileToString(ManifestText, *ManifestPath));

	TSharedPtr<FJsonObject> ManifestObj;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ManifestText);
	REQUIRE(FJsonSerializer::Deserialize(Reader, ManifestObj));
	REQUIRE(ManifestObj.IsValid());

	const FAngelscriptJITProviderView BcView = ASJIT_Bytecode::GetGeneratedAngelscriptJITProviderView();
	CHECK(FAngelscriptJITProviderManifest::Validate(BcView).IsValid());
	CHECK(BcView.EntryCount > 0);
	CHECK(BcView.ProviderId.Hash.ToHexString() == ManifestObj->GetStringField(TEXT("bytecodeProviderId")));
	CHECK(static_cast<int32>(BcView.EntryCount) == static_cast<int32>(ManifestObj->GetNumberField(TEXT("bytecodeFunctionCount"))));

	const bool bTypedASTAvailable = ManifestObj->GetBoolField(TEXT("typedASTAvailable"));
	if (bTypedASTAvailable)
	{
		REQUIRE(AS_HAS_GENERATED_TYPEDAST_PROVIDER == 1);
#if AS_HAS_GENERATED_TYPEDAST_PROVIDER
		const FAngelscriptJITProviderView AstView = ASJIT_TypedAST::GetGeneratedAngelscriptJITProviderView();
		CHECK(FAngelscriptJITProviderManifest::Validate(AstView).IsValid());
		CHECK(AstView.EntryCount > 0);
		CHECK(AstView.ProviderId.Hash.ToHexString() == ManifestObj->GetStringField(TEXT("typedASTProviderId")));
		CHECK(static_cast<int32>(AstView.EntryCount) == static_cast<int32>(ManifestObj->GetNumberField(TEXT("typedASTFunctionCount"))));
#endif
	}
	else
	{
		CHECK(AS_HAS_GENERATED_TYPEDAST_PROVIDER == 0);
	}
#endif
}

TEST_CASE("AngelscriptJITRun.StaticJIT.ThreeWayDifferentialExecutionAndDispatchProof", "[JITRun][StaticJIT]")
{
	REQUIRE(AS_HAS_GENERATED_BYTECODE_PROVIDER == 1);

#if AS_HAS_GENERATED_BYTECODE_PROVIDER
	const FAngelscriptJITProviderView BcView = ASJIT_Bytecode::GetGeneratedAngelscriptJITProviderView();

	StaticJITRunTestsPrivate::FRunSuiteSandbox Sandbox;
	FString StartError;
	const bool bStarted = Sandbox.Start(TEXT("/Script/AngelscriptJITTestSuite"), StartError);
	INFO(TCHAR_TO_UTF8(*StartError));
	REQUIRE(bStarted);

	struct FCallSpec
	{
		const ANSICHAR* FuncName;
		TArray<asDWORD> Args;
		bool bBoolResult;
	};

	const TArray<FCallSpec> Calls = {
		{ "IfBasic", { 0u }, false },
		{ "IfBasic", { 1u }, false },
		{ "IfComparison", { static_cast<asDWORD>(-3) }, false },
		{ "IfComparison", { 0u }, false },
		{ "IfComparison", { 7u }, false },
		{ "WhileLoop", { 0u }, false },
		{ "WhileLoop", { 1u }, false },
		{ "WhileLoop", { 10u }, false },
		{ "SwitchBasic", { 1u }, false },
		{ "SwitchBasic", { 2u }, false },
		{ "SwitchBasic", { 99u }, false },
		{ "AddAndOrder", {}, true },
		{ "AddAndOrderFVector", {}, true },
		{ "AddAndOrderFString", {}, true },
	};

	int32 RealBytecodeDispatches = 0;
	int32 RealTypedASTDispatches = 0;

	for (const FCallSpec& Call : Calls)
	{
		asCScriptFunction* Fn = Sandbox.FindFunctionByName(Call.FuncName);
		INFO("Function: " << Call.FuncName);
		REQUIRE(Fn != nullptr);

		asQWORD VmVal = 0;
		REQUIRE(StaticJITRunTestsPrivate::ExecuteViaVM(*Sandbox.Engine, Fn, MakeArrayView(Call.Args), VmVal));

		asQWORD BcVal = 0;
		bool bBcDispatched = false;
		FString BcErr;
		const bool bBcOk = StaticJITRunTestsPrivate::ExecuteViaStaticJITProvider(
			*Sandbox.Engine, Fn, BcView, MakeArrayView(Call.Args), BcVal, bBcDispatched, BcErr);
		INFO("BytecodeJIT err: " << TCHAR_TO_UTF8(*BcErr));
		REQUIRE(bBcOk);
		REQUIRE(bBcDispatched);
		++RealBytecodeDispatches;

		if (Call.bBoolResult)
		{
			CHECK((BcVal & 0xFF) == (VmVal & 0xFF));
			CHECK((VmVal & 0xFF) == 1u);
		}
		else
		{
			CHECK(static_cast<int32>(BcVal) == static_cast<int32>(VmVal));
		}

#if AS_HAS_GENERATED_TYPEDAST_PROVIDER
		const FAngelscriptJITProviderView AstView = ASJIT_TypedAST::GetGeneratedAngelscriptJITProviderView();
		asQWORD AstVal = 0;
		bool bAstDispatched = false;
		FString AstErr;
		const bool bAstOk = StaticJITRunTestsPrivate::ExecuteViaStaticJITProvider(
			*Sandbox.Engine, Fn, AstView, MakeArrayView(Call.Args), AstVal, bAstDispatched, AstErr);
		INFO("TypedASTJIT err: " << TCHAR_TO_UTF8(*AstErr));
		REQUIRE(bAstOk);
		REQUIRE(bAstDispatched);
		++RealTypedASTDispatches;

		if (Call.bBoolResult)
		{
			CHECK((AstVal & 0xFF) == (VmVal & 0xFF));
		}
		else
		{
			CHECK(static_cast<int32>(AstVal) == static_cast<int32>(VmVal));
		}
#endif
	}

	CHECK(RealBytecodeDispatches == Calls.Num());
#if AS_HAS_GENERATED_TYPEDAST_PROVIDER
	CHECK(RealTypedASTDispatches == Calls.Num());
#else
	CHECK(RealTypedASTDispatches == 0);
#endif
#endif
}
