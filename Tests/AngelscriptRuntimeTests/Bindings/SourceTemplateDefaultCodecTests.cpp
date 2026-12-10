#include "BindTestHarness.h"
#include "Core/AngelscriptBindsInternal.h"
#include "NativeEngine/SourceExecution/NativeSourceExecutionTestSupport.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS
struct FBindFixture_SourceTemplateDefaultCodecTests_SourceTemplateDefaults_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void SourceArrayDefaultSurvivesAstAndByteCodeRoundTrip()
    {
        UE::Angelscript::Private::FAngelscriptBindCollection Collection;
        FString Error;
        for (const FName Name : {FName(TEXT("TArray.Declaration")), FName(TEXT("TArray.MethodSurface"))})
        {
            bool Found = false;
            for (const FAngelscriptBindRecord& Record : FAngelscriptBind::GetRegisteredCollection().GetRecords())
                if (Record.BindName == Name) { const bool Appended = Collection.Append(Record, Error); ASSERT_THAT(IsTrue(Appended, *Error)); Found = true; break; }
            ASSERT_THAT(IsTrue(Found));
        }
        const bool Finalized = Collection.Finalize(Error); ASSERT_THAT(IsTrue(Finalized, *Error));
        const bool Executed = Collection.ExecuteToHost(Error); ASSERT_THAT(IsTrue(Executed, *Error));
        asCDefinitionGraphLease Graph = Collection.RetainHostGraph(); ASSERT_THAT(IsTrue(bool(Graph)));
        auto Types = ConstCastSharedPtr<AS_NAMESPACE_QUALIFIER asCTypeContext>(Graph->GetIdentityContext());
        FSourceExecutionInput Input(TEXT("class Node {} int Run() { TArray<Node@> Values; Values.Empty(); return Values.Num(); }"), Types, Graph.Get());
        asCBuilder Builder(Input.Sources, Input.Options);
        const bool Built = Builder.RunThrough(); ASSERT_THAT(IsTrue(Built, *DescribeBuilderFailure(Builder)));
        const auto* Session = Builder.GetCompilationSession(); ASSERT_THAT(IsNotNull(Session));
        AS_NAMESPACE_QUALIFIER asCASTProjection Projection, DecodedAST;
        ASSERT_THAT(IsTrue(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error), *Error));
        TArray<uint8> ASTBytes;
        ASSERT_THAT(AreEqual(AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded, AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, ASTBytes)));
        ASSERT_THAT(AreEqual(AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded, AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(ASTBytes, DecodedAST)));
        ASSERT_THAT(IsTrue(Projection.Equals(DecodedAST)));
        ASSERT_THAT(IsTrue(DecodedAST.ValidateIdentities(Session->GetASTContext().GetTypeContext()->GetIdentityRegistry(), Error), *Error));
        bool SawDefault = false;
        for (const auto& Record : DecodedAST.GetRecords())
            if (const auto* Default = Record.TryGetPayload<AS_NAMESPACE_QUALIFIER asSASTDefaultArgumentPayload>(); Default && Default->NativeParameterIndex == 0)
            { ASSERT_THAT(AreEqual(1, Record.CrossReferences.Num())); ASSERT_THAT(AreEqual(AS_NAMESPACE_QUALIFIER asEASTCrossReferenceKind::NativeDefaultFunction, Record.CrossReferences[0].Kind)); SawDefault = true; }
        ASSERT_THAT(IsTrue(SawDefault));
        auto Emitted = EmitFromSession(Builder); ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, Emitted.Status));
        ASSERT_THAT(IsTrue(bool(Emitted.Image)));
        TArray<uint8> ImageBytes; TUniquePtr<asCByteCodeImage> DecodedImage;
        ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Encode(*Emitted.Image, ImageBytes)));
        ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Decode(ImageBytes, DecodedImage)));
        asCScriptFunction* Run = FindSourceFunction(Builder, "Run"); ASSERT_THAT(IsNotNull(Run));
        FNativeEngineOwner Engine;
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, Engine.Ptr->InjectDefinitions(*Graph)));
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder)));
        asCExecutableSnapshot* Snapshot = nullptr;
        ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, asLinkByteCodeImage(*Engine.Ptr, *DecodedImage, Snapshot)));
        asIScriptContext* Context = Engine.Ptr->CreateContext(); ASSERT_THAT(IsNotNull(Context));
        ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
        ASSERT_THAT(AreEqual(0, Context->Prepare(Run)));
        ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Context->Execute()));
        ASSERT_THAT(AreEqual(uint32(0), Context->GetReturnDWord()));
    }
};

TEST_CASE("AngelscriptBind.Bindings.SourceTemplateDefaults.SourceArrayDefaultSurvivesAstAndByteCodeRoundTrip", "[Bindings][SourceTemplateDefaults]")
{
	FBindFixture_SourceTemplateDefaultCodecTests_SourceTemplateDefaults_0 FixtureInstance;
	FixtureInstance.SourceArrayDefaultSurvivesAstAndByteCodeRoundTrip();
}

#endif
