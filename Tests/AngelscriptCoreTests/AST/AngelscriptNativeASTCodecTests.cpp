#include "TestHarness.h"
#include "NativeEngineTestSupport.h"

#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_context.h"
#include "frontend/AST/as_ast_projection.h"
#include "frontend/AST/as_ast_verifier.h"
#include "frontend/AST/as_ast_visitor.h"


namespace TypedASTCodecTests
{
	using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;

	struct FRootWireOffsets
	{
		int32 FirstCrossKind = INDEX_NONE;
		int32 FirstCrossLocalIndex = INDEX_NONE;
		int32 PayloadTag = INDEX_NONE;
	};

	static bool ReadWireU32(TConstArrayView<uint8> Bytes, int32& Position, uint32& Out)
	{
		if (Position < 0 || Position + 4 > Bytes.Num()) return false;
		Out = static_cast<uint32>(Bytes[Position])
			| (static_cast<uint32>(Bytes[Position + 1]) << 8)
			| (static_cast<uint32>(Bytes[Position + 2]) << 16)
			| (static_cast<uint32>(Bytes[Position + 3]) << 24);
		Position += 4;
		return true;
	}

	static bool SkipWireString(TConstArrayView<uint8> Bytes, int32& Position)
	{
		uint32 Length = 0;
		if (!ReadWireU32(Bytes, Position, Length)
			|| Length > static_cast<uint32>(Bytes.Num() - Position)) return false;
		Position += static_cast<int32>(Length);
		return true;
	}

	static bool SkipWireAnchor(TConstArrayView<uint8> Bytes, int32& Position)
	{
		if (!SkipWireString(Bytes, Position) || Position + 16 > Bytes.Num()) return false;
		Position += 16;
		return true;
	}

	static bool LocateRootWireOffsets(
		TConstArrayView<uint8> Bytes,
		FRootWireOffsets& Out)
	{
		Out = {};
		int32 Position = 10;
		if (Position + 3 > Bytes.Num()) return false;
		Position += 3;
		if (!SkipWireAnchor(Bytes, Position)) return false;
		uint32 Count = 0;
		if (!ReadWireU32(Bytes, Position, Count)
			|| Count > static_cast<uint32>((Bytes.Num() - Position) / 4)) return false;
		Position += static_cast<int32>(Count * 4);
		if (!ReadWireU32(Bytes, Position, Count)) return false;
		if (Count > 0)
		{
			Out.FirstCrossKind = Position;
			Out.FirstCrossLocalIndex = Position + 1;
		}
		if (Count > static_cast<uint32>((Bytes.Num() - Position) / 37)) return false;
		Position += static_cast<int32>(Count * 37);
		if (!ReadWireU32(Bytes, Position, Count)
			|| Count > static_cast<uint32>((Bytes.Num() - Position) / 38)) return false;
		Position += static_cast<int32>(Count * 38);
		if (Position >= Bytes.Num()) return false;
		const bool bDeclaration = Bytes[Position++] != 0;
		if (bDeclaration)
		{
			if (Position + 2 > Bytes.Num()) return false;
			++Position;
			const bool bAuthoredAccess = Bytes[Position++] != 0;
			if (bAuthoredAccess)
			{
				if (!SkipWireString(Bytes, Position)) return false;
				for (int32 Anchor = 0; Anchor < 3; ++Anchor)
					if (!SkipWireAnchor(Bytes, Position)) return false;
			}
		}
		if (Position >= Bytes.Num()) return false;
		const bool bExpression = Bytes[Position++] != 0;
		if (bExpression)
		{
			if (Position + static_cast<int32>(AS_NAMESPACE_QUALIFIER asSStableKey::ByteCount) + 2
				> Bytes.Num()) return false;
			Position += static_cast<int32>(AS_NAMESPACE_QUALIFIER asSStableKey::ByteCount) + 2;
		}
		if (Position >= Bytes.Num()) return false;
		Out.PayloadTag = Position;
		return true;
	}

	static void WriteWireU32(TArray<uint8>& Bytes, int32 Position, uint32 Value)
	{
		check(Position >= 0 && Position + 4 <= Bytes.Num());
		for (int32 Byte = 0; Byte < 4; ++Byte)
			Bytes[Position + Byte] = static_cast<uint8>(Value >> (Byte * 8));
	}

	static AS_NAMESPACE_QUALIFIER asCSourceManager Snapshot()
	{
		const uint8 Bytes[] = {'r','e','t','u','r','n',' ','1',';'};
		return AngelscriptNativeEngineTest::MakeSourceManagerFromBytes(TEXT("Codec.as"), MakeArrayView(Bytes));
	}

	static AS_NAMESPACE_QUALIFIER asCSourceRange Range(const AS_NAMESPACE_QUALIFIER asCSourceManager& Source, asUINT Begin, asUINT End)
	{
		return Source.MakeRange(AS_NAMESPACE_QUALIFIER asCSourceFileID(1), Begin, End);
	}

	static bool MakeProjection(AS_NAMESPACE_QUALIFIER asCASTProjection& Out)
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Compound = Context.Create<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Range(Source, 0, 9));
		auto* Literal = Context.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(1, Range(Source, 7, 8));
		if (!Literal->SetExpressionSemantics(
			Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32),
			AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue)) return false;
		Compound->AddStatement(Literal);
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verify;
		if (!Context.VerifyAndSeal(Compound, Verify)) return false;
		FString Error;
		return AS_NAMESPACE_QUALIFIER asCASTProjection::Build(Context, Compound, Out, Error);
	}

	static AS_NAMESPACE_QUALIFIER asCSourceManager ControlSnapshot()
	{
		const uint8 Bytes[] =
		{
			's','w','i','t','c','h','(','x',')','{','c','a','s','e',' ','1',':',
			'f','a','l','l','t','h','r','o','u','g','h',';','d','e','f','a','u','l','t',
			':','b','r','e','a','k',';','}'
		};
		return AngelscriptNativeEngineTest::MakeSourceManagerFromBytes(TEXT("CodecControl.as"), MakeArrayView(Bytes));
	}

	static AS_NAMESPACE_QUALIFIER asCIntegerLiteral* TypedInteger(
		AS_NAMESPACE_QUALIFIER asCASTContext& Context,
		const AS_NAMESPACE_QUALIFIER asCSourceManager& Source,
		int64 Value,
		asUINT Begin,
		asUINT End)
	{
		auto* Literal = Context.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(
			Value, Range(Source, Begin, End));
		if (!Literal->SetExpressionSemantics(
			Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32),
			AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue)) return nullptr;
		return Literal;
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.ProjectionAndCodecRoundTripDeterministically", "[AST][ASTCodec]")
	{
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		CHECK(MakeProjection(Projection));
		TArray<uint8> First;
		TArray<uint8> Second;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, First)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Second)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK(First == Second);
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(First, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK(Projection.Equals(Decoded));
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.ProjectionPreservesSourceAnchorsAndOwningOrder", "[AST][ASTCodec]")
	{
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		CHECK(MakeProjection(Projection));
		CHECK(Projection.GetRecords().Num() == 2);
		CHECK(Projection.GetRecords()[0].Source.LogicalSourceKey == FString(TEXT("Codec.as")));
		CHECK(Projection.GetRecords()[0].Children.Num() == 1);
		CHECK(Projection.GetRecords()[0].Children[0] == static_cast<uint32>(1));
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.TypeProjectionCarriesTypedPayloadAndFixedIdentity", "[AST][ASTCodec]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Type = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verify;
		CHECK(Context.VerifyAndSeal(Type, Verify));
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		FString Error;
		CHECK(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(Context, Type, Projection, Error));
		CHECK(Projection.GetRecords()[0].StableIdentity == Type->GetStableIdentity());
		CHECK_FALSE(Projection.GetRecords()[0].StableIdentity.IsZero());
		const auto* Payload = Projection.GetRecords()[0].TryGetPayload<AS_NAMESPACE_QUALIFIER asSASTBuiltinTypePayload>();
		REQUIRE(Payload != nullptr);
		CHECK(Payload->Primitive == (AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32));
		TArray<uint8> Bytes;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK(Bytes.Num() > static_cast<int32>(AS_NAMESPACE_QUALIFIER asSStableKey::ByteCount));
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.TypedBuiltinPayloadMustAuthenticateAgainstItsRetainedIdentity", "[AST][ASTCodec]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Type = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verify;
		CHECK(Context.VerifyAndSeal(Type, Verify));
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		FString Error;
		CHECK(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(Context, Type, Projection, Error));
		TArray<uint8> Bytes;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));

		// A one-record v6 type projection has declaration/expression presence
		// bytes before its payload tag at byte 47 and primitive at byte 48.
		// Retain the valid Int32 key in the final 32
		// bytes while changing only the structurally-valid typed payload.
		CHECK(Bytes.Num() >= 81);
		Bytes[48] = static_cast<uint8>(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Bool);
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK_FALSE(Decoded.ValidateIdentities(
			Context.GetTypeContext()->GetIdentityRegistry(), Error));
		CHECK_FALSE(Error.IsEmpty());
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.ExpressionPayloadSemanticTypeAndOperatorRangeRoundTrip", "[AST][ASTCodec]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Type = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		auto* Left = Context.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(41, Range(Source, 0, 1));
		auto* Right = Context.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(1, Range(Source, 2, 3));
		auto* Add = Context.Create<AS_NAMESPACE_QUALIFIER asCBinaryOperator>(
			AS_NAMESPACE_QUALIFIER asEBinaryOperator::Add, Left, Right,
			Range(Source, 1, 2), Range(Source, 0, 3));
		auto* Root = Context.Create<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Range(Source, 0, 9));
		CHECK(Left->SetExpressionSemantics(Type, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		CHECK(Right->SetExpressionSemantics(Type, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		CHECK(Add->SetExpressionSemantics(Type, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		CHECK(Left->SetReadOnly(true));
		CHECK(Root->AddStatement(Add));
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verify;
		CHECK(Context.VerifyAndSeal(Root, Verify));

		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		FString Error;
		CHECK(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(Context, Root, Projection, Error));
		CHECK(Projection.GetRecords().Num() == 4);
		const auto& AddRecord = Projection.GetRecords()[1];
		const auto* AddPayload = AddRecord.TryGetPayload<AS_NAMESPACE_QUALIFIER asSASTBinaryOperatorPayload>();
		REQUIRE(AddPayload != nullptr);
		CHECK(AddPayload->Operator == (AS_NAMESPACE_QUALIFIER asEBinaryOperator::Add));
		CHECK(AddPayload->OperatorSource.BeginByteOffset == static_cast<asUINT>(1));
		CHECK(AddRecord.Expression.bPresent);
		CHECK(AddRecord.Expression.TypeIdentity == Type->GetStableIdentity());
		CHECK(AddRecord.Expression.ValueCategory == (AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		const auto* LeftPayload = Projection.GetRecords()[2].TryGetPayload<AS_NAMESPACE_QUALIFIER asSASTIntegerLiteralPayload>();
		REQUIRE(LeftPayload != nullptr);
		CHECK(LeftPayload->Value == static_cast<int64>(41));
		CHECK(Projection.GetRecords()[2].Expression.bReadOnly);
		AS_NAMESPACE_QUALIFIER asSStableKey ReadOnlyTypeIdentity;
		CHECK(Context.GetTypeContext()->GetIdentityRegistry().InternQualifiedTypeUse(
				Type->GetStableIdentity(), AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Const,
				ReadOnlyTypeIdentity) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Projection.GetRecords()[2].Expression.TypeIdentity == ReadOnlyTypeIdentity);

		TArray<uint8> Bytes;
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK(Projection.Equals(Decoded));
		CHECK(Projection.DumpText().Contains(TEXT("BinaryOperator")));
		CHECK(Projection.DumpText().Contains(TEXT("value=41")));
		const FString Json = Projection.DumpJson();
		CHECK(Json.Contains(TEXT("\"format\":\"typed-ast-v7\"")));
		CHECK(Json.Contains(TEXT("\"expression\":{")));
		CHECK(Json.Contains(TEXT("\"semanticReferences\":")));
		CHECK(Json.Contains(TEXT("\"crossReferences\":")));
		CHECK(Json.Contains(TEXT("\"type\":\"integer-literal\",\"bits\":\"0000000000000029\"")));
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.AuthoredTypeSyntaxAndNestedAttributePayloadRoundTrip", "[AST][ASTCodec]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Variable = Context.Create<AS_NAMESPACE_QUALIFIER asCVarDecl>(
			AS_NAMESPACE_QUALIFIER asEDeclKind::Var, TEXT("Score"), Range(Source, 0, 9));
		AS_NAMESPACE_QUALIFIER asSTypeSyntax Syntax;
		Syntax.NameParts = {TEXT("Score")};
		Syntax.ComponentRanges = {Range(Source, 0, 5)};
		Syntax.Range = Range(Source, 0, 9);
		AS_NAMESPACE_QUALIFIER asSTypeSyntax GenericArgument;
		GenericArgument.NameParts = {TEXT("int")};
		GenericArgument.ComponentRanges = {Range(Source, 6, 9)};
		GenericArgument.Range = Range(Source, 6, 9);
		Syntax.GenericArguments.Add(MoveTemp(GenericArgument));
		Syntax.ArrayDimensions.Add(Range(Source, 7, 9));
		CHECK(Variable->SetTypeSyntax(MoveTemp(Syntax)));
		CHECK(Variable->SetResolvedType(
			Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32)));

		AS_NAMESPACE_QUALIFIER asSAnnotationArgument Nested;
		Nested.Name = TEXT("Count");
		Nested.Kind = AS_NAMESPACE_QUALIFIER asEAnnotationValueKind::Scalar;
		Nested.Value = TEXT("2");
		Nested.Range = Range(Source, 4, 8);
		Nested.ValueRange = Range(Source, 7, 8);
		AS_NAMESPACE_QUALIFIER asSAnnotationArgument Group;
		Group.Name = TEXT("Meta");
		Group.Kind = AS_NAMESPACE_QUALIFIER asEAnnotationValueKind::Group;
		Group.Range = Range(Source, 0, 9);
		Group.ValueRange = Range(Source, 4, 9);
		Group.Arguments.Add(MoveTemp(Nested));
		auto* Attribute = Context.Create<AS_NAMESPACE_QUALIFIER asCAnnotationAttr>(
			AS_NAMESPACE_QUALIFIER asEAnnotationKind::UProperty,
			TArray<AS_NAMESPACE_QUALIFIER asSAnnotationArgument>{MoveTemp(Group)},
			Range(Source, 0, 9), AS_NAMESPACE_QUALIFIER asEAttrTarget::Variable);
		CHECK(Variable->AddAttr(Attribute));
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verify;
		CHECK(Context.VerifyAndSeal(Variable, Verify));

		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		FString Error;
		CHECK(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(Context, Variable, Projection, Error));
		CHECK(Projection.GetRecords().Num() == 2);
		const auto* VarPayload = Projection.GetRecords()[0].TryGetPayload<AS_NAMESPACE_QUALIFIER asSASTVarDeclPayload>();
		REQUIRE(VarPayload != nullptr);
		CHECK(VarPayload->Name == FString(TEXT("Score")));
		CHECK(VarPayload->TypeSyntax.bPresent);
		CHECK(VarPayload->TypeSyntax.Spelling == FString(TEXT("Score<int>[]")));
		CHECK(VarPayload->TypeSyntax.ComponentRanges.Num() == 1);
		CHECK(VarPayload->TypeSyntax.GenericArguments.Num() == 1);
		CHECK(VarPayload->TypeSyntax.GenericArguments[0].Spelling == FString(TEXT("int")));
		CHECK(VarPayload->TypeSyntax.ArrayDimensions.Num() == 1);
		CHECK(Projection.GetRecords()[0].Declaration.bPresent);
		CHECK(Projection.GetRecords()[0].Declaration.Access == (AS_NAMESPACE_QUALIFIER asEAccessSpecifier::Public));
		CHECK_FALSE(Projection.GetRecords()[1].Declaration.bPresent);
		const auto* AttrPayload = Projection.GetRecords()[1].TryGetPayload<AS_NAMESPACE_QUALIFIER asSASTAnnotationAttrPayload>();
		REQUIRE(AttrPayload != nullptr);
		CHECK(AttrPayload->AnnotationKind == (AS_NAMESPACE_QUALIFIER asEAnnotationKind::UProperty));
		CHECK(AttrPayload->Arguments.Num() == 2);
		CHECK(AttrPayload->Arguments[0].ParentIndex == MAX_uint32);
		CHECK(AttrPayload->Arguments[1].ParentIndex == static_cast<uint32>(0));

		TArray<uint8> Bytes;
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK(Projection.Equals(Decoded));
		CHECK(Decoded.GetRecords()[0].Declaration.bPresent);
		CHECK(Decoded.GetRecords()[0].Declaration.Access == (AS_NAMESPACE_QUALIFIER asEAccessSpecifier::Public));

		AS_NAMESPACE_QUALIFIER asSASTCodecBudgets ShallowBudget;
		ShallowBudget.MaxTypeSyntaxDepth = 1;
		Decoded = Projection;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded, ShallowBudget)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::BudgetExceeded));
		CHECK(Decoded.GetRecords().Num() == 0);

		int32 SpellingOffset = INDEX_NONE;
		for (int32 Index = 0; Index + 5 < Bytes.Num(); ++Index)
		{
			if (Bytes[Index] == 'S' && Bytes[Index + 1] == 'c'
				&& Bytes[Index + 2] == 'o' && Bytes[Index + 3] == 'r'
				&& Bytes[Index + 4] == 'e' && Bytes[Index + 5] == '<')
			{
				SpellingOffset = Index;
				break;
			}
		}
		CHECK(SpellingOffset != INDEX_NONE);
		if (SpellingOffset == INDEX_NONE) return;
		Bytes[SpellingOffset] = 'X';
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::InvalidPayload));
		CHECK(Decoded.GetRecords().Num() == 0);
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.StringLiteralAndCallSourceMappingRoundTrip", "[AST][ASTCodec]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Type = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		AS_NAMESPACE_QUALIFIER asCQualType QualifiedType;
		CHECK(AS_NAMESPACE_QUALIFIER asCQualType::TryCreate(
			Type, AS_NAMESPACE_QUALIFIER asETypeQualifiers::None, QualifiedType));
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor StringDeclarationDescriptor;
		StringDeclarationDescriptor.StableScope = TEXT("codec");
		StringDeclarationDescriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct;
		StringDeclarationDescriptor.Name = TEXT("FString");
		AS_NAMESPACE_QUALIFIER asSStableKey StringDeclarationIdentity;
		CHECK(Context.GetTypeContext()->GetIdentityRegistry().InternNominalType(
				StringDeclarationDescriptor, StringDeclarationIdentity) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor StringUseDescriptor;
		StringUseDescriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Nominal;
		StringUseDescriptor.Declaration = StringDeclarationIdentity;
		AS_NAMESPACE_QUALIFIER asSStableKey StringUseIdentity;
		CHECK(Context.GetTypeContext()->GetIdentityRegistry().InternTypeUse(
				StringUseDescriptor, StringUseIdentity) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		auto* StringType = Context.Create<AS_NAMESPACE_QUALIFIER asCNominalType>(
			StringDeclarationIdentity, StringUseIdentity);
		AS_NAMESPACE_QUALIFIER asCQualType QualifiedStringType;
		CHECK(AS_NAMESPACE_QUALIFIER asCQualType::TryCreate(
			StringType, AS_NAMESPACE_QUALIFIER asETypeQualifiers::None, QualifiedStringType));
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor SignatureDescriptor;
		SignatureDescriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Callable;
		SignatureDescriptor.ReturnType = Type->GetStableIdentity();
		SignatureDescriptor.Parameters.Add({
			StringUseIdentity, AS_NAMESPACE_QUALIFIER asEParameterPassingMode::Value});
		AS_NAMESPACE_QUALIFIER asSStableKey SignatureIdentity;
		CHECK(Context.GetTypeContext()->GetIdentityRegistry().InternTypeUse(
				SignatureDescriptor, SignatureIdentity) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		auto* Signature = Context.Create<AS_NAMESPACE_QUALIFIER asCFunctionType>(
			QualifiedType, TArray<AS_NAMESPACE_QUALIFIER asCQualType>{QualifiedStringType}, SignatureIdentity);

		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor FunctionDescriptor;
		FunctionDescriptor.StableScope = TEXT("codec");
		FunctionDescriptor.Kind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Global;
		FunctionDescriptor.Name = TEXT("Invoke");
		FunctionDescriptor.Parameters = SignatureDescriptor.Parameters;
		FunctionDescriptor.ReturnType = Type->GetStableIdentity();
		AS_NAMESPACE_QUALIFIER asSStableKey FunctionIdentity;
		CHECK(Context.GetTypeContext()->GetIdentityRegistry().InternFunction(
				FunctionDescriptor, FunctionIdentity) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		auto* Function = Context.Create<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(
			TEXT("Invoke"), Range(Source, 0, 1));
		CHECK(Function->SetStableIdentity(FunctionIdentity));
		CHECK(Function->SetResolvedSignature(Signature));
		CHECK(Function->SetResolvedReturnType(Type));
		auto* Callee = Context.Create<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(Function, Range(Source, 0, 1));
		auto* String = Context.Create<AS_NAMESPACE_QUALIFIER asCStringLiteral>(TEXT("hello"), Range(Source, 2, 7));
		auto* Call = Context.Create<AS_NAMESPACE_QUALIFIER asCCallExpr>(Callee, Range(Source, 0, 9));
		CHECK(Call->AddArgument(String));
		CHECK(Call->SetArgumentSourceOrdinals(TArray<int32>{0}));
		CHECK(Callee->SetExpressionSemantics(Signature, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		CHECK(String->SetExpressionSemantics(StringType, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		CHECK(Call->SetExpressionSemantics(Type, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verify;
		CHECK(Context.VerifyAndSeal(Call, Verify));

		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		FString Error;
		CHECK(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(Context, Call, Projection, Error));
		const auto* CallPayload = Projection.GetRecords()[0].TryGetPayload<AS_NAMESPACE_QUALIFIER asSASTCallExprPayload>();
		REQUIRE(CallPayload != nullptr);
		CHECK(CallPayload->ArgumentSourceOrdinals.Num() == 1);
		CHECK(CallPayload->ArgumentSourceOrdinals[0] == 0);
		const auto* StringPayload = Projection.GetRecords()[2].TryGetPayload<AS_NAMESPACE_QUALIFIER asSASTStringLiteralPayload>();
		REQUIRE(StringPayload != nullptr);
		CHECK(StringPayload->Value == FString(TEXT("hello")));

		TArray<uint8> Bytes;
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK(Projection.Equals(Decoded));
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.SwitchRoundTripPreservesClauseOrderAndTypedTransferTargets", "[AST][ASTCodec]")
	{
		auto Source = ControlSnapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Selector = TypedInteger(Context, Source, 0, 7, 8);
		auto* Switch = Context.Create<AS_NAMESPACE_QUALIFIER asCSwitchStmt>(
			Selector, Range(Source, 0, 9), Range(Source, 0, 44));
		auto* Label = TypedInteger(Context, Source, 1, 15, 16);
		auto* Case = Context.Create<AS_NAMESPACE_QUALIFIER asCCaseStmt>(
			Switch, Label, Range(Source, 10, 14), Range(Source, 16, 17),
			Range(Source, 10, 29));
		CHECK(Case->SetResolvedValueBits(1));
		auto* Default = Context.Create<AS_NAMESPACE_QUALIFIER asCDefaultStmt>(
			Switch, Range(Source, 29, 36), Range(Source, 36, 37),
			Range(Source, 29, 43));
		auto* Fallthrough = Context.Create<AS_NAMESPACE_QUALIFIER asCFallthroughStmt>(
			Default, Range(Source, 17, 29));
		CHECK(Case->AddStatement(Fallthrough));
		CHECK(Default->AddStatement(Context.Create<AS_NAMESPACE_QUALIFIER asCBreakStmt>(
			Switch, Range(Source, 37, 43))));
		CHECK(Switch->AddClause(Case));
		CHECK(Switch->AddClause(Default));
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verify;
		CHECK(Context.VerifyAndSeal(Switch, Verify));

		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		FString Error;
		CHECK(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(Context, Switch, Projection, Error));
		const auto* SwitchPayload = Projection.GetRecords()[0].TryGetPayload<AS_NAMESPACE_QUALIFIER asSASTSwitchStmtPayload>();
		REQUIRE(SwitchPayload != nullptr);
		CHECK(SwitchPayload->ClauseCount == static_cast<uint32>(2));
		CHECK(SwitchPayload->DefaultOrdinal == static_cast<uint32>(1));
		CHECK(SwitchPayload->HeaderSource.BeginByteOffset == static_cast<uint32>(0));
		CHECK(SwitchPayload->HeaderSource.EndByteOffset == static_cast<uint32>(9));
		const auto* CasePayload = Projection.GetRecords()[2].TryGetPayload<AS_NAMESPACE_QUALIFIER asSASTCaseStmtPayload>();
		REQUIRE(CasePayload != nullptr);
		CHECK(CasePayload->StatementCount == static_cast<uint32>(1));
		CHECK(CasePayload->ResolvedValueBits == static_cast<uint64>(1));
		TArray<uint8> Bytes;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK(Projection.Equals(Decoded));
		CHECK(Decoded.GetRecords().Num() == 7);
		CHECK(Decoded.GetRecords()[0].Kind == static_cast<uint16>(AS_NAMESPACE_QUALIFIER asEStmtKind::Switch));
		CHECK(Decoded.GetRecords()[0].Children[1] == static_cast<uint32>(2));
		CHECK(Decoded.GetRecords()[0].Children[2] == static_cast<uint32>(5));
		CHECK(Decoded.GetRecords()[2].CrossReferences[0].Kind == (AS_NAMESPACE_QUALIFIER asEASTCrossReferenceKind::SwitchParent));
		CHECK(Decoded.GetRecords()[2].CrossReferences[0].LocalIndex == static_cast<uint32>(1));
		CHECK(Decoded.GetRecords()[4].CrossReferences[0].Kind == (AS_NAMESPACE_QUALIFIER asEASTCrossReferenceKind::FallthroughTarget));
		CHECK(Decoded.GetRecords()[4].CrossReferences[0].LocalIndex == static_cast<uint32>(6));
		CHECK(Decoded.GetRecords()[6].CrossReferences[0].Kind == (AS_NAMESPACE_QUALIFIER asEASTCrossReferenceKind::BreakTarget));
		CHECK(Decoded.GetRecords()[6].CrossReferences[0].LocalIndex == static_cast<uint32>(1));

		// Root record's stable prefix is unchanged in v6. With the fifteen-byte
		// logical source name and three owning children, the Switch payload tag
		// is byte 74 and ClauseCount begins at byte 75.
		CHECK(Bytes.Num() > 79);
		TArray<uint8> WrongClauseCount = Bytes;
		WrongClauseCount[75] = 1;
		Decoded = Projection;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(WrongClauseCount, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::InvalidPayload));
		CHECK(Decoded.GetRecords().Num() == 0);

		// Case begins at byte 277 in this fixed fixture. Its first cross-role is
		// byte 331; changing SwitchParent to the valid ContinueTarget enum must
		// still fail because continue may not target a switch.
		CHECK(Bytes.Num() > 331);
		TArray<uint8> WrongCrossRole = Bytes;
		WrongCrossRole[331] = static_cast<uint8>(AS_NAMESPACE_QUALIFIER asEASTCrossReferenceKind::ContinueTarget);
		Decoded = Projection;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(WrongCrossRole, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::InvalidPayload));
		CHECK(Decoded.GetRecords().Num() == 0);
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.MultiForRoundTripPreservesExactPhaseBoundaries", "[AST][ASTCodec]")
	{
		auto Source = ControlSnapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* InitA = Context.Create<AS_NAMESPACE_QUALIFIER asCNullStmt>(Range(Source, 0, 1));
		auto* InitB = Context.Create<AS_NAMESPACE_QUALIFIER asCNullStmt>(Range(Source, 1, 2));
		auto* Condition = Context.Create<AS_NAMESPACE_QUALIFIER asCBooleanLiteral>(true, Range(Source, 2, 3));
		CHECK(Condition->SetExpressionSemantics(
			Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Bool),
			AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		auto* IncrementA = TypedInteger(Context, Source, 1, 3, 4);
		auto* IncrementB = TypedInteger(Context, Source, 2, 4, 5);
		auto* Body = Context.Create<AS_NAMESPACE_QUALIFIER asCNullStmt>(Range(Source, 5, 6));
		auto* For = Context.Create<AS_NAMESPACE_QUALIFIER asCForStmt>(
			TArray<AS_NAMESPACE_QUALIFIER asCStmt*>{InitA, InitB}, Condition,
			TArray<AS_NAMESPACE_QUALIFIER asCExpr*>{IncrementA, IncrementB}, Body,
			Range(Source, 0, 5), Range(Source, 0, 6));
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verify;
		CHECK(Context.VerifyAndSeal(For, Verify));

		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		FString Error;
		CHECK(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(Context, For, Projection, Error));
		const auto* Payload = Projection.GetRecords()[0].TryGetPayload<AS_NAMESPACE_QUALIFIER asSASTForStmtPayload>();
		REQUIRE(Payload != nullptr);
		CHECK(Payload->InitializerCount == static_cast<uint32>(2));
		CHECK(Payload->bHasCondition);
		CHECK(Payload->IncrementCount == static_cast<uint32>(2));
		CHECK(Projection.GetRecords()[0].Children.Num() == 6);

		TArray<uint8> Bytes;
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK(Projection.Equals(Decoded));
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.InitializerListAndValueInitializationRoundTripTypedBinding", "[AST][ASTCodec]")
	{
		auto Source = ControlSnapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Type = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Descriptor;
		Descriptor.StableScope = TEXT("codec");
		Descriptor.Kind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Global;
		Descriptor.Name = TEXT("InitializePair");
		Descriptor.ReturnType = Type->GetStableIdentity();
		AS_NAMESPACE_QUALIFIER asSStableKey InitializerIdentity;
		CHECK(Context.GetTypeContext()->GetIdentityRegistry().InternFunction(
				Descriptor, InitializerIdentity) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		auto* ValueInit = Context.Create<AS_NAMESPACE_QUALIFIER asCValueInitExpr>(Range(Source, 1, 2));
		auto* Explicit = TypedInteger(Context, Source, 7, 3, 4);
		CHECK(ValueInit->SetExpressionSemantics(
			Type, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		auto* Initializer = Context.Create<AS_NAMESPACE_QUALIFIER asCInitListExpr>(
			TArray<AS_NAMESPACE_QUALIFIER asCExpr*>{ValueInit, Explicit}, Range(Source, 0, 5));
		CHECK(Initializer->SetInitializerBinding(
			InitializerIdentity, TArray<int32>{1, 1}));
		CHECK(Initializer->SetExpressionSemantics(
			Type, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verify;
		CHECK(Context.VerifyAndSeal(Initializer, Verify));

		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		FString Error;
		CHECK(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(Context, Initializer, Projection, Error));
		const auto* Payload = Projection.GetRecords()[0].TryGetPayload<AS_NAMESPACE_QUALIFIER asSASTInitListExprPayload>();
		REQUIRE(Payload != nullptr);
		CHECK(Payload->InitializerIdentity == InitializerIdentity);
		CHECK(Payload->ElementPatternIndices == TArray<int32>{1, 1});
		REQUIRE(Projection.GetRecords()[1].TryGetPayload<AS_NAMESPACE_QUALIFIER asSASTValueInitExprPayload>() != nullptr);

		TArray<uint8> Bytes;
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK(Projection.Equals(Decoded));
		CHECK(Decoded.ValidateIdentities(
			Context.GetTypeContext()->GetIdentityRegistry(), Error));

		const uint8 MappingWire[] = {2, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0};
		int32 MappingOffset = INDEX_NONE;
		for (int32 Offset = 0; Offset + UE_ARRAY_COUNT(MappingWire) <= Bytes.Num(); ++Offset)
		{
			if (FMemory::Memcmp(Bytes.GetData() + Offset, MappingWire, UE_ARRAY_COUNT(MappingWire)) != 0) continue;
			CHECK(MappingOffset == INDEX_NONE);
			MappingOffset = Offset;
		}
		CHECK(MappingOffset != INDEX_NONE);
		TArray<uint8> NegativeMapping = Bytes;
		for (int32 Byte = 0; Byte < 4; ++Byte)
			NegativeMapping[MappingOffset + 8 + Byte] = 0xff;
		Decoded = Projection;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(NegativeMapping, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::InvalidPayload));
		CHECK(Decoded.GetRecords().Num() == 0);

		AS_NAMESPACE_QUALIFIER asSASTCodecBudgets PayloadBudget;
		PayloadBudget.MaxEdges = 3;
		Decoded = Projection;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded, PayloadBudget)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::BudgetExceeded));
		CHECK(Decoded.GetRecords().Num() == 0);
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.EnumInitializerStateAndSourceRoundTrip", "[AST][ASTCodec]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Initializer = TypedInteger(Context, Source, 7, 7, 8);
		auto* Constant = Context.Create<AS_NAMESPACE_QUALIFIER asCEnumConstantDecl>(
			TEXT("Entry"), 7, true, Range(Source, 0, 9));
		CHECK(Constant->SetDeferredInitializerRange(Range(Source, 7, 8)));
		CHECK(Constant->SetInitializer(Initializer));
		CHECK(Constant->SetResolvedValue(7));
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verify;
		CHECK(Context.VerifyAndSeal(Constant, Verify));

		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		FString Error;
		CHECK(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(Context, Constant, Projection, Error));
		const auto* Payload = Projection.GetRecords()[0].TryGetPayload<AS_NAMESPACE_QUALIFIER asSASTEnumConstantDeclPayload>();
		REQUIRE(Payload != nullptr);
		CHECK(Payload->bExplicitValue);
		CHECK(Payload->bResolvedValue);
		CHECK(Payload->bHasDeferredInitializer);
		CHECK(Payload->DeferredInitializerSource.BeginByteOffset == static_cast<uint32>(7));

		TArray<uint8> Bytes;
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK(Projection.Equals(Decoded));
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.OldAndUnknownVersionsFailWithoutPartialOutput", "[AST][ASTCodec]")
	{
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		CHECK(MakeProjection(Projection));
		TArray<uint8> Bytes;
		AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes);
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded;
		TArray<uint8> Old = Bytes;
		Old[4] = 1; Old[5] = 0;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Old, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::IncompatibleVersion));
		CHECK(Decoded.GetRecords().Num() == 0);
		Old[4] = 2;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Old, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::IncompatibleVersion));
		CHECK(Decoded.GetRecords().Num() == 0);
		Old[4] = 3;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Old, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::IncompatibleVersion));
		CHECK(Decoded.GetRecords().Num() == 0);
		Old[4] = 4;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Old, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::IncompatibleVersion));
		CHECK(Decoded.GetRecords().Num() == 0);
		Old[4] = 5;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Old, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::IncompatibleVersion));
		CHECK(Decoded.GetRecords().Num() == 0);
		TArray<uint8> Unknown = Bytes;
		Unknown[4] = 99; Unknown[5] = 0;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Unknown, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::UnsupportedVersion));
		CHECK(Decoded.GetRecords().Num() == 0);
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.CorruptIndicesAndTruncationFailClosed", "[AST][ASTCodec]")
	{
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		CHECK(MakeProjection(Projection));
		TArray<uint8> Bytes;
		AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes);
		// This fixture has an eight-byte logical source name; its first child
		// starts at byte 45 in the documented v6 projection, after edge count.
		CHECK(Bytes.Num() > 49);
		Bytes[45] = 0x0f; Bytes[46] = 0x27; Bytes[47] = 0; Bytes[48] = 0;
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::InvalidIndex));
		Bytes.SetNum(7);
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Malformed));
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.DecodeBudgetsAreEnforcedBeforePublication", "[AST][ASTCodec]")
	{
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		CHECK(MakeProjection(Projection));
		TArray<uint8> Bytes;
		AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes);
		AS_NAMESPACE_QUALIFIER asSASTCodecBudgets Budgets;
		Budgets.MaxNodes = 1;
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded, Budgets)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::BudgetExceeded));
		CHECK(Decoded.GetRecords().Num() == 0);
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.FixedIdentitySurvivesSourceAndContextDestruction", "[AST][ASTCodec]")
	{
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		AS_NAMESPACE_QUALIFIER asSStableKey Expected;
		{
			auto Source = Snapshot();
			AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
			auto* Type = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::UInt64);
			Expected = Type->GetStableIdentity();
			AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verify;
			CHECK(Context.VerifyAndSeal(Type, Verify));
			FString Error;
			CHECK(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(Context, Type, Projection, Error));
		}
		TArray<uint8> Bytes;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK(Decoded.GetRecords()[0].StableIdentity == Expected);
		CHECK(Projection.Equals(Decoded));
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.EveryTruncatedFixedKeyRecordClearsPreviousOutput", "[AST][ASTCodec]")
	{
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		CHECK(MakeProjection(Projection));
		TArray<uint8> Bytes;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		for (int32 Size = 0; Size < Bytes.Num(); ++Size)
		{
			AS_NAMESPACE_QUALIFIER asCASTProjection Decoded = Projection;
			CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(MakeArrayView(Bytes.GetData(), Size), Decoded)) != (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
			CHECK(Decoded.GetRecords().Num() == 0);
		}
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.ByteAndEdgeBudgetsRejectBeforePublishingAnyRecord", "[AST][ASTCodec]")
	{
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		CHECK(MakeProjection(Projection));
		TArray<uint8> Bytes;
		AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes);
		AS_NAMESPACE_QUALIFIER asSASTCodecBudgets Budgets;
		Budgets.MaxBytes = static_cast<uint32>(Bytes.Num() - 1);
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded = Projection;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded, Budgets)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::BudgetExceeded));
		CHECK(Decoded.GetRecords().Num() == 0);
		Budgets.MaxBytes = static_cast<uint32>(Bytes.Num());
		Budgets.MaxEdges = 0;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded, Budgets)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::BudgetExceeded));
		CHECK(Decoded.GetRecords().Num() == 0);
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.UnknownConcreteKindAndTrailingDataFailClosed", "[AST][ASTCodec]")
	{
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		CHECK(MakeProjection(Projection));
		TArray<uint8> Bytes;
		AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes);
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded;
		TArray<uint8> Unknown = Bytes;
		Unknown[11] = 0xff; Unknown[12] = 0xff;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Unknown, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Malformed));
		CHECK(Decoded.GetRecords().Num() == 0);
		Bytes.Add(0);
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Malformed));
		CHECK(Decoded.GetRecords().Num() == 0);
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.WrongPayloadAlternativeAndInvalidExpressionEnumFailClosed", "[AST][ASTCodec]")
	{
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		CHECK(MakeProjection(Projection));
		TArray<uint8> Bytes;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));

		// The root Compound payload tag is byte 59 after its one child,
		// empty cross/semantic lists, and declaration/expression flags.
		TArray<uint8> WrongPayload = Bytes;
		WrongPayload[59] = 0xff;
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded = Projection;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(WrongPayload, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::InvalidPayload));
		CHECK(Decoded.GetRecords().Num() == 0);

		// The following IntegerLiteral begins at byte 92; its expression
		// value category is byte 169 in this fixed fixture.
		TArray<uint8> InvalidEnum = Bytes;
		InvalidEnum[169] = 0xff;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(InvalidEnum, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::InvalidPayload));
		CHECK(Decoded.GetRecords().Num() == 0);
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.DecodedIdentityRequiresAnExplicitMatchingRegistry", "[AST][ASTCodec]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Type = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verify;
		CHECK(Context.VerifyAndSeal(Type, Verify));
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		FString Error;
		CHECK(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(Context, Type, Projection, Error));
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		CHECK_FALSE(Projection.ValidateIdentities(Registry, Error));
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Descriptor;
		Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Primitive;
		Descriptor.Primitive = AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32;
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		CHECK(Registry.InternTypeUse(Descriptor, Key) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Projection.ValidateIdentities(Registry, Error));
		TArray<uint8> Bytes;
		AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes);
		for (int32 Index = Bytes.Num() - 32; Index < Bytes.Num(); ++Index) Bytes[Index] = 0xff;
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK_FALSE(Decoded.ValidateIdentities(Registry, Error));
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Nominal;
		Nominal.StableScope = TEXT("codec"); Nominal.Name = TEXT("KnownButWrongRole"); Nominal.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Class;
		CHECK(Registry.InternNominalType(Nominal, Key) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		FMemory::Memcpy(Bytes.GetData() + Bytes.Num() - 32, Key.GetBytes().GetData(), 32);
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK_FALSE(Decoded.ValidateIdentities(Registry, Error));
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.ProjectionRejectsUnownedIdentityBeforePublishingRecords", "[AST][ASTCodec]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry ForeignRegistry;
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Descriptor;
		Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Primitive;
		Descriptor.Primitive = AS_NAMESPACE_QUALIFIER asEPrimitiveType::UInt16;
		AS_NAMESPACE_QUALIFIER asSStableKey ForeignKey;
		CHECK(ForeignRegistry.InternTypeUse(Descriptor, ForeignKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		auto* Type = Context.Create<AS_NAMESPACE_QUALIFIER asCBuiltinType>(AS_NAMESPACE_QUALIFIER asEPrimitiveType::UInt16, ForeignKey);
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verify;
		CHECK_FALSE(Context.VerifyAndSeal(Type, Verify));
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		FString Error;
		CHECK_FALSE(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(Context, Type, Projection, Error));
		CHECK(Projection.GetRecords().Num() == 0);
		CHECK_FALSE(Error.IsEmpty());
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.ReversedSourceRangeDoesNotSurviveDecode", "[AST][ASTCodec]")
	{
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		CHECK(MakeProjection(Projection));
		TArray<uint8> Bytes;
		AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes);
		// Root source begin is byte 33 and end is byte 37; authored end is 9.
		Bytes[33] = 10;
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Malformed));
		CHECK(Decoded.GetRecords().Num() == 0);
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.V7AccessAndUserConversionRoundTripPreservesAuthoredSemantics", "[AST][ASTCodec]")
	{
		FSessionRun Run({{TEXT("AccessConversionCodecV7.as"), TEXT(
			"class Source { "
			"access GateV7Unique = private, Reader(readonly), *(editdefaults, inherited); "
			"access:GateV7Unique int Value; "
			"int opImplConv() const; "
			"} "
			"int Convert(Source Input) { return Input; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		const bool bVerified = Run.Session->VerifyAST();
		{ INFO(TCHAR_TO_UTF8(*(Run.Session->GetVerificationError()))); CHECK(bVerified); }

		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		FString Error;
		{ INFO(TCHAR_TO_UTF8(*(Error))); CHECK(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(
			Run.Session->GetASTContext(), Run.Session->GetTranslationUnit(), Projection, Error)); }

		int32 AccessIndex = INDEX_NONE;
		int32 MemberIndex = INDEX_NONE;
		int32 ConversionIndex = INDEX_NONE;
		for (int32 Index = 0; Index < Projection.GetRecords().Num(); ++Index)
		{
			const AS_NAMESPACE_QUALIFIER asSASTProjectionRecord& Record = Projection.GetRecords()[Index];
			if (Record.Family == AS_NAMESPACE_QUALIFIER asEASTNodeFamily::Decl
				&& Record.Kind == static_cast<uint16>(AS_NAMESPACE_QUALIFIER asEDeclKind::AccessSpecifier))
				AccessIndex = Index;
			if (Record.Declaration.AuthoredAccess.bPresent) MemberIndex = Index;
			if (Record.Family == AS_NAMESPACE_QUALIFIER asEASTNodeFamily::Stmt
				&& Record.Kind == static_cast<uint16>(AS_NAMESPACE_QUALIFIER asEStmtKind::UserConversionExpr))
				ConversionIndex = Index;
		}
		CHECK(AccessIndex != INDEX_NONE);
		CHECK(MemberIndex != INDEX_NONE);
		CHECK(ConversionIndex != INDEX_NONE);

		const auto& AccessRecord = Projection.GetRecords()[AccessIndex];
		const auto* Access = AccessRecord.TryGetPayload<AS_NAMESPACE_QUALIFIER asSASTAccessSpecifierDeclPayload>();
		REQUIRE(Access != nullptr);
		CHECK(Access->Name == FString(TEXT("GateV7Unique")));
		CHECK(Access->BaseAccess == (AS_NAMESPACE_QUALIFIER asEAccessSpecifier::Private));
		CHECK(Access->Permissions.Num() == 2);
		CHECK(Access->Permissions[0].Subject == (AS_NAMESPACE_QUALIFIER asEAccessPermissionSubject::Named));
		CHECK(Access->Permissions[0].Name == FString(TEXT("Reader")));
		CHECK(Access->Permissions[0].Modifiers[0].Kind == (AS_NAMESPACE_QUALIFIER asEAccessPermissionModifier::ReadOnly));
		CHECK(Access->Permissions[1].Subject == (AS_NAMESPACE_QUALIFIER asEAccessPermissionSubject::Wildcard));
		CHECK(Access->Permissions[1].Name.IsEmpty());
		CHECK(Access->Permissions[1].Modifiers.Num() == 2);
		CHECK(Access->Permissions[1].Modifiers[1].Kind == (AS_NAMESPACE_QUALIFIER asEAccessPermissionModifier::Inherited));

		const auto& Member = Projection.GetRecords()[MemberIndex];
		CHECK(Member.Declaration.AuthoredAccess.Name == FString(TEXT("GateV7Unique")));
		CHECK(Member.CrossReferences.Num() == 1);
		CHECK(Member.CrossReferences[0].Kind == (AS_NAMESPACE_QUALIFIER asEASTCrossReferenceKind::CustomAccessSpecifier));
		CHECK(Member.CrossReferences[0].LocalIndex == static_cast<uint32>(AccessIndex + 1));

		const auto& ConversionRecord = Projection.GetRecords()[ConversionIndex];
		const auto* Conversion =
			ConversionRecord.TryGetPayload<AS_NAMESPACE_QUALIFIER asSASTUserConversionPayload>();
		REQUIRE(Conversion != nullptr);
		CHECK(Conversion->Mode == (AS_NAMESPACE_QUALIFIER asEUserConversionMode::Implicit));
		CHECK(ConversionRecord.Children.Num() == 1);
		CHECK(ConversionRecord.CrossReferences.Num() == 1);
		CHECK(ConversionRecord.CrossReferences[0].Kind == (AS_NAMESPACE_QUALIFIER asEASTCrossReferenceKind::ConversionFunction));
		CHECK(ConversionRecord.CrossReferences[0].LocalIndex != 0);

		TArray<uint8> First;
		TArray<uint8> Second;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, First)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Second)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK(First == Second);
		CHECK(First[4] == static_cast<uint8>(AS_NAMESPACE_QUALIFIER asCASTCodec::CurrentVersion));
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(First, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		CHECK(Projection.Equals(Decoded));
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.V7AccessPayloadRejectsTagEnumRangeAndNestedBudgetCorruption", "[AST][ASTCodec]")
	{
		FSessionRun Run({{TEXT("AccessCodecV7.as"), TEXT(
			"class Source { "
			"access GateV7Unique = protected, Reader(readonly), *(editdefaults, inherited); "
			"}")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		const bool bVerified = Run.Session->VerifyAST();
		{ INFO(TCHAR_TO_UTF8(*(Run.Session->GetVerificationError()))); CHECK(bVerified); }
		auto* Record = Run.Record(TEXT("Source"));
		const TConstArrayView<AS_NAMESPACE_QUALIFIER asCDecl*> Found = Record->Lookup(TEXT("GateV7Unique"));
		CHECK(Found.Num() == 1);
		auto* Access = AS_NAMESPACE_QUALIFIER cast<AS_NAMESPACE_QUALIFIER asCAccessSpecifierDecl>(Found[0]);
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		FString Error;
		{ INFO(TCHAR_TO_UTF8(*(Error))); CHECK(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(
			Run.Session->GetASTContext(), Access, Projection, Error)); }
		TArray<uint8> Bytes;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		FRootWireOffsets Offsets;
		CHECK(LocateRootWireOffsets(Bytes, Offsets));
		// Tags 0..36 are the frozen v6 payload tags. Access is appended as 37.
		CHECK(Bytes[Offsets.PayloadTag] == static_cast<uint8>(37));

		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded = Projection;
		TArray<uint8> WrongTag = Bytes;
		WrongTag[Offsets.PayloadTag] = 0;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(WrongTag, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::InvalidPayload));
		CHECK(Decoded.GetRecords().Num() == 0);

		int32 NameLengthOffset = Offsets.PayloadTag + 1;
		uint32 NameLength = 0;
		CHECK(ReadWireU32(Bytes, NameLengthOffset, NameLength));
		const int32 BaseAccessOffset = NameLengthOffset + static_cast<int32>(NameLength);
		TArray<uint8> PublicBase = Bytes;
		PublicBase[BaseAccessOffset] = static_cast<uint8>(AS_NAMESPACE_QUALIFIER asEAccessSpecifier::Public);
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(PublicBase, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::InvalidPayload));
		CHECK(Decoded.GetRecords().Num() == 0);

		int32 KeywordAnchor = BaseAccessOffset + 1;
		uint32 LogicalNameLength = 0;
		CHECK(ReadWireU32(Bytes, KeywordAnchor, LogicalNameLength));
		const int32 KeywordBegin = KeywordAnchor
			+ static_cast<int32>(LogicalNameLength) + 8;
		TArray<uint8> InvalidRange = Bytes;
		WriteWireU32(InvalidRange, KeywordBegin, MAX_uint32);
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(InvalidRange, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::InvalidPayload));
		CHECK(Decoded.GetRecords().Num() == 0);

		AS_NAMESPACE_QUALIFIER asSASTCodecBudgets Budget;
		Budget.MaxEdges = 4;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(Bytes, Decoded, Budget)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::BudgetExceeded));
		CHECK(Decoded.GetRecords().Num() == 0);
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.V7UserConversionRejectsModeCrossRoleAndIndexCorruption", "[AST][ASTCodec]")
	{
		FSessionRun Run({{TEXT("ConversionCodecV7.as"), TEXT(
			"class Source { int opImplConv() const; } "
			"int Convert(Source Input) { return Input; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		const bool bVerified = Run.Session->VerifyAST();
		{ INFO(TCHAR_TO_UTF8(*(Run.Session->GetVerificationError()))); CHECK(bVerified); }
		const AS_NAMESPACE_QUALIFIER asCUserConversionExpr* Conversion = nullptr;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTVisitor::Walk(Run.Session->GetTranslationUnit(),
				[&Conversion](const AS_NAMESPACE_QUALIFIER asCASTNode& Node)
				{
					if (!Conversion)
						Conversion = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCUserConversionExpr>(&Node);
				})) == (AS_NAMESPACE_QUALIFIER asEASTVisitStatus::Succeeded));
		REQUIRE(Conversion != nullptr);
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		FString Error;
		{ INFO(TCHAR_TO_UTF8(*(Error))); CHECK(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(
			Run.Session->GetASTContext(), Conversion, Projection, Error)); }
		TArray<uint8> Bytes;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		FRootWireOffsets Offsets;
		CHECK(LocateRootWireOffsets(Bytes, Offsets));
		CHECK(Offsets.FirstCrossKind != INDEX_NONE);
		// UserConversion is appended after Access as v7 payload tag 38.
		CHECK(Bytes[Offsets.PayloadTag] == static_cast<uint8>(38));

		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded = Projection;
		TArray<uint8> InvalidMode = Bytes;
		InvalidMode[Offsets.PayloadTag + 1] = 0xff;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(InvalidMode, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::InvalidPayload));
		CHECK(Decoded.GetRecords().Num() == 0);

		TArray<uint8> WrongRole = Bytes;
		WrongRole[Offsets.FirstCrossKind] =
			static_cast<uint8>(AS_NAMESPACE_QUALIFIER asEASTCrossReferenceKind::CustomAccessSpecifier);
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(WrongRole, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::InvalidPayload));
		CHECK(Decoded.GetRecords().Num() == 0);

		TArray<uint8> InvalidRole = Bytes;
		InvalidRole[Offsets.FirstCrossKind] = 0xff;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(InvalidRole, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::InvalidPayload));
		CHECK(Decoded.GetRecords().Num() == 0);

		TArray<uint8> InvalidIndex = Bytes;
		WriteWireU32(InvalidIndex, Offsets.FirstCrossLocalIndex,
			static_cast<uint32>(Projection.GetRecords().Num() + 1));
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(InvalidIndex, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::InvalidIndex));
		CHECK(Decoded.GetRecords().Num() == 0);
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.V7UserConversionRejectsAdmittedTypeUseKeyInFunctionSlot", "[AST][ASTCodec]")
	{
		FSessionRun Run({{TEXT("ConversionCodecWrongRole.as"), TEXT(
			"class Source { int opImplConv() const; } "
			"int Convert(Source Input) { return Input; }")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		{ INFO(TCHAR_TO_UTF8(*(Run.Session->GetVerificationError()))); CHECK(Run.Session->VerifyAST()); }
		const AS_NAMESPACE_QUALIFIER asCUserConversionExpr* Conversion = nullptr;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTVisitor::Walk(Run.Session->GetTranslationUnit(),
				[&Conversion](const AS_NAMESPACE_QUALIFIER asCASTNode& Node)
				{
					if (!Conversion)
						Conversion = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCUserConversionExpr>(&Node);
				})) == (AS_NAMESPACE_QUALIFIER asEASTVisitStatus::Succeeded));
		REQUIRE(Conversion != nullptr);
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		FString Error;
		{ INFO(TCHAR_TO_UTF8(*(Error))); CHECK(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(
			Run.Session->GetASTContext(), Conversion, Projection, Error)); }
		TArray<uint8> Bytes;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Encode(Projection, Bytes)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		FRootWireOffsets Offsets;
		CHECK(LocateRootWireOffsets(Bytes, Offsets));
		CHECK(Offsets.FirstCrossKind != INDEX_NONE);
		const TConstArrayView<uint8> TypeUse =
			Projection.GetRecords()[0].Expression.TypeIdentity.GetBytes();
		CHECK(TypeUse.Num() == static_cast<int32>(AS_NAMESPACE_QUALIFIER asSStableKey::ByteCount));
		TArray<uint8> WrongKey = Bytes;
		FMemory::Memcpy(&WrongKey[Offsets.FirstCrossKind + 5], TypeUse.GetData(), TypeUse.Num());
		AS_NAMESPACE_QUALIFIER asCASTProjection Decoded = Projection;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTCodec::Decode(WrongKey, Decoded)) == (AS_NAMESPACE_QUALIFIER asEASTCodecStatus::Succeeded));
		FString IdentityError;
		CHECK_FALSE(Decoded.ValidateIdentities(
			Run.Session->GetASTContext().GetTypeContext()->GetIdentityRegistry(), IdentityError));
	}

	TEST_CASE("AngelscriptCore.AST.ASTCodec.VerificationFailureCannotSealOrPublishMismatchedTypeIdentity", "[AST][ASTCodec]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Int = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		auto* Forged = Context.Create<AS_NAMESPACE_QUALIFIER asCBuiltinType>(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Bool, Int->GetStableIdentity());
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verify;
		CHECK_FALSE(Context.VerifyAndSeal(Forged, Verify));
		CHECK_FALSE(Context.IsSealed());
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		FString Error;
		// The key belongs to this registry and has the TypeUse role, but the
		// actual type node does not describe that key. Failed verification never
		// establishes a publishable sealed state.
		CHECK_FALSE(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(Context, Forged, Projection, Error));
		CHECK(Projection.GetRecords().Num() == 0);
		CHECK_FALSE(Error.IsEmpty());
	}

}
