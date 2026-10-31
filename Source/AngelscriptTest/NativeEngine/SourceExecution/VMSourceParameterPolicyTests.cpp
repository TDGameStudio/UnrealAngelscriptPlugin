#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_objecttype.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_attr.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_verifier.h"
#include "Misc/Guid.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
TEST_CLASS_WITH_FLAGS(VMSourceParameterPolicy,"Angelscript.UnitTest.NativeEngine.SourceExecution",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TUniquePtr<asCBuilder> Build(const FString& Source,bool ReadOnly)
    {
        FSourceExecutionInput Input(Source);
        Input.Options.StableScope=TEXT("source-parameter-policy-")+FGuid::NewGuid().ToString(EGuidFormats::Digits);
        Input.Options.ReadOnlyValueParameters=ReadOnly;
        return MakeUnique<asCBuilder>(Input.Sources,Input.Options);
    }
    void Execute(asCBuilder& Builder,int32 Expected)
    {
        auto Emitted=EmitFromSession(Builder);
        ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded,Emitted.Status));
        auto* Entry=FindSourceFunction(Builder,"Run"); ASSERT_THAT(IsNotNull(Entry));
        FNativeEngineOwner Engine;
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded,RegisterCompiledDefinitions(*Engine.Ptr,Builder)));
        asCExecutableSnapshot* Snapshot=nullptr;
        ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded,asLinkByteCodeImage(*Engine.Ptr,*Emitted.Image,Snapshot)));
        ON_SCOPE_EXIT { if(Snapshot) Snapshot->Release(); };
        auto* Context=Engine.Ptr->CreateContext(); ASSERT_THAT(IsNotNull(Context));
        ON_SCOPE_EXIT { if(Context) Context->Release(); };
        ASSERT_THAT(AreEqual(0,Context->Prepare(Entry)));
        ASSERT_THAT(AreEqual(asEXECUTION_FINISHED,Context->Execute(),
            Context->GetExceptionString()?UTF8_TO_TCHAR(Context->GetExceptionString()):TEXT("")));
        ASSERT_THAT(AreEqual(Expected,static_cast<int32>(Context->GetReturnDWord())));
    }
    TEST_METHOD(DefaultSdkScalarParametersRemainMutableAndIndependent)
    {
        auto Builder=Build(TEXT("int Change(int Value) { Value+=2; return Value; } int Run() { int Original=5; return Change(Original)*10+Original; }"),false);
        const bool Built=Builder->RunThrough(); ASSERT_THAT(IsTrue(Built,DescribeBuilderFailure(*Builder)));
        auto* Change=FindSourceFunction(*Builder,"Change"); ASSERT_THAT(IsNotNull(Change));
        ASSERT_THAT(AreEqual(1u,Change->sourceValueParameterBorrows.GetLength()));
        ASSERT_THAT(IsFalse(Change->sourceValueParameterBorrows[0]));
        Execute(*Builder,75);
    }
    TEST_METHOD(ReadOnlyPolicyRejectsScalarAndSourceValueFieldWrites)
    {
        for(const FString Source:{FString(TEXT("void Mutate(int Value) { Value+=1; }")),
            FString(TEXT("struct Payload { int Number; } void Mutate(Payload Value) { Value.Number=2; }"))})
        {
            auto Default=Build(Source,false); ASSERT_THAT(IsTrue(Default->RunThrough(asEBuilderStage::BodiesAnalyzed),DescribeBuilderFailure(*Default)));
            auto ReadOnly=Build(Source,true); const bool Built=ReadOnly->RunThrough(asEBuilderStage::BodiesAnalyzed);
            ASSERT_THAT(IsFalse(Built,DescribeBuilderFailure(*ReadOnly)));
            const auto* Declarations=ReadOnly->GetStageResult(asEBuilderStage::DeclarationsResolved);
            const auto* Bodies=ReadOnly->GetStageResult(asEBuilderStage::BodiesAnalyzed);
            ASSERT_THAT(IsNotNull(Declarations)); ASSERT_THAT(IsTrue(Declarations->Succeeded));
            ASSERT_THAT(IsNotNull(Bodies)); ASSERT_THAT(IsFalse(Bodies->Succeeded));
            ASSERT_THAT(IsTrue(Bodies->Error.Contains(TEXT("body-analysis-failed")),*Bodies->Error));
        }
    }
    TEST_METHOD(ReadOnlyPolicyNormalizesSourceValuesBeforeIdentityAndEmission)
    {
        auto Builder=Build(TEXT("struct Payload { int Number; } int Read(Payload Value) { return Value.Number; } int ReadExplicit(const Payload&in Value) { return Value.Number; } int Run() { Payload Item; Item.Number=19; return Read(Item); }"),true);
        const bool Built=Builder->RunThrough(); ASSERT_THAT(IsTrue(Built,DescribeBuilderFailure(*Builder)));
        auto* Read=FindSourceFunction(*Builder,"Read"); ASSERT_THAT(IsNotNull(Read)); ASSERT_THAT(AreEqual(1,static_cast<int32>(Read->parameterTypes.GetLength())));
        ASSERT_THAT(IsTrue(Read->parameterTypes[0].IsReference())); ASSERT_THAT(IsTrue(Read->parameterTypes[0].IsReadOnly()));
        ASSERT_THAT(AreEqual(asTM_INREF,Read->inOutFlags[0]));
        ASSERT_THAT(AreEqual(1u,Read->sourceValueParameterBorrows.GetLength()));
        ASSERT_THAT(IsTrue(Read->sourceValueParameterBorrows[0]));
        auto* Explicit=FindSourceFunction(*Builder,"ReadExplicit"); ASSERT_THAT(IsNotNull(Explicit));
        ASSERT_THAT(AreEqual(1u,Explicit->sourceValueParameterBorrows.GetLength()));
        ASSERT_THAT(IsFalse(Explicit->sourceValueParameterBorrows[0]));
        ASSERT_THAT(IsTrue(Explicit->parameterTypes[0].IsReference()));
        ASSERT_THAT(IsTrue(Explicit->parameterTypes[0].IsReadOnly()));
        ASSERT_THAT(AreEqual(asTM_INREF,Explicit->inOutFlags[0]));
        Execute(*Builder,19);
    }
    TEST_METHOD(ReadOnlyPolicyLeavesExplicitReferencesAndObjectHandlesWritable)
    {
        auto Builder=Build(TEXT(R"AS(
class Node { int Number; }
void Touch(Node@ Item) { Item.Number+=2; }
void Fill(int&out Value) { Value=17; }
void Change(int&inout Value) { Value+=3; }
int Run() { Node@ Item=Node(); Item.Number=5; int Output=0; int Value=5; Touch(Item); Fill(Output); Change(Value); return Item.Number*100+Output*10+Value; }
)AS"),true);
        const bool Built=Builder->RunThrough(); ASSERT_THAT(IsTrue(Built,DescribeBuilderFailure(*Builder)));
        for(const char* Name:{"Touch","Fill","Change"})
        {
            auto* Function=FindSourceFunction(*Builder,Name); ASSERT_THAT(IsNotNull(Function));
            ASSERT_THAT(AreEqual(1u,Function->sourceValueParameterBorrows.GetLength()));
            ASSERT_THAT(IsFalse(Function->sourceValueParameterBorrows[0]));
        }
        Execute(*Builder,878);
    }
    TEST_METHOD(ReadOnlyPolicyKeepsReturnedValuesOwnedBeyondTheCallee)
    {
        auto Builder=Build(TEXT(R"AS(
struct Payload { int Number; }
Payload Copy(Payload Value) { return Value; }
int Run() { Payload Original; Original.Number=19; Payload Result=Copy(Original); Original.Number=23; return Result.Number*100+Original.Number; }
)AS"),true);
        const bool Built=Builder->RunThrough(); ASSERT_THAT(IsTrue(Built,DescribeBuilderFailure(*Builder)));
        Execute(*Builder,1923);
    }
    TEST_METHOD(ImplicitBorrowMarkersAndAuthoredSyntaxRoundTripThroughTheAstCodec)
    {
        auto Builder=Build(TEXT("struct Payload { int Number; } int Read(Payload Value) { return Value.Number; }"),true);
        const bool Built=Builder->RunThrough(asEBuilderStage::ASTVerified); ASSERT_THAT(IsTrue(Built,DescribeBuilderFailure(*Builder)));
        auto* Session=Builder->GetCompilationSession(); ASSERT_THAT(IsNotNull(Session));
        asCASTProjection Projection; FString Error;
        ASSERT_THAT(IsTrue(asCASTProjection::Build(Session->GetASTContext(),Session->GetTranslationUnit(),Projection,Error),*Error));
        TArray<uint8> Bytes; ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded,asCASTCodec::Encode(Projection,Bytes)));
        asCASTProjection Decoded; ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded,asCASTCodec::Decode(Bytes,Decoded)));
        ASSERT_THAT(IsTrue(Projection.Equals(Decoded)));
        int32 Markers=0,Parameters=0;
        for(const auto& Record:Decoded.GetRecords())
        {
            if(const auto* Flag=Record.TryGetPayload<asSASTFlagAttrPayload>();Flag&&Flag->Name==TEXT("__readonly_value_parameter")) ++Markers;
            if(Record.Family==asEASTNodeFamily::Decl&&Record.Kind==static_cast<uint16>(asEDeclKind::ParmVar))
            {
                const auto* Parameter=Record.TryGetPayload<asSASTVarDeclPayload>(); ASSERT_THAT(IsNotNull(Parameter));
                ASSERT_THAT(IsTrue(Parameter->TypeSyntax.Reference==asETypeReferenceDirection::None));
                ASSERT_THAT(IsFalse(Parameter->TypeSyntax.bConst)); ++Parameters;
            }
        }
        ASSERT_THAT(AreEqual(1,Markers)); ASSERT_THAT(AreEqual(1,Parameters));
    }
    TEST_METHOD(AstVerifierRejectsBorrowMarkersOnMutableValuesAndAuthoredReferences)
    {
        for(const FString Source:{FString(TEXT("struct Payload { int Number; } void Read(Payload Value) {}")),FString(TEXT("void Read(const int&in Value) {}"))})
        {
            auto Builder=Build(Source,false); ASSERT_THAT(IsTrue(Builder->RunThrough(asEBuilderStage::BodiesAnalyzed),DescribeBuilderFailure(*Builder)));
            auto* Session=Builder->GetCompilationSession(); ASSERT_THAT(IsNotNull(Session)); auto& Context=Session->GetASTContext();
            asSASTVerificationResult Before; ASSERT_THAT(IsTrue(asCASTVerifier::Verify(Context,Session->GetTranslationUnit(),Before),*Before.Diagnostic));
            asCFunctionDecl* Function=nullptr;
            for(auto* Decl:Session->Lookup(TEXT("Read"))) if(auto* Candidate=dyn_cast<asCFunctionDecl>(Decl)) Function=Candidate;
            ASSERT_THAT(IsNotNull(Function)); ASSERT_THAT(AreEqual(1,Function->GetParameters().Num()));
            auto* Parameter=Function->GetParameters()[0];
            Parameter->AddAttr(Context.Create<asCFlagAttr>(TEXT("__readonly_value_parameter"),Parameter->GetTypeSyntax().Range,asEAttrTarget::Variable));
            asSASTVerificationResult After; ASSERT_THAT(IsFalse(asCASTVerifier::Verify(Context,Session->GetTranslationUnit(),After)));
            ASSERT_THAT(IsTrue(After.Diagnostic.Contains(TEXT("resolved callable signature disagree")),*After.Diagnostic));
        }
    }
    TEST_METHOD(ReadOnlyPolicyPreservesCallableReferenceTypeParameters)
    {
        auto Builder=Build(TEXT("DECLARE_DELEGATE(FCallback); DECLARE_MULTICAST_DELEGATE(FEvent); void Use(FCallback Callback, FEvent Event) {}"),true);
        const bool Built=Builder->RunThrough(asEBuilderStage::ASTVerified); ASSERT_THAT(IsTrue(Built,DescribeBuilderFailure(*Builder)));
        auto* Session=Builder->GetCompilationSession(); ASSERT_THAT(IsNotNull(Session));
        asCFunctionDecl* Function=nullptr;
        for(auto* Decl:Session->Lookup(TEXT("Use"))) if(auto* Candidate=dyn_cast<asCFunctionDecl>(Decl)) Function=Candidate;
        ASSERT_THAT(IsNotNull(Function)); ASSERT_THAT(AreEqual(2,Function->GetParameters().Num()));
        for(const auto* Parameter:Function->GetParameters())
        {
            ASSERT_THAT(IsFalse(Parameter->GetResolvedQualType().IsReference()));
            ASSERT_THAT(IsFalse(Parameter->GetResolvedQualType().IsConst()));
            for(const auto* Attr:Parameter->GetAttrs()) if(const auto* Flag=dyn_cast<asCFlagAttr>(Attr))
                ASSERT_THAT(IsFalse(Flag->GetName()==TEXT("__readonly_value_parameter")));
        }
    }

};
#endif
