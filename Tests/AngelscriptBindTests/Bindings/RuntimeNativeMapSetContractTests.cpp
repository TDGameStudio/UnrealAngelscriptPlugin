#include "BindTestHarness.h"
#include "Core/AngelscriptBindsInternal.h"
#include "NativeEngine/SourceExecution/NativeSourceExecutionTestSupport.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "Misc/Guid.h"
#if WITH_ANGELSCRIPT_TESTS
namespace
{
	struct FNativeMapSetContractFixture
	{
		UE::Angelscript::Private::FAngelscriptBindCollection Collection;
		asCDefinitionGraphLease Host;
		TUniquePtr<FSourceExecutionInput> Input;
		TUniquePtr<asCBuilder> Builder;
		FNativeEngineOwner Engine;
		asCDefinitions* Definitions = nullptr;
		asCExecutableSnapshot* Snapshot = nullptr;
		FString Error;
		~FNativeMapSetContractFixture()
		{
			if (Engine.Ptr) { Engine.Ptr->ShutDownAndRelease(); Engine.Ptr = nullptr; }
			if (Snapshot) Snapshot->Release();
		}
		bool Start(const FString& Source, bool bSerialize = false)
		{
			for (const FName Name : {FName(TEXT("TArray.Declaration")), FName(TEXT("TArray.MethodSurface")),
				FName(TEXT("TMap.Declaration")), FName(TEXT("TMap.MethodSurface")),
				FName(TEXT("TSet.Declaration")), FName(TEXT("TSet.MethodSurface"))})
			{
				bool Found = false;
				for (const FAngelscriptBindRecord& Record : FAngelscriptBind::GetRegisteredCollection().GetRecords())
					if (Record.BindName == Name) { if (!Collection.Append(Record, Error)) return false; Found = true; break; }
				if (!Found) { Error = TEXT("Missing production container binding"); return false; }
			}
			if (!Collection.Finalize(Error) || !Collection.ExecuteToHost(Error)) return false;
			Host = Collection.RetainHostGraph();
			auto Types = ConstCastSharedPtr<asCTypeContext>(Host->GetIdentityContext());
			Input = MakeUnique<FSourceExecutionInput>(Source, Types, Host.Get());
			Input->Options.StableScope = TEXT("native-map-set-contract-") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
			Builder = MakeUnique<asCBuilder>(Input->Sources, Input->Options);
			if (!Builder->RunThrough())
			{
				for (uint8 Stage = 0; Stage <= uint8(asEBuilderStage::ByteCodeEmitted); ++Stage)
					if (const auto* Result = Builder->GetStageResult(asEBuilderStage(Stage)); Result && !Result->Succeeded)
						Error += FString::Printf(TEXT("stage=%d %s\n"), int(Stage), *Result->Error);
				return false;
			}
			Definitions = Builder->GetDefinitions();
            if (bSerialize)
            {
                const auto* Session = Builder->GetCompilationSession(); asCASTProjection Projection, Decoded; FString Why;
                if (!asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Why)) { Error = Why; return false; }
                if (!Projection.ValidateIdentities(Types->GetIdentityRegistry(), Why)) { Error = TEXT("Foreach source AST identities: ") + Why; return false; }
                TArray<uint8> Bytes;
                const auto Encoded = asCASTCodec::Encode(Projection, Bytes);
                if (Encoded != asEASTCodecStatus::Succeeded) { Error = FString::Printf(TEXT("Foreach AST encode=%d"), int32(Encoded)); return false; }
                const auto DecodedStatus = asCASTCodec::Decode(Bytes, Decoded);
                if (DecodedStatus != asEASTCodecStatus::Succeeded) { Error = FString::Printf(TEXT("Foreach AST decode=%d"), int32(DecodedStatus)); return false; }
                if (!Projection.Equals(Decoded)) { Error = TEXT("Foreach decoded AST differs"); return false; }
                if (!Decoded.ValidateIdentities(Types->GetIdentityRegistry(), Why)) { Error = TEXT("Foreach AST identities: ") + Why; return false; }
            }
			auto Emitted = EmitFromSession(*Builder);
			if (!Emitted.Image) { Error = TEXT("No emitted container image"); return false; }
            if (bSerialize)
            {
                TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
                if (asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes) != asEByteCodeImageStatus::Succeeded
                    || asCByteCodeImageCodec::Decode(Bytes, Decoded) != asEByteCodeImageStatus::Succeeded) { Error = TEXT("Foreach bytecode round-trip"); return false; }
                Emitted.Image = MoveTemp(Decoded);
            }
			if (Engine.Ptr->InjectDefinitions(*Host) != asERegistrationResult::Succeeded
				|| RegisterCompiledDefinitions(*Engine.Ptr, *Builder) != asERegistrationResult::Succeeded)
			{ Error = TEXT("Could not register source container definitions"); return false; }
			if (asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) != asEByteCodeLinkStatus::Succeeded)
			{ Error = TEXT("Could not link source container image"); return false; }
			return Engine.Ptr->InitializeScriptGlobals(Error) == asSUCCESS;
		}
		bool Run(int32& Result)
		{
			asCScriptFunction* Function = nullptr;
			for (auto* Candidate : Definitions->GetFunctions())
				if (Candidate && Candidate->name == "Run") Function = Candidate;
			asIScriptContext* Context = Engine.Ptr->CreateContext();
			const int Prepared = Function ? Context->Prepare(Function) : -999;
			const int Executed = Prepared >= 0 ? Context->Execute() : -999;
			if (Executed == asEXECUTION_FINISHED) Result = static_cast<int32>(Context->GetReturnDWord());
			else Error = FString::Printf(TEXT("Run prepare=%d execution=%d: %s"), Prepared, Executed,
				Context->GetExceptionString() ? UTF8_TO_TCHAR(Context->GetExceptionString()) : TEXT("no exception"));
			Context->Release();
			return Executed == asEXECUTION_FINISHED;
		}
	};
}
#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeNativeMapSetContractTests_NativeMapSetContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    class FScopedAngelscriptModule
    {
        FRuntimeLiteralFixture Runtime;
        asIScriptModule* Module = nullptr;
    public:
        FScopedAngelscriptModule(FAutomationTestBase& Test, const TCHAR* Name, const FString& Source) : Runtime(Test)
        {
            FCompileObservation Observation;
            const bool Ready = Runtime.Compile(FName(Name), FString(Name)+TEXT(".as"), Source, Observation);
            if (!Test.TestTrue(TEXT("Original input module should compile"), Ready)) return;
            Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
            Test.TestNotNull(TEXT("Find the published original input module"), Module);
        }
        bool IsValid() const { return Module != nullptr; }
        asIScriptModule& GetModule() const { check(Module); return *Module; }
    };

    static bool ExecuteAndExpectInt(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    {
        Test.AddInfo(Label);
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<int32>(INDEX_NONE), Expected);
    }
    struct FExpectedGlobalInt { const TCHAR* Declaration; const TCHAR* Label; int32 Expected; };
    static bool ExpectGlobalInt(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    { return ExecuteAndExpectInt(Test, Module, Declaration, Label, Expected); }
    static bool ExpectGlobalInts(FAutomationTestBase& Test, asIScriptModule& Module, TConstArrayView<FExpectedGlobalInt> Cases)
    {
        bool Passed = true;
        for (const auto& Case : Cases) Passed &= ExpectGlobalInt(Test, Module, Case.Declaration, Case.Label, Case.Expected);
        return Passed;
    }
    static bool ExpectGlobalReturnBool(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, bool Expected)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<bool>(!Expected), Expected);
    }
    static bool ExpectGlobalIntAtLeast(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Minimum)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestTrue(Label, Invoke.CallAndReturn<int32>(MIN_int32) >= Minimum);
    }
    void ExpectRun(const TCHAR* Source,int32 Expected)
    {
        FScopedAngelscriptModule Scope(*TestRunner,TEXT("ASNativeMapSetContract"),Source);
        ASSERT_THAT(IsTrue(Scope.IsValid())); if(!Scope.IsValid())return;
        ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner,Scope.GetModule(),TEXT("int Run()"),TEXT("Native map/set contract result"),Expected)));
    }
    void ExpectNativeRun(const TCHAR* Source,int32 Expected)
    {
        FNativeMapSetContractFixture Fixture; const bool Ready=Fixture.Start(Source);
        ASSERT_THAT(IsTrue(Ready,*Fixture.Error)); if(!Ready)return;
        int32 Result=-99; ASSERT_THAT(IsTrue(Fixture.Run(Result),*Fixture.Error)); ASSERT_THAT(AreEqual(Expected,Result));
    }
    void ExpectNativeException(const TCHAR* Source,const TCHAR* Expected)
    {
        FNativeMapSetContractFixture Fixture; const bool Ready=Fixture.Start(Source);
        ASSERT_THAT(IsTrue(Ready,*Fixture.Error)); if(!Ready)return;
        int32 Result=-99; ASSERT_THAT(IsFalse(Fixture.Run(Result)));
        ASSERT_THAT(IsTrue(Fixture.Error.Contains(TEXT("execution=3:")),*Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Error.Contains(Expected),*Fixture.Error));
    }
    void SetEqualityIgnoresInsertionOrderAndHoles()
    { ExpectRun(TEXT("int Run() { TSet<int> Left; Left.Add(1); Left.Add(2); Left.Add(3); Left.Remove(2); TSet<int> Right; Right.Add(3); Right.Add(1); int Mask=(Left==Right && !(Left!=Right))?1:0; Right.Add(4); if(Left!=Right) Mask|=2; TSet<int> Empty; if(Empty==Empty) Mask|=4; return Mask; }"),7); }
    void MapEqualityIncludesValuesAndIgnoresOrder()
    { ExpectRun(TEXT("int Run() { TMap<int,FString> Left; Left.Add(1,\"one\"); Left.Add(2,\"two\"); TMap<int,FString> Right; Right.Add(2,\"two\"); Right.Add(1,\"one\"); int Mask=Left==Right?1:0; Right[2]=\"other\"; if(Left!=Right) Mask|=2; return Mask; }"),3); }
    void MapHandleValuesCompareByIdentity()
    { ExpectNativeRun(TEXT("class Node { int Value=7; } int Run() { Node@ Original=Node(); TMap<int,Node@> Left; Left.Add(1,Original); Left.Add(2,nullptr); TMap<int,Node@> Right; Right.Add(2,nullptr); Right.Add(1,Original); int Mask=Left==Right?1:0; Right[1]=Node(); if(Left!=Right) Mask|=2; return Mask; }"),3); }
    void RemoveCopyMissPreservesOutputAndHitRemovesEntry()
    { ExpectRun(TEXT("int Run() { TMap<int,FString> Values; Values.Add(1,\"first\"); FString Output=\"sentinel\"; if(Values.RemoveAndCopyValue(9,Output) || Output!=\"sentinel\" || Values.Num()!=1) return -1; if(!Values.RemoveAndCopyValue(1,Output) || Output!=\"first\" || !Values.IsEmpty()) return -2; return 1; }"),1); }
    void RemoveCopyCapturesBeforeWritingAliasedValue()
    { ExpectRun(TEXT("int Run() { TMap<int,FString> Values; Values.Add(1,\"first\"); Values.Add(2,\"second\"); FString& Output=Values[2]; if(!Values.RemoveAndCopyValue(1,Output)) return -1; return Values.Num()==1 && Values[2]==\"first\" && !Values.Contains(1)?1:0; }"),1); }
    void RemoveCopyHandleOutlivesRemovedEntry()
    { ExpectNativeRun(TEXT("class Node { int Value=7; } int Run() { Node@ Original=Node(); TMap<int,Node@> Values; Values.Add(1,Original); Node@ Output=nullptr; if(!Values.RemoveAndCopyValue(1,Output) || Output!=Original) return -1; Original=nullptr; return Values.IsEmpty() && Output!=nullptr && Output.Value==7?1:0; }"),1); }
    void NonComparableMapValuesReportTheOriginalDiagnostic()
    { ExpectNativeException(TEXT("struct Payload { int Value=1; } int Run() { Payload P; TMap<int,Payload> Left; TMap<int,Payload> Right; Left.Add(1,P); Right.Add(1,P); return Left==Right?1:0; }"),TEXT("Cannot compare map key/value type for equality.")); }
    void EqualityPreventsReentrantMutationOfLeft()
    { ExpectNativeException(TEXT("struct Payload { int Value=1; bool opEquals(const Payload&in Other) const { Left.Add(9,Payload()); return Value==Other.Value; } } TMap<int,Payload> Left; TMap<int,Payload> Right; int Run() { Payload P; Left.Add(1,P); Right.Add(1,P); return Left==Right?1:0; }"),TEXT("Cannot modify a container during a read copy.")); }
    void EqualityPreventsReentrantMutationOfRight()
    { ExpectNativeException(TEXT("struct Payload { int Value=1; bool opEquals(const Payload&in Other) const { Right.Add(9,Payload()); return Value==Other.Value; } } TMap<int,Payload> Left; TMap<int,Payload> Right; int Run() { Payload P; Left.Add(1,P); Right.Add(1,P); return Left==Right?1:0; }"),TEXT("Cannot modify a container during a read copy.")); }
};

TEST_CASE("AngelscriptBind.Bindings.NativeMapSetContracts.SetEqualityIgnoresInsertionOrderAndHoles", "[Bindings][NativeMapSetContracts]")
{
	FBindFixture_RuntimeNativeMapSetContractTests_NativeMapSetContracts_0 FixtureInstance;
	FixtureInstance.SetEqualityIgnoresInsertionOrderAndHoles();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMapSetContracts.MapEqualityIncludesValuesAndIgnoresOrder", "[Bindings][NativeMapSetContracts]")
{
	FBindFixture_RuntimeNativeMapSetContractTests_NativeMapSetContracts_0 FixtureInstance;
	FixtureInstance.MapEqualityIncludesValuesAndIgnoresOrder();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMapSetContracts.MapHandleValuesCompareByIdentity", "[Bindings][NativeMapSetContracts]")
{
	FBindFixture_RuntimeNativeMapSetContractTests_NativeMapSetContracts_0 FixtureInstance;
	FixtureInstance.MapHandleValuesCompareByIdentity();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMapSetContracts.RemoveCopyMissPreservesOutputAndHitRemovesEntry", "[Bindings][NativeMapSetContracts]")
{
	FBindFixture_RuntimeNativeMapSetContractTests_NativeMapSetContracts_0 FixtureInstance;
	FixtureInstance.RemoveCopyMissPreservesOutputAndHitRemovesEntry();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMapSetContracts.RemoveCopyCapturesBeforeWritingAliasedValue", "[Bindings][NativeMapSetContracts]")
{
	FBindFixture_RuntimeNativeMapSetContractTests_NativeMapSetContracts_0 FixtureInstance;
	FixtureInstance.RemoveCopyCapturesBeforeWritingAliasedValue();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMapSetContracts.RemoveCopyHandleOutlivesRemovedEntry", "[Bindings][NativeMapSetContracts]")
{
	FBindFixture_RuntimeNativeMapSetContractTests_NativeMapSetContracts_0 FixtureInstance;
	FixtureInstance.RemoveCopyHandleOutlivesRemovedEntry();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMapSetContracts.NonComparableMapValuesReportTheOriginalDiagnostic", "[Bindings][NativeMapSetContracts]")
{
	FBindFixture_RuntimeNativeMapSetContractTests_NativeMapSetContracts_0 FixtureInstance;
	FixtureInstance.NonComparableMapValuesReportTheOriginalDiagnostic();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMapSetContracts.EqualityPreventsReentrantMutationOfLeft", "[Bindings][NativeMapSetContracts]")
{
	FBindFixture_RuntimeNativeMapSetContractTests_NativeMapSetContracts_0 FixtureInstance;
	FixtureInstance.EqualityPreventsReentrantMutationOfLeft();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMapSetContracts.EqualityPreventsReentrantMutationOfRight", "[Bindings][NativeMapSetContracts]")
{
	FBindFixture_RuntimeNativeMapSetContractTests_NativeMapSetContracts_0 FixtureInstance;
	FixtureInstance.EqualityPreventsReentrantMutationOfRight();
}

#endif
#endif
