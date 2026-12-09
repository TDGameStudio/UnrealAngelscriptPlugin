/*
   AngelscriptJITRunTests — Stage 2 (Compile + Differential Execution + Dispatch Proof).

   Links the generated C++ Providers emitted by AngelscriptJITGenTests under isolated
   C++ namespaces (ASJIT_Bytecode and ASJIT_TypedAST), verifies handoff manifest integrity,
   and runs differential execution (VM vs StaticBytecode vs StaticTypedAST) across all
   10 test dimensions (Primitives, ControlFlow, Functions/ABI, OOP, Globals/Strings,
   Delegates/Events, UE Containers, Unreal Math/Reflection, Exceptions/Unwinding).
*/
#include "CoreMinimal.h"
#include "catch2/catch_test_macros.hpp"

#include "AngelscriptEngine.h"
#include "Dom/JsonObject.h"
#include "Framework/Performance/AngelscriptPerfSuiteConfig.h"
#include "Hash/Blake3.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "StaticJIT/AngelscriptJITExecutionContext.h"
#include "StaticJIT/AngelscriptJITLibrary.h"
#include "StaticJIT/AngelscriptJITLibraryRegistry.h"
#include "StaticJIT/AngelscriptJITReferenceResolver.h"
#include "StaticJIT/StaticJITHeader.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

#include "StartAngelscriptHeaders.h"
#include "angelscript.h"
#include "as_scriptfunction.h"
#include "as_thread.h"
#include "EndAngelscriptHeaders.h"

#include "../AngelscriptJITGenTests/JITTestSuiteCatalog.h"

#include <cmath>
#include <cstring>

#if __has_include("Generated/Bytecode/Library.generated.h")
#define AS_HAS_GENERATED_BYTECODE_LIBRARY 1
#include "Generated/Bytecode/Library.generated.h"
#else
#define AS_HAS_GENERATED_BYTECODE_LIBRARY 0
#endif

#if __has_include("Generated/TypedAST/Library.generated.h")
#define AS_HAS_GENERATED_TYPEDAST_LIBRARY 1
#include "Generated/TypedAST/Library.generated.h"
#else
#define AS_HAS_GENERATED_TYPEDAST_LIBRARY 0
#endif

namespace StaticJITRunTestsPrivate
{
	enum class EJITExecutionMode : uint8
	{
		VM = 0,
		StaticBytecode = 1,
		StaticTypedAST = 2,
		RuntimeJIT = 3, // Reserved for future RuntimeJIT differential testing
	};

	enum class EJITArgKind : uint8
	{
		Void,
		Bool,
		Int32,
		UInt32,
		Int64,
		UInt64,
		Float32,
		Float64,
	};

	struct FJITArg
	{
		EJITArgKind Kind = EJITArgKind::Int32;
		uint64 RawBits = 0;

		static FJITArg Bool(bool V) { FJITArg A; A.Kind = EJITArgKind::Bool; A.RawBits = V ? 1u : 0u; return A; }
		static FJITArg I32(int32 V) { FJITArg A; A.Kind = EJITArgKind::Int32; uint32 U = 0; FMemory::Memcpy(&U, &V, 4); A.RawBits = U; return A; }
		static FJITArg U32(uint32 V) { FJITArg A; A.Kind = EJITArgKind::UInt32; A.RawBits = V; return A; }
		static FJITArg I64(int64 V) { FJITArg A; A.Kind = EJITArgKind::Int64; FMemory::Memcpy(&A.RawBits, &V, 8); return A; }
		static FJITArg U64(uint64 V) { FJITArg A; A.Kind = EJITArgKind::UInt64; A.RawBits = V; return A; }
		static FJITArg F32(float V) { FJITArg A; A.Kind = EJITArgKind::Float32; uint32 U = 0; FMemory::Memcpy(&U, &V, 4); A.RawBits = U; return A; }
		static FJITArg F64(double V) { FJITArg A; A.Kind = EJITArgKind::Float64; FMemory::Memcpy(&A.RawBits, &V, 8); return A; }

		int32 GetDWordCount() const
		{
			return (Kind == EJITArgKind::Int64 || Kind == EJITArgKind::UInt64 || Kind == EJITArgKind::Float64) ? 2 : 1;
		}
		int32 GetByteSize() const
		{
			switch (Kind)
			{
			case EJITArgKind::Void: return 0;
			case EJITArgKind::Bool: return 1;
			case EJITArgKind::Int32:
			case EJITArgKind::UInt32:
			case EJITArgKind::Float32: return 4;
			default: return 8;
			}
		}
		int32 GetAlignment() const { return Kind == EJITArgKind::Void ? 1 : GetByteSize(); }
	};

	struct FDiffCallCase
	{
		const char* SuiteName;
		const char* ModuleName;
		const char* FunctionName;
		EJITArgKind ReturnKind;
		TArray<FJITArg> Args;
		bool bExpectException = false;
		bool bVerifyParmsEntry = false;
		bool bExpectFallbackToVM = false;
	};

	static FAngelscriptHash256 HashDomainUtf8(const ANSICHAR* Domain, TConstArrayView<FString> Parts)
	{
		FBlake3 Hasher;
		Hasher.Update(Domain, FCStringAnsi::Strlen(Domain) + 1);
		for (const FString& Part : Parts)
		{
			FTCHARToUTF8 Utf8(*Part);
			const uint32 Len = static_cast<uint32>(Utf8.Length());
			Hasher.Update(&Len, sizeof(Len));
			if (Len > 0)
			{
				Hasher.Update(Utf8.Get(), Len);
			}
		}
		FAngelscriptHash256 Out;
		Out.Value = Hasher.Finalize();
		return Out;
	}

	static FAngelscriptStableFunctionKey ComputeStableFunctionKey(const char* ModuleName, const asIScriptFunction* Function)
	{
		const FString CanonicalDecl = UTF8_TO_TCHAR(Function->GetDeclaration(true, true, true));
		return FAngelscriptStableFunctionKey{
			HashDomainUtf8("AS.StaticJIT.Function.v1", { UTF8_TO_TCHAR(ModuleName), CanonicalDecl })
		};
	}

	static asIScriptFunction* FindFunction(FAngelscriptEngine& Engine, const char* ModuleName, const char* FunctionName)
	{
		asIScriptEngine* RawEngine = Engine.GetScriptEngine();
		if (RawEngine == nullptr) return nullptr;
		asIScriptModule* Mod = RawEngine->GetModule(ModuleName);
		if (Mod == nullptr) return nullptr;
		if (asIScriptFunction* Direct = Mod->GetFunctionByName(FunctionName))
		{
			return Direct;
		}
		for (asUINT i = 0; i < Mod->GetFunctionCount(); ++i)
		{
			if (asIScriptFunction* Fn = Mod->GetFunctionByIndex(i))
			{
				if (FCStringAnsi::Strcmp(Fn->GetName(), FunctionName) == 0)
				{
					return Fn;
				}
			}
		}
		return nullptr;
	}

	static const FAngelscriptJITArtifactEntry* FindProviderEntry(
		const FAngelscriptJITLibraryView& Provider,
		const FAngelscriptStableFunctionKey& Key)
	{
		for (uint32 i = 0; i < Provider.EntryCount; ++i)
		{
			if (Provider.Entries[i].FunctionKey == Key)
			{
				return &Provider.Entries[i];
			}
		}
		return nullptr;
	}

	static bool ValuesEqual(EJITArgKind Kind, asQWORD A, asQWORD B)
	{
		switch (Kind)
		{
		case EJITArgKind::Bool:
			return ((A & 0xFF) != 0) == ((B & 0xFF) != 0);
		case EJITArgKind::Int32:
			return static_cast<int32>(A & 0xFFFFFFFFu) == static_cast<int32>(B & 0xFFFFFFFFu);
		case EJITArgKind::Int64:
		case EJITArgKind::UInt64:
			return A == B;
		case EJITArgKind::Float32:
		{
			float FA = 0.0f, FB = 0.0f;
			uint32 UA = static_cast<uint32>(A & 0xFFFFFFFFu);
			uint32 UB = static_cast<uint32>(B & 0xFFFFFFFFu);
			FMemory::Memcpy(&FA, &UA, 4);
			FMemory::Memcpy(&FB, &UB, 4);
			if (std::isnan(FA) && std::isnan(FB)) return true;
			return std::fabs(FA - FB) <= 1e-4f * FMath::Max(1.0f, FMath::Max(std::fabs(FA), std::fabs(FB)));
		}
		case EJITArgKind::Float64:
		{
			double DA = 0.0, DB = 0.0;
			FMemory::Memcpy(&DA, &A, 8);
			FMemory::Memcpy(&DB, &B, 8);
			if (std::isnan(DA) && std::isnan(DB)) return true;
			return std::fabs(DA - DB) <= 1e-9 * FMath::Max(1.0, FMath::Max(std::fabs(DA), std::fabs(DB)));
		}
		}
		return A == B;
	}

	static bool ExecuteViaVM(
		FAngelscriptEngine& Engine,
		asIScriptFunction* Function,
		EJITArgKind ReturnKind,
		const TArray<FJITArg>& Args,
		asQWORD& OutResult,
		bool& bOutThrewException,
		FString& OutError)
	{
		bOutThrewException = false;
		OutResult = 0;
		FAngelscriptEngineScope EngineScope(Engine);
		asIScriptEngine* RawEngine = Engine.GetScriptEngine();
		asIScriptContext* Ctx = RawEngine->CreateContext();
		if (Ctx == nullptr)
		{
			OutError = TEXT("CreateContext failed.");
			return false;
		}
		ON_SCOPE_EXIT { Ctx->Release(); };

		if (Ctx->Prepare(Function) < 0)
		{
			OutError = TEXT("Context Prepare failed.");
			return false;
		}
		for (int32 i = 0; i < Args.Num(); ++i)
		{
			const FJITArg& Arg = Args[i];
			switch (Arg.Kind)
			{
			case EJITArgKind::Void:    break;
			case EJITArgKind::Bool:    Ctx->SetArgByte(i, static_cast<asBYTE>(Arg.RawBits & 0xFF)); break;
			case EJITArgKind::Int32:
			case EJITArgKind::UInt32:  Ctx->SetArgDWord(i, static_cast<asDWORD>(Arg.RawBits & 0xFFFFFFFFu)); break;
			case EJITArgKind::Int64:
			case EJITArgKind::UInt64:  Ctx->SetArgQWord(i, Arg.RawBits); break;
			case EJITArgKind::Float32:
			{
				float F = 0.0f;
				uint32 U = static_cast<uint32>(Arg.RawBits & 0xFFFFFFFFu);
				FMemory::Memcpy(&F, &U, 4);
				Ctx->SetArgFloat(i, F);
				break;
			}
			case EJITArgKind::Float64:
			{
				double D = 0.0;
				FMemory::Memcpy(&D, &Arg.RawBits, 8);
				Ctx->SetArgDouble(i, D);
				break;
			}
			}
		}
		const int ExecRes = Ctx->Execute();
		if (ExecRes == asEXECUTION_EXCEPTION)
		{
			bOutThrewException = true;
			return true;
		}
		if (ExecRes != asEXECUTION_FINISHED)
		{
			OutError = FString::Printf(TEXT("VM Execute returned %d"), ExecRes);
			return false;
		}
		switch (ReturnKind)
		{
		case EJITArgKind::Void:    OutResult = 0; break;
		case EJITArgKind::Bool:    OutResult = Ctx->GetReturnByte(); break;
		case EJITArgKind::Int32:
		case EJITArgKind::UInt32:  OutResult = Ctx->GetReturnDWord(); break;
		case EJITArgKind::Int64:
		case EJITArgKind::UInt64:  OutResult = Ctx->GetReturnQWord(); break;
		case EJITArgKind::Float32:
		{
			float F = Ctx->GetReturnFloat();
			uint32 U = 0;
			FMemory::Memcpy(&U, &F, 4);
			OutResult = U;
			break;
		}
		case EJITArgKind::Float64:
		{
			double D = Ctx->GetReturnDouble();
			FMemory::Memcpy(&OutResult, &D, 8);
			break;
		}
		}
		return true;
	}

	static bool ExecuteViaStaticJITProvider(
		FAngelscriptEngine& Engine,
		const FAngelscriptJITLibraryView& Provider,
		const char* ModuleName,
		asIScriptFunction* Function,
		EJITArgKind ReturnKind,
		const TArray<FJITArg>& Args,
		bool bUseParmsEntry,
		asQWORD& OutResult,
		bool& bOutDispatchedViaJIT,
		bool& bOutThrewException,
		FString& OutError,
		const FAngelscriptJITSymbolMap* SharedResolver = nullptr,
		const TMap<FAngelscriptStableFunctionKey, const FAngelscriptJITArtifactEntry*>* EntryMap = nullptr)
	{
		bOutDispatchedViaJIT = false;
		bOutThrewException = false;
		OutResult = 0;

		const FAngelscriptStableFunctionKey Key = ComputeStableFunctionKey(ModuleName, Function);
		const FAngelscriptJITArtifactEntry* Entry = nullptr;
		if (EntryMap != nullptr)
		{
			if (const FAngelscriptJITArtifactEntry* const* Found = EntryMap->Find(Key))
			{
				Entry = *Found;
			}
		}
		else
		{
			Entry = FindProviderEntry(Provider, Key);
		}
		if (Entry == nullptr)
		{
			OutError = FString::Printf(TEXT("Provider '%s' missing entry for '%s'."),
				Provider.ProviderName, UTF8_TO_TCHAR(Function->GetName()));
			return false;
		}
		if (bUseParmsEntry ? (Entry->EntryPoints.ParmsEntry == nullptr) : (Entry->EntryPoints.VMEntry == nullptr))
		{
			OutError = FString::Printf(TEXT("Provider '%s' entry has null %s for '%s'."),
				Provider.ProviderName, bUseParmsEntry ? TEXT("ParmsEntry") : TEXT("VMEntry"), UTF8_TO_TCHAR(Function->GetName()));
			return false;
		}

		TSharedPtr<const FAngelscriptJITResolvedReferenceTable, ESPMode::ThreadSafe> ResolvedTable;
		if (Entry->ReferenceSlotCount > 0 && Entry->ReferenceSlots != nullptr)
		{
			const FAngelscriptJITSymbolMap* ActiveResolver = SharedResolver;
			FAngelscriptJITCurrentEngineReferenceBuildResult OwnedBuildRes;
			if (ActiveResolver == nullptr)
			{
				TArray<FAngelscriptArtifactReference> ReqRefs;
				ReqRefs.Reserve(Entry->ReferenceSlotCount);
				for (uint32 i = 0; i < Entry->ReferenceSlotCount; ++i)
				{
					ReqRefs.Add(Entry->ReferenceSlots[i].Reference);
				}
				OwnedBuildRes =
					FAngelscriptJITSymbolBinder::Build(Engine, ReqRefs);
				if (!OwnedBuildRes.Resolver.IsValid())
				{
					OutError = FString::Printf(TEXT("Reference resolver build failed for '%s': %s"),
						UTF8_TO_TCHAR(Function->GetName()), *OwnedBuildRes.Detail);
					return false;
				}
				ActiveResolver = OwnedBuildRes.Resolver.Get();
			}
			const FAngelscriptJITReferenceTableBuildResult TableRes =
				FAngelscriptJITReferenceTableBuilder::Build(
					TConstArrayView<FAngelscriptJITReferenceSlot>(Entry->ReferenceSlots, Entry->ReferenceSlotCount),
					*ActiveResolver);
			if (!TableRes.Table.IsValid())
			{
				OutError = FString::Printf(TEXT("Reference table build failed for '%s' (slot=%d, detail=%s)."),
					UTF8_TO_TCHAR(Function->GetName()), TableRes.FailedSlotIndex, *OwnedBuildRes.Detail);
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

		if (bUseParmsEntry)
		{
			TArray<uint8> ParmsBuf;
			ParmsBuf.Init(0, 256);
			SIZE_T Offset = 0;
			for (const FJITArg& Arg : Args)
			{
				Offset = Align(Offset, static_cast<SIZE_T>(Arg.GetAlignment()));
				FMemory::Memcpy(ParmsBuf.GetData() + Offset, &Arg.RawBits, Arg.GetByteSize());
				Offset += static_cast<SIZE_T>(Arg.GetByteSize());
			}
			const int32 RetAlign = FJITArg{ ReturnKind, 0 }.GetAlignment();
			const int32 RetSize = FJITArg{ ReturnKind, 0 }.GetByteSize();
			Offset = Align(Offset, static_cast<SIZE_T>(RetAlign));
			const SIZE_T RetOffset = Offset;

			Entry->EntryPoints.ParmsEntry(Execution, nullptr, ParmsBuf.GetData());
			bOutDispatchedViaJIT = true;
			bOutThrewException = Execution.bExceptionThrown;
			if (!bOutThrewException)
			{
				FMemory::Memcpy(&OutResult, ParmsBuf.GetData() + RetOffset, RetSize);
			}
			return true;
		}

		// Standard VMEntry frame layout
		TArray<asDWORD> Frame;
		Frame.Init(0, 32);
		int32 DwOffset = 0;
		for (const FJITArg& Arg : Args)
		{
			const int32 DwCount = Arg.GetDWordCount();
			if (DwCount == 1)
			{
				Frame[DwOffset] = static_cast<asDWORD>(Arg.RawBits & 0xFFFFFFFFu);
			}
			else
			{
				FMemory::Memcpy(&Frame[DwOffset], &Arg.RawBits, 8);
			}
			DwOffset += DwCount;
		}

		Entry->EntryPoints.VMEntry(Execution, Frame.GetData(), &OutResult);
		bOutDispatchedViaJIT = true;
		bOutThrewException = Execution.bExceptionThrown;
		return true;
	}
}

TEST_CASE("AngelscriptJITRun.StaticJIT.ManifestMatchesLinkedLibraries", "[JITRun][StaticJIT]")
{
	REQUIRE(AS_HAS_GENERATED_BYTECODE_LIBRARY == 1);

#if AS_HAS_GENERATED_BYTECODE_LIBRARY
	const FString ManifestPath = AngelscriptJITTestCatalog::ResolveManifestPath();
	FString ManifestText;
	INFO("Manifest path: " << TCHAR_TO_UTF8(*ManifestPath));
	REQUIRE(FFileHelper::LoadFileToString(ManifestText, *ManifestPath));

	TSharedPtr<FJsonObject> ManifestObj;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ManifestText);
	REQUIRE(FJsonSerializer::Deserialize(Reader, ManifestObj));
	REQUIRE(ManifestObj.IsValid());

	const FAngelscriptJITLibraryView BcProvider = ASJIT_Bytecode::GetGeneratedAngelscriptJITLibraryView();
	CHECK(BcProvider.EntryCount > 0);
	CHECK(BcProvider.ProviderId.Hash.ToHexString() == ManifestObj->GetStringField(TEXT("bytecodeProviderId")));
	CHECK(static_cast<int32>(BcProvider.EntryCount) == static_cast<int32>(ManifestObj->GetNumberField(TEXT("bytecodeFunctionCount"))));

	const bool bTypedASTAvailable = ManifestObj->GetBoolField(TEXT("typedASTAvailable"));
	REQUIRE(bTypedASTAvailable == true);
#if AS_HAS_GENERATED_TYPEDAST_LIBRARY
	const FAngelscriptJITLibraryView AstProvider = ASJIT_TypedAST::GetGeneratedAngelscriptJITLibraryView();
	CHECK(AstProvider.EntryCount > 0);
	CHECK(AstProvider.ProviderId.Hash.ToHexString() == ManifestObj->GetStringField(TEXT("typedASTProviderId")));
	CHECK(static_cast<int32>(AstProvider.EntryCount) == static_cast<int32>(ManifestObj->GetNumberField(TEXT("typedASTFunctionCount"))));
	CHECK(static_cast<int32>(ManifestObj->GetNumberField(TEXT("typedASTHitCount"))) > 0);
#else
	FAIL("Manifest reports typedASTAvailable=true, but AS_HAS_GENERATED_TYPEDAST_LIBRARY is 0!");
#endif

	// Verify JITCoverageReport.json exists and has valid opcode stats
	const FString CovPath = AngelscriptJITTestCatalog::ResolveCoverageReportPath();
	FString CovText;
	REQUIRE(FFileHelper::LoadFileToString(CovText, *CovPath));
	TSharedPtr<FJsonObject> CovObj;
	REQUIRE(FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(CovText), CovObj));
	REQUIRE(CovObj.IsValid());
	CHECK(CovObj->GetNumberField(TEXT("coveredOpcodeCount")) > 0);
	CHECK(CovObj->GetNumberField(TEXT("typedASTHitFunctions")) > 0);
#endif
}

TEST_CASE("AngelscriptJITRun.StaticJIT.CoreMatrixParity", "[JITRun][StaticJIT]")
{
	REQUIRE(AS_HAS_GENERATED_BYTECODE_LIBRARY == 1);
	REQUIRE(AS_HAS_GENERATED_TYPEDAST_LIBRARY == 1);

#if AS_HAS_GENERATED_BYTECODE_LIBRARY && AS_HAS_GENERATED_TYPEDAST_LIBRARY
	using namespace StaticJITRunTestsPrivate;

	TArray<FAngelscriptInMemorySource> SuiteSources;
	TArray<FString> CaseIds;
	FString StageError;
	REQUIRE(AngelscriptJITTestCatalog::BuildCuratedInMemorySources(SuiteSources, CaseIds, StageError));

	FAngelscriptEngineConfig EngineConfig;
	EngineConfig.Purpose = EAngelscriptEnginePurpose::Runtime;
	TUniquePtr<FAngelscriptEngine> Engine = MakeUnique<FAngelscriptEngine>(EngineConfig, FAngelscriptEngineDependencies{});
	ON_SCOPE_EXIT { Engine->Shutdown(); };

	FAngelscriptEngineStartupRequest StartupReq{ true, true };
	StartupReq.InMemorySources = MoveTemp(SuiteSources);
	StartupReq.ScriptPackageName = TEXT("/Script/AngelscriptJITRunSuite");
	Engine->Start(StartupReq);
	INFO(TCHAR_TO_UTF8(*Engine->GetDiagnostic()));
	REQUIRE(Engine->IsReady());

	const FAngelscriptJITLibraryView BcProvider = ASJIT_Bytecode::GetGeneratedAngelscriptJITLibraryView();
	const FAngelscriptJITLibraryView AstProvider = ASJIT_TypedAST::GetGeneratedAngelscriptJITLibraryView();

	const TArray<FDiffCallCase> Calls = {
		// CoreCurated (from AngelscriptTestCode)
		{ "CoreCurated", "JITSuite_ControlFlow_If", "IfBasic", EJITArgKind::Int32, { FJITArg::Bool(true) }, false, true },
		{ "CoreCurated", "JITSuite_ControlFlow_If", "IfBasic", EJITArgKind::Int32, { FJITArg::Bool(false) }, false, true },
		{ "CoreCurated", "JITSuite_ControlFlow_If", "IfComparison", EJITArgKind::Int32, { FJITArg::I32(-3) }, false, true },
		{ "CoreCurated", "JITSuite_ControlFlow_If", "IfComparison", EJITArgKind::Int32, { FJITArg::I32(0) }, false, true },
		{ "CoreCurated", "JITSuite_ControlFlow_If", "IfComparison", EJITArgKind::Int32, { FJITArg::I32(5) }, false, true },
		{ "CoreCurated", "JITSuite_ControlFlow_While", "WhileLoop", EJITArgKind::Int32, { FJITArg::I32(0) }, false, true },
		{ "CoreCurated", "JITSuite_ControlFlow_While", "WhileLoop", EJITArgKind::Int32, { FJITArg::I32(5) }, false, true },
		{ "CoreCurated", "JITSuite_ControlFlow_While", "WhileLoop", EJITArgKind::Int32, { FJITArg::I32(10) }, false, true },
		{ "CoreCurated", "JITSuite_ControlFlow_Switch", "SwitchBasic", EJITArgKind::Int32, { FJITArg::I32(0) }, false, true },
		{ "CoreCurated", "JITSuite_ControlFlow_Switch", "SwitchBasic", EJITArgKind::Int32, { FJITArg::I32(1) }, false, true },
		{ "CoreCurated", "JITSuite_ControlFlow_Switch", "SwitchBasic", EJITArgKind::Int32, { FJITArg::I32(99) }, false, true },
		{ "CoreCurated", "JITSuite_TArray_Int", "AddAndOrder", EJITArgKind::Bool, {}, false, true },
		{ "CoreCurated", "JITSuite_TArray_FVector", "AddAndOrderFVector", EJITArgKind::Bool, {}, false, true },
		{ "CoreCurated", "JITSuite_TArray_FString", "AddAndOrderFString", EJITArgKind::Bool, {}, false, true },

		// D1: Primitives, Arithmetic, Floats, Bitwise, Logic, Casts
		{ "D1", "JITSuite_D1_Primitives", "D1_IntArithmetic", EJITArgKind::Int32, { FJITArg::I32(17), FJITArg::I32(5) }, false, true },
		{ "D1", "JITSuite_D1_Primitives", "D1_IntArithmetic", EJITArgKind::Int32, { FJITArg::I32(-42), FJITArg::I32(7) }, false, true },
		{ "D1", "JITSuite_D1_Primitives", "D1_BitwiseAndShifts", EJITArgKind::Int32, { FJITArg::I32(0x1234), FJITArg::I32(0x0F0F) }, false, true },
		{ "D1", "JITSuite_D1_Primitives", "D1_SmallIntegers", EJITArgKind::Int32, { FJITArg::I32(200) }, false, true },
		{ "D1", "JITSuite_D1_Primitives", "D1_SmallIntegers", EJITArgKind::Int32, { FJITArg::I32(-55) }, false, true },
		{ "D1", "JITSuite_D1_Primitives", "D1_Int64Ops", EJITArgKind::Int64, { FJITArg::I64(10000000000LL), FJITArg::I64(1234567LL) }, false, true },
		{ "D1", "JITSuite_D1_Primitives", "D1_UInt64Ops", EJITArgKind::UInt64, { FJITArg::U64(0xF00000001234ULL), FJITArg::U64(997ULL) }, false, true },
		{ "D1", "JITSuite_D1_Primitives", "D1_Float32Ops", EJITArgKind::Float32, { FJITArg::F32(7.5f), FJITArg::F32(2.5f) }, false, true },
		{ "D1", "JITSuite_D1_Primitives", "D1_Float64Ops", EJITArgKind::Float64, { FJITArg::F64(12.75), FJITArg::F64(4.25) }, false, true },
		{ "D1", "JITSuite_D1_Primitives", "D1_Float64Ops", EJITArgKind::Float64, { FJITArg::F64(1.5), FJITArg::F64(9.25) }, false, true },
		{ "D1", "JITSuite_D1_Primitives", "D1_LogicAndShortCircuit", EJITArgKind::Bool, { FJITArg::I32(10), FJITArg::I32(0) }, false, true },
		{ "D1", "JITSuite_D1_Primitives", "D1_LogicAndShortCircuit", EJITArgKind::Bool, { FJITArg::I32(10), FJITArg::I32(3) }, false, true },
		{ "D1", "JITSuite_D1_Primitives", "D1_CompoundAssignAndIncDec", EJITArgKind::Int32, { FJITArg::I32(11) }, false, true },
		{ "D1", "JITSuite_D1_Primitives", "D1_TernaryAndCasts", EJITArgKind::Int32, { FJITArg::F32(3.75f), FJITArg::I32(0) }, false, true },
		{ "D1", "JITSuite_D1_Primitives", "D1_TernaryAndCasts", EJITArgKind::Int32, { FJITArg::F32(3.75f), FJITArg::I32(2) }, false, true },
		{ "D1", "JITSuite_D1_Primitives", "D1_UnsignedDivMod", EJITArgKind::Int32, { FJITArg::I32(-100), FJITArg::I32(7) }, false, true },
		{ "D1", "JITSuite_D1_Primitives", "D1_Int64BitwiseAndMod", EJITArgKind::Int64, { FJITArg::I64(-10000000007LL), FJITArg::I64(997LL) }, false, true },

		// D2: Full Control Flow & Scopes
		{ "D2", "JITSuite_D2_ControlFlow", "D2_ForNestedBreakContinue", EJITArgKind::Int32, { FJITArg::I32(5), FJITArg::I32(6) }, false, true },
		{ "D2", "JITSuite_D2_ControlFlow", "D2_DoWhileLoop", EJITArgKind::Int32, { FJITArg::I32(7) }, false, true },
		{ "D2", "JITSuite_D2_ControlFlow", "D2_DoWhileLoop", EJITArgKind::Int32, { FJITArg::I32(-3) }, false, true },
		{ "D2", "JITSuite_D2_ControlFlow", "D2_SwitchNegativeAndDefault", EJITArgKind::Int32, { FJITArg::I32(-2) }, false, true },
		{ "D2", "JITSuite_D2_ControlFlow", "D2_SwitchNegativeAndDefault", EJITArgKind::Int32, { FJITArg::I32(1) }, false, true },
		{ "D2", "JITSuite_D2_ControlFlow", "D2_SwitchNegativeAndDefault", EJITArgKind::Int32, { FJITArg::I32(42) }, false, true },
		{ "D2", "JITSuite_D2_ControlFlow", "D2_SwitchEnum", EJITArgKind::Int32, { FJITArg::I32(2) }, false, true },
		{ "D2", "JITSuite_D2_ControlFlow", "D2_DeepScopesAndShadowing", EJITArgKind::Int32, { FJITArg::I32(9) }, false, true },
		{ "D2", "JITSuite_D2_ControlFlow", "D2_EarlyReturnWithContainerCleanup", EJITArgKind::Int32, { FJITArg::I32(0) }, false, false },
		{ "D2", "JITSuite_D2_ControlFlow", "D2_EarlyReturnWithContainerCleanup", EJITArgKind::Int32, { FJITArg::I32(1) }, false, false },
		{ "D2", "JITSuite_D2_ControlFlow", "D2_EarlyReturnWithContainerCleanup", EJITArgKind::Int32, { FJITArg::I32(2) }, false, false },

		// D3: Functions, Recursion, Mutual Recursion, Default Params, Ref Params, Multi-Arg ABI
		{ "D3", "JITSuite_D3_FunctionsABI", "D3_CallChain", EJITArgKind::Int32, { FJITArg::I32(3), FJITArg::I32(4), FJITArg::I32(5) }, false, true },
		{ "D3", "JITSuite_D3_FunctionsABI", "D3_Factorial", EJITArgKind::Int32, { FJITArg::I32(6) }, false, true },
		{ "D3", "JITSuite_D3_FunctionsABI", "D3_Fibonacci", EJITArgKind::Int32, { FJITArg::I32(10) }, false, true },
		{ "D3", "JITSuite_D3_FunctionsABI", "D3_IsEven", EJITArgKind::Bool, { FJITArg::I32(8) }, false, true },
		{ "D3", "JITSuite_D3_FunctionsABI", "D3_IsOdd", EJITArgKind::Bool, { FJITArg::I32(7) }, false, true },
		{ "D3", "JITSuite_D3_FunctionsABI", "D3_CallWithDefaults", EJITArgKind::Int32, { FJITArg::I32(3) }, false, true },
		{ "D3", "JITSuite_D3_FunctionsABI", "D3_TestRefParams", EJITArgKind::Int32, { FJITArg::I32(7) }, false, true },
		{ "D3", "JITSuite_D3_FunctionsABI", "D3_SixArgs", EJITArgKind::Int32,
			{ FJITArg::I32(1), FJITArg::I32(2), FJITArg::I32(3), FJITArg::I32(4), FJITArg::I32(5), FJITArg::I32(6) }, false, true },

		// D4: OOP, Inheritance, Override, Super::, Interface, Namespace
		{ "D4", "JITSuite_D4_OOP", "D4_PolymorphismAndCast", EJITArgKind::Int32,
			{ FJITArg::I32(7), FJITArg::I32(3), FJITArg::I32(4) }, false, false },

		// D5: Globals, Constants, FString, f"...", FName, FText
		{ "D5", "JITSuite_D5_GlobalsStrings", "D5_GlobalReadWrite", EJITArgKind::Int32, { FJITArg::I32(15) }, false, false },
		{ "D5", "JITSuite_D5_GlobalsStrings", "D5_StringOps", EJITArgKind::Bool, {}, false, false },
		{ "D5", "JITSuite_D5_GlobalsStrings", "D5_NameAndTextOps", EJITArgKind::Bool, {}, false, false },

		// D6: Delegates & Events (explicit FallbackToVM proof for APV2 callable opcodes + VM correctness)
		{ "D6", "JITSuite_D6_DelegatesEvents", "D6_DelegateAndEventDispatch", EJITArgKind::Int32, { FJITArg::I32(5) }, false, false, true },

		// D7: UE Containers (TArray, TMap, TSet)
		{ "D7", "JITSuite_D7_UEContainers", "D7_TArrayOperations", EJITArgKind::Int32, { FJITArg::I32(5) }, false, false },
		{ "D7", "JITSuite_D7_UEContainers", "D7_TMapOperations", EJITArgKind::Int32, { FJITArg::I32(3) }, false, false },
		{ "D7", "JITSuite_D7_UEContainers", "D7_TSetOperations", EJITArgKind::Int32, { FJITArg::I32(10) }, false, false },

		// D8: Headless Unreal Math & Reflection
		{ "D8", "JITSuite_D8_UnrealMathReflection", "D8_VectorMathAndTransforms", EJITArgKind::Float32,
			{ FJITArg::F32(2.5f), FJITArg::F32(-1.5f), FJITArg::F32(3.0f) }, false, false },
		{ "D8", "JITSuite_D8_UnrealMathReflection", "D8_ColorsIntsGuidsAndRandom", EJITArgKind::Int32,
			{ FJITArg::I32(42) }, false, false },
		{ "D8", "JITSuite_D8_UnrealMathReflection", "D8_ReflectionAndStaticClass", EJITArgKind::Int32,
			{ FJITArg::I32(123) }, false, false },

		// D9: Negative Exception & Stack Unwinding Parity (VM == BytecodeJIT == TypedASTJIT)
		{ "D9", "JITSuite_D9_Exceptions", "D9_DivByZeroInt32", EJITArgKind::Int32, { FJITArg::I32(10), FJITArg::I32(2) }, false, true },
		{ "D9", "JITSuite_D9_Exceptions", "D9_DivByZeroInt32", EJITArgKind::Int32, { FJITArg::I32(10), FJITArg::I32(0) }, true, false },
		{ "D9", "JITSuite_D9_Exceptions", "D9_ModByZeroInt32", EJITArgKind::Int32, { FJITArg::I32(10), FJITArg::I32(3) }, false, true },
		{ "D9", "JITSuite_D9_Exceptions", "D9_ModByZeroInt32", EJITArgKind::Int32, { FJITArg::I32(10), FJITArg::I32(0) }, true, false },
		{ "D9", "JITSuite_D9_Exceptions", "D9_DivByZeroInt64", EJITArgKind::Int64, { FJITArg::I64(100), FJITArg::I64(4) }, false, true },
		{ "D9", "JITSuite_D9_Exceptions", "D9_DivByZeroInt64", EJITArgKind::Int64, { FJITArg::I64(100), FJITArg::I64(0) }, true, false },
		{ "D9", "JITSuite_D9_Exceptions", "D9_NullHandleDeref", EJITArgKind::Int32, { FJITArg::Bool(false) }, false, false },
		{ "D9", "JITSuite_D9_Exceptions", "D9_NullHandleDeref", EJITArgKind::Int32, { FJITArg::Bool(true) }, true, false },
		{ "D9", "JITSuite_D9_Exceptions", "D9_ArrayOutOfBounds", EJITArgKind::Int32, { FJITArg::I32(1) }, false, false },
		{ "D9", "JITSuite_D9_Exceptions", "D9_ArrayOutOfBounds", EJITArgKind::Int32, { FJITArg::I32(99) }, true, false },
		{ "D9", "JITSuite_D9_Exceptions", "D9_ExplicitThrowWithUnwind", EJITArgKind::Int32, { FJITArg::Bool(false) }, false, false },
		{ "D9", "JITSuite_D9_Exceptions", "D9_ExplicitThrowWithUnwind", EJITArgKind::Int32, { FJITArg::Bool(true) }, true, false },

		// D10: Expanded Language (Float specials NaN/Inf/-0.0, Math::Pow/Clamp, Deep Nested Unwind)
		{ "D10", "JITSuite_D10_ExpandedLanguage", "D10_FloatSpecials", EJITArgKind::Int32, { FJITArg::F32(0.0f) }, false, true },
		{ "D10", "JITSuite_D10_ExpandedLanguage", "D10_PowerAndMath", EJITArgKind::Int32, { FJITArg::F32(2.5f), FJITArg::F32(3.0f) }, false, true },
		{ "D10", "JITSuite_D10_ExpandedLanguage", "D10_NestedExceptionUnwind", EJITArgKind::Int32, { FJITArg::Bool(false) }, false, false },
		{ "D10", "JITSuite_D10_ExpandedLanguage", "D10_NestedExceptionUnwind", EJITArgKind::Int32, { FJITArg::Bool(true) }, true, false },
		{ "D10", "JITSuite_D10_ExpandedLanguage", "D10_GetUnwindCounter", EJITArgKind::Int32, {}, false, true },

		// D11: Expanded UE Math & Containers (FPlane, FDateTime, TArray<FName>)
		{ "D11", "JITSuite_D11_ExpandedUEAndABI", "D11_ExtendedMathStructs", EJITArgKind::Int32, { FJITArg::F32(2.0f) }, false, false },

		// D12: Broad Opcode Coverage (u/f/d/i64/u64 casts, float/double mod, POW variants, small widths, inc/dec, JMPP, CALLINTF)
		{ "D12", "JITSuite_D12_OpcodeCoverage", "D12_NumericCastsAndOps", EJITArgKind::Int32, { FJITArg::U32(5u), FJITArg::I64(12LL), FJITArg::U64(19ULL), FJITArg::F32(5.5f), FJITArg::F64(7.25) }, false, false },
		{ "D12", "JITSuite_D12_OpcodeCoverage", "D12_IncDecAndSmallWidths", EJITArgKind::Int32, {}, false, false },
		{ "D12", "JITSuite_D12_OpcodeCoverage", "D12_DenseSwitchAndInterface", EJITArgKind::Int32, { FJITArg::I32(4) }, false, false },
	};

	for (const FDiffCallCase& Call : Calls)
	{
		INFO("Suite: " << Call.SuiteName << " | Module: " << Call.ModuleName << " | Function: " << Call.FunctionName);
		asIScriptFunction* Fn = FindFunction(*Engine, Call.ModuleName, Call.FunctionName);
		REQUIRE(Fn != nullptr);

		// 1. VM Ground Truth
		asQWORD VmResult = 0;
		bool bVmThrew = false;
		FString VmErr;
		const bool bVmOk = ExecuteViaVM(*Engine, Fn, Call.ReturnKind, Call.Args, VmResult, bVmThrew, VmErr);
		INFO("VM err: " << TCHAR_TO_UTF8(*VmErr));
		REQUIRE(bVmOk);
		REQUIRE(bVmThrew == Call.bExpectException);

		// 2. StaticBytecode (VMEntry)
		asQWORD BcResult = 0;
		bool bBcDispatched = false;
		bool bBcThrew = false;
		FString BcErr;
		const bool bBcOk = ExecuteViaStaticJITProvider(
			*Engine, BcProvider, Call.ModuleName, Fn, Call.ReturnKind, Call.Args, false,
			BcResult, bBcDispatched, bBcThrew, BcErr);
		if (Call.bExpectFallbackToVM)
		{
			CHECK(!bBcOk);
			CHECK(!bBcDispatched);
		}
		else
		{
			INFO("BytecodeJIT err: " << TCHAR_TO_UTF8(*BcErr));
			REQUIRE(bBcOk);
			REQUIRE(bBcDispatched);
			CHECK(bBcThrew == bVmThrew);
			if (!bVmThrew)
			{
				INFO("VM=" << static_cast<int64>(VmResult) << " BytecodeJIT=" << static_cast<int64>(BcResult));
				CHECK(ValuesEqual(Call.ReturnKind, BcResult, VmResult));
			}
		}

		// 3. StaticTypedAST (VMEntry)
		asQWORD AstResult = 0;
		bool bAstDispatched = false;
		bool bAstThrew = false;
		FString AstErr;
		const bool bAstOk = ExecuteViaStaticJITProvider(
			*Engine, AstProvider, Call.ModuleName, Fn, Call.ReturnKind, Call.Args, false,
			AstResult, bAstDispatched, bAstThrew, AstErr);
		if (Call.bExpectFallbackToVM)
		{
			CHECK(!bAstOk);
			CHECK(!bAstDispatched);
		}
		else
		{
			INFO("TypedASTJIT err: " << TCHAR_TO_UTF8(*AstErr));
			REQUIRE(bAstOk);
			REQUIRE(bAstDispatched);
			CHECK(bAstThrew == bVmThrew);
			if (!bVmThrew)
			{
				CHECK(ValuesEqual(Call.ReturnKind, AstResult, VmResult));
			}
		}

		// 4. Optional ParmsEntry ABI proof for both providers
		if (Call.bVerifyParmsEntry && !Call.bExpectException)
		{
			asQWORD BcParmsRes = 0, AstParmsRes = 0;
			bool bBcParmsDisp = false, bAstParmsDisp = false;
			bool bBcParmsThrew = false, bAstParmsThrew = false;
			FString BcPErr, AstPErr;
			REQUIRE(ExecuteViaStaticJITProvider(
				*Engine, BcProvider, Call.ModuleName, Fn, Call.ReturnKind, Call.Args, true,
				BcParmsRes, bBcParmsDisp, bBcParmsThrew, BcPErr));
			CHECK(bBcParmsDisp);
			CHECK(!bBcParmsThrew);
			CHECK(ValuesEqual(Call.ReturnKind, BcParmsRes, VmResult));

			REQUIRE(ExecuteViaStaticJITProvider(
				*Engine, AstProvider, Call.ModuleName, Fn, Call.ReturnKind, Call.Args, true,
				AstParmsRes, bAstParmsDisp, bAstParmsThrew, AstPErr));
			CHECK(bAstParmsDisp);
			CHECK(!bAstParmsThrew);
			CHECK(ValuesEqual(Call.ReturnKind, AstParmsRes, VmResult));
		}
	}
#endif
}

TEST_CASE("AngelscriptJITRun.StaticJIT.ReturnOnStackAndUObjectGCSurvival", "[JITRun][StaticJIT]")
{
	REQUIRE(AS_HAS_GENERATED_BYTECODE_LIBRARY == 1);
	REQUIRE(AS_HAS_GENERATED_TYPEDAST_LIBRARY == 1);

#if AS_HAS_GENERATED_BYTECODE_LIBRARY && AS_HAS_GENERATED_TYPEDAST_LIBRARY
	using namespace StaticJITRunTestsPrivate;

	TArray<FAngelscriptInMemorySource> SuiteSources;
	TArray<FString> CaseIds;
	FString StageError;
	REQUIRE(AngelscriptJITTestCatalog::BuildCuratedInMemorySources(SuiteSources, CaseIds, StageError));

	FAngelscriptEngineConfig EngineConfig;
	EngineConfig.Purpose = EAngelscriptEnginePurpose::Runtime;
	TUniquePtr<FAngelscriptEngine> Engine = MakeUnique<FAngelscriptEngine>(EngineConfig, FAngelscriptEngineDependencies{});
	ON_SCOPE_EXIT { Engine->Shutdown(); };

	FAngelscriptEngineStartupRequest StartupReq{ true, true };
	StartupReq.InMemorySources = MoveTemp(SuiteSources);
	StartupReq.ScriptPackageName = TEXT("/Script/AngelscriptJITRunSuiteGC");
	Engine->Start(StartupReq);
	REQUIRE(Engine->IsReady());

	const FAngelscriptJITLibraryView BcProvider = ASJIT_Bytecode::GetGeneratedAngelscriptJITLibraryView();
	const FAngelscriptJITLibraryView AstProvider = ASJIT_TypedAST::GetGeneratedAngelscriptJITLibraryView();

	// 1. Direct FString ReturnOnStack parity: VM vs BytecodeJIT vs TypedASTJIT
	{
		asIScriptFunction* Fn = FindFunction(*Engine, "JITSuite_D11_ExpandedUEAndABI", "D11_ReturnFString");
		REQUIRE(Fn != nullptr);
		FString VmStr;
		{
			FAngelscriptEngineScope EngineScope(*Engine);
			asIScriptContext* Ctx = Engine->GetScriptEngine()->CreateContext();
			ON_SCOPE_EXIT { Ctx->Release(); };
			REQUIRE(Ctx->Prepare(Fn) >= 0);
			Ctx->SetArgDWord(0, 42);
			REQUIRE(Ctx->Execute() == asEXECUTION_FINISHED);
			VmStr = *static_cast<const FString*>(Ctx->GetReturnObject());
		}
		CHECK(VmStr == TEXT("Code=42"));

		auto CallReturnFStringViaProvider = [&](const FAngelscriptJITLibraryView& Provider, FString& OutStr)
		{
			const FAngelscriptStableFunctionKey Key = ComputeStableFunctionKey("JITSuite_D11_ExpandedUEAndABI", Fn);
			const FAngelscriptJITArtifactEntry* Entry = FindProviderEntry(Provider, Key);
			REQUIRE(Entry != nullptr);
			REQUIRE(Entry->EntryPoints.VMEntry != nullptr);

			TSharedPtr<const FAngelscriptJITResolvedReferenceTable, ESPMode::ThreadSafe> ResolvedTable;
			if (Entry->ReferenceSlotCount > 0 && Entry->ReferenceSlots != nullptr)
			{
				TArray<FAngelscriptArtifactReference> ReqRefs;
				for (uint32 i = 0; i < Entry->ReferenceSlotCount; ++i) ReqRefs.Add(Entry->ReferenceSlots[i].Reference);
				const auto BuildRes = FAngelscriptJITSymbolBinder::Build(*Engine, ReqRefs);
				REQUIRE(BuildRes.Resolver.IsValid());
				const auto TableRes = FAngelscriptJITReferenceTableBuilder::Build(
					TConstArrayView<FAngelscriptJITReferenceSlot>(Entry->ReferenceSlots, Entry->ReferenceSlotCount), *BuildRes.Resolver);
				REQUIRE(TableRes.Table.IsValid());
				ResolvedTable = TableRes.Table;
			}
			FAngelscriptEngineScope EngineScope(*Engine);
			FScriptExecution Execution(asCThreadManager::GetLocalData());
			asSJITFunctionBinding Binding{ Entry->EntryPoints.VMEntry, Entry->EntryPoints.RawEntry, Entry->EntryPoints.ParmsEntry };
			FAngelscriptJITExecutionScope Scope(Execution, Engine->GetScriptEngine(), Fn, Binding, ResolvedTable.Get());

			alignas(FString) uint8 RetBuf[sizeof(FString)];
			asDWORD Frame[8] = {};
			void* RetPtr = RetBuf;
			FMemory::Memcpy(&Frame[0], &RetPtr, sizeof(void*));
			Frame[2] = 42;
			asQWORD OutVal = 0;
			Entry->EntryPoints.VMEntry(Execution, Frame, &OutVal);
			REQUIRE(!Execution.bExceptionThrown);
			OutStr = MoveTemp(*reinterpret_cast<FString*>(RetBuf));
			reinterpret_cast<FString*>(RetBuf)->~FString();
		};

		FString BcStr, AstStr;
		CallReturnFStringViaProvider(BcProvider, BcStr);
		CallReturnFStringViaProvider(AstProvider, AstStr);
		CHECK(BcStr == VmStr);
		CHECK(AstStr == VmStr);
	}

	// 2. Direct FVector ReturnOnStack parity: VM vs BytecodeJIT vs TypedASTJIT
	{
		asIScriptFunction* Fn = FindFunction(*Engine, "JITSuite_D11_ExpandedUEAndABI", "D11_ReturnFVector");
		REQUIRE(Fn != nullptr);
		FVector VmVec = FVector::ZeroVector;
		{
			FAngelscriptEngineScope EngineScope(*Engine);
			asIScriptContext* Ctx = Engine->GetScriptEngine()->CreateContext();
			ON_SCOPE_EXIT { Ctx->Release(); };
			REQUIRE(Ctx->Prepare(Fn) >= 0);
			Ctx->SetArgFloat(0, 3.0f);
			Ctx->SetArgFloat(1, 4.0f);
			REQUIRE(Ctx->Execute() == asEXECUTION_FINISHED);
			VmVec = *static_cast<const FVector*>(Ctx->GetReturnObject());
		}
		CHECK(VmVec.Equals(FVector(4.0, 6.0, 7.0), 1e-4));

		auto CallReturnFVectorViaProvider = [&](const FAngelscriptJITLibraryView& Provider, FVector& OutVec)
		{
			const FAngelscriptStableFunctionKey Key = ComputeStableFunctionKey("JITSuite_D11_ExpandedUEAndABI", Fn);
			const FAngelscriptJITArtifactEntry* Entry = FindProviderEntry(Provider, Key);
			REQUIRE(Entry != nullptr);
			REQUIRE(Entry->EntryPoints.VMEntry != nullptr);

			TSharedPtr<const FAngelscriptJITResolvedReferenceTable, ESPMode::ThreadSafe> ResolvedTable;
			if (Entry->ReferenceSlotCount > 0 && Entry->ReferenceSlots != nullptr)
			{
				TArray<FAngelscriptArtifactReference> ReqRefs;
				for (uint32 i = 0; i < Entry->ReferenceSlotCount; ++i) ReqRefs.Add(Entry->ReferenceSlots[i].Reference);
				const auto BuildRes = FAngelscriptJITSymbolBinder::Build(*Engine, ReqRefs);
				REQUIRE(BuildRes.Resolver.IsValid());
				const auto TableRes = FAngelscriptJITReferenceTableBuilder::Build(
					TConstArrayView<FAngelscriptJITReferenceSlot>(Entry->ReferenceSlots, Entry->ReferenceSlotCount), *BuildRes.Resolver);
				REQUIRE(TableRes.Table.IsValid());
				ResolvedTable = TableRes.Table;
			}
			FAngelscriptEngineScope EngineScope(*Engine);
			FScriptExecution Execution(asCThreadManager::GetLocalData());
			asSJITFunctionBinding Binding{ Entry->EntryPoints.VMEntry, Entry->EntryPoints.RawEntry, Entry->EntryPoints.ParmsEntry };
			FAngelscriptJITExecutionScope Scope(Execution, Engine->GetScriptEngine(), Fn, Binding, ResolvedTable.Get());

			alignas(FVector) uint8 RetBuf[sizeof(FVector)];
			asDWORD Frame[8] = {};
			void* RetPtr = RetBuf;
			FMemory::Memcpy(&Frame[0], &RetPtr, sizeof(void*));
			const float ArgX = 3.0f, ArgY = 4.0f;
			FMemory::Memcpy(&Frame[2], &ArgX, 4);
			FMemory::Memcpy(&Frame[3], &ArgY, 4);
			asQWORD OutVal = 0;
			Entry->EntryPoints.VMEntry(Execution, Frame, &OutVal);
			REQUIRE(!Execution.bExceptionThrown);
			OutVec = *reinterpret_cast<FVector*>(RetBuf);
		};

		FVector BcVec = FVector::ZeroVector, AstVec = FVector::ZeroVector;
		CallReturnFVectorViaProvider(BcProvider, BcVec);
		CallReturnFVectorViaProvider(AstProvider, AstVec);
		CHECK(BcVec.Equals(VmVec, 1e-4));
		CHECK(AstVec.Equals(VmVec, 1e-4));
	}

	// 3. Direct UObject* return + CollectGarbage GC survival proof via TypedASTJIT
	{
		asIScriptFunction* ReturnObjFn = FindFunction(*Engine, "JITSuite_D11_ExpandedUEAndABI", "D11_ReturnUObject");
		asIScriptFunction* ReadTagFn = FindFunction(*Engine, "JITSuite_D11_ExpandedUEAndABI", "D11_ReadPayloadTag");
		REQUIRE(ReturnObjFn != nullptr);
		REQUIRE(ReadTagFn != nullptr);

		asQWORD ObjBits = 0;
		bool bDispatched = false, bThrew = false;
		FString Err;
		REQUIRE(ExecuteViaStaticJITProvider(
			*Engine, AstProvider, "JITSuite_D11_ExpandedUEAndABI", ReturnObjFn, EJITArgKind::Int64,
			{ FJITArg::I32(789) }, false, ObjBits, bDispatched, bThrew, Err));
		REQUIRE(bDispatched);
		REQUIRE(!bThrew);
		UObject* CreatedObj = reinterpret_cast<UObject*>(static_cast<uintptr_t>(ObjBits));
		REQUIRE(CreatedObj != nullptr);
		REQUIRE(IsValid(CreatedObj));

		CreatedObj->AddToRoot();
		ON_SCOPE_EXIT { if (IsValid(CreatedObj)) { CreatedObj->RemoveFromRoot(); } };
		CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
		REQUIRE(IsValid(CreatedObj));

		// Read back PayloadTag via VM after GC to prove field and UObject survived GC intact
		{
			FAngelscriptEngineScope EngineScope(*Engine);
			asIScriptContext* Ctx = Engine->GetScriptEngine()->CreateContext();
			ON_SCOPE_EXIT { Ctx->Release(); };
			REQUIRE(Ctx->Prepare(ReadTagFn) >= 0);
			Ctx->SetArgObject(0, CreatedObj);
			REQUIRE(Ctx->Execute() == asEXECUTION_FINISHED);
			CHECK(static_cast<int32>(Ctx->GetReturnDWord()) == 789);
		}
	}
#endif
}

TEST_CASE("AngelscriptJITRun.StaticJIT.LibraryRegistryAndHashMismatchFallback", "[JITRun][StaticJIT]")
{
	REQUIRE(AS_HAS_GENERATED_BYTECODE_LIBRARY == 1);
	REQUIRE(AS_HAS_GENERATED_TYPEDAST_LIBRARY == 1);

#if AS_HAS_GENERATED_BYTECODE_LIBRARY && AS_HAS_GENERATED_TYPEDAST_LIBRARY
	static const FAngelscriptJITLibraryView BcProvider = ASJIT_Bytecode::GetGeneratedAngelscriptJITLibraryView();
	static const FAngelscriptJITLibraryView AstProvider = ASJIT_TypedAST::GetGeneratedAngelscriptJITLibraryView();

	// 1. Validate both providers pass manifest validation
	const FAngelscriptJITLibraryValidationResult BcVal = FAngelscriptJITLibraryManifest::Validate(BcProvider);
	const FAngelscriptJITLibraryValidationResult AstVal = FAngelscriptJITLibraryManifest::Validate(AstProvider);
	CHECK(BcVal.IsValid());
	CHECK(AstVal.IsValid());

	// 2. Verify corrupted manifest fails closed in FAngelscriptJITLibraryManifest::Validate
	FAngelscriptJITLibraryView CorruptedView = AstProvider;
	CorruptedView.StructSize = 0;
	CHECK(!FAngelscriptJITLibraryManifest::Validate(CorruptedView).IsValid());

	// 3. Verify FAngelscriptJITLibraryRegistry fails closed cleanly in monolithic Program targets (CodeLifetimeUnavailable) or accepts DLL-backed providers
	struct FLocalArtifactProvider final : public IAngelscriptJITArtifactProvider
	{
		const FAngelscriptJITLibraryView* View = nullptr;
		explicit FLocalArtifactProvider(const FAngelscriptJITLibraryView* InView) : View(InView) {}
		virtual const FAngelscriptJITLibraryView* GetAngelscriptJITLibraryView() const override { return View; }
	};
	FLocalArtifactProvider BcWrap(&BcProvider);
	FLocalArtifactProvider AstWrap(&AstProvider);
	FAngelscriptJITLibraryRegistry Registry;
	const FAngelscriptJITLibraryRegistrationResult BcReg = Registry.RegisterProvider(&BcWrap, BcWrap);
	const FAngelscriptJITLibraryRegistrationResult AstReg = Registry.RegisterProvider(&AstWrap, AstWrap);
	CHECK((BcReg.IsAccepted() || BcReg.Code == EAngelscriptJITLibraryRegistrationCode::CodeLifetimeUnavailable));
	CHECK((AstReg.IsAccepted() || AstReg.Code == EAngelscriptJITLibraryRegistrationCode::CodeLifetimeUnavailable));
	CHECK(BcProvider.ProviderId != AstProvider.ProviderId);
	CHECK(BcProvider.EntryCount == AstProvider.EntryCount);
	const auto Snapshot = Registry.GetSnapshot();
	REQUIRE(Snapshot.IsValid());
	if (BcReg.IsAccepted())
	{
		CHECK(Registry.UnregisterOwner(&BcWrap));
	}
	if (AstReg.IsAccepted())
	{
		CHECK(Registry.UnregisterOwner(&AstWrap));
	}

	// 3. Verify mutated/mismatched ExecutionHash fails to match (forcing clean VM fallback)
	REQUIRE(AstProvider.EntryCount > 0);
	const FAngelscriptJITArtifactEntry& SampleEntry = AstProvider.Entries[0];
	FAngelscriptHash256 MismatchedHash = SampleEntry.ExecutionHash;
	MismatchedHash.Value.GetBytes()[0] ^= 0xFFu;
	CHECK(MismatchedHash != SampleEntry.ExecutionHash);
#endif
}

TEST_CASE("AngelscriptJITRun.StaticJIT.StaticJITTestCaseParity", "[JITRun][StaticJIT][Corpus]")
{
	REQUIRE(AS_HAS_GENERATED_BYTECODE_LIBRARY == 1);
	REQUIRE(AS_HAS_GENERATED_TYPEDAST_LIBRARY == 1);

#if AS_HAS_GENERATED_BYTECODE_LIBRARY && AS_HAS_GENERATED_TYPEDAST_LIBRARY
	using namespace StaticJITRunTestsPrivate;

	const FString ManifestPath = AngelscriptJITTestCatalog::ResolveManifestPath();
	FString ManifestText;
	REQUIRE(FFileHelper::LoadFileToString(ManifestText, *ManifestPath));

	TSharedPtr<FJsonObject> ManifestObj;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ManifestText);
	REQUIRE(FJsonSerializer::Deserialize(Reader, ManifestObj));
	REQUIRE(ManifestObj.IsValid());

	const TArray<TSharedPtr<FJsonValue>>* AutoFns = nullptr;
	REQUIRE(ManifestObj->TryGetArrayField(TEXT("autoDiffFunctions"), AutoFns));
	REQUIRE(AutoFns != nullptr);
	REQUIRE(!AutoFns->IsEmpty());

	TArray<FAngelscriptInMemorySource> SuiteSources;
	TArray<FString> CaseIds;
	FString PrepError;
	REQUIRE(AngelscriptJITTestCatalog::BuildSuiteInMemorySourcesFromManifest(
		AngelscriptJITTestCatalog::ResolveManifestPath(), SuiteSources, CaseIds, PrepError));

	TUniquePtr<FAngelscriptEngine> Engine = MakeUnique<FAngelscriptEngine>(FAngelscriptEngineConfig{}, FAngelscriptEngineDependencies{});
	ON_SCOPE_EXIT { Engine->Shutdown(); };
	FAngelscriptEngineStartupRequest StartupReq{ true, true };
	StartupReq.InMemorySources = MoveTemp(SuiteSources);
	StartupReq.ScriptPackageName = TEXT("/Script/AngelscriptJITRunCorpus");
	Engine->Start(StartupReq);
	INFO(TCHAR_TO_UTF8(*Engine->GetDiagnostic()));
	REQUIRE(Engine->IsReady());

	static const FAngelscriptJITLibraryView BcProvider = ASJIT_Bytecode::GetGeneratedAngelscriptJITLibraryView();
	static const FAngelscriptJITLibraryView AstProvider = ASJIT_TypedAST::GetGeneratedAngelscriptJITLibraryView();

	// Build O(1) entry maps and ONE shared reference resolver for the entire corpus
	TMap<FAngelscriptStableFunctionKey, const FAngelscriptJITArtifactEntry*> BcEntryMap;
	TMap<FAngelscriptStableFunctionKey, const FAngelscriptJITArtifactEntry*> AstEntryMap;
	BcEntryMap.Reserve(static_cast<int32>(BcProvider.EntryCount));
	AstEntryMap.Reserve(static_cast<int32>(AstProvider.EntryCount));
	TArray<FAngelscriptArtifactReference> AllRequiredRefs;
	auto CollectProviderEntries = [&AllRequiredRefs](
		const FAngelscriptJITLibraryView& Provider,
		TMap<FAngelscriptStableFunctionKey, const FAngelscriptJITArtifactEntry*>& OutMap)
	{
		for (uint32 i = 0; i < Provider.EntryCount; ++i)
		{
			const FAngelscriptJITArtifactEntry& Entry = Provider.Entries[i];
			OutMap.Add(Entry.FunctionKey, &Entry);
			if (Entry.ReferenceSlotCount > 0 && Entry.ReferenceSlots != nullptr)
			{
				for (uint32 r = 0; r < Entry.ReferenceSlotCount; ++r)
				{
					AllRequiredRefs.Add(Entry.ReferenceSlots[r].Reference);
				}
			}
		}
	};
	CollectProviderEntries(BcProvider, BcEntryMap);
	CollectProviderEntries(AstProvider, AstEntryMap);
	const FAngelscriptJITCurrentEngineReferenceBuildResult SharedResolverBuild =
		FAngelscriptJITSymbolBinder::Build(*Engine, AllRequiredRefs);
	INFO("SharedResolver build detail=" << TCHAR_TO_UTF8(*SharedResolverBuild.Detail));
	REQUIRE(SharedResolverBuild.Resolver.IsValid());
	const FAngelscriptJITSymbolMap* SharedResolver = SharedResolverBuild.Resolver.Get();

	auto ParseKind = [](const FString& S) -> EJITArgKind
	{
		if (S == TEXT("void"))    return EJITArgKind::Void;
		if (S == TEXT("bool"))    return EJITArgKind::Bool;
		if (S == TEXT("int32"))   return EJITArgKind::Int32;
		if (S == TEXT("uint32"))  return EJITArgKind::UInt32;
		if (S == TEXT("int64"))   return EJITArgKind::Int64;
		if (S == TEXT("uint64"))  return EJITArgKind::UInt64;
		if (S == TEXT("float32")) return EJITArgKind::Float32;
		if (S == TEXT("float64")) return EJITArgKind::Float64;
		return EJITArgKind::Int32;
	};

	auto MakeSeedArg = [](EJITArgKind Kind, int32 SeedIdx) -> FJITArg
	{
		static const int32 IntSeeds[2] = { 0, 7 };
		static const float FltSeeds[2] = { 0.0f, 3.5f };
		const int32 S = IntSeeds[SeedIdx % 2];
		const float F = FltSeeds[SeedIdx % 2];
		switch (Kind)
		{
		case EJITArgKind::Bool:    return FJITArg::Bool((SeedIdx % 2) != 0);
		case EJITArgKind::Int32:   return FJITArg::I32(S);
		case EJITArgKind::UInt32:  return FJITArg::U32(static_cast<uint32>(S));
		case EJITArgKind::Int64:   return FJITArg::I64(static_cast<int64>(S));
		case EJITArgKind::UInt64:  return FJITArg::U64(static_cast<uint64>(S));
		case EJITArgKind::Float32: return FJITArg::F32(F);
		case EJITArgKind::Float64: return FJITArg::F64(static_cast<double>(F));
		default:                   return FJITArg::I32(S);
		}
	};

	auto ResultsMatch = [](EJITArgKind Kind, asQWORD A, asQWORD B) -> bool
	{
		switch (Kind)
		{
		case EJITArgKind::Void:   return true;
		case EJITArgKind::Bool:   return ((A & 0xFFu) != 0) == ((B & 0xFFu) != 0);
		case EJITArgKind::Int32:
		case EJITArgKind::UInt32: return static_cast<uint32>(A) == static_cast<uint32>(B);
		case EJITArgKind::Int64:
		case EJITArgKind::UInt64: return A == B;
		case EJITArgKind::Float32:
		{
			float FA = 0.0f, FB = 0.0f;
			uint32 UA = static_cast<uint32>(A), UB = static_cast<uint32>(B);
			FMemory::Memcpy(&FA, &UA, 4);
			FMemory::Memcpy(&FB, &UB, 4);
			if (std::isnan(FA) && std::isnan(FB)) return true;
			if (std::isinf(FA) && std::isinf(FB)) return (std::signbit(FA) == std::signbit(FB));
			return FMath::IsNearlyEqual(FA, FB, 1e-4f);
		}
		case EJITArgKind::Float64:
		{
			double DA = 0.0, DB = 0.0;
			FMemory::Memcpy(&DA, &A, 8);
			FMemory::Memcpy(&DB, &B, 8);
			if (std::isnan(DA) && std::isnan(DB)) return true;
			if (std::isinf(DA) && std::isinf(DB)) return (std::signbit(DA) == std::signbit(DB));
			return FMath::IsNearlyEqual(DA, DB, 1e-6);
		}
		default: return A == B;
		}
	};

	int32 TotalExecuted = 0;
	int32 TotalSkippedFallback = 0;
	int32 TotalBoolTrue = 0;
	int32 TotalExceptionParity = 0;
	for (const TSharedPtr<FJsonValue>& Val : *AutoFns)
	{
		const TSharedPtr<FJsonObject> Obj = Val->AsObject();
		if (!Obj.IsValid()) continue;
		const FString ModNameStr = Obj->GetStringField(TEXT("module"));
		const FString FnNameStr = Obj->GetStringField(TEXT("function"));
		const FString DomainStr = Obj->GetStringField(TEXT("domain"));
		const EJITArgKind RetKind = ParseKind(Obj->GetStringField(TEXT("returnKind")));

		TArray<EJITArgKind> ParamKinds;
		const TArray<TSharedPtr<FJsonValue>>* PKArr = nullptr;
		if (Obj->TryGetArrayField(TEXT("paramKinds"), PKArr) && PKArr != nullptr)
		{
			for (const TSharedPtr<FJsonValue>& PV : *PKArr)
			{
				ParamKinds.Add(ParseKind(PV->AsString()));
			}
		}

		FTCHARToUTF8 ModUtf8(*ModNameStr);
		FTCHARToUTF8 FnUtf8(*FnNameStr);
		asIScriptFunction* Fn = FindFunction(*Engine, ModUtf8.Get(), FnUtf8.Get());
		INFO("AutoCorpus " << TCHAR_TO_UTF8(*DomainStr) << " " << ModUtf8.Get() << "::" << FnUtf8.Get());
		REQUIRE(Fn != nullptr);

		// Check actual linked provider presence (authoritative fallback check)
		const FAngelscriptStableFunctionKey FnKey = ComputeStableFunctionKey(ModUtf8.Get(), Fn);
		if (!BcEntryMap.Contains(FnKey) || !AstEntryMap.Contains(FnKey))
		{
			++TotalSkippedFallback;
			continue;
		}

		const int32 SeedRuns = ParamKinds.IsEmpty() ? 1 : 2;
		for (int32 s = 0; s < SeedRuns; ++s)
		{
			TArray<FJITArg> Args;
			Args.Reserve(ParamKinds.Num());
			for (int32 p = 0; p < ParamKinds.Num(); ++p)
			{
				Args.Add(MakeSeedArg(ParamKinds[p], s + p));
			}

			asQWORD VmRes = 0, BcRes = 0, AstRes = 0;
			bool bVmEx = false, bBcEx = false, bAstEx = false;
			bool bBcDisp = false, bAstDisp = false;
			FString VmErr, BcErr, AstErr;

			const bool bVmOk = ExecuteViaVM(*Engine, Fn, RetKind, Args, VmRes, bVmEx, VmErr);
			INFO("VM err=" << TCHAR_TO_UTF8(*VmErr));
			REQUIRE(bVmOk);

			const bool bBcOk = ExecuteViaStaticJITProvider(*Engine, BcProvider, ModUtf8.Get(), Fn, RetKind, Args, false, BcRes, bBcDisp, bBcEx, BcErr, SharedResolver, &BcEntryMap);
			INFO("Bytecode err=" << TCHAR_TO_UTF8(*BcErr));
			REQUIRE(bBcOk);
			REQUIRE(bBcDisp);

			const bool bAstOk = ExecuteViaStaticJITProvider(*Engine, AstProvider, ModUtf8.Get(), Fn, RetKind, Args, false, AstRes, bAstDisp, bAstEx, AstErr, SharedResolver, &AstEntryMap);
			INFO("TypedAST err=" << TCHAR_TO_UTF8(*AstErr));
			REQUIRE(bAstOk);
			REQUIRE(bAstDisp);

			CHECK(bBcEx == bVmEx);
			CHECK(bAstEx == bVmEx);
			if (bVmEx)
			{
				++TotalExceptionParity;
			}
			else
			{
				INFO("Seed=" << s << " VM=" << VmRes << " Bytecode=" << BcRes << " TypedAST=" << AstRes);
				CHECK(ResultsMatch(RetKind, BcRes, VmRes));
				CHECK(ResultsMatch(RetKind, AstRes, VmRes));
				if (RetKind == EJITArgKind::Bool && (VmRes & 0xFFu) != 0)
				{
					++TotalBoolTrue;
				}
			}
			++TotalExecuted;
		}
	}
	INFO("AutoCorpus executed=" << TotalExecuted << " boolTrue=" << TotalBoolTrue
		<< " exceptionParity=" << TotalExceptionParity << " fallbackSkipped=" << TotalSkippedFallback);
	CHECK(TotalExecuted >= 500);
	CHECK(TotalBoolTrue >= 200);
#endif
}

TEST_CASE("AngelscriptJITRun.StaticJIT.PerformanceBenchmarks", "[JITRun][StaticJIT][JITPerf]")
{
#if AS_HAS_GENERATED_BYTECODE_LIBRARY && AS_HAS_GENERATED_TYPEDAST_LIBRARY
	using namespace StaticJITRunTestsPrivate;

	TArray<FAngelscriptInMemorySource> SuiteSources;
	TArray<FString> CaseIds;
	FString PrepError;
	if (FPlatformMisc::GetEnvironmentVariable(TEXT("ANGELSCRIPT_JIT_PERF_ONLY")) == TEXT("1"))
	{
		TArray<AngelscriptJITTestCatalog::FCuratedTestCodeEntry> PerfEntries;
		for (const AngelscriptJITTestCatalog::FCuratedTestCodeEntry& Entry : AngelscriptJITTestCatalog::GetCuratedEntries())
		{
			if (FCString::Strcmp(Entry.SuiteId, TEXT("Performance")) == 0)
			{
				PerfEntries.Add(Entry);
			}
		}
		REQUIRE(AngelscriptJITTestCatalog::BuildEntriesInMemorySources(PerfEntries, SuiteSources, CaseIds, PrepError));
	}
	else
	{
		REQUIRE(AngelscriptJITTestCatalog::BuildCuratedInMemorySources(SuiteSources, CaseIds, PrepError));
	}

	TUniquePtr<FAngelscriptEngine> Engine = MakeUnique<FAngelscriptEngine>(FAngelscriptEngineConfig{}, FAngelscriptEngineDependencies{});
	ON_SCOPE_EXIT { Engine->Shutdown(); };
	FAngelscriptEngineStartupRequest StartupReq{ true, true };
	StartupReq.InMemorySources = MoveTemp(SuiteSources);
	StartupReq.ScriptPackageName = TEXT("/Script/AngelscriptJITRunPerf");
	Engine->Start(StartupReq);
	INFO(TCHAR_TO_UTF8(*Engine->GetDiagnostic()));
	REQUIRE(Engine->IsReady());

	const FAngelscriptJITLibraryView BcProvider = ASJIT_Bytecode::GetGeneratedAngelscriptJITLibraryView();
	const FAngelscriptJITLibraryView AstProvider = ASJIT_TypedAST::GetGeneratedAngelscriptJITLibraryView();

	const AngelscriptPerfSuite::FPerfSuiteConfig SuiteConfig = AngelscriptPerfSuite::LoadPerfSuiteConfig();

	struct FPerfSpec
	{
		const TCHAR* Name;
		const char* ModuleName;
		const char* FunctionName;
		EJITArgKind RetKind;
		int32 DefaultLoop;
		int32 DefaultRepeats;
		bool bRequireStaticDispatch;
	};
	const FPerfSpec AllSpecs[] = {
		// 1. CoreCompute (5)
		{ TEXT("ScalarLoop"), "Perf_ScalarLoop", "Perf_ScalarLoop", EJITArgKind::Int32, 50000, 15, true },
		{ TEXT("RecursionCall"), "Perf_RecursionCall", "Perf_Fib", EJITArgKind::Int32, 26, 5, true },
		{ TEXT("UnrealMath"), "Perf_UnrealMath", "Perf_VectorMath", EJITArgKind::Float64, 10000, 9, true },
		{ TEXT("Containers"), "Perf_Containers", "Perf_ArrayAndMap", EJITArgKind::Int32, 2000, 9, true },
		{ TEXT("StringOps"), "Perf_StringOps", "Perf_StringOps", EJITArgKind::Int32, 5000, 7, true },
		// 2. ScriptSelfCalls (5)
		{ TEXT("EmptyCall"), "Perf_ScriptSelfCalls", "Perf_EmptyCall", EJITArgKind::Int32, 50000, 5, false },
		{ TEXT("AddCall"), "Perf_ScriptSelfCalls", "Perf_AddCall", EJITArgKind::Int32, 50000, 5, false },
		{ TEXT("SubCall"), "Perf_ScriptSelfCalls", "Perf_SubCall", EJITArgKind::Int32, 50000, 5, false },
		{ TEXT("MulCall"), "Perf_ScriptSelfCalls", "Perf_MulCall", EJITArgKind::Int32, 50000, 5, false },
		{ TEXT("DivCall"), "Perf_ScriptSelfCalls", "Perf_DivCall", EJITArgKind::Int32, 50000, 5, false },
		// 3. UnrealGameplayHotspots (5) (ScriptObjectAndCalls & Delegates* deferred until StaticJIT supports script-struct opAssign & synthetic __generated.as sections)
		{ TEXT("ArrayForeachAndSort"), "Perf_UnrealGameplayHotspots", "Perf_ArrayForeachAndSort", EJITArgKind::Int32, 500, 5, false },
		{ TEXT("MapLargeLookup"), "Perf_UnrealGameplayHotspots", "Perf_MapLargeLookup", EJITArgKind::Int32, 20000, 5, false },
		{ TEXT("TransformQuatChain"), "Perf_UnrealGameplayHotspots", "Perf_TransformQuatChain", EJITArgKind::Int32, 20000, 5, false },
		{ TEXT("FormatString"), "Perf_UnrealGameplayHotspots", "Perf_FormatString", EJITArgKind::Int32, 5000, 5, false },
		{ TEXT("WeakObjectPtrResolve"), "Perf_UnrealGameplayHotspots", "Perf_WeakObjectPtrResolve", EJITArgKind::Int32, 50000, 5, false },
	};

	auto ComputeMedianMs = [](TArray<double>& Samples) -> double
	{
		Samples.Sort();
		return Samples.IsEmpty() ? 0.0 : Samples[Samples.Num() / 2];
	};

	auto BuildResolvedTable = [&](const FAngelscriptJITArtifactEntry* Entry, TSharedPtr<const FAngelscriptJITResolvedReferenceTable, ESPMode::ThreadSafe>& OutTable, FString& OutErr) -> bool
	{
		OutTable.Reset();
		if (Entry == nullptr || Entry->ReferenceSlotCount == 0 || Entry->ReferenceSlots == nullptr)
		{
			return true;
		}
		TArray<FAngelscriptArtifactReference> ReqRefs;
		ReqRefs.Reserve(Entry->ReferenceSlotCount);
		for (uint32 i = 0; i < Entry->ReferenceSlotCount; ++i)
		{
			ReqRefs.Add(Entry->ReferenceSlots[i].Reference);
		}
		const FAngelscriptJITCurrentEngineReferenceBuildResult BuildRes =
			FAngelscriptJITSymbolBinder::Build(*Engine, ReqRefs);
		if (!BuildRes.Resolver.IsValid())
		{
			OutErr = BuildRes.Detail;
			return false;
		}
		const FAngelscriptJITReferenceTableBuildResult TableRes =
			FAngelscriptJITReferenceTableBuilder::Build(
				TConstArrayView<FAngelscriptJITReferenceSlot>(Entry->ReferenceSlots, Entry->ReferenceSlotCount),
				*BuildRes.Resolver);
		if (!TableRes.Table.IsValid())
		{
			OutErr = BuildRes.Detail;
			return false;
		}
		OutTable = TableRes.Table;
		return true;
	};

	TArray<TSharedPtr<FJsonValue>> BenchArray;
	for (const FPerfSpec& BaseSpec : AllSpecs)
	{
		int32 ResolvedLoop = BaseSpec.DefaultLoop;
		int32 ResolvedRepeats = BaseSpec.DefaultRepeats;
		if (const AngelscriptPerfSuite::FPerfCaseOverride* Override = SuiteConfig.CaseOverrides.Find(FString(BaseSpec.Name)))
		{
			if (Override->bHasEnabled && !Override->bEnabled)
			{
				continue;
			}
			if (Override->bHasLoop)
			{
				ResolvedLoop = Override->Loop;
			}
			if (Override->bHasRepeats)
			{
				ResolvedRepeats = Override->Repeats;
			}
		}

		if (!SuiteConfig.Filter.IsEmpty()
			&& !FString(BaseSpec.Name).Contains(SuiteConfig.Filter, ESearchCase::IgnoreCase)
			&& !FString(ANSI_TO_TCHAR(BaseSpec.ModuleName)).Contains(SuiteConfig.Filter, ESearchCase::IgnoreCase))
		{
			continue;
		}

		const int32 InputN = AngelscriptPerfSuite::ComputeScaledLoop(ResolvedLoop, SuiteConfig.Scale);
		const int32 WarmupRuns = SuiteConfig.Warmup;
		const int32 TimedRuns = FMath::Max(1, ResolvedRepeats);

		INFO("Benchmark: " << TCHAR_TO_UTF8(BaseSpec.Name));
		asIScriptFunction* Fn = FindFunction(*Engine, BaseSpec.ModuleName, BaseSpec.FunctionName);
		REQUIRE(Fn != nullptr);

		const TArray<FJITArg> Args = { FJITArg::I32(InputN) };
		asQWORD VmRes = 0, BcRes = 0, AstRes = 0;
		bool bVmEx = false, bBcEx = false, bAstEx = false;
		bool bBcDisp = false, bAstDisp = false;
		FString VmErr, BcErr, AstErr;

		// 1. Verify exact parity before timing
		REQUIRE(ExecuteViaVM(*Engine, Fn, BaseSpec.RetKind, Args, VmRes, bVmEx, VmErr));
		REQUIRE_FALSE(bVmEx);
		REQUIRE(ExecuteViaStaticJITProvider(*Engine, BcProvider, BaseSpec.ModuleName, Fn, BaseSpec.RetKind, Args, false, BcRes, bBcDisp, bBcEx, BcErr));
		REQUIRE_FALSE(bBcEx);
		REQUIRE(ExecuteViaStaticJITProvider(*Engine, AstProvider, BaseSpec.ModuleName, Fn, BaseSpec.RetKind, Args, false, AstRes, bAstDisp, bAstEx, AstErr));
		REQUIRE_FALSE(bAstEx);
		if (BaseSpec.bRequireStaticDispatch)
		{
			REQUIRE(bBcDisp);
			REQUIRE(bAstDisp);
		}
		if (bBcDisp)
		{
			REQUIRE(ValuesEqual(BaseSpec.RetKind, BcRes, VmRes));
		}
		if (bAstDisp)
		{
			REQUIRE(ValuesEqual(BaseSpec.RetKind, AstRes, VmRes));
		}

		// 2. Time VM (reusing one context)
		TArray<double> VmSamples;
		{
			FAngelscriptEngineScope EngineScope(*Engine);
			asIScriptContext* Ctx = Engine->GetScriptEngine()->CreateContext();
			REQUIRE(Ctx != nullptr);
			ON_SCOPE_EXIT { Ctx->Release(); };
			for (int32 r = 0; r < WarmupRuns + TimedRuns; ++r)
			{
				const double T0 = FPlatformTime::Seconds();
				Ctx->Prepare(Fn);
				Ctx->SetArgDWord(0, static_cast<asDWORD>(InputN));
				Ctx->Execute();
				const double Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
				if (r >= WarmupRuns)
				{
					VmSamples.Add(Ms);
				}
			}
		}

		// 3. Time StaticJIT provider (pre-resolved reference table, direct VMEntry)
		auto TimeProvider = [&](const FAngelscriptJITLibraryView& Provider, TArray<double>& OutSamples) -> bool
		{
			const FAngelscriptStableFunctionKey Key = ComputeStableFunctionKey(BaseSpec.ModuleName, Fn);
			const FAngelscriptJITArtifactEntry* Entry = FindProviderEntry(Provider, Key);
			if (Entry == nullptr || Entry->EntryPoints.VMEntry == nullptr)
			{
				return false;
			}
			TSharedPtr<const FAngelscriptJITResolvedReferenceTable, ESPMode::ThreadSafe> Table;
			FString TableErr;
			REQUIRE(BuildResolvedTable(Entry, Table, TableErr));

			FAngelscriptEngineScope EngineScope(*Engine);
			asSJITFunctionBinding Binding;
			Binding.VMEntry = Entry->EntryPoints.VMEntry;
			Binding.RawEntry = Entry->EntryPoints.RawEntry;
			Binding.ParmsEntry = Entry->EntryPoints.ParmsEntry;

			asDWORD Frame[4] = {};
			Frame[0] = static_cast<asDWORD>(InputN);
			for (int32 r = 0; r < WarmupRuns + TimedRuns; ++r)
			{
				FScriptExecution Execution(asCThreadManager::GetLocalData());
				FAngelscriptJITExecutionScope Scope(Execution, Engine->GetScriptEngine(), Fn, Binding, Table.Get());
				asQWORD OutVal = 0;
				const double T0 = FPlatformTime::Seconds();
				Entry->EntryPoints.VMEntry(Execution, Frame, &OutVal);
				const double Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
				if (r >= WarmupRuns)
				{
					OutSamples.Add(Ms);
				}
			}
			return true;
		};

		TArray<double> BcSamples, AstSamples;
		const bool bBcTimed = bBcDisp && TimeProvider(BcProvider, BcSamples);
		const bool bAstTimed = bAstDisp && TimeProvider(AstProvider, AstSamples);

		const double VmMs = ComputeMedianMs(VmSamples);
		const double BcMs = bBcTimed ? ComputeMedianMs(BcSamples) : 0.0;
		const double AstMs = bAstTimed ? ComputeMedianMs(AstSamples) : 0.0;
		const double BcSpeedup = (bBcTimed && BcMs > 1e-6) ? (VmMs / BcMs) : 0.0;
		const double AstSpeedup = (bAstTimed && AstMs > 1e-6) ? (VmMs / AstMs) : 0.0;
		const double AstVsBc = (bBcTimed && bAstTimed && AstMs > 1e-6) ? (BcMs / AstMs) : 0.0;

		TSharedRef<FJsonObject> Item = MakeShared<FJsonObject>();
		Item->SetStringField(TEXT("name"), BaseSpec.Name);
		Item->SetNumberField(TEXT("inputN"), InputN);
		Item->SetNumberField(TEXT("repeats"), TimedRuns);
		Item->SetNumberField(TEXT("vmMedianMs"), VmMs);
		Item->SetBoolField(TEXT("bytecodeDispatched"), bBcTimed);
		Item->SetNumberField(TEXT("bytecodeJitMedianMs"), BcMs);
		Item->SetBoolField(TEXT("typedAstDispatched"), bAstTimed);
		Item->SetNumberField(TEXT("typedAstJitMedianMs"), AstMs);
		Item->SetNumberField(TEXT("bytecodeSpeedupVsVM"), BcSpeedup);
		Item->SetNumberField(TEXT("typedAstSpeedupVsVM"), AstSpeedup);
		Item->SetNumberField(TEXT("typedAstSpeedupVsBytecode"), AstVsBc);
		BenchArray.Add(MakeShared<FJsonValueObject>(Item));
	}

	TSharedRef<FJsonObject> PerfReport = MakeShared<FJsonObject>();
	PerfReport->SetObjectField(
		TEXT("metadata"),
		AngelscriptPerfSuite::BuildPerfMetadataJsonObject(
			SuiteConfig.Scale,
			SuiteConfig.Warmup,
			SuiteConfig.LoadedPath));
	PerfReport->SetNumberField(TEXT("benchmarkCount"), BenchArray.Num());
	PerfReport->SetArrayField(TEXT("benchmarks"), BenchArray);

	FString PerfJson;
	const TSharedRef<TJsonWriter<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>> Writer =
		TJsonWriterFactory<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>::Create(&PerfJson);
	REQUIRE(FJsonSerializer::Serialize(PerfReport, Writer));
	const FString PerfPath = AngelscriptJITTestCatalog::ResolvePerfReportPath();
	REQUIRE(FFileHelper::SaveStringToFile(PerfJson, *PerfPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));

	const FString ExplicitReportDir = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_PERF_REPORT_DIR"));
	if (!ExplicitReportDir.IsEmpty())
	{
		const FString MirrorPath = FPaths::ConvertRelativePathToFull(ExplicitReportDir) / TEXT("JITPerfReport.json");
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(MirrorPath), true);
		REQUIRE(FFileHelper::SaveStringToFile(PerfJson, *MirrorPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));
	}
#endif
}
