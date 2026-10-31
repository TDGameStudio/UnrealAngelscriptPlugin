#include "CQTest.h"
#include "NativeEngine/NativeEngineTestSupport.h"
#include "frontend/AST/as_ast_context.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "frontend/AST/as_ast_verifier.h"
#include "frontend/AST/as_expr.h"
#include "frontend/AST/as_type_context.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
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
TEST_CLASS_WITH_FLAGS(DeferredConstructors,"Angelscript.UnitTest.NativeEngine.AST",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(DeclaredIdentitySealsAndCodecRoundTrips)
    {
        FFixture F;ASSERT_THAT(IsTrue(F.Ready));ASSERT_THAT(IsTrue(F.Expression->SetExternalConstructorIdentity(F.Constructor)));
        asSASTVerificationResult Verify;ASSERT_THAT(IsTrue(F.Context.VerifyAndSeal(F.Expression,Verify)));
        ASSERT_THAT(IsNull(F.Expression->GetExternalConstructor()));ASSERT_THAT(IsTrue(F.Expression->GetExternalConstructorIdentity()==F.Constructor));
        ASSERT_THAT(IsFalse(F.Expression->SetExternalConstructorIdentity(F.Constructor)));
        asCASTProjection Projection,Decoded;FString Error;ASSERT_THAT(IsTrue(asCASTProjection::Build(F.Context,F.Expression,Projection,Error)));
        ASSERT_THAT(AreEqual(1,Projection.GetRecords()[0].CrossReferences.Num()));
        ASSERT_THAT(IsTrue(Projection.GetRecords()[0].CrossReferences[0].StableIdentity==F.Constructor));
        TArray<uint8> Bytes;ASSERT_THAT(IsTrue(asCASTCodec::Encode(Projection,Bytes)==asEASTCodecStatus::Succeeded));
        ASSERT_THAT(IsTrue(asCASTCodec::Decode(Bytes,Decoded)==asEASTCodecStatus::Succeeded));ASSERT_THAT(IsTrue(Projection.Equals(Decoded)));
    }
    TEST_METHOD(WrongOwnerConstructorIdentityRejects)
    {
        FFixture F;ASSERT_THAT(IsTrue(F.Ready));asSStableKey Wrong;ASSERT_THAT(IsTrue(F.Function(TEXT("deferred-constructors"),F.OtherOwner,asEFunctionIdentityKind::Constructor,0,Wrong)));
        ASSERT_THAT(IsTrue(F.Expression->SetExternalConstructorIdentity(Wrong)));asSASTVerificationResult Verify;ASSERT_THAT(IsFalse(F.Context.VerifyAndSeal(F.Expression,Verify)));
        ASSERT_THAT(IsTrue(Verify.Diagnostic.Contains(TEXT("invalid deferred external constructor identity"))));
    }
    TEST_METHOD(MethodIdentityCannotBecomeConstructor)
    {
        FFixture F;ASSERT_THAT(IsTrue(F.Ready));asSStableKey Method;ASSERT_THAT(IsTrue(F.Function(TEXT("deferred-constructors"),F.Owner,asEFunctionIdentityKind::Method,0,Method)));
        ASSERT_THAT(IsTrue(F.Expression->SetExternalConstructorIdentity(Method)));asSASTVerificationResult Verify;ASSERT_THAT(IsFalse(F.Context.VerifyAndSeal(F.Expression,Verify)));
        ASSERT_THAT(IsTrue(Verify.Diagnostic.Contains(TEXT("invalid deferred external constructor identity"))));
    }
    TEST_METHOD(ConstructorArityMustMatchArguments)
    {
        FFixture F;ASSERT_THAT(IsTrue(F.Ready));asSStableKey Wrong;ASSERT_THAT(IsTrue(F.Function(TEXT("deferred-constructors"),F.Owner,asEFunctionIdentityKind::Constructor,1,Wrong)));
        ASSERT_THAT(IsTrue(F.Expression->SetExternalConstructorIdentity(Wrong)));asSASTVerificationResult Verify;ASSERT_THAT(IsFalse(F.Context.VerifyAndSeal(F.Expression,Verify)));
        ASSERT_THAT(IsTrue(Verify.Diagnostic.Contains(TEXT("invalid deferred external constructor identity"))));
    }
    TEST_METHOD(UnknownConstructorIdentityRejects)
    {
        FFixture F,Other(TEXT("absent-constructor"));ASSERT_THAT(IsTrue(F.Ready));ASSERT_THAT(IsTrue(Other.Ready));
        ASSERT_THAT(IsTrue(F.Expression->SetExternalConstructorIdentity(Other.Constructor)));asSASTVerificationResult Verify;ASSERT_THAT(IsFalse(F.Context.VerifyAndSeal(F.Expression,Verify)));
        ASSERT_THAT(IsTrue(Verify.Diagnostic.Contains(TEXT("invalid deferred external constructor identity"))));
    }
};
}
#endif
