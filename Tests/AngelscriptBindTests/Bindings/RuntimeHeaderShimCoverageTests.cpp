#include "Core/AngelscriptInclude.h"

#include "BindTestHarness.h"
#include "RuntimeHeaderShimCompiler.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS


struct FBindFixture_RuntimeHeaderShimCoverageTests_HeaderShimCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
private:
struct FNativeMessageEntry
{
	FString Section;
	int32 Row = 0;
	int32 Column = 0;
	FString Message;
};

struct FNativeMessageCollector
{
	TArray<FNativeMessageEntry> Entries;

	static void Callback(const asSMessageInfo* MessageInfo, void* UserData)
	{
		if (MessageInfo == nullptr || UserData == nullptr)
		{
			return;
		}

		FNativeMessageCollector* Collector = static_cast<FNativeMessageCollector*>(UserData);
		FNativeMessageEntry Entry;
		Entry.Section = UTF8_TO_TCHAR(MessageInfo->section != nullptr ? MessageInfo->section : "");
		Entry.Row = MessageInfo->row;
		Entry.Column = MessageInfo->col;
		Entry.Message = UTF8_TO_TCHAR(MessageInfo->message != nullptr ? MessageInfo->message : "");
		Collector->Entries.Add(MoveTemp(Entry));
	}

	FString Format() const
	{
		FString Result;
		for (const FNativeMessageEntry& Entry : Entries)
		{
			if (!Result.IsEmpty())
			{
				Result += LINE_TERMINATOR;
			}

			Result += FString::Printf(
				TEXT("%s:%d:%d %s"),
				Entry.Section.IsEmpty() ? TEXT("<memory>") : *Entry.Section,
				Entry.Row,
				Entry.Column,
				*Entry.Message);
		}

		return Result.IsEmpty() ? TEXT("<no native AngelScript diagnostics>") : Result;
	}
};

template<typename TObjectType>
struct TScopedAsRelease
{
	TObjectType* Object = nullptr;

	explicit TScopedAsRelease(TObjectType* InObject)
		: Object(InObject)
	{
	}

	~TScopedAsRelease()
	{
		if (Object != nullptr)
		{
			Object->Release();
		}
	}
};

struct FScopedAsEngineRelease
{
	asIScriptEngine* Engine = nullptr;

	explicit FScopedAsEngineRelease(asIScriptEngine* InEngine)
		: Engine(InEngine)
	{
	}

	~FScopedAsEngineRelease()
	{
		if (Engine != nullptr)
		{
			Engine->ShutDownAndRelease();
		}
	}
};

public:
	void RawAngelscriptApiRoundTrip()
	{
		const ANSICHAR* RawLibraryVersion = asGetLibraryVersion();
		ASSERT_THAT(IsNotNull(RawLibraryVersion, TEXT("HeaderShim native API test should expose a library version string")));

		const FString LibraryVersion = ANSI_TO_TCHAR(RawLibraryVersion);
		ASSERT_THAT(IsFalse(LibraryVersion.IsEmpty(), TEXT("HeaderShim native API test should expose a non-empty library version string")));

		FNativeMessageCollector MessageCollector;
		asIScriptEngine* NativeEngine = asCreateScriptEngine(ANGELSCRIPT_VERSION);
		ASSERT_THAT(IsNotNull(NativeEngine, TEXT("HeaderShim native API test should create a raw AngelScript engine")));

		FScopedAsEngineRelease EngineScope(NativeEngine);

		const int32 CallbackResult = NativeEngine->SetMessageCallback(
			asFUNCTION(FNativeMessageCollector::Callback),
			&MessageCollector,
			asCALL_CDECL);
		ASSERT_THAT(AreEqual(static_cast<int32>(asSUCCESS), CallbackResult, TEXT("HeaderShim native API test should install the message callback")));

		asIScriptModule* Module = nullptr;

		const char* Source = "int Entry() { return 5; }";
		asIScriptFunction* Function = nullptr;
		const int32 CompileResult = CompileHeaderShimSource(*NativeEngine,"ASHeaderShimRoundTrip","ASHeaderShimRoundTrip",Source,Module,Function);
		TestRunner->AddInfo(FString::Printf(TEXT("ActualHeaderShimCompile status=%d messages=%s"),CompileResult,*MessageCollector.Format()));
		ASSERT_THAT(IsNotNull(Module, TEXT("HeaderShim native API test should create a native script module")));
		ASSERT_THAT(AreEqual(
			static_cast<int32>(asSUCCESS),
			CompileResult,
			FString::Printf(TEXT("HeaderShim native API test should compile the raw function successfully. Diagnostics: %s"), *MessageCollector.Format())));

		ASSERT_THAT(IsNotNull(Function, TEXT("HeaderShim native API test should receive a compiled function")));

		TScopedAsRelease<asIScriptFunction> FunctionScope(Function);

		asIScriptContext* Context = NativeEngine->CreateContext();
		ASSERT_THAT(IsNotNull(Context, TEXT("HeaderShim native API test should create a native script context")));

		TScopedAsRelease<asIScriptContext> ContextScope(Context);

		const int32 PrepareResult = Context->Prepare(Function);
		ASSERT_THAT(AreEqual(static_cast<int32>(asSUCCESS), PrepareResult, TEXT("HeaderShim native API test should prepare the raw function successfully")));

		const int32 ExecuteResult = Context->Execute();
		ASSERT_THAT(AreEqual(static_cast<int32>(asEXECUTION_FINISHED), ExecuteResult, TEXT("HeaderShim native API test should finish execution successfully")));

		ASSERT_THAT(AreEqual(5, static_cast<int32>(Context->GetReturnDWord()), TEXT("HeaderShim native API test should return the compiled Entry() result")));
	}
	void CurrentCompilerExecutesActualSourceAndPublishesOwnedFunction()
	{
		asIScriptEngine* Engine=asCreateScriptEngine(ANGELSCRIPT_VERSION);
		ASSERT_THAT(IsNotNull(Engine));FScopedAsEngineRelease EngineScope(Engine);
		asIScriptModule* Module=nullptr;asIScriptFunction* Function=nullptr;
		const int32 Compiled=CompileHeaderShimSource(*Engine,"ASHeaderCurrentBody","ASHeaderCurrentBody","int Entry(){int A=6;int B=7;return A*B;}",Module,Function);
		ASSERT_THAT(AreEqual(int32(asSUCCESS),Compiled));ASSERT_THAT(IsNotNull(Module));ASSERT_THAT(IsNotNull(Function));
		TScopedAsRelease<asIScriptFunction> FunctionScope(Function);
		ASSERT_THAT(IsTrue(Engine->GetModule("ASHeaderCurrentBody")==Module));ASSERT_THAT(IsTrue(Module->GetEngine()==Engine));ASSERT_THAT(IsTrue(Function->GetEngine()==Engine));
		ASSERT_THAT(AreEqual(FString(TEXT("ASHeaderCurrentBody")),FString(UTF8_TO_TCHAR(Module->GetName()))));
		bool Found=false;for(asUINT Index=0;Index<Module->GetFunctionCount();++Index)Found|=Module->GetFunctionByIndex(Index)==Function;
		ASSERT_THAT(IsTrue(Found));ASSERT_THAT(AreEqual(asUINT(0),Function->GetParamCount()));ASSERT_THAT(AreEqual(int32(asTYPEID_INT32),Function->GetReturnTypeId()));
		asIScriptContext* Context=Engine->CreateContext();ASSERT_THAT(IsNotNull(Context));TScopedAsRelease<asIScriptContext> ContextScope(Context);
		ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->Prepare(Function)));ASSERT_THAT(AreEqual(int32(asEXECUTION_FINISHED),Context->Execute()));ASSERT_THAT(AreEqual(42,int32(Context->GetReturnDWord())));
	}

	void CurrentCompilerFailureUsesNativeMessageCallbackAndCanRetry()
	{
		asIScriptEngine* Engine=asCreateScriptEngine(ANGELSCRIPT_VERSION);
		ASSERT_THAT(IsNotNull(Engine));FScopedAsEngineRelease EngineScope(Engine);FNativeMessageCollector Collector;
		ASSERT_THAT(AreEqual(int32(asSUCCESS),Engine->SetMessageCallback(asFUNCTION(FNativeMessageCollector::Callback),&Collector,asCALL_CDECL)));
		asIScriptModule* Module=nullptr;asIScriptFunction* Function=nullptr;
		const int32 Failed=CompileHeaderShimSource(*Engine,"ASHeaderCurrentRetry","ASHeaderCurrentRetry","int Entry(){int Broken=;return Broken;}",Module,Function);
		ASSERT_THAT(AreNotEqual(int32(asSUCCESS),Failed));ASSERT_THAT(IsNull(Module));ASSERT_THAT(IsNull(Function));ASSERT_THAT(IsNull(Engine->GetModule("ASHeaderCurrentRetry")));
		ASSERT_THAT(IsTrue(Collector.Entries.Num()>0));
		bool ActualError=false;for(const auto& Entry:Collector.Entries)ActualError|=Entry.Section==TEXT("ASHeaderCurrentRetry") && Entry.Message.Contains(TEXT("missing-local-initializer"));
		ASSERT_THAT(IsTrue(ActualError));const FString Retained=Collector.Format();
		const int32 Compiled=CompileHeaderShimSource(*Engine,"ASHeaderCurrentRetry","ASHeaderCurrentRetry","int Entry(){return 23;}",Module,Function);
		ASSERT_THAT(AreEqual(int32(asSUCCESS),Compiled));ASSERT_THAT(IsNotNull(Module));ASSERT_THAT(IsNotNull(Function));TScopedAsRelease<asIScriptFunction> FunctionScope(Function);
		ASSERT_THAT(AreEqual(Retained,Collector.Format()));
		asIScriptContext* Context=Engine->CreateContext();ASSERT_THAT(IsNotNull(Context));TScopedAsRelease<asIScriptContext> ContextScope(Context);
		ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->Prepare(Function)));ASSERT_THAT(AreEqual(int32(asEXECUTION_FINISHED),Context->Execute()));ASSERT_THAT(AreEqual(23,int32(Context->GetReturnDWord())));
	}

};

TEST_CASE("AngelscriptBind.Bindings.HeaderShimCoverage.RawAngelscriptApiRoundTrip", "[Bindings][HeaderShimCoverage]")
{
	FBindFixture_RuntimeHeaderShimCoverageTests_HeaderShimCoverage_0 FixtureInstance;
	FixtureInstance.RawAngelscriptApiRoundTrip();
}
TEST_CASE("AngelscriptBind.Bindings.HeaderShimCoverage.CurrentCompilerExecutesActualSourceAndPublishesOwnedFunction", "[Bindings][HeaderShimCoverage]")
{
	FBindFixture_RuntimeHeaderShimCoverageTests_HeaderShimCoverage_0 FixtureInstance;
	FixtureInstance.CurrentCompilerExecutesActualSourceAndPublishesOwnedFunction();
}
TEST_CASE("AngelscriptBind.Bindings.HeaderShimCoverage.CurrentCompilerFailureUsesNativeMessageCallbackAndCanRetry", "[Bindings][HeaderShimCoverage]")
{
	FBindFixture_RuntimeHeaderShimCoverageTests_HeaderShimCoverage_0 FixtureInstance;
	FixtureInstance.CurrentCompilerFailureUsesNativeMessageCallbackAndCanRetry();
}


#endif
