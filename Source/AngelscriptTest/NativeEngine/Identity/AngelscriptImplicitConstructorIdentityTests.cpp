#include "CQTest.h"
#include "frontend/Sema/as_type_identity.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace ImplicitConstructorIdentityTests
{
    using FRegistry = AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry;
    using FFunction = AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor;
    using FConstructorKey = AS_NAMESPACE_QUALIFIER asSStableKey;
    using EStatus = AS_NAMESPACE_QUALIFIER asETypeIdentityStatus;
    using EKind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind;
    using EFact = AS_NAMESPACE_QUALIFIER asEFunctionDefinitionModifiers;

    struct FFixture
    {
        FRegistry Registry;
        FFunction Constructor;
        FFixture()
        {
            AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Owner;
            Owner.StableScope = TEXT("implicit-constructor-identity"); Owner.Name = TEXT("Box");
            Owner.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct;
            FConstructorKey OwnerKey;
            check(Registry.InternNominalType(Owner, OwnerKey) == EStatus::Succeeded);
            const auto Primitive = [&](AS_NAMESPACE_QUALIFIER asEPrimitiveType Type)
            {
                AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Use;
                Use.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Primitive; Use.Primitive = Type;
                FConstructorKey Key; check(Registry.InternTypeUse(Use, Key) == EStatus::Succeeded); return Key;
            };
            Constructor.StableScope = Owner.StableScope; Constructor.Owner = OwnerKey;
            Constructor.Kind = EKind::Constructor; Constructor.Name = Owner.Name;
            Constructor.ReturnType = Primitive(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Void);
            AS_NAMESPACE_QUALIFIER asSStableParameter Parameter;
            Parameter.Type = Primitive(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
            Parameter.PassingMode = AS_NAMESPACE_QUALIFIER asEParameterPassingMode::Value;
            Constructor.Parameters.Add(Parameter);
        }
    };
}

TEST_CLASS_WITH_FLAGS(ImplicitConstructorIdentity, "Angelscript.UnitTest.NativeEngine.Identity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(PermissionIsAValidatedDefinitionFactRatherThanAnOverload)
    {
        using namespace ImplicitConstructorIdentityTests;
        FFixture Implicit, Ordinary;
        Implicit.Constructor.DefinitionModifiers = EFact::ImplicitConstructor;
        FConstructorKey ImplicitKey, OrdinaryKey;
        ASSERT_THAT(AreEqual(EStatus::Succeeded, Implicit.Registry.InternFunction(Implicit.Constructor, ImplicitKey)));
        ASSERT_THAT(AreEqual(EStatus::Succeeded, Ordinary.Registry.InternFunction(Ordinary.Constructor, OrdinaryKey)));
        ASSERT_THAT(IsTrue(ImplicitKey == OrdinaryKey));
        FFunction Resolved;
        ASSERT_THAT(AreEqual(EStatus::Succeeded, Implicit.Registry.ResolveFunction(ImplicitKey, Resolved)));
        ASSERT_THAT(AreEqual(EFact::ImplicitConstructor, Resolved.DefinitionModifiers));
        Resolved.DefinitionModifiers = EFact::None;
        ASSERT_THAT(AreEqual(EStatus::DescriptorMismatch, Implicit.Registry.ValidateFunction(ImplicitKey, Resolved)));
    }

    TEST_METHOD(OnlySingleArgumentConstructorsCanAdvertiseConversionPermission)
    {
        using namespace ImplicitConstructorIdentityTests;
        for (int32 Case = 0; Case != 4; ++Case)
        {
            FFixture Fixture;
            auto& Function = Fixture.Constructor;
            Function.DefinitionModifiers = EFact::ImplicitConstructor;
            if (Case == 0) { Function.Kind = EKind::Global; Function.Owner = {}; }
            if (Case == 1) Function.Kind = EKind::Method;
            if (Case == 2) Function.Parameters.Reset();
            if (Case == 3)
            {
                const auto Duplicate = Function.Parameters[0];
                Function.Parameters.Add(Duplicate);
            }
            FConstructorKey Key;
            ASSERT_THAT(AreEqual(EStatus::InvalidDescriptor, Fixture.Registry.InternFunction(Function, Key)));
        }
    }

    TEST_METHOD(ExplicitConstructionCannotAlsoAuthorizeImplicitConversion)
    {
        using namespace ImplicitConstructorIdentityTests;
        FFixture Fixture; FConstructorKey Key;
        Fixture.Constructor.DefinitionModifiers = EFact::Explicit | EFact::ImplicitConstructor;
        ASSERT_THAT(AreEqual(EStatus::InvalidDescriptor, Fixture.Registry.InternFunction(Fixture.Constructor, Key)));
        Fixture.Constructor.DefinitionModifiers = EFact::Explicit;
        ASSERT_THAT(AreEqual(EStatus::Succeeded, Fixture.Registry.InternFunction(Fixture.Constructor, Key)));
    }
};
#endif
