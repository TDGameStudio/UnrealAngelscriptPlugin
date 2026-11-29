#include "TestHarness.h"

#include "Artifacts/AngelscriptArtifactIdentity.h"
#include "as_runtime_type_binding.h"
#include "frontend/Sema/as_type_identity.h"


namespace TypeScopeIdentityTests
{
	static AS_NAMESPACE_QUALIFIER asSStableKey MakeUnknownKey(uint8 Marker)
	{
		uint8 Bytes[AS_NAMESPACE_QUALIFIER asSStableKey::ByteCount] = {};
		Bytes[0] = Marker;
		AS_NAMESPACE_QUALIFIER asSStableKey Result;
		check(AS_NAMESPACE_QUALIFIER asSStableKey::TryCreate(MakeArrayView(Bytes), Result));
		return Result;
	}

	static AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor NominalDescriptor(const TCHAR* Name)
	{
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor;
		Descriptor.StableScope = TEXT("scope-tests");
		Descriptor.NamespacePath = {TEXT("Types")};
		Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Class;
		Descriptor.Name = Name;
		return Descriptor;
	}

	TEST_CASE("AngelscriptCore.Identity.IdentityScope.RuntimeTypeIdsAreGenerationLocalAndNeverDurable", "[Identity][IdentityScope]")
	{
		const asSRuntimeTypeGeneration FirstGeneration{601};
		const asSRuntimeTypeGeneration SecondGeneration{602};
		const asSRuntimeTypeId First{FirstGeneration, 17};
		const asSRuntimeTypeId Second{SecondGeneration, 42};
		CHECK(asValidateRuntimeTypeIdOwner(First, FirstGeneration) == asRUNTIME_TYPE_BIND_OK);
		CHECK(asValidateRuntimeTypeIdOwner(First, SecondGeneration) == asRUNTIME_TYPE_BIND_INVALID_OWNER);
		CHECK_FALSE(First.Equals(Second));
		CHECK(asRejectRuntimeTypeIdForDurableEncoding(First) == asRUNTIME_TYPE_BIND_INVALID_DURABLE_ID);
	}

	TEST_CASE("AngelscriptCore.Identity.IdentityScope.RuntimeProjectionRequiresTheOwningTypeUseRegistry", "[Identity][IdentityScope]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		AS_NAMESPACE_QUALIFIER asSStableKey Declaration;
		CHECK(Registry.InternNominalType(NominalDescriptor(TEXT("Alpha")), Declaration) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor UseDescriptor;
		UseDescriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Nominal;
		UseDescriptor.Declaration = Declaration;
		AS_NAMESPACE_QUALIFIER asSStableKey TypeUse;
		CHECK(Registry.InternTypeUse(UseDescriptor, TypeUse) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));

		asSTypeABIKey Projected;
		CHECK(asProjectCanonicalTypeUse(Registry, TypeUse, Projected) == asRUNTIME_TYPE_BIND_OK);
		CHECK(Projected.canonicalTypeUse == TypeUse);

		const AS_NAMESPACE_QUALIFIER asSStableKey Sentinel = MakeUnknownKey(0x8d);
		asSTypeABIKey Unchanged;
		Unchanged.canonicalTypeUse = Sentinel;
		CHECK(asProjectCanonicalTypeUse(Registry, Declaration, Unchanged) == asRUNTIME_TYPE_BIND_INVALID);
		CHECK(Unchanged.canonicalTypeUse == Sentinel);
		CHECK(asProjectCanonicalTypeUse(Registry, MakeUnknownKey(0x8e), Unchanged) == asRUNTIME_TYPE_BIND_INVALID);
		CHECK(Unchanged.canonicalTypeUse == Sentinel);
	}

	TEST_CASE("AngelscriptCore.Identity.IdentityScope.CoreTypeAndFunctionAdaptersAreLosslessNotAuthenticators", "[Identity][IdentityScope]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		AS_NAMESPACE_QUALIFIER asSStableKey Owner;
		CHECK(Registry.InternNominalType(NominalDescriptor(TEXT("Owner")), Owner) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor VoidDescriptor;
		VoidDescriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Primitive;
		VoidDescriptor.Primitive = AS_NAMESPACE_QUALIFIER asEPrimitiveType::Void;
		AS_NAMESPACE_QUALIFIER asSStableKey VoidType;
		CHECK(Registry.InternTypeUse(VoidDescriptor, VoidType) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Function;
		Function.StableScope = TEXT("scope-tests");
		Function.Owner = Owner;
		Function.Kind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Method;
		Function.Name = TEXT("Reset");
		Function.ReturnType = VoidType;
		AS_NAMESPACE_QUALIFIER asSStableKey FunctionKey;
		CHECK(Registry.InternFunction(Function, FunctionKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));

		const FAngelscriptStableTypeKey CoreType =
			FAngelscriptArtifactIdentityBuilder::ProjectTypeKey(Owner);
		const FAngelscriptStableFunctionKey CoreFunction =
			FAngelscriptArtifactIdentityBuilder::ProjectFunctionKey(FunctionKey);
		CHECK(CoreType.Hash.ToHexString() == Owner.ToHexString());
		CHECK(CoreFunction.Hash.ToHexString() == FunctionKey.ToHexString());
	}

}
