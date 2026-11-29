#include "TestHarness.h"

#include "frontend/AST/as_attr.h"
#include "frontend/AST/as_type.h"
#include "frontend/AST/as_type_loc.h"


namespace TypedASTTypeAttrTests
{
	static AS_NAMESPACE_QUALIFIER asCSourceRange Range(asUINT Begin, asUINT End)
	{
		return {{11, AS_NAMESPACE_QUALIFIER asCSourceFileID(1), Begin}, {11, AS_NAMESPACE_QUALIFIER asCSourceFileID(1), End}};
	}

	static AS_NAMESPACE_QUALIFIER asSStableKey DeclKey(AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry& Registry, const TCHAR* Name, asUINT Arity = 0)
	{
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor;
		Descriptor.StableScope = TEXT("game");
		Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Class;
		Descriptor.Name = Name;
		Descriptor.GenericArity = Arity;
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		Registry.InternNominalType(Descriptor, Key);
		return Key;
	}

	static AS_NAMESPACE_QUALIFIER asSStableKey NominalUse(AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry& Registry, const AS_NAMESPACE_QUALIFIER asSStableKey& Decl, TArray<AS_NAMESPACE_QUALIFIER asSStableKey> Arguments = {})
	{
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Descriptor;
		Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Nominal;
		Descriptor.Declaration = Decl;
		Descriptor.Arguments = MoveTemp(Arguments);
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		Registry.InternTypeUse(Descriptor, Key);
		return Key;
	}

	static AS_NAMESPACE_QUALIFIER asSStableKey PrimitiveUse(AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry& Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType Primitive)
	{
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Descriptor;
		Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Primitive;
		Descriptor.Primitive = Primitive;
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		Registry.InternTypeUse(Descriptor, Key);
		return Key;
	}

	TEST_CASE("AngelscriptCore.AST.ASTTypeAndAttr.CanonicalTypeFormsHaveConcretePayload", "[AST][ASTTypeAndAttr]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		const auto IntKey = PrimitiveUse(Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		const auto VectorDecl = DeclKey(Registry, TEXT("Vector"), 1);
		const auto VectorUse = NominalUse(Registry, VectorDecl);
		const auto VectorOfInt = NominalUse(Registry, VectorDecl, {IntKey});
		AS_NAMESPACE_QUALIFIER asCBuiltinType IntType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32, IntKey);
		AS_NAMESPACE_QUALIFIER asCNominalType VectorType(VectorDecl, VectorUse);
		AS_NAMESPACE_QUALIFIER asCQualType IntUse;
		CHECK(AS_NAMESPACE_QUALIFIER asCQualType::TryCreate(&IntType, AS_NAMESPACE_QUALIFIER asETypeQualifiers::None, IntUse));
		AS_NAMESPACE_QUALIFIER asCGenericType ArrayType(&VectorType, {IntUse}, VectorOfInt);
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Signature;
		Signature.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Callable;
		Signature.ReturnType = IntKey;
		Signature.Parameters = {{IntKey, AS_NAMESPACE_QUALIFIER asEParameterPassingMode::Value}};
		AS_NAMESPACE_QUALIFIER asSStableKey SignatureKey;
		CHECK(Registry.InternTypeUse(Signature, SignatureKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asCFunctionType FunctionType(IntUse, {IntUse}, SignatureKey);

		CHECK(IntType.GetKind() == (AS_NAMESPACE_QUALIFIER asETypeKind::Builtin));
		CHECK(VectorType.GetDeclarationIdentity() == VectorDecl);
		CHECK_FALSE(VectorOfInt.IsZero());
		CHECK((VectorOfInt != VectorUse && SignatureKey != VectorOfInt));
		CHECK(ArrayType.GetArguments().Num() == 1);
		CHECK(FunctionType.GetParameterTypes().Num() == 1);
	}

	TEST_CASE("AngelscriptCore.AST.ASTTypeAndAttr.QualTypeAcceptsOnlyGeneralUseQualifiers", "[AST][ASTTypeAndAttr]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		AS_NAMESPACE_QUALIFIER asCBuiltinType IntType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32, PrimitiveUse(Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32));
		AS_NAMESPACE_QUALIFIER asCQualType Legal;
		CHECK(AS_NAMESPACE_QUALIFIER asCQualType::TryCreate(
			&IntType,
			AS_NAMESPACE_QUALIFIER asETypeQualifiers::Const | AS_NAMESPACE_QUALIFIER asETypeQualifiers::Reference,
			Legal));
		CHECK(Legal.IsConst());
		CHECK(Legal.IsReference());

		AS_NAMESPACE_QUALIFIER asCQualType Invalid;
		CHECK_FALSE(AS_NAMESPACE_QUALIFIER asCQualType::TryCreateRaw(&IntType, 0x80, Invalid));
		CHECK_FALSE(Invalid.IsValid());
	}

	TEST_CASE("AngelscriptCore.AST.ASTTypeAndAttr.AuthoredTypeLocationIsSeparateFromCanonicalType", "[AST][ASTTypeAndAttr]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		AS_NAMESPACE_QUALIFIER asCBuiltinType IntType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32, PrimitiveUse(Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32));
		AS_NAMESPACE_QUALIFIER asCQualType Use;
		AS_NAMESPACE_QUALIFIER asCQualType::TryCreate(&IntType, AS_NAMESPACE_QUALIFIER asETypeQualifiers::None, Use);
		AS_NAMESPACE_QUALIFIER asCTypeLoc AliasSpelling(Use, TEXT("Score"), Range(2, 7));
		AS_NAMESPACE_QUALIFIER asCTypeLoc CanonicalSpelling(Use, TEXT("int"), Range(12, 15));

		CHECK(AliasSpelling.GetQualType() == CanonicalSpelling.GetQualType());
		CHECK_FALSE(AliasSpelling.GetSpelling() == CanonicalSpelling.GetSpelling());
		CHECK_FALSE(AliasSpelling.GetSourceRange() == CanonicalSpelling.GetSourceRange());
	}

	TEST_CASE("AngelscriptCore.AST.ASTTypeAndAttr.OrderedGenericArgumentsRemainStructural", "[AST][ASTTypeAndAttr]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		const auto IntKey = PrimitiveUse(Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		const auto BoolKey = PrimitiveUse(Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Bool);
		AS_NAMESPACE_QUALIFIER asCBuiltinType IntType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32, IntKey);
		AS_NAMESPACE_QUALIFIER asCBuiltinType BoolType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Bool, BoolKey);
		AS_NAMESPACE_QUALIFIER asCQualType IntUse;
		AS_NAMESPACE_QUALIFIER asCQualType BoolUse;
		AS_NAMESPACE_QUALIFIER asCQualType::TryCreate(&IntType, AS_NAMESPACE_QUALIFIER asETypeQualifiers::None, IntUse);
		AS_NAMESPACE_QUALIFIER asCQualType::TryCreate(&BoolType, AS_NAMESPACE_QUALIFIER asETypeQualifiers::None, BoolUse);
		const auto PairDecl = DeclKey(Registry, TEXT("Pair"), 2);
		AS_NAMESPACE_QUALIFIER asCNominalType PairType(PairDecl, NominalUse(Registry, PairDecl));
		AS_NAMESPACE_QUALIFIER asCGenericType First(&PairType, {IntUse, BoolUse}, NominalUse(Registry, PairDecl, {IntKey, BoolKey}));
		AS_NAMESPACE_QUALIFIER asCGenericType Second(&PairType, {BoolUse, IntUse}, NominalUse(Registry, PairDecl, {BoolKey, IntKey}));
		CHECK(First.GetArguments()[0].GetType() == &IntType);
		CHECK(Second.GetArguments()[0].GetType() == &BoolType);
		CHECK_FALSE(First.GetStableIdentity().IsZero());
		CHECK(First.GetStableIdentity() != Second.GetStableIdentity());
	}

	TEST_CASE("AngelscriptCore.AST.ASTTypeAndAttr.TypedAttributesPreserveArgumentsRangeAndTargets", "[AST][ASTTypeAndAttr]")
	{
		AS_NAMESPACE_QUALIFIER asCStringAttr Category(TEXT("Category"), TEXT("Gameplay"), Range(1, 20), AS_NAMESPACE_QUALIFIER asEAttrTarget::Function);
		AS_NAMESPACE_QUALIFIER asCFunctionDecl Function(TEXT("Run"), Range(0, 30));
		AS_NAMESPACE_QUALIFIER asCVarDecl Variable(AS_NAMESPACE_QUALIFIER asEDeclKind::Var, TEXT("Count"), Range(40, 50));
		CHECK(Function.AddAttr(&Category));
		CHECK_FALSE(Variable.AddAttr(&Category));
		CHECK(Category.GetValue() == FString(TEXT("Gameplay")));
		CHECK(Function.GetAttrs().Num() == 1);
	}

	TEST_CASE("AngelscriptCore.AST.ASTTypeAndAttr.ErrorTypeIsExplicitAndNeverAStableIdentity", "[AST][ASTTypeAndAttr]")
	{
		AS_NAMESPACE_QUALIFIER asCErrorType Error;
		CHECK(Error.GetKind() == (AS_NAMESPACE_QUALIFIER asETypeKind::Error));
		CHECK_FALSE(Error.HasStableIdentity());
		CHECK(Error.IsInvalid());
	}

}
