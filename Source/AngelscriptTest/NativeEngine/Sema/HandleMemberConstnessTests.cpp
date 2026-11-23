#include "CQTest.h"
#include "NativeEngine/NativeEngineTestSupport.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace HandleMemberConstnessContractsPrivate
{
    using FSessionRun=AngelscriptNativeEngineTest::FFrontendSessionRun;
    TEST_CLASS_WITH_FLAGS(HandleMemberConstness,"Angelscript.UnitTest.NativeEngine.Sema",
        EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
    {
        TEST_METHOD(ConstReceiverCanCopyMutableHandleMembersAndAccessTheirTargets)
        {
            for(const TCHAR* Body:{TEXT("Target@ Get() const { return Value; }"),
                TEXT("Target@ Get() const { return (this.Value); }"),
                TEXT("void Touch() const { Value.Mutate(); Value.Number=7; }")})
            {
                const FString Source=FString(TEXT("class Target { int Number; void Mutate() { Number=9; } } class Holder { Target@ Value; "))+Body+TEXT(" }");
                FSessionRun Run({{TEXT("HandleMemberConstness.as"),Source}});
                ASSERT_THAT(IsTrue(Run.ResolveDeclarations()));
                const bool Analyzed=Run.Session->AnalyzeBodies(1);
                ASSERT_THAT(IsTrue(Analyzed,Run.Session->SerializeStableBodyDiagnostics()));
                const bool Verified=Run.Session->VerifyAST();ASSERT_THAT(IsTrue(Verified,Run.Session->GetVerificationError()));
                AS_NAMESPACE_QUALIFIER asCASTProjection Projection;FString Error;
                ASSERT_THAT(IsTrue(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(Run.Session->GetASTContext(),Run.Session->GetTranslationUnit(),Projection,Error),Error));
                TArray<uint8> Bytes;
                ASSERT_THAT(AreEqual(AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded,AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection,Bytes)));
                AS_NAMESPACE_QUALIFIER asCASTProjection Decoded;
                ASSERT_THAT(AreEqual(AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded,AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes,Decoded)));
                ASSERT_THAT(IsTrue(Projection.Equals(Decoded)));
            }
        }
        TEST_METHOD(ConstReceiverCannotReassignHandleSlotsOrRemoveDeclaredPointeeConst)
        {
            for(const TCHAR* Source:{
                TEXT("class Target {} class Holder { Target@ Value; void Replace(Target@ Other) const { Value=Other; } }"),
                TEXT("class Target {} class Holder { Target@ Value; void Replace(Target@ Other) const { (this.Value)=Other; } }"),
                TEXT("class Target {} void Replace(Target@&out Slot); class Holder { Target@ Value; void F() const { Replace(Value); } }"),
                TEXT("class Target {} class Holder { const Target@ Value; Target@ Get() const { return Value; } }"),
                TEXT("class Target { void Mutate(); } class Holder { const Target@ Value; void F() const { Value.Mutate(); } }")})
            {
                FSessionRun Run({{TEXT("HandleMemberConstnessDenied.as"),Source}});
                ASSERT_THAT(IsTrue(Run.ResolveDeclarations()));
                ASSERT_THAT(IsFalse(Run.Session->AnalyzeBodies(1)));
                ASSERT_THAT(IsFalse(Run.Session->VerifyAST()));
            }
        }
    };
}
#endif
