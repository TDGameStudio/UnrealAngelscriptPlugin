#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
namespace HandleMemberConstnessContractsPrivate
{
    using FSessionRun=AngelscriptNativeEngineTest::FFrontendSessionRun;
    TEST_CASE("AngelscriptCore.Sema.HandleMemberConstness.ConstReceiverCanCopyMutableHandleMembersAndAccessTheirTargets", "[Sema][HandleMemberConstness]")
{
            for(const TCHAR* Body:{TEXT("Target@ Get() const { return Value; }"),
                TEXT("Target@ Get() const { return (this.Value); }"),
                TEXT("void Touch() const { Value.Mutate(); Value.Number=7; }")})
            {
                const FString Source=FString(TEXT("class Target { int Number; void Mutate() { Number=9; } } class Holder { Target@ Value; "))+Body+TEXT(" }");
                FSessionRun Run({{TEXT("HandleMemberConstness.as"),Source}});
                CHECK(Run.ResolveDeclarations());
                const bool Analyzed=Run.Session->AnalyzeBodies(1);
                {
                	INFO(TCHAR_TO_UTF8(*FString(Run.Session->SerializeStableBodyDiagnostics())));
                	CHECK(Analyzed);
                }
                const bool Verified=Run.Session->VerifyAST();{
                	INFO(TCHAR_TO_UTF8(*FString(Run.Session->GetVerificationError())));
                	CHECK(Verified);
                }
                AS_NAMESPACE_QUALIFIER asCASTProjection Projection;FString Error;
                {
                	INFO(TCHAR_TO_UTF8(*FString(Error)));
                	CHECK(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(Run.Session->GetASTContext(),Run.Session->GetTranslationUnit(),Projection,Error));
                }
                TArray<uint8> Bytes;
                CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection,Bytes)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
                AS_NAMESPACE_QUALIFIER asCASTProjection Decoded;
                CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes,Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
                CHECK(Projection.Equals(Decoded));
            }
        }

    TEST_CASE("AngelscriptCore.Sema.HandleMemberConstness.ConstReceiverCannotReassignHandleSlotsOrRemoveDeclaredPointeeConst", "[Sema][HandleMemberConstness]")
{
            for(const TCHAR* Source:{
                TEXT("class Target {} class Holder { Target@ Value; void Replace(Target@ Other) const { Value=Other; } }"),
                TEXT("class Target {} class Holder { Target@ Value; void Replace(Target@ Other) const { (this.Value)=Other; } }"),
                TEXT("class Target {} void Replace(Target@&out Slot); class Holder { Target@ Value; void F() const { Replace(Value); } }"),
                TEXT("class Target {} class Holder { const Target@ Value; Target@ Get() const { return Value; } }"),
                TEXT("class Target { void Mutate(); } class Holder { const Target@ Value; void F() const { Value.Mutate(); } }")})
            {
                FSessionRun Run({{TEXT("HandleMemberConstnessDenied.as"),Source}});
                CHECK(Run.ResolveDeclarations());
                CHECK_FALSE(Run.Session->AnalyzeBodies(1));
                CHECK_FALSE(Run.Session->VerifyAST());
            }
        }

}
