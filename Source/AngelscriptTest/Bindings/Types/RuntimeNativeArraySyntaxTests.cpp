#include "CQTest.h"
#include "Core/AngelscriptBindsInternal.h"
#include "NativeEngine/SourceExecution/NativeSourceExecutionTestSupport.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "Misc/Guid.h"
#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
	struct FNativeArraySyntaxFixture
	{
		UE::Angelscript::Private::FAngelscriptBindCollection Collection;
		asCDefinitionGraphLease Host;
		TUniquePtr<FSourceExecutionInput> Input;
		TUniquePtr<asCBuilder> Builder;
		FNativeEngineOwner Engine;
		asCDefinitions* Definitions = nullptr;
		asCExecutableSnapshot* Snapshot = nullptr;
		FString Error;
		~FNativeArraySyntaxFixture()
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
			Input->Options.StableScope = TEXT("native-array-syntax-") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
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
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_EDITOR
using namespace AngelscriptPreprocessorTestUtils;
TEST_CLASS_WITH_FLAGS(NativeArraySyntax, "Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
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
    void ExpectRuntime(const TCHAR* Source,int32 Expected)
    {
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeArraySyntax"),Source);
        ASSERT_THAT(IsTrue(Module.IsValid())); if(!Module.IsValid())return;
        ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner,Module.GetModule(),TEXT("int Run()"),TEXT("Native shorthand array result"),Expected)));
    }
    void ExpectCompileFailure(const TCHAR* Source,bool Duplicate)
    {
        FRuntimeLiteralFixture Runtime(*TestRunner); FCompileObservation Observation;
        const bool Compiled=Runtime.Compile(FName(TEXT("ASNativeArraySyntaxFailure")),TEXT("ASNativeArraySyntaxFailure.as"),Source,Observation);
        ASSERT_THAT(IsFalse(Compiled)); ASSERT_THAT(AreEqual(ECompileResult::Error,Observation.CompileResult));
        ASSERT_THAT(AreEqual(0,Observation.CompiledModuleCount));
        bool Matched=false;
        for(const auto& Diagnostic:Observation.Diagnostics)
            if(Diagnostic.bIsError && (Duplicate?Diagnostic.Message.Contains(TEXT("duplicate")):
                (Diagnostic.Message.Contains(TEXT("const")) || Diagnostic.Message.Contains(TEXT("modifiable")) || Diagnostic.Message.Contains(TEXT("assignment")))))Matched=true;
        ASSERT_THAT(IsTrue(Matched));
    }
    TEST_METHOD(ShorthandAndExplicitArraysInterchangeAcrossCallsAndReturns)
    { ExpectRuntime(TEXT("int[] Make() { int[] Values; Values.Add(2); Values.Add(3); return Values; } int Sum(const TArray<int>&in Values) { return Values[0]+Values[1]; } void Mutate(int[]&inout Values) { Values[0]+=7; } int Run() { TArray<int> Original=Make(); int[] Copy=Original; Mutate(Copy); return Sum(Original)*100+Sum(Copy); }"),512); }
    TEST_METHOD(ShorthandResolvesInSourceNamespaces)
    { ExpectRuntime(TEXT("namespace Scoped { int Sum(const int[]&in Values) { int Total=0; foreach(int Value : Values) { Total+=Value; } return Total; } } int Run() { int[] Values; Values.Add(3); Values.Add(4); return Scoped::Sum(Values); }"),7); }
    TEST_METHOD(NativeValueAliasesUseTheirRegisteredEquality)
    { ExpectRuntime(TEXT("int Run() { FString[] Strings; Strings.Add(\"one\"); Strings.Add(\"two\"); FName[] Names; Names.Add(FName(\"Alpha\")); FVector[] Vectors; Vectors.Add(FVector(0.0,2.0,3.0)); return Strings.FindIndex(\"two\")==1 && Names.Contains(FName(\"ALPHA\")) && Vectors.Contains(FVector(-0.0,2.0,3.0))?1:0; }"),1); }
    TEST_METHOD(NestedShorthandAndExplicitArraysShareValueSemantics)
    { ExpectRuntime(TEXT("int Run() { int[][] Rows; int[] Row; Row.Add(3); Row.Add(7); Rows.Add(Row); TArray<TArray<int>> Explicit=Rows; int[][] Copy=Explicit; Copy[0][1]=9; return Rows[0][1]==7 && Copy[0][1]==9?1:0; }"),1); }
    TEST_METHOD(UObjectAliasesPreserveNullIdentityAndNativeInterop)
    { ExpectRuntime(TEXT("int Run() { UObject[] Objects; Objects.Add(nullptr); Objects.Add(GetTransientPackage()); TArray<UObject> Explicit=Objects; UObject[] Copy=Explicit; int Mask=0; foreach(UObject Value,int Index : Copy) { if(Index==0 && Value==nullptr) Mask|=1; if(Index==1 && Value==GetTransientPackage()) Mask|=2; } return Mask; }"),3); }
    TEST_METHOD(BoolAndFloatSuffixArraysKeepTheirElementTypes)
    { ExpectRuntime(TEXT("int Run() { bool[] Flags; Flags.Add(true); Flags.Add(false); float32[] Singles; Singles.Add(float32(1.25)); float64[] Doubles; Doubles.Add(2.5); return Flags[0] && !Flags[1] && Singles[0]>1.0 && Doubles[0]==2.5?1:0; }"),1); }
    TEST_METHOD(ShorthandAndExplicitParametersHaveIdenticalCanonicalTypeIds)
    {
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASArraySyntaxCanonicalParameters"),TEXT("void AliasInt(const int[]&in Values) {} void ExplicitInt(const TArray<int>&in Values) {} void AliasObject(const UObject[]&in Values) {} void ExplicitObject(const TArray<UObject>&in Values) {} void AliasPackage(const UPackage[]&in Values) {} void ExplicitPackage(const TArray<UPackage>&in Values) {}"));
        ASSERT_THAT(IsTrue(Module.IsValid())); if(!Module.IsValid())return;
        const auto ParameterType=[&](const char* Name) -> int32
        {
            for(asUINT I=0;I<Module.GetModule().GetFunctionCount();++I)
            {
                auto* Function=Module.GetModule().GetFunctionByIndex(I);
                if(!Function || FCStringAnsi::Strcmp(Function->GetName(),Name)!=0)continue;
                int32 Id=0; asDWORD Flags=0;
                TestRunner->TestEqual(TEXT("Alias parameter count"),Function->GetParamCount(),asUINT(1));
                TestRunner->TestTrue(TEXT("Alias parameter is an input reference"),Function->GetParam(0,&Id,&Flags)>=0 && (Flags&asTM_INREF));
                return Id;
            }
            TestRunner->AddError(TEXT("Missing canonical alias parameter function")); return INDEX_NONE;
        };
        ASSERT_THAT(AreEqual(ParameterType("AliasInt"),ParameterType("ExplicitInt")));
        ASSERT_THAT(AreEqual(ParameterType("AliasObject"),ParameterType("ExplicitObject")));
        ASSERT_THAT(AreEqual(ParameterType("AliasPackage"),ParameterType("ExplicitPackage")));
    }
    TEST_METHOD(ShorthandCanonicalTypesSurviveAstAndBytecodeRoundTrips)
    {
        FNativeArraySyntaxFixture Fixture;
        const bool Ready=Fixture.Start(TEXT("int[] Make() { int[] Values; Values.Add(5); Values.Add(7); return Values; } int Sum(const TArray<int>&in Values) { return Values[0]+Values[1]; } int Run() { int[] Values=Make(); return Sum(Values); }"),true);
        ASSERT_THAT(IsTrue(Ready,*Fixture.Error)); if(!Ready)return;
        ASSERT_THAT(AreEqual(FString(TEXT("TArray")),Fixture.Host->GetIdentityContext()->GetOptions().ArrayTemplateTypeName));
        ASSERT_THAT(IsNotNull(Fixture.Host->FindType("TArray")));
        ASSERT_THAT(IsNull(Fixture.Host->FindType("array")));
        int32 Result=-1; ASSERT_THAT(IsTrue(Fixture.Run(Result),*Fixture.Error)); ASSERT_THAT(AreEqual(12,Result));
    }
    TEST_METHOD(ConstSuffixArrayRejectsWritableElementAccess)
    { ExpectCompileFailure(TEXT("void Modify(const int[]&in Values) { Values[0]=9; }"),false); }
    TEST_METHOD(AliasSpellingsCannotDefineDuplicateFunctionBodies)
    { ExpectCompileFailure(TEXT("void Accept(const int[]&in Values) {} void Accept(const TArray<int>&in Values) {}"),true); }
};
#endif
#endif
