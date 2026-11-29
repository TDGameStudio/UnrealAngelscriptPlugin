#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "frontend/AST/as_ast_context.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "frontend/AST/as_ast_verifier.h"
#include "frontend/AST/as_expr.h"
#include "frontend/AST/as_type_context.h"


namespace DeferredConstructorTests
{
#ifdef AS_USE_NAMESPACE
    using namespace AngelScript;
#endif
    asCSourceManager Source()
    {
        const uint8 Bytes[]={'F','B','o','x','(',')',';'};
        return AngelscriptNativeEngineTest::MakeSourceManagerFromBytes(TEXT("DeferredConstructor.as"),MakeArrayView(Bytes));
    }
    struct FFixture
    {
        asCSourceManager Sources=Source();
        asCASTContext Context{Sources};
        asSStableKey Owner;
        asSStableKey OtherOwner;
        asSStableKey Constructor;
        asCConstructExpr* Expression=nullptr;
        bool Ready=false;
        explicit FFixture(const TCHAR* Scope=TEXT("deferred-constructors"))
        {
            auto& Registry=Context.GetTypeContext()->GetIdentityRegistry();
            asSNominalTypeDescriptor Type;Type.StableScope=Scope;Type.Kind=asETypeDeclKind::Struct;Type.Name=TEXT("FBox");
            if(Registry.InternNominalType(Type,Owner)!=asETypeIdentityStatus::Succeeded)return;
            Type.Name=TEXT("FOther");if(Registry.InternNominalType(Type,OtherOwner)!=asETypeIdentityStatus::Succeeded)return;
            asSStableTypeUseDescriptor Use;Use.Kind=asETypeUseKind::Nominal;Use.Declaration=Owner;asSStableKey TypeKey;
            if(Registry.InternTypeUse(Use,TypeKey)!=asETypeIdentityStatus::Succeeded)return;
            auto* Nominal=Context.GetNominalType(Owner,TypeKey);asCQualType Qualified;
            if(!asCQualType::TryCreate(Nominal,asETypeQualifiers::None,Qualified))return;
            asSTypeSyntax Syntax;Syntax.NameParts={TEXT("FBox")};Syntax.ComponentRanges={Sources.MakeRange(asCSourceFileID(1),0,4)};Syntax.Range=Sources.MakeRange(asCSourceFileID(1),0,4);
            Expression=Context.Create<asCConstructExpr>(MoveTemp(Syntax),TArray<asCExpr*>{},nullptr,Sources.MakeRange(asCSourceFileID(1),0,6));
            if(!Expression->SetExpressionQualType(Qualified,asEValueCategory::PRValue)||!Expression->SetArgumentSourceOrdinals({}))return;
            Ready=Function(Scope,Owner,asEFunctionIdentityKind::Constructor,0,Constructor);
        }
        bool Function(const TCHAR* Scope,const asSStableKey& OwnerKey,asEFunctionIdentityKind Kind,int32 Parameters,asSStableKey& Out)
        {
            asSFunctionIdentityDescriptor Target;Target.StableScope=Scope;Target.Owner=OwnerKey;Target.Kind=Kind;
            Target.Name=Kind==asEFunctionIdentityKind::Constructor?(OwnerKey==Owner?TEXT("FBox"):TEXT("FOther")):TEXT("Build");
            Target.ReturnType=Context.GetBuiltinType(asEPrimitiveType::Void)->GetStableIdentity();
            for(int32 I=0;I<Parameters;++I)Target.Parameters.Add({Context.GetBuiltinType(asEPrimitiveType::Int32)->GetStableIdentity(),asEParameterPassingMode::Value});
            return Context.GetTypeContext()->GetIdentityRegistry().InternFunction(Target,Out)==asETypeIdentityStatus::Succeeded;
        }
    };
TEST_CASE("AngelscriptCore.AST.DeferredConstructors.DeclaredIdentitySealsAndCodecRoundTrips", "[AST][DeferredConstructors]")
{
    FFixture F;CHECK(F.Ready);CHECK(F.Expression->SetExternalConstructorIdentity(F.Constructor));
    asSASTVerificationResult Verify;CHECK(F.Context.VerifyAndSeal(F.Expression,Verify));
    CHECK(F.Expression->GetExternalConstructor() == nullptr);CHECK(F.Expression->GetExternalConstructorIdentity()==F.Constructor);
    CHECK_FALSE(F.Expression->SetExternalConstructorIdentity(F.Constructor));
    asCASTProjection Projection,Decoded;FString Error;CHECK(asCASTProjection::Build(F.Context,F.Expression,Projection,Error));
    CHECK(Projection.GetRecords()[0].CrossReferences.Num() == 1);
    CHECK(Projection.GetRecords()[0].CrossReferences[0].StableIdentity==F.Constructor);
    TArray<uint8> Bytes;CHECK(asCASTCodec::Encode(Projection,Bytes)==asEASTCodecStatus::Succeeded);
    CHECK(asCASTCodec::Decode(Bytes,Decoded)==asEASTCodecStatus::Succeeded);CHECK(Projection.Equals(Decoded));
}

TEST_CASE("AngelscriptCore.AST.DeferredConstructors.WrongOwnerConstructorIdentityRejects", "[AST][DeferredConstructors]")
{
    FFixture F;CHECK(F.Ready);asSStableKey Wrong;CHECK(F.Function(TEXT("deferred-constructors"),F.OtherOwner,asEFunctionIdentityKind::Constructor,0,Wrong));
    CHECK(F.Expression->SetExternalConstructorIdentity(Wrong));asSASTVerificationResult Verify;CHECK_FALSE(F.Context.VerifyAndSeal(F.Expression,Verify));
    CHECK(Verify.Diagnostic.Contains(TEXT("invalid deferred external constructor identity")));
}

TEST_CASE("AngelscriptCore.AST.DeferredConstructors.MethodIdentityCannotBecomeConstructor", "[AST][DeferredConstructors]")
{
    FFixture F;CHECK(F.Ready);asSStableKey Method;CHECK(F.Function(TEXT("deferred-constructors"),F.Owner,asEFunctionIdentityKind::Method,0,Method));
    CHECK(F.Expression->SetExternalConstructorIdentity(Method));asSASTVerificationResult Verify;CHECK_FALSE(F.Context.VerifyAndSeal(F.Expression,Verify));
    CHECK(Verify.Diagnostic.Contains(TEXT("invalid deferred external constructor identity")));
}

TEST_CASE("AngelscriptCore.AST.DeferredConstructors.ConstructorArityMustMatchArguments", "[AST][DeferredConstructors]")
{
    FFixture F;CHECK(F.Ready);asSStableKey Wrong;CHECK(F.Function(TEXT("deferred-constructors"),F.Owner,asEFunctionIdentityKind::Constructor,1,Wrong));
    CHECK(F.Expression->SetExternalConstructorIdentity(Wrong));asSASTVerificationResult Verify;CHECK_FALSE(F.Context.VerifyAndSeal(F.Expression,Verify));
    CHECK(Verify.Diagnostic.Contains(TEXT("invalid deferred external constructor identity")));
}

TEST_CASE("AngelscriptCore.AST.DeferredConstructors.UnknownConstructorIdentityRejects", "[AST][DeferredConstructors]")
{
    FFixture F,Other(TEXT("absent-constructor"));CHECK(F.Ready);CHECK(Other.Ready);
    CHECK(F.Expression->SetExternalConstructorIdentity(Other.Constructor));asSASTVerificationResult Verify;CHECK_FALSE(F.Context.VerifyAndSeal(F.Expression,Verify));
    CHECK(Verify.Diagnostic.Contains(TEXT("invalid deferred external constructor identity")));
}

}
