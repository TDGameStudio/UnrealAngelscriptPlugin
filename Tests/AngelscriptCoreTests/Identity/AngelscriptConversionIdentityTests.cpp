#include "TestHarness.h"

#include "frontend/Sema/as_type_identity.h"

#include "Hash/Blake3.h"


namespace ConversionIdentityTests
{
	static AS_NAMESPACE_QUALIFIER asSStableKey MakeInjectedKey(uint8 Marker)
	{
		uint8 Bytes[AS_NAMESPACE_QUALIFIER asSStableKey::ByteCount] = {};
		Bytes[0] = Marker;
		AS_NAMESPACE_QUALIFIER asSStableKey Result;
		check(AS_NAMESPACE_QUALIFIER asSStableKey::TryCreate(MakeArrayView(Bytes), Result));
		return Result;
	}

	class FFunctionCollisionDigestProvider final
		: public AS_NAMESPACE_QUALIFIER asIStableKeyDigestProvider
	{
	public:
		explicit FFunctionCollisionDigestProvider(AS_NAMESPACE_QUALIFIER asSStableKey InFunctionKey)
			: FunctionKey(InFunctionKey)
		{
		}

		AS_NAMESPACE_QUALIFIER asSStableKey ComputeDigest(
			TConstArrayView<uint8> CanonicalDescription) const override
		{
			check(CanonicalDescription.Num() > 7);
			if (CanonicalDescription[7]
				== static_cast<uint8>(AS_NAMESPACE_QUALIFIER asECanonicalIdentityDomain::Function))
			{
				return FunctionKey;
			}

			const FBlake3Hash Hash = FBlake3::HashBuffer(
				CanonicalDescription.GetData(),
				static_cast<uint64>(CanonicalDescription.Num()));
			AS_NAMESPACE_QUALIFIER asSStableKey Result;
			check(AS_NAMESPACE_QUALIFIER asSStableKey::TryCreate(
				MakeArrayView(Hash.GetBytes(), AS_NAMESPACE_QUALIFIER asSStableKey::ByteCount), Result));
			return Result;
		}

	private:
		AS_NAMESPACE_QUALIFIER asSStableKey FunctionKey;
	};

	static AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Nominal(const TCHAR* Name)
	{
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Result;
		Result.StableScope = TEXT("conversion-identity-tests");
		Result.NamespacePath = {TEXT("Gameplay"), TEXT("Conversions")};
		Result.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct;
		Result.Name = Name;
		return Result;
	}

	static AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Primitive(
		AS_NAMESPACE_QUALIFIER asEPrimitiveType PrimitiveType)
	{
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Result;
		Result.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Primitive;
		Result.Primitive = PrimitiveType;
		return Result;
	}

	static AS_NAMESPACE_QUALIFIER asSStableKey InternNominal(
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry& Registry,
		const TCHAR* Name)
	{
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		check(Registry.InternNominalType(Nominal(Name), Key)
			== AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
		return Key;
	}

	static AS_NAMESPACE_QUALIFIER asSStableKey InternPrimitive(
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry& Registry,
		AS_NAMESPACE_QUALIFIER asEPrimitiveType PrimitiveType)
	{
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		check(Registry.InternTypeUse(Primitive(PrimitiveType), Key)
			== AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
		return Key;
	}

	static AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Conversion(
		const AS_NAMESPACE_QUALIFIER asSStableKey& Owner,
		const AS_NAMESPACE_QUALIFIER asSStableKey& Destination,
		const TCHAR* Name = TEXT("opImplConv"))
	{
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Result;
		Result.StableScope = TEXT("conversion-identity-tests");
		Result.NamespacePath = {TEXT("Gameplay"), TEXT("Conversions")};
		Result.Owner = Owner;
		Result.Kind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Conversion;
		Result.Name = Name;
		Result.ReturnType = Destination;
		Result.ConversionDestination = Destination;
		return Result;
	}

	TEST_CASE("AngelscriptCore.Identity.ConversionIdentity.ConversionKindIsAppendOnlyAndAllMaintainedNamesAreAdmitted", "[Identity][ConversionIdentity]")
	{
		CHECK(static_cast<uint8>(AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Conversion) == static_cast<uint8>(
				static_cast<uint8>(AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::ClassDefault) + 1));

		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		const AS_NAMESPACE_QUALIFIER asSStableKey Owner = InternNominal(Registry, TEXT("Source"));
		const AS_NAMESPACE_QUALIFIER asSStableKey IntType = InternPrimitive(
			Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		TArray<AS_NAMESPACE_QUALIFIER asSStableKey> Keys;
		for (const TCHAR* Name : {
			TEXT("opConv"), TEXT("opImplConv"), TEXT("opCast"), TEXT("opImplCast")})
		{
			AS_NAMESPACE_QUALIFIER asSStableKey Key;
			CHECK(Registry.InternFunction(Conversion(Owner, IntType, Name), Key) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
			CHECK_FALSE(Key.IsZero());
			Keys.Add(Key);
		}
		CHECK_FALSE(Keys[0] == Keys[1]);
		CHECK_FALSE(Keys[1] == Keys[2]);
		CHECK_FALSE(Keys[2] == Keys[3]);
	}

	TEST_CASE("AngelscriptCore.Identity.ConversionIdentity.DestinationAndReceiverQualificationAreIdentitySignificant", "[Identity][ConversionIdentity]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		const AS_NAMESPACE_QUALIFIER asSStableKey Owner = InternNominal(Registry, TEXT("Source"));
		const AS_NAMESPACE_QUALIFIER asSStableKey IntType = InternPrimitive(
			Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		const AS_NAMESPACE_QUALIFIER asSStableKey FloatType = InternPrimitive(
			Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float32);

		AS_NAMESPACE_QUALIFIER asSStableKey IntKey;
		AS_NAMESPACE_QUALIFIER asSStableKey IntDuplicate;
		AS_NAMESPACE_QUALIFIER asSStableKey FloatKey;
		AS_NAMESPACE_QUALIFIER asSStableKey ConstIntKey;
		CHECK(Registry.InternFunction(Conversion(Owner, IntType), IntKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Registry.InternFunction(Conversion(Owner, IntType), IntDuplicate) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(IntKey == IntDuplicate);
		CHECK(Registry.InternFunction(Conversion(Owner, FloatType), FloatKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor ConstInt = Conversion(Owner, IntType);
		ConstInt.Modifiers = AS_NAMESPACE_QUALIFIER asEFunctionIdentityModifiers::ConstMethod;
		CHECK(Registry.InternFunction(ConstInt, ConstIntKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK_FALSE(IntKey == FloatKey);
		CHECK_FALSE(IntKey == ConstIntKey);
		CHECK(Registry.GetIdentityCount() == 6u);

		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Resolved;
		CHECK(Registry.ResolveFunction(FloatKey, Resolved) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Resolved.Kind == (AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Conversion));
		CHECK(Resolved.Owner == Owner);
		CHECK(Resolved.ReturnType == FloatType);
		CHECK(Resolved.ConversionDestination == FloatType);
		CHECK(Resolved.Parameters.IsEmpty());
	}

	TEST_CASE("AngelscriptCore.Identity.ConversionIdentity.OrdinaryReturnOnlyConflictContractRemainsUnchanged", "[Identity][ConversionIdentity]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		const AS_NAMESPACE_QUALIFIER asSStableKey Owner = InternNominal(Registry, TEXT("Source"));
		const AS_NAMESPACE_QUALIFIER asSStableKey IntType = InternPrimitive(
			Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		const AS_NAMESPACE_QUALIFIER asSStableKey FloatType = InternPrimitive(
			Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float32);

		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Ordinary;
		Ordinary.StableScope = TEXT("conversion-identity-tests");
		Ordinary.Owner = Owner;
		Ordinary.Kind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Method;
		Ordinary.Name = TEXT("Value");
		Ordinary.ReturnType = IntType;
		AS_NAMESPACE_QUALIFIER asSStableKey OrdinaryKey;
		CHECK(Registry.InternFunction(Ordinary, OrdinaryKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		Ordinary.ReturnType = FloatType;
		AS_NAMESPACE_QUALIFIER asSStableKey Rejected;
		CHECK(Registry.InternFunction(Ordinary, Rejected) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::ReturnTypeConflict));
		CHECK(Rejected.IsZero());

		Ordinary.ReturnType = IntType;
		Ordinary.ConversionDestination = IntType;
		CHECK(Registry.InternFunction(Ordinary, Rejected) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidDescriptor));
		CHECK(Rejected.IsZero());
	}

	TEST_CASE("AngelscriptCore.Identity.ConversionIdentity.ConversionShapeRejectsSyntheticOrVoidSignaturesWithoutPublishing", "[Identity][ConversionIdentity]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		const AS_NAMESPACE_QUALIFIER asSStableKey Owner = InternNominal(Registry, TEXT("Source"));
		const AS_NAMESPACE_QUALIFIER asSStableKey IntType = InternPrimitive(
			Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		const AS_NAMESPACE_QUALIFIER asSStableKey VoidType = InternPrimitive(
			Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Void);
		const asUINT InitialCount = Registry.GetIdentityCount();

		TArray<AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor> Invalid;
		Invalid.Add(Conversion(Owner, IntType, TEXT("ConvertToInt")));
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Parameter = Conversion(Owner, IntType);
		Parameter.Parameters = {{IntType}};
		Invalid.Add(Parameter);
		Invalid.Add(Conversion(Owner, VoidType));
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Mismatch = Conversion(Owner, IntType);
		Mismatch.ConversionDestination = VoidType;
		Invalid.Add(Mismatch);

		for (const AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor& Descriptor : Invalid)
		{
			AS_NAMESPACE_QUALIFIER asSStableKey Rejected;
			CHECK(Registry.InternFunction(Descriptor, Rejected) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidDescriptor));
			CHECK(Rejected.IsZero());
		}
		CHECK(Registry.GetIdentityCount() == InitialCount);
	}

	TEST_CASE("AngelscriptCore.Identity.ConversionIdentity.ConversionEdgesAuthenticateOwnerRoleAndDestinationRole", "[Identity][ConversionIdentity]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		const AS_NAMESPACE_QUALIFIER asSStableKey Owner = InternNominal(Registry, TEXT("Source"));
		const AS_NAMESPACE_QUALIFIER asSStableKey IntType = InternPrimitive(
			Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		const asUINT InitialCount = Registry.GetIdentityCount();

		AS_NAMESPACE_QUALIFIER asSStableKey Rejected;
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor MissingOwner = Conversion({}, IntType);
		CHECK(Registry.InternFunction(MissingOwner, Rejected) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidOwner));
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor WrongOwner = Conversion(IntType, IntType);
		CHECK(Registry.InternFunction(WrongOwner, Rejected) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidOwner));
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor WrongDestination = Conversion(Owner, Owner);
		CHECK(Registry.InternFunction(WrongDestination, Rejected) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidRole));
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor UnknownDestination =
			Conversion(Owner, MakeInjectedKey(0x51));
		CHECK(Registry.InternFunction(UnknownDestination, Rejected) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidRecord));
		CHECK(Rejected.IsZero());
		CHECK(Registry.GetIdentityCount() == InitialCount);
	}

	TEST_CASE("AngelscriptCore.Identity.ConversionIdentity.ValidationAuthenticatesKindOwnerDestinationAndDefinitionFacts", "[Identity][ConversionIdentity]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		const AS_NAMESPACE_QUALIFIER asSStableKey Owner = InternNominal(Registry, TEXT("Source"));
		const AS_NAMESPACE_QUALIFIER asSStableKey OtherOwner = InternNominal(Registry, TEXT("Other"));
		const AS_NAMESPACE_QUALIFIER asSStableKey IntType = InternPrimitive(
			Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		const AS_NAMESPACE_QUALIFIER asSStableKey FloatType = InternPrimitive(
			Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float32);
		const AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Baseline = Conversion(Owner, IntType);
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		CHECK(Registry.InternFunction(Baseline, Key) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));

		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor WrongKind = Baseline;
		WrongKind.Kind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Method;
		WrongKind.ConversionDestination = {};
		CHECK(Registry.ValidateFunction(Key, WrongKind) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::DescriptorMismatch));
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor WrongOwner = Baseline;
		WrongOwner.Owner = OtherOwner;
		CHECK(Registry.ValidateFunction(Key, WrongOwner) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::DescriptorMismatch));
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor WrongDestination = Conversion(Owner, FloatType);
		CHECK(Registry.ValidateFunction(Key, WrongDestination) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::DescriptorMismatch));
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor MismatchedEdge = Baseline;
		MismatchedEdge.ConversionDestination = FloatType;
		CHECK(Registry.ValidateFunction(Key, MismatchedEdge) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidDescriptor));
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor WrongDefinitionFacts = Baseline;
		WrongDefinitionFacts.DefinitionModifiers =
			AS_NAMESPACE_QUALIFIER asEFunctionDefinitionModifiers::Explicit;
		CHECK(Registry.ValidateFunction(Key, WrongDefinitionFacts) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::DescriptorMismatch));
		CHECK(Registry.ValidateFunction(Key, Baseline) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
	}

	TEST_CASE("AngelscriptCore.Identity.ConversionIdentity.DestinationDistinctConversionsRejectInjectedDigestCollision", "[Identity][ConversionIdentity]")
	{
		const AS_NAMESPACE_QUALIFIER asSStableKey Injected = MakeInjectedKey(0xc6);
		const FFunctionCollisionDigestProvider DigestProvider(Injected);
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry(DigestProvider);
		const AS_NAMESPACE_QUALIFIER asSStableKey Owner = InternNominal(Registry, TEXT("Source"));
		const AS_NAMESPACE_QUALIFIER asSStableKey IntType = InternPrimitive(
			Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		const AS_NAMESPACE_QUALIFIER asSStableKey FloatType = InternPrimitive(
			Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float32);

		AS_NAMESPACE_QUALIFIER asSStableKey First;
		AS_NAMESPACE_QUALIFIER asSStableKey Rejected;
		CHECK(Registry.InternFunction(Conversion(Owner, IntType), First) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(First == Injected);
		CHECK(Registry.InternFunction(Conversion(Owner, FloatType), Rejected) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Collision));
		CHECK(Rejected.IsZero());
		CHECK(Registry.GetIdentityCount() == 4u);
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Resolved;
		CHECK(Registry.ResolveFunction(First, Resolved) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Resolved.ConversionDestination == IntType);
	}

}
