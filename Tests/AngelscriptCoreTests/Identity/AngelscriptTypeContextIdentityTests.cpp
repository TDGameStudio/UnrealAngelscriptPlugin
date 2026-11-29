#include "TestHarness.h"

#include "frontend/AST/as_type_context.h"


namespace TypeContextIdentityTests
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
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Result;
		Result.StableScope = TEXT("type-context-tests");
		Result.NamespacePath = {TEXT("Gameplay"), TEXT("Types")};
		Result.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct;
		Result.Name = Name;
		return Result;
	}

	static AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor PrimitiveDescriptor(
		AS_NAMESPACE_QUALIFIER asEPrimitiveType Primitive)
	{
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Result;
		Result.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Primitive;
		Result.Primitive = Primitive;
		return Result;
	}

	TEST_CASE("AngelscriptCore.Identity.IdentityTypeContext.SharedContextsRetainOneRegistryAndImmutableOptions", "[Identity][IdentityTypeContext]")
	{
		AS_NAMESPACE_QUALIFIER asSTypeContextOptions Options;
		Options.FloatIsFloat64 = false;
		Options.ExpandDefaultArrayToTemplate = false;
		Options.PointerByteSize = 4;
		Options.TargetProfile = TEXT("wasm32-test");

		TWeakPtr<AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry, ESPMode::ThreadSafe> WeakRegistry;
		TSharedPtr<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> FirstContext;
		{
			TSharedRef<AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry, ESPMode::ThreadSafe> Registry =
				MakeShared<AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry, ESPMode::ThreadSafe>();
			WeakRegistry = Registry;
			FirstContext = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>(
				Options, Registry);
		}
		CHECK(WeakRegistry.IsValid());
		TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> SecondContext =
			MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>(
				Options, FirstContext->GetIdentityRegistryOwner());
		CHECK(&FirstContext->GetIdentityRegistry() == &SecondContext->GetIdentityRegistry());

		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor SharedDescriptor =
			NominalDescriptor(TEXT("SharedAcrossBuilders"));
		AS_NAMESPACE_QUALIFIER asSStableKey SharedKey;
		CHECK(FirstContext->GetIdentityRegistry().InternNominalType(SharedDescriptor, SharedKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		FirstContext.Reset();
		CHECK(WeakRegistry.IsValid());
		CHECK(SecondContext->GetIdentityRegistry().ValidateNominalType(
				SharedKey, SharedDescriptor) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK_FALSE(SecondContext->GetOptions().FloatIsFloat64);
		CHECK_FALSE(SecondContext->GetOptions().ExpandDefaultArrayToTemplate);
		CHECK(SecondContext->GetOptions().PointerByteSize == 4u);
		CHECK(SecondContext->GetOptions().TargetProfile == FString(TEXT("wasm32-test")));
	}

	TEST_CASE("AngelscriptCore.Identity.IdentityTypeContext.QualifiedTypeUsesAreCanonicalizedThroughTheirOwningRegistry", "[Identity][IdentityTypeContext]")
	{
		AS_NAMESPACE_QUALIFIER asCTypeContext Context;
		AS_NAMESPACE_QUALIFIER asSStableKey IntType;
		CHECK(Context.InternPrimitiveTypeUse(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32, IntType) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));

		AS_NAMESPACE_QUALIFIER asSStableKey SameType;
		CHECK(Context.InternQualifiedTypeUse(
				IntType, AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::None, SameType) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(SameType == IntType);

		AS_NAMESPACE_QUALIFIER asSStableKey ConstType;
		AS_NAMESPACE_QUALIFIER asSStableKey ConstReferenceType;
		AS_NAMESPACE_QUALIFIER asSStableKey Duplicate;
		CHECK(Context.InternQualifiedTypeUse(
				IntType, AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Const, ConstType) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Context.InternQualifiedTypeUse(
				ConstType, AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Reference, ConstReferenceType) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Context.InternQualifiedTypeUse(
				IntType,
				AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Const
					| AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Reference,
				Duplicate) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(ConstReferenceType == Duplicate);

		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Resolved;
		CHECK(Context.GetIdentityRegistry().ResolveTypeUse(ConstReferenceType, Resolved) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Resolved.Qualifiers == (AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Const
				| AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Reference));
		CHECK(Resolved.Kind == (AS_NAMESPACE_QUALIFIER asETypeUseKind::Primitive));
		CHECK(Resolved.Primitive == (AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32));

		AS_NAMESPACE_QUALIFIER asSStableKey Rejected;
		const asUINT CountBeforeFailures = Context.GetIdentityRegistry().GetIdentityCount();
		CHECK(Context.InternQualifiedTypeUse(
				IntType, AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Nullable, Rejected) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidDescriptor));
		CHECK(Context.InternQualifiedTypeUse(
				IntType, AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::ParameterOut, Rejected) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidRole));
		CHECK(Context.InternQualifiedTypeUse(
				MakeUnknownKey(0x41), AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Const, Rejected) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidRecord));
		CHECK(Rejected.IsZero());
		CHECK(Context.GetIdentityRegistry().GetIdentityCount() == CountBeforeFailures);
	}

	TEST_CASE("AngelscriptCore.Identity.IdentityTypeContext.TypedValidationAuthenticatesExactSemanticDescriptors", "[Identity][IdentityTypeContext]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		const AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor OwnerDescriptor =
			NominalDescriptor(TEXT("ValidationOwner"));
		AS_NAMESPACE_QUALIFIER asSStableKey Owner;
		CHECK(Registry.InternNominalType(OwnerDescriptor, Owner) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));

		const AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor IntDescriptor =
			PrimitiveDescriptor(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		const AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor FloatDescriptor =
			PrimitiveDescriptor(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float32);
		const AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor VoidDescriptor =
			PrimitiveDescriptor(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Void);
		AS_NAMESPACE_QUALIFIER asSStableKey IntType;
		AS_NAMESPACE_QUALIFIER asSStableKey FloatType;
		AS_NAMESPACE_QUALIFIER asSStableKey VoidType;
		CHECK(Registry.InternTypeUse(IntDescriptor, IntType) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Registry.InternTypeUse(FloatDescriptor, FloatType) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Registry.InternTypeUse(VoidDescriptor, VoidType) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));

		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Function;
		Function.StableScope = TEXT("type-context-tests");
		Function.Owner = Owner;
		Function.Kind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Method;
		Function.Name = TEXT("ValidateMe");
		Function.Parameters = {{IntType, AS_NAMESPACE_QUALIFIER asEParameterPassingMode::In}};
		Function.ReturnType = VoidType;
		AS_NAMESPACE_QUALIFIER asSStableKey FunctionKey;
		CHECK(Registry.InternFunction(Function, FunctionKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		const asUINT IdentityCount = Registry.GetIdentityCount();

		CHECK(Registry.ValidateNominalType(Owner, OwnerDescriptor) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Registry.ValidateTypeUse(IntType, IntDescriptor) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Registry.ValidateFunction(FunctionKey, Function) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));

		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor WrongNominal = OwnerDescriptor;
		WrongNominal.Name = TEXT("DifferentName");
		CHECK(Registry.ValidateNominalType(Owner, WrongNominal) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::DescriptorMismatch));
		CHECK(Registry.ValidateTypeUse(IntType, FloatDescriptor) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::DescriptorMismatch));
		CHECK(Registry.ValidateTypeUse(Owner, IntDescriptor) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidRole));
		CHECK(Registry.ValidateNominalType(MakeUnknownKey(0x42), OwnerDescriptor) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidRecord));

		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor WrongFunction = Function;
		WrongFunction.Name = TEXT("OtherName");
		CHECK(Registry.ValidateFunction(FunctionKey, WrongFunction) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::DescriptorMismatch));
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor ReturnOnlyConflict = Function;
		ReturnOnlyConflict.ReturnType = FloatType;
		CHECK(Registry.ValidateFunction(FunctionKey, ReturnOnlyConflict) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::ReturnTypeConflict));
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor DefinitionOnlyChange = Function;
		DefinitionOnlyChange.DefinitionModifiers =
			AS_NAMESPACE_QUALIFIER asEFunctionDefinitionModifiers::Static
			| AS_NAMESPACE_QUALIFIER asEFunctionDefinitionModifiers::Final;
		CHECK(Registry.ValidateFunction(FunctionKey, DefinitionOnlyChange) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::DescriptorMismatch));

		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor ResolvedNominal;
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor ResolvedTypeUse;
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor ResolvedFunction;
		CHECK(Registry.ResolveNominalType(Owner, ResolvedNominal) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(ResolvedNominal.Name == OwnerDescriptor.Name);
		CHECK(Registry.ResolveTypeUse(IntType, ResolvedTypeUse) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(ResolvedTypeUse.Primitive == IntDescriptor.Primitive);
		CHECK(Registry.ResolveFunction(FunctionKey, ResolvedFunction) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(ResolvedFunction.Name == Function.Name);
		CHECK(Function.ReturnType == ResolvedFunction.ReturnType);
		CHECK(Registry.GetIdentityCount() == IdentityCount);
	}

	TEST_CASE("AngelscriptCore.Identity.IdentityTypeContext.DeclarationCoordinatesUseConstrainedOwnerRoles", "[Identity][IdentityTypeContext]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		AS_NAMESPACE_QUALIFIER asSDeclarationIdentityDescriptor Module;
		Module.StableScope = TEXT("type-context-tests");
		Module.Kind = AS_NAMESPACE_QUALIFIER asEDeclarationIdentityKind::Module;
		Module.Name = TEXT("GameplayModule");
		AS_NAMESPACE_QUALIFIER asSStableKey ModuleKey;
		CHECK(Registry.InternDeclaration(Module, ModuleKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));

		AS_NAMESPACE_QUALIFIER asSDeclarationIdentityDescriptor Namespace;
		Namespace.StableScope = Module.StableScope;
		Namespace.Owner = ModuleKey;
		Namespace.Kind = AS_NAMESPACE_QUALIFIER asEDeclarationIdentityKind::Namespace;
		Namespace.Name = TEXT("Gameplay");
		AS_NAMESPACE_QUALIFIER asSStableKey NamespaceKey;
		CHECK(Registry.InternDeclaration(Namespace, NamespaceKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));

		AS_NAMESPACE_QUALIFIER asSDeclarationIdentityDescriptor Global;
		Global.StableScope = Module.StableScope;
		Global.Owner = NamespaceKey;
		Global.Kind = AS_NAMESPACE_QUALIFIER asEDeclarationIdentityKind::GlobalVariable;
		Global.Name = TEXT("Difficulty");
		AS_NAMESPACE_QUALIFIER asSStableKey GlobalKey;
		CHECK(Registry.InternDeclaration(Global, GlobalKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));

		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor OwnerDescriptor =
			NominalDescriptor(TEXT("Inventory"));
		AS_NAMESPACE_QUALIFIER asSStableKey Owner;
		CHECK(Registry.InternNominalType(OwnerDescriptor, Owner) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asSDeclarationIdentityDescriptor Property;
		Property.StableScope = Module.StableScope;
		Property.Owner = Owner;
		Property.Kind = AS_NAMESPACE_QUALIFIER asEDeclarationIdentityKind::Property;
		Property.Name = TEXT("Capacity");
		AS_NAMESPACE_QUALIFIER asSStableKey PropertyKey;
		CHECK(Registry.InternDeclaration(Property, PropertyKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asSDeclarationIdentityDescriptor Enumerator = Property;
		Enumerator.Kind = AS_NAMESPACE_QUALIFIER asEDeclarationIdentityKind::EnumConstant;
		Enumerator.Name = TEXT("Rare");
		AS_NAMESPACE_QUALIFIER asSStableKey EnumeratorKey;
		CHECK(Registry.InternDeclaration(Enumerator, EnumeratorKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));

		AS_NAMESPACE_QUALIFIER asSStableKey VoidType;
		CHECK(Registry.InternTypeUse(
				PrimitiveDescriptor(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Void), VoidType) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Function;
		Function.StableScope = Module.StableScope;
		Function.Kind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Global;
		Function.Name = TEXT("SetDifficulty");
		Function.ReturnType = VoidType;
		AS_NAMESPACE_QUALIFIER asSStableKey FunctionKey;
		CHECK(Registry.InternFunction(Function, FunctionKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asSDeclarationIdentityDescriptor Parameter;
		Parameter.StableScope = Module.StableScope;
		Parameter.Owner = FunctionKey;
		Parameter.Kind = AS_NAMESPACE_QUALIFIER asEDeclarationIdentityKind::Parameter;
		Parameter.Ordinal = 0;
		AS_NAMESPACE_QUALIFIER asSStableKey ParameterKey;
		CHECK(Registry.InternDeclaration(Parameter, ParameterKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asSDeclarationIdentityDescriptor SecondParameter = Parameter;
		SecondParameter.Ordinal = 1;
		AS_NAMESPACE_QUALIFIER asSStableKey SecondParameterKey;
		CHECK(Registry.InternDeclaration(SecondParameter, SecondParameterKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK_FALSE(ParameterKey == SecondParameterKey);

		AS_NAMESPACE_QUALIFIER asSDeclarationIdentityDescriptor Resolved;
		CHECK(Registry.ResolveDeclaration(PropertyKey, Resolved) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Resolved.Kind == (AS_NAMESPACE_QUALIFIER asEDeclarationIdentityKind::Property));
		CHECK(Resolved.Name == FString(TEXT("Capacity")));
		CHECK(Registry.ValidateDeclaration(PropertyKey, Property) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asSDeclarationIdentityDescriptor WrongProperty = Property;
		WrongProperty.Name = TEXT("OtherProperty");
		CHECK(Registry.ValidateDeclaration(PropertyKey, WrongProperty) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::DescriptorMismatch));

		AS_NAMESPACE_QUALIFIER asSStableKey Rejected;
		AS_NAMESPACE_QUALIFIER asSDeclarationIdentityDescriptor WrongOwner = Property;
		WrongOwner.Owner = ModuleKey;
		CHECK(Registry.InternDeclaration(WrongOwner, Rejected) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidOwner));
		WrongOwner = Parameter;
		WrongOwner.Owner = Owner;
		CHECK(Registry.InternDeclaration(WrongOwner, Rejected) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidOwner));
		WrongOwner = Namespace;
		WrongOwner.Owner = Owner;
		CHECK(Registry.InternDeclaration(WrongOwner, Rejected) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidOwner));
		AS_NAMESPACE_QUALIFIER asSDeclarationIdentityDescriptor NamedParameter = Parameter;
		NamedParameter.Name = TEXT("ExcludedParameterName");
		CHECK(Registry.InternDeclaration(NamedParameter, Rejected) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidDescriptor));
		AS_NAMESPACE_QUALIFIER asSDeclarationIdentityDescriptor OwnedModule = Module;
		OwnedModule.Owner = ModuleKey;
		CHECK(Registry.InternDeclaration(OwnedModule, Rejected) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidOwner));
		CHECK(Rejected.IsZero());

		AS_NAMESPACE_QUALIFIER asEStableIdentityRole Role = AS_NAMESPACE_QUALIFIER asEStableIdentityRole::Invalid;
		CHECK(Registry.ResolveIdentityRole(ModuleKey, Role) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Role == (AS_NAMESPACE_QUALIFIER asEStableIdentityRole::Declaration));
	}

}
