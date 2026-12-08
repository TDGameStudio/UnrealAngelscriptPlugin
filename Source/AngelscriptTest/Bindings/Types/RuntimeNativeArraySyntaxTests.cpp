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
    { ExpectRuntime(TEXT("int[] Make() { int[] Values; Values.Add(2); Values.Add(3); return Values; } int Sum(const TArray<int>& Values) { return Values[0]+Values[1]; } void Mutate(int[]& Values) { Values[0]+=7; } int Run() { TArray<int> Original=Make(); int[] Copy=Original; Mutate(Copy); return Sum(Original)*100+Sum(Copy); }"),512); }
    TEST_METHOD(ShorthandResolvesInSourceNamespaces)
    { ExpectRuntime(TEXT("namespace Scoped { int Sum(const int[]& Values) { int Total=0; for(int Value : Values) { Total+=Value; } return Total; } } int Run() { int[] Values; Values.Add(3); Values.Add(4); return Scoped::Sum(Values); }"),7); }
    TEST_METHOD(NativeValueAliasesUseTheirRegisteredEquality)
    { ExpectRuntime(TEXT("int Run() { FString[] Strings; Strings.Add(\"one\"); Strings.Add(\"two\"); FName[] Names; Names.Add(FName(\"Alpha\")); FVector[] Vectors; Vectors.Add(FVector(0.0,2.0,3.0)); return Strings.FindIndex(\"two\")==1 && Names.Contains(FName(\"ALPHA\")) && Vectors.Contains(FVector(-0.0,2.0,3.0))?1:0; }"),1); }
    TEST_METHOD(NestedShorthandAndExplicitArraysShareValueSemantics)
    { ExpectRuntime(TEXT("int Run() { int[][] Rows; int[] Row; Row.Add(3); Row.Add(7); Rows.Add(Row); TArray<TArray<int>> Explicit=Rows; int[][] Copy=Explicit; Copy[0][1]=9; return Rows[0][1]==7 && Copy[0][1]==9?1:0; }"),1); }
    TEST_METHOD(UObjectAliasesPreserveNullIdentityAndNativeInterop)
    { ExpectRuntime(TEXT("int Run() { UObject[] Objects; Objects.Add(nullptr); Objects.Add(GetTransientPackage()); TArray<UObject> Explicit=Objects; UObject[] Copy=Explicit; int Mask=0; for(int Index=0; Index<Copy.Num(); ++Index) { UObject Value=Copy[Index]; if(Index==0 && Value==nullptr) Mask|=1; if(Index==1 && Value==GetTransientPackage()) Mask|=2; } return Mask; }"),3); }
    TEST_METHOD(BoolAndFloatSuffixArraysKeepTheirElementTypes)
    { ExpectRuntime(TEXT("int Run() { bool[] Flags; Flags.Add(true); Flags.Add(false); float32[] Singles; Singles.Add(float32(1.25)); float64[] Doubles; Doubles.Add(2.5); return Flags[0] && !Flags[1] && Singles[0]>1.0 && Doubles[0]==2.5?1:0; }"),1); }
    TEST_METHOD(ShorthandAndExplicitParametersHaveIdenticalCanonicalTypeIds)
    {
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASArraySyntaxCanonicalParameters"),TEXT("void AliasInt(const int[]& Values) {} void ExplicitInt(const TArray<int>& Values) {} void AliasObject(const UObject[]& Values) {} void ExplicitObject(const TArray<UObject>& Values) {} void AliasPackage(const UPackage[]& Values) {} void ExplicitPackage(const TArray<UPackage>& Values) {}"));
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
        const bool Ready=Fixture.Start(TEXT("int[] Make() { int[] Values; Values.Add(5); Values.Add(7); return Values; } int Sum(const TArray<int>& Values) { return Values[0]+Values[1]; } int Run() { int[] Values=Make(); return Sum(Values); }"),true);
        ASSERT_THAT(IsTrue(Ready,*Fixture.Error)); if(!Ready)return;
        ASSERT_THAT(AreEqual(FString(TEXT("TArray")),Fixture.Host->GetIdentityContext()->GetOptions().ArrayTemplateTypeName));
        ASSERT_THAT(IsNotNull(Fixture.Host->FindType("TArray")));
        ASSERT_THAT(IsNull(Fixture.Host->FindType("array")));
        int32 Result=-1; ASSERT_THAT(IsTrue(Fixture.Run(Result),*Fixture.Error)); ASSERT_THAT(AreEqual(12,Result));
    }
    TEST_METHOD(ConstSuffixArrayRejectsWritableElementAccess)
    { ExpectCompileFailure(TEXT("void Modify(const int[]& Values) { Values[0]=9; }"),false); }
    TEST_METHOD(AliasSpellingsCannotDefineDuplicateFunctionBodies)
    { ExpectCompileFailure(TEXT("void Accept(const int[]& Values) {} void Accept(const TArray<int>& Values) {}"),true); }
    TEST_METHOD(ForeachKeywordIsLiberatedAsIdentifier)
    { ExpectRuntime(TEXT("struct FForeachHolder { int foreach = 4; } int Helper(int foreach) { return foreach + 1; } int Run() { int foreach = 10; FForeachHolder H; return foreach + H.foreach + Helper(2); }"),17); }
    TEST_METHOD(ForeachStatementAndDualVarRangeForAreRejected)
    {
        auto ExpectFail = [&](const TCHAR* Code)
        {
            FRuntimeLiteralFixture Runtime(*TestRunner); FCompileObservation Observation;
            const bool Compiled = Runtime.Compile(FName(TEXT("ASRangeForReject")), TEXT("ASRangeForReject.as"), Code, Observation);
            ASSERT_THAT(IsFalse(Compiled));
            ASSERT_THAT(AreEqual(ECompileResult::Error, Observation.CompileResult));
        };
        ExpectFail(TEXT("void F() { TArray<int> A; foreach (int x : A) {} }"));
        ExpectFail(TEXT("void F() { TMap<int, int> M; for (auto K, auto V : M) {} }"));
        ExpectFail(TEXT("void F() { TArray<int> A; for (int I, int& V : A) {} }"));
    }
    TEST_METHOD(TMapRangeForPairMutableWritesBackInPlaceAndCopyDoesNot)
    {
        ExpectRuntime(TEXT(
            "int Run() {\n"
            "  TMap<int, int> M;\n"
            "  M.Add(1, 10);\n"
            "  M.Add(2, 20);\n"
            "  for (auto& Pair : M) { Pair.Value += Pair.Key; }\n"
            "  for (auto CopyPair : M) { CopyPair.Value = 999; }\n"
            "  int Sum = 0;\n"
            "  for (const auto& Pair : M) { Sum += Pair.Key * 100 + Pair.Value; }\n"
            "  return Sum;\n"
            "}\n"), 333);
    }
    TEST_METHOD(TMapRangeForPairKeyAndConstValueAreReadOnly)
    {
        auto ExpectFail = [&](const TCHAR* Code)
        {
            FRuntimeLiteralFixture Runtime(*TestRunner); FCompileObservation Observation;
            const bool Compiled = Runtime.Compile(FName(TEXT("ASMapPairConstReject")), TEXT("ASMapPairConstReject.as"), Code, Observation);
            ASSERT_THAT(IsFalse(Compiled));
            ASSERT_THAT(AreEqual(ECompileResult::Error, Observation.CompileResult));
        };
        ExpectFail(TEXT("void F() { TMap<int, int> M; for (auto& Pair : M) { Pair.Key = 5; } }"));
        ExpectFail(TEXT("void F() { TMap<int, int> M; for (const auto& Pair : M) { Pair.Value = 5; } }"));
        ExpectFail(TEXT("void F(const TMap<int, int>& M) { for (auto& Pair : M) { Pair.Value = 5; } }"));
    }
    TEST_METHOD(TMapRangeForSupportsStringsNamesAndObjects)
    {
        ExpectRuntime(TEXT(
            "int Run() {\n"
            "  TMap<FString, int> StrMap;\n"
            "  StrMap.Add(\"a\", 3); StrMap.Add(\"bb\", 4);\n"
            "  int Score = 0;\n"
            "  for (auto& Pair : StrMap) { Pair.Value += Pair.Key.Len(); }\n"
            "  for (const auto& Pair : StrMap) { Score += Pair.Value; }\n"
            "  TMap<int, UObject> ObjMap;\n"
            "  ObjMap.Add(1, GetTransientPackage());\n"
            "  for (const auto& Pair : ObjMap) { if (Pair.Key == 1 && Pair.Value == GetTransientPackage()) Score += 100; }\n"
            "  return Score;\n"
            "}\n"), 110);
    }
    TEST_METHOD(RefDirectionKeywordsInOutInoutAreLiberatedAsIdentifiers)
    {
        ExpectRuntime(TEXT(
            "int Compute(int& in, const int& out, int inout) { in += out + inout; return in; }\n"
            "int Run() {\n"
            "  int in = 10; int out = 20; int inout = 12;\n"
            "  return Compute(in, out, inout) + in;\n"
            "}\n"), 84);
    }
    TEST_METHOD(LegacyRefDirectionModifiersAreRejected)
    {
        auto ExpectFail = [&](const TCHAR* Code)
        {
            FRuntimeLiteralFixture Runtime(*TestRunner); FCompileObservation Observation;
            const bool Compiled = Runtime.Compile(FName(TEXT("ASRefDirReject")), TEXT("ASRefDirReject.as"), Code, Observation);
            ASSERT_THAT(IsFalse(Compiled));
            ASSERT_THAT(AreEqual(ECompileResult::Error, Observation.CompileResult));
        };
        ExpectFail(TEXT("void A(const int&in X) {}"));
        ExpectFail(TEXT("void B(int&out X) { X = 1; }"));
        ExpectFail(TEXT("void C(int&inout X) { X = 1; }"));
    }
    TEST_METHOD(FNameLiteralFoldsToStaticNameAndDynamicFNameStillWorks)
    {
        FRuntimeLiteralFixture BaselineRuntime(*TestRunner);
        FCompileObservation BaselineObs;
        ASSERT_THAT(IsTrue(BaselineRuntime.Compile(
            FName(TEXT("ASFNameFoldBaseline")),
            TEXT("ASFNameFoldBaseline.as"),
            TEXT("int Run() { return 1; }"),
            BaselineObs)));
        int32 BaselineCount = 0;
        {
            FAngelscriptEngineScope Scope(*BaselineRuntime.CompiledOwner);
            BaselineCount = FAngelscriptEngine::GetStaticNameCount();
        }

        FRuntimeLiteralFixture Runtime(*TestRunner);
        FCompileObservation Observation;
        const TCHAR* Source = TEXT(
            "int Run()\n"
            "{\n"
            "  FName TagA = FName(\"MyTag\");\n"
            "  FName TagB = FName(\"MyTag\");\n"
            "  FName Empty = FName(\"\");\n"
            "  FName Numbered = FName(\"Foo_12\");\n"
            "  FString S = \"Dyn\";\n"
            "  FName Dyn = FName(S);\n"
            "  FName Unique = FName(\"UniqueFoldedStaticName_Plan5\");\n"
            "  int Mask = 0;\n"
            "  if (TagA == TagB) Mask |= 1;\n"
            "  if (Empty == NAME_None) Mask |= 2;\n"
            "  if (Numbered.GetNumber() == 13 && Numbered.GetPlainNameString() == \"Foo\") Mask |= 4;\n"
            "  if (Dyn == FName(\"Dyn\")) Mask |= 8;\n"
            "  if (Unique != NAME_None && Unique == FName(FString(\"UniqueFoldedStaticName_Plan5\"))) Mask |= 16;\n"
            "  return Mask;\n"
            "}\n");
        ASSERT_THAT(IsTrue(Runtime.Compile(
            FName(TEXT("ASFNameFoldVerify")),
            TEXT("ASFNameFoldVerify.as"),
            Source,
            Observation)));

        int32 AfterCount = 0;
        bool bHasUnique = false;
        {
            FAngelscriptEngineScope Scope(*Runtime.CompiledOwner);
            AfterCount = FAngelscriptEngine::GetStaticNameCount();
            bHasUnique = FAngelscriptEngine::GetStaticNames().Contains(FName(TEXT("UniqueFoldedStaticName_Plan5")));
        }
        ASSERT_THAT(IsTrue(AfterCount > BaselineCount));
        ASSERT_THAT(IsTrue(bHasUnique));

        asIScriptModule* Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule("ASFNameFoldVerify");
        ASSERT_THAT(IsNotNull(Module));
        if (!Module) return;
        ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, *Module, TEXT("int Run()"), TEXT("Folded and dynamic FName results"), 31)));
    }
    TEST_METHOD(LegacyNameLiteralPrefixIsRejected)
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        FCompileObservation Observation;
        const bool Compiled = Runtime.Compile(
            FName(TEXT("ASLegacyNameLiteralReject")),
            TEXT("ASLegacyNameLiteralReject.as"),
            TEXT("void Run() { FName X = n\"MyTag\"; }"),
            Observation);
        ASSERT_THAT(IsFalse(Compiled));
        ASSERT_THAT(AreEqual(ECompileResult::Error, Observation.CompileResult));
    }
    TEST_METHOD(FNameLiteralParallelMultiFunctionFoldingIsDeterministic)
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        FCompileObservation Observation;
        const TCHAR* Source = TEXT(
            "FName Get0() { return FName(\"ParallelStaticName_Plan5_F0\"); }\n"
            "FName Get1() { return FName(\"ParallelStaticName_Plan5_F1\"); }\n"
            "FName Get2() { return FName(\"ParallelStaticName_Plan5_F2\"); }\n"
            "FName Get3() { return FName(\"ParallelStaticName_Plan5_F3\"); }\n"
            "FName Get4() { return FName(\"ParallelStaticName_Plan5_F4\"); }\n"
            "FName Get5() { return FName(\"ParallelStaticName_Plan5_F5\"); }\n"
            "FName Get6() { return FName(\"ParallelStaticName_Plan5_F6\"); }\n"
            "FName Get7() { return FName(\"ParallelStaticName_Plan5_F7\"); }\n"
            "int Run()\n"
            "{\n"
            "  int Matches = 0;\n"
            "  if (Get0() == FName(FString(\"ParallelStaticName_Plan5_F0\"))) Matches++;\n"
            "  if (Get1() == FName(FString(\"ParallelStaticName_Plan5_F1\"))) Matches++;\n"
            "  if (Get2() == FName(FString(\"ParallelStaticName_Plan5_F2\"))) Matches++;\n"
            "  if (Get3() == FName(FString(\"ParallelStaticName_Plan5_F3\"))) Matches++;\n"
            "  if (Get4() == FName(FString(\"ParallelStaticName_Plan5_F4\"))) Matches++;\n"
            "  if (Get5() == FName(FString(\"ParallelStaticName_Plan5_F5\"))) Matches++;\n"
            "  if (Get6() == FName(FString(\"ParallelStaticName_Plan5_F6\"))) Matches++;\n"
            "  if (Get7() == FName(FString(\"ParallelStaticName_Plan5_F7\"))) Matches++;\n"
            "  return Matches;\n"
            "}\n");
        ASSERT_THAT(IsTrue(Runtime.Compile(
            FName(TEXT("ASFNameParallelFoldVerify")),
            TEXT("ASFNameParallelFoldVerify.as"),
            Source,
            Observation)));

        TArray<int32> FirstRunIndices;
        {
            FAngelscriptEngineScope Scope(*Runtime.CompiledOwner);
            const TArray<FName>& Names = FAngelscriptEngine::GetStaticNames();
            for (int32 i = 0; i < 8; ++i)
            {
                const FName Expected(*FString::Printf(TEXT("ParallelStaticName_Plan5_F%d"), i));
                const int32 FoundIdx = Names.IndexOfByKey(Expected);
                ASSERT_THAT(IsTrue(FoundIdx != INDEX_NONE));
                FirstRunIndices.Add(FoundIdx);
            }
        }
        FRuntimeLiteralFixture Runtime2(*TestRunner);
        FCompileObservation Observation2;
        ASSERT_THAT(IsTrue(Runtime2.Compile(
            FName(TEXT("ASFNameParallelFoldVerify")),
            TEXT("ASFNameParallelFoldVerify.as"),
            Source,
            Observation2)));
        {
            FAngelscriptEngineScope Scope(*Runtime2.CompiledOwner);
            const TArray<FName>& Names2 = FAngelscriptEngine::GetStaticNames();
            for (int32 i = 0; i < 8; ++i)
            {
                const FName Expected(*FString::Printf(TEXT("ParallelStaticName_Plan5_F%d"), i));
                const int32 FoundIdx2 = Names2.IndexOfByKey(Expected);
                ASSERT_THAT(IsTrue(FoundIdx2 != INDEX_NONE));
                ASSERT_THAT(AreEqual(FirstRunIndices[i], FoundIdx2));
            }
        }
        asIScriptModule* Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule("ASFNameParallelFoldVerify");
        ASSERT_THAT(IsNotNull(Module));
        if (!Module) return;
        ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, *Module, TEXT("int Run()"), TEXT("Parallel multi-function folded FNames"), 8)));
    }
    TEST_METHOD(FStringViewAndFStringBuilderWorkWithZeroHeapViews)
    {
        ExpectRuntime(TEXT(
            "int Run()\n"
            "{\n"
            "  FString Base = \"AngelscriptUE58\";\n"
            "  FStringView View = Base.AsView();\n"
            "  int Mask = 0;\n"
            "  if (View.Len() == 15 && !View.IsEmpty()) Mask |= 1;\n"
            "  if (View.StartsWith(\"Angel\") && View.EndsWith(\"UE58\") && View.Contains(\"script\")) Mask |= 2;\n"
            "  if (View.Left(5).ToString() == \"Angel\" && View.Right(4).ToString() == \"UE58\" && View.Mid(5, 6).ToString() == \"script\") Mask |= 4;\n"
            "  FStringBuilder Sb;\n"
            "  Sb.Append(\"Count=\").AppendInt32(42).Append(\" Ok=\").AppendBool(true).Append(\" Tag=\").AppendName(FName(\"Hero\"));\n"
            "  if (Sb.ToString() == \"Count=42 Ok=true Tag=Hero\" && Sb.Len() == 25) Mask |= 8;\n"
            "  Sb.Reset();\n"
            "  Sb.AppendView(View.Left(5));\n"
            "  if (Sb.ToString() == \"Angel\" && Sb.Len() == 5) Mask |= 16;\n"
            "  return Mask;\n"
            "}\n"), 31);
    }
    TEST_METHOD(CompileTimeFormatFoldingAndUnlimitedArgsWork)
    {
        ExpectRuntime(TEXT(
            "int Run()\n"
            "{\n"
            "  int Mask = 0;\n"
            "  FString Concat = \"Hello \" + \"World\";\n"
            "  if (Concat == \"Hello World\") Mask |= 1;\n"
            "  FString Folded = FString::Format(\"Hi {} {}\", \"UE\", 5);\n"
            "  if (Folded == \"Hi UE 5\") Mask |= 2;\n"
            "  int N = 6;\n"
            "  FString Seven = FString::Format(\"{}-{}-{}-{}-{}-{}-{}\", 1, 2, 3, 4, 5, N, 7);\n"
            "  if (Seven == \"1-2-3-4-5-6-7\") Mask |= 4;\n"
            "  FString Indexed = FString::Format(\"{1}:{0}:{{ok}}\", FName(\"Tag\"), true);\n"
            "  if (Indexed == \"true:Tag:{ok}\") Mask |= 8;\n"
            "  float32 Hp = 12.5f;\n"
            "  FString Spec = FString::Format(TEXT(\"hp={:.1f}\"), Hp);\n"
            "  if (Spec == \"hp=12.5\") Mask |= 16;\n"
            "  FVector Vec(1.0, 2.0, 3.0);\n"
            "  FText Txt = FText::FromString(\"Quest\");\n"
            "  FString StructFmt = FString::Format(\"{} | {}\", Txt, Vec);\n"
            "  if (StructFmt.StartsWith(\"Quest | X=1\") && StructFmt.Contains(\"Y=2\") && StructFmt.Contains(\"Z=3\")) Mask |= 32;\n"
            "  return Mask;\n"
            "}\n"), 63);
    }
    TEST_METHOD(CompileTimeFormatDiagnosticsRejectMalformedFormatStrings)
    {
        auto ExpectFail = [&](const TCHAR* Code)
        {
            FRuntimeLiteralFixture Runtime(*TestRunner);
            FCompileObservation Observation;
            const bool Compiled = Runtime.Compile(FName(TEXT("ASFormatReject")), TEXT("ASFormatReject.as"), Code, Observation);
            ASSERT_THAT(IsFalse(Compiled));
            ASSERT_THAT(AreEqual(ECompileResult::Error, Observation.CompileResult));
        };
        ExpectFail(TEXT("void F() { FString S = FString::Format(\"unclosed {\", 1); }"));
        ExpectFail(TEXT("void F() { FString S = FString::Format(\"stray }\", 1); }"));
        ExpectFail(TEXT("void F() { FString S = FString::Format(\"{2}\", 1); }"));
        ExpectFail(TEXT("void F() { FString S = FString::Format(\"{} {}\", 1); }"));
        ExpectFail(TEXT("void F() { int X = 1; FString S = f\"legacy {X}\"; }"));
        ExpectFail(TEXT("void F() { Log(\"legacy\"); }"));
        ExpectFail(TEXT("void F() { UE_LOGFMT(LogTemp, BogusVerbosity, \"hi\"); }"));
        ExpectFail(TEXT("void F() { UE_LOG(LogTemp, Log, TEXT(\"%d %d\"), 1); }"));
    }
    TEST_METHOD(UnrealLogFmtAndPrintfShortCircuitWithoutEvaluatingSuppressedArgs)
    {
        ExpectRuntime(TEXT(
            "int GCounter = 0;\n"
            "int SideEffect() { GCounter += 1; return GCounter; }\n"
            "int Run()\n"
            "{\n"
            "  UE_CLOGFMT(false, LogTemp, Error, \"ShouldNotRun {}\", SideEffect());\n"
            "  UE_LOGFMT(LogTemp, Verbose, \"SuppressedVerbose {}\", SideEffect());\n"
            "  UE_CLOG(false, LogTemp, Warning, TEXT(\"SuppressedPrintf %d\"), SideEffect());\n"
            "  int BeforeActive = GCounter;\n"
            "  UE_LOGFMT(LogTemp, Display, \"ActiveLogFmt count={} tag={}\", 7, FName(\"Plan6\"));\n"
            "  UE_LOG(LogTemp, Display, TEXT(\"ActivePrintf num=%d str=%s\"), 9, \"ok\");\n"
            "  UE_CLOGFMT(true, LogTemp, Display, \"ActiveCLogFmt {}\", SideEffect());\n"
            "  return (BeforeActive == 0 && GCounter == 1) ? 1 : 0;\n"
            "}\n"), 1);
    }
};
#endif
#endif
