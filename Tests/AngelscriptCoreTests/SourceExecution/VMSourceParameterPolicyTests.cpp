#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_objecttype.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_attr.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_verifier.h"
#include "Misc/Guid.h"
#include "Misc/ScopeExit.h"


namespace VMSourceParameterPolicyTestHelpers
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
    CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
    auto* Entry=FindSourceFunction(Builder,"Run"); REQUIRE(Entry != nullptr);
    FNativeEngineOwner Engine;
    CHECK(RegisterCompiledDefinitions(*Engine.Ptr,Builder) == asERegistrationResult::Succeeded);
    asCExecutableSnapshot* Snapshot=nullptr;
    CHECK(asLinkByteCodeImage(*Engine.Ptr,*Emitted.Image,Snapshot) == asEByteCodeLinkStatus::Succeeded);
    ON_SCOPE_EXIT { if(Snapshot) Snapshot->Release(); };
    auto* Context=Engine.Ptr->CreateContext(); REQUIRE(Context != nullptr);
    ON_SCOPE_EXIT { if(Context) Context->Release(); };
    CHECK(Context->Prepare(Entry) == 0);
    { INFO(TCHAR_TO_UTF8(Context->GetExceptionString()?UTF8_TO_TCHAR(Context->GetExceptionString()):TEXT(""))); CHECK(Context->Execute() == asEXECUTION_FINISHED); }
    CHECK(static_cast<int32>(Context->GetReturnDWord()) == Expected);
}


TEST_CASE("AngelscriptCore.SourceExecution.VMSourceParameterPolicy.DefaultSdkScalarParametersRemainMutableAndIndependent", "[SourceExecution][VMSourceParameterPolicy]")
{
    auto Builder=Build(TEXT("int Change(int Value) { Value+=2; return Value; } int Run() { int Original=5; return Change(Original)*10+Original; }"),false);
    const bool Built=Builder->RunThrough(); { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(*Builder)))); CHECK(Built); }
    auto* Change=FindSourceFunction(*Builder,"Change"); REQUIRE(Change != nullptr);
    CHECK(Change->sourceValueParameterBorrows.GetLength() == 1u);
    CHECK_FALSE(Change->sourceValueParameterBorrows[0]);
    Execute(*Builder,75);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceParameterPolicy.ReadOnlyPolicyRejectsScalarAndSourceValueFieldWrites", "[SourceExecution][VMSourceParameterPolicy]")
{
    for(const FString Source:{FString(TEXT("void Mutate(int Value) { Value+=1; }")),
        FString(TEXT("struct Payload { int Number; } void Mutate(Payload Value) { Value.Number=2; }"))})
    {
        auto Default=Build(Source,false); { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(*Default)))); CHECK(Default->RunThrough(asEBuilderStage::BodiesAnalyzed)); }
        auto ReadOnly=Build(Source,true); const bool Built=ReadOnly->RunThrough(asEBuilderStage::BodiesAnalyzed);
        { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(*ReadOnly)))); CHECK_FALSE(Built); }
        const auto* Declarations=ReadOnly->GetStageResult(asEBuilderStage::DeclarationsResolved);
        const auto* Bodies=ReadOnly->GetStageResult(asEBuilderStage::BodiesAnalyzed);
        REQUIRE(Declarations != nullptr); CHECK(Declarations->Succeeded);
        REQUIRE(Bodies != nullptr); CHECK_FALSE(Bodies->Succeeded);
        { INFO(TCHAR_TO_UTF8(*Bodies->Error)); CHECK(Bodies->Error.Contains(TEXT("body-analysis-failed"))); }
    }
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceParameterPolicy.ReadOnlyPolicyNormalizesSourceValuesBeforeIdentityAndEmission", "[SourceExecution][VMSourceParameterPolicy]")
{
    auto Builder=Build(TEXT("struct Payload { int Number; } int Read(Payload Value) { return Value.Number; } int ReadExplicit(const Payload&in Value) { return Value.Number; } int Run() { Payload Item; Item.Number=19; return Read(Item); }"),true);
    const bool Built=Builder->RunThrough(); { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(*Builder)))); CHECK(Built); }
    auto* Read=FindSourceFunction(*Builder,"Read"); REQUIRE(Read != nullptr); CHECK(static_cast<int32>(Read->parameterTypes.GetLength()) == 1);
    CHECK(Read->parameterTypes[0].IsReference()); CHECK(Read->parameterTypes[0].IsReadOnly());
    CHECK(Read->inOutFlags[0] == asTM_INREF);
    CHECK(Read->sourceValueParameterBorrows.GetLength() == 1u);
    CHECK(Read->sourceValueParameterBorrows[0]);
    auto* Explicit=FindSourceFunction(*Builder,"ReadExplicit"); REQUIRE(Explicit != nullptr);
    CHECK(Explicit->sourceValueParameterBorrows.GetLength() == 1u);
    CHECK_FALSE(Explicit->sourceValueParameterBorrows[0]);
    CHECK(Explicit->parameterTypes[0].IsReference());
    CHECK(Explicit->parameterTypes[0].IsReadOnly());
    CHECK(Explicit->inOutFlags[0] == asTM_INREF);
    Execute(*Builder,19);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceParameterPolicy.ReadOnlyPolicyLeavesExplicitReferencesAndObjectHandlesWritable", "[SourceExecution][VMSourceParameterPolicy]")
{
    auto Builder=Build(TEXT(R"AS(
class Node { int Number; }
void Touch(Node@ Item) { Item.Number+=2; }
void Fill(int&out Value) { Value=17; }
void Change(int&inout Value) { Value+=3; }
int Run() { Node@ Item=Node(); Item.Number=5; int Output=0; int Value=5; Touch(Item); Fill(Output); Change(Value); return Item.Number*100+Output*10+Value; }
)AS"),true);
    const bool Built=Builder->RunThrough(); { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(*Builder)))); CHECK(Built); }
    for(const char* Name:{"Touch","Fill","Change"})
    {
        auto* Function=FindSourceFunction(*Builder,Name); REQUIRE(Function != nullptr);
        CHECK(Function->sourceValueParameterBorrows.GetLength() == 1u);
        CHECK_FALSE(Function->sourceValueParameterBorrows[0]);
    }
    Execute(*Builder,878);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceParameterPolicy.ReadOnlyPolicyKeepsReturnedValuesOwnedBeyondTheCallee", "[SourceExecution][VMSourceParameterPolicy]")
{
    auto Builder=Build(TEXT(R"AS(
struct Payload { int Number; }
Payload Copy(Payload Value) { return Value; }
int Run() { Payload Original; Original.Number=19; Payload Result=Copy(Original); Original.Number=23; return Result.Number*100+Original.Number; }
)AS"),true);
    const bool Built=Builder->RunThrough(); { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(*Builder)))); CHECK(Built); }
    Execute(*Builder,1923);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceParameterPolicy.ImplicitBorrowMarkersAndAuthoredSyntaxRoundTripThroughTheAstCodec", "[SourceExecution][VMSourceParameterPolicy]")
{
    auto Builder=Build(TEXT("struct Payload { int Number; } int Read(Payload Value) { return Value.Number; }"),true);
    const bool Built=Builder->RunThrough(asEBuilderStage::ASTVerified); { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(*Builder)))); CHECK(Built); }
    auto* Session=Builder->GetCompilationSession(); REQUIRE(Session != nullptr);
    asCASTProjection Projection; FString Error;
    { INFO(TCHAR_TO_UTF8(*Error)); CHECK(asCASTProjection::Build(Session->GetASTContext(),Session->GetTranslationUnit(),Projection,Error)); }
    TArray<uint8> Bytes; CHECK(asCASTCodec::Encode(Projection,Bytes) == asEASTCodecStatus::Succeeded);
    asCASTProjection Decoded; CHECK(asCASTCodec::Decode(Bytes,Decoded) == asEASTCodecStatus::Succeeded);
    CHECK(Projection.Equals(Decoded));
    int32 Markers=0,Parameters=0;
    for(const auto& Record:Decoded.GetRecords())
    {
        if(const auto* Flag=Record.TryGetPayload<asSASTFlagAttrPayload>();Flag&&Flag->Name==TEXT("__readonly_value_parameter")) ++Markers;
        if(Record.Family==asEASTNodeFamily::Decl&&Record.Kind==static_cast<uint16>(asEDeclKind::ParmVar))
        {
            const auto* Parameter=Record.TryGetPayload<asSASTVarDeclPayload>(); REQUIRE(Parameter != nullptr);
            CHECK(Parameter->TypeSyntax.Reference==asETypeReferenceDirection::None);
            CHECK_FALSE(Parameter->TypeSyntax.bConst); ++Parameters;
        }
    }
    CHECK(Markers == 1); CHECK(Parameters == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceParameterPolicy.AstVerifierRejectsBorrowMarkersOnMutableValuesAndAuthoredReferences", "[SourceExecution][VMSourceParameterPolicy]")
{
    for(const FString Source:{FString(TEXT("struct Payload { int Number; } void Read(Payload Value) {}")),FString(TEXT("void Read(const int&in Value) {}"))})
    {
        auto Builder=Build(Source,false); { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(*Builder)))); CHECK(Builder->RunThrough(asEBuilderStage::BodiesAnalyzed)); }
        auto* Session=Builder->GetCompilationSession(); REQUIRE(Session != nullptr); auto& Context=Session->GetASTContext();
        asSASTVerificationResult Before; { INFO(TCHAR_TO_UTF8(*Before.Diagnostic)); CHECK(asCASTVerifier::Verify(Context,Session->GetTranslationUnit(),Before)); }
        asCFunctionDecl* Function=nullptr;
        for(auto* Decl:Session->Lookup(TEXT("Read"))) if(auto* Candidate=dyn_cast<asCFunctionDecl>(Decl)) Function=Candidate;
        REQUIRE(Function != nullptr); CHECK(Function->GetParameters().Num() == 1);
        auto* Parameter=Function->GetParameters()[0];
        Parameter->AddAttr(Context.Create<asCFlagAttr>(TEXT("__readonly_value_parameter"),Parameter->GetTypeSyntax().Range,asEAttrTarget::Variable));
        asSASTVerificationResult After; CHECK_FALSE(asCASTVerifier::Verify(Context,Session->GetTranslationUnit(),After));
        { INFO(TCHAR_TO_UTF8(*After.Diagnostic)); CHECK(After.Diagnostic.Contains(TEXT("resolved callable signature disagree"))); }
    }
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceParameterPolicy.ReadOnlyPolicyPreservesCallableReferenceTypeParameters", "[SourceExecution][VMSourceParameterPolicy]")
{
    auto Builder=Build(TEXT("DECLARE_DELEGATE(FCallback); DECLARE_MULTICAST_DELEGATE(FEvent); void Use(FCallback Callback, FEvent Event) {}"),true);
    const bool Built=Builder->RunThrough(asEBuilderStage::ASTVerified); { INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(*Builder)))); CHECK(Built); }
    auto* Session=Builder->GetCompilationSession(); REQUIRE(Session != nullptr);
    asCFunctionDecl* Function=nullptr;
    for(auto* Decl:Session->Lookup(TEXT("Use"))) if(auto* Candidate=dyn_cast<asCFunctionDecl>(Decl)) Function=Candidate;
    REQUIRE(Function != nullptr); CHECK(Function->GetParameters().Num() == 2);
    for(const auto* Parameter:Function->GetParameters())
    {
        CHECK_FALSE(Parameter->GetResolvedQualType().IsReference());
        CHECK_FALSE(Parameter->GetResolvedQualType().IsConst());
        for(const auto* Attr:Parameter->GetAttrs()) if(const auto* Flag=dyn_cast<asCFlagAttr>(Attr))
            CHECK_FALSE(Flag->GetName()==TEXT("__readonly_value_parameter"));
    }
}
}

