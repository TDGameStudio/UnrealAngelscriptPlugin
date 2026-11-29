#include "TestHarness.h"
#include "NativeEngineTestSupport.h"

#include "frontend/AST/as_ast_context.h"
#include "frontend/AST/as_ast_projection.h"
#include "frontend/AST/as_ast_verifier.h"
#include "frontend/AST/as_ast_visitor.h"
#include "frontend/AST/as_attr.h"

#include <limits>


namespace TypedASTTraversalTests
{
	static AS_NAMESPACE_QUALIFIER asCSourceManager Snapshot()
	{
		const uint8 Bytes[] = {'n','a','m','e','s','p','a','c','e',' ','N',' ','{','}',';'};
		return AngelscriptNativeEngineTest::MakeSourceManagerFromBytes(TEXT("Tree.as"), MakeArrayView(Bytes));
	}

	static AS_NAMESPACE_QUALIFIER asCSourceRange Range(const AS_NAMESPACE_QUALIFIER asCSourceManager& Source, asUINT Begin, asUINT End)
	{
		return Source.MakeRange(AS_NAMESPACE_QUALIFIER asCSourceFileID(1), Begin, End);
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.OwningTraversalIsDeterministicAndOnceOnly", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Root = Context.Create<AS_NAMESPACE_QUALIFIER asCTranslationUnitDecl>(Range(Source, 0, 15));
		auto* Namespace = Context.Create<AS_NAMESPACE_QUALIFIER asCNamespaceDecl>(TEXT("N"), Range(Source, 0, 14));
		auto* Record = Context.Create<AS_NAMESPACE_QUALIFIER asCRecordDecl>(TEXT("R"), Range(Source, 2, 10));
		auto* Field = Context.Create<AS_NAMESPACE_QUALIFIER asCVarDecl>(AS_NAMESPACE_QUALIFIER asEDeclKind::Var, TEXT("V"), Range(Source, 4, 5));
		Root->AddDecl(Namespace);
		Namespace->AddDecl(Record);
		Record->AddDecl(Field);

		TArray<uint16> First;
		TArray<uint16> Second;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTVisitor::Walk(Root, [&First](const AS_NAMESPACE_QUALIFIER asCASTNode& Node) { First.Add(Node.GetRawKind()); })) == (AS_NAMESPACE_QUALIFIER asEASTVisitStatus::Succeeded));
		CHECK((AS_NAMESPACE_QUALIFIER asCASTVisitor::Walk(Root, [&Second](const AS_NAMESPACE_QUALIFIER asCASTNode& Node) { Second.Add(Node.GetRawKind()); })) == (AS_NAMESPACE_QUALIFIER asEASTVisitStatus::Succeeded));
		CHECK(First == Second);
		CHECK(First.Num() == 4);
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.NonOwningDeclReferencesDoNotCreateCycles", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Variable = Context.Create<AS_NAMESPACE_QUALIFIER asCVarDecl>(AS_NAMESPACE_QUALIFIER asEDeclKind::Var, TEXT("V"), Range(Source, 0, 1));
		auto* Reference = Context.Create<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(Variable, Range(Source, 2, 3));
		int32 Count = 0;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTVisitor::Walk(Reference, [&Count](const AS_NAMESPACE_QUALIFIER asCASTNode&) { ++Count; })) == (AS_NAMESPACE_QUALIFIER asEASTVisitStatus::Succeeded));
		CHECK(Count == 1);
		CHECK(AS_NAMESPACE_QUALIFIER asCASTVisitor::GetCrossReference(*Reference) == Variable);
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.SharedCanonicalTypesAreSemanticReferencesNotOwningChildren", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* SharedType = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		auto* Compound = Context.Create<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Range(Source, 0, 15));
		auto* First = Context.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(1, Range(Source, 1, 2));
		auto* Second = Context.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(2, Range(Source, 3, 4));
		CHECK(First->SetExpressionSemantics(SharedType, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		CHECK(Second->SetExpressionSemantics(SharedType, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		CHECK(Compound->AddStatement(First));
		CHECK(Compound->AddStatement(Second));

		int32 OwningVisitCount = 0;
		CHECK((AS_NAMESPACE_QUALIFIER asCASTVisitor::Walk(Compound,
				[&OwningVisitCount](const AS_NAMESPACE_QUALIFIER asCASTNode&) { ++OwningVisitCount; })) == (AS_NAMESPACE_QUALIFIER asEASTVisitStatus::Succeeded));
		CHECK(OwningVisitCount == 3);
		TArray<AS_NAMESPACE_QUALIFIER asSASTSemanticTypeReference> FirstReferences;
		TArray<AS_NAMESPACE_QUALIFIER asSASTSemanticTypeReference> SecondReferences;
		CHECK(AS_NAMESPACE_QUALIFIER asCASTVisitor::CollectSemanticTypeReferences(*First, FirstReferences));
		CHECK(AS_NAMESPACE_QUALIFIER asCASTVisitor::CollectSemanticTypeReferences(*Second, SecondReferences));
		CHECK(FirstReferences.Num() == 1);
		CHECK(FirstReferences[0].Kind == (AS_NAMESPACE_QUALIFIER asEASTSemanticTypeReferenceKind::ExpressionType));
		CHECK(FirstReferences[0].Type.GetType() == SharedType);
		CHECK(SecondReferences[0].Type.GetType() == SharedType);
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.VerifierRejectsDuplicateOwningEdges", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Compound = Context.Create<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Range(Source, 0, 5));
		auto* Literal = Context.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(1, Range(Source, 1, 2));
		CHECK(Literal->SetExpressionSemantics(
			Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32),
			AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		Compound->AddStatement(Literal);
		Compound->AddStatement(Literal);
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Result;
		CHECK_FALSE(AS_NAMESPACE_QUALIFIER asCASTVerifier::Verify(Context, Compound, Result));
		CHECK(Result.Status == (AS_NAMESPACE_QUALIFIER asEASTVerificationStatus::DuplicateOwningEdge));
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.VerifierRejectsOwningCycles", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Compound = Context.Create<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Range(Source, 0, 5));
		Compound->AddStatement(Compound);
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Result;
		CHECK_FALSE(AS_NAMESPACE_QUALIFIER asCASTVerifier::Verify(Context, Compound, Result));
		CHECK(Result.Status == (AS_NAMESPACE_QUALIFIER asEASTVerificationStatus::OwningCycle));
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.VerifierRejectsForeignChildrenAndRanges", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		AS_NAMESPACE_QUALIFIER asCASTContext Foreign(Source);
		auto* Compound = Context.Create<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Range(Source, 0, 5));
		auto* ForeignLiteral = Foreign.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(1, Range(Source, 1, 2));
		Compound->AddStatement(ForeignLiteral);
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Result;
		CHECK_FALSE(AS_NAMESPACE_QUALIFIER asCASTVerifier::Verify(Context, Compound, Result));
		CHECK(Result.Status == (AS_NAMESPACE_QUALIFIER asEASTVerificationStatus::ForeignNode));

		AS_NAMESPACE_QUALIFIER asCASTContext OtherContext(Source);
		AS_NAMESPACE_QUALIFIER asCSourceRange Wrong = Range(Source, 0, 1);
		Wrong.Begin.SnapshotID += 1;
		Wrong.End.SnapshotID += 1;
		auto* WrongRange = OtherContext.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(1, Wrong);
		CHECK_FALSE(AS_NAMESPACE_QUALIFIER asCASTVerifier::Verify(OtherContext, WrongRange, Result));
		CHECK(Result.Status == (AS_NAMESPACE_QUALIFIER asEASTVerificationStatus::InvalidSourceRange));
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.RecoveryNodesCannotSealAPublishableRoot", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Compound = Context.Create<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Range(Source, 0, 5));
		Compound->AddStatement(Context.Create<AS_NAMESPACE_QUALIFIER asCRecoveryExpr>(Range(Source, 1, 2)));
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Result;
		CHECK_FALSE(Context.VerifyAndSeal(Compound, Result));
		CHECK(Result.Status == (AS_NAMESPACE_QUALIFIER asEASTVerificationStatus::RecoveryReachable));
		CHECK_FALSE(Context.IsSealed());
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.VerifierRejectsMissingExpressionSemantics", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Literal = Context.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(1, Range(Source, 1, 2));
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Result;
		CHECK_FALSE(Context.VerifyAndSeal(Literal, Result));
		CHECK(Result.Status == (AS_NAMESPACE_QUALIFIER asEASTVerificationStatus::MissingSemanticReference));
		CHECK_FALSE(Context.IsSealed());
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.VerifierRejectsInvalidConcretePayloadAndCrossReferenceTarget", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext InvalidPayloadContext(Source);
		auto* Type = InvalidPayloadContext.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		auto* Operand = InvalidPayloadContext.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(1, Range(Source, 1, 2));
		Operand->SetExpressionSemantics(Type, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue);
		auto* InvalidOperator = InvalidPayloadContext.Create<AS_NAMESPACE_QUALIFIER asCUnaryOperator>(
			static_cast<AS_NAMESPACE_QUALIFIER asEUnaryOperator>(255), Operand,
			Range(Source, 0, 1), Range(Source, 0, 2));
		InvalidOperator->SetExpressionSemantics(Type, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue);
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Result;
		CHECK_FALSE(InvalidPayloadContext.VerifyAndSeal(InvalidOperator, Result));
		CHECK(Result.Status == (AS_NAMESPACE_QUALIFIER asEASTVerificationStatus::InvalidPayload));

		AS_NAMESPACE_QUALIFIER asCASTContext InvalidReferenceContext(Source);
		auto* NonLoop = InvalidReferenceContext.Create<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Range(Source, 0, 4));
		auto* Break = InvalidReferenceContext.Create<AS_NAMESPACE_QUALIFIER asCBreakStmt>(NonLoop, Range(Source, 1, 2));
		CHECK_FALSE(InvalidReferenceContext.VerifyAndSeal(Break, Result));
		CHECK(Result.Status == (AS_NAMESPACE_QUALIFIER asEASTVerificationStatus::InvalidCrossReference));
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.VerifierAcceptsAuthoredEmptyValuesAndUnnamedParameters", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext ParameterContext(Source);
		auto* Parameter = ParameterContext.Create<AS_NAMESPACE_QUALIFIER asCVarDecl>(
			AS_NAMESPACE_QUALIFIER asEDeclKind::ParmVar, FString{}, Range(Source, 0, 4));
		AS_NAMESPACE_QUALIFIER asSTypeSyntax ParameterSyntax;
		ParameterSyntax.NameParts.Add(TEXT("int"));
		ParameterSyntax.ComponentRanges.Add(Range(Source, 0, 3));
		ParameterSyntax.Range = Range(Source, 0, 3);
		CHECK(Parameter->SetTypeSyntax(MoveTemp(ParameterSyntax)));
		CHECK(Parameter->SetResolvedType(
			ParameterContext.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32)));
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Result;
		CHECK(ParameterContext.VerifyAndSeal(Parameter, Result));

		AS_NAMESPACE_QUALIFIER asSAnnotationArgument EmptyString;
		EmptyString.Name = TEXT("DisplayName");
		EmptyString.Kind = AS_NAMESPACE_QUALIFIER asEAnnotationValueKind::String;
		EmptyString.Range = Range(Source, 0, 4);
		EmptyString.ValueRange = Range(Source, 3, 4);
		AS_NAMESPACE_QUALIFIER asSAnnotationArgument EmptyGroup;
		EmptyGroup.Name = TEXT("Meta");
		EmptyGroup.Kind = AS_NAMESPACE_QUALIFIER asEAnnotationValueKind::Group;
		EmptyGroup.Range = Range(Source, 5, 10);
		EmptyGroup.ValueRange = Range(Source, 9, 10);
		AS_NAMESPACE_QUALIFIER asCASTContext AttributeContext(Source);
		auto* Attribute = AttributeContext.Create<AS_NAMESPACE_QUALIFIER asCAnnotationAttr>(
			AS_NAMESPACE_QUALIFIER asEAnnotationKind::UProperty,
			TArray<AS_NAMESPACE_QUALIFIER asSAnnotationArgument>{MoveTemp(EmptyString), MoveTemp(EmptyGroup)},
			Range(Source, 0, 11), AS_NAMESPACE_QUALIFIER asEAttrTarget::Variable);
		CHECK(AttributeContext.VerifyAndSeal(Attribute, Result));
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.VerifierRejectsLiteralPayloadsThatDisagreeWithSemanticTypes", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Result;

		AS_NAMESPACE_QUALIFIER asCASTContext IntegerContext(Source);
		auto* Integer = IntegerContext.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(256, Range(Source, 0, 3));
		CHECK(Integer->SetExpressionSemantics(
			IntegerContext.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::UInt8),
			AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		CHECK_FALSE(IntegerContext.VerifyAndSeal(Integer, Result));
		CHECK(Result.Status == (AS_NAMESPACE_QUALIFIER asEASTVerificationStatus::InvalidPayload));

		AS_NAMESPACE_QUALIFIER asCASTContext BooleanContext(Source);
		auto* Boolean = BooleanContext.Create<AS_NAMESPACE_QUALIFIER asCBooleanLiteral>(true, Range(Source, 0, 4));
		CHECK(Boolean->SetExpressionSemantics(
			BooleanContext.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32),
			AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		CHECK_FALSE(BooleanContext.VerifyAndSeal(Boolean, Result));
		CHECK(Result.Status == (AS_NAMESPACE_QUALIFIER asEASTVerificationStatus::InvalidPayload));

		AS_NAMESPACE_QUALIFIER asCASTContext FloatingContext(Source);
		auto* Floating = FloatingContext.Create<AS_NAMESPACE_QUALIFIER asCFloatingLiteral>(
			std::numeric_limits<double>::quiet_NaN(), Range(Source, 0, 4));
		CHECK(Floating->SetExpressionSemantics(
			FloatingContext.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float64),
			AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		CHECK_FALSE(FloatingContext.VerifyAndSeal(Floating, Result));
		CHECK(Result.Status == (AS_NAMESPACE_QUALIFIER asEASTVerificationStatus::InvalidPayload));
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.QualifiedExpressionTypeIsACompleteSemanticReference", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Type = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		AS_NAMESPACE_QUALIFIER asCQualType Qualified;
		CHECK(AS_NAMESPACE_QUALIFIER asCQualType::TryCreate(
			Type,
			AS_NAMESPACE_QUALIFIER asETypeQualifiers::Const
				| AS_NAMESPACE_QUALIFIER asETypeQualifiers::Reference
				| AS_NAMESPACE_QUALIFIER asETypeQualifiers::Handle
				| AS_NAMESPACE_QUALIFIER asETypeQualifiers::Nullable,
			Qualified));
		auto* Expression = Context.Create<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(
			Context.Create<AS_NAMESPACE_QUALIFIER asCVarDecl>(
				AS_NAMESPACE_QUALIFIER asEDeclKind::Var, TEXT("Value"), Range(Source, 0, 5)),
			Range(Source, 0, 5));
		CHECK(Expression->SetExpressionQualType(
			Qualified, AS_NAMESPACE_QUALIFIER asEValueCategory::LValue));

		TArray<AS_NAMESPACE_QUALIFIER asSASTSemanticTypeReference> References;
		CHECK(AS_NAMESPACE_QUALIFIER asCASTVisitor::CollectSemanticTypeReferences(
			*Expression, References));
		CHECK(References.Num() == 1);
		CHECK(References[0].Type == Qualified);
		CHECK(References[0].Type.IsConst());
		CHECK(References[0].Type.IsReference());
		CHECK(References[0].Type.IsHandle());
		CHECK(References[0].Type.IsNullable());
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.MemberAndSubscriptReferencesDoNotOwnTheirDeclarations", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* BaseDecl = Context.Create<AS_NAMESPACE_QUALIFIER asCVarDecl>(
			AS_NAMESPACE_QUALIFIER asEDeclKind::Var, TEXT("Object"), Range(Source, 0, 6));
		auto* MemberDecl = Context.Create<AS_NAMESPACE_QUALIFIER asCVarDecl>(
			AS_NAMESPACE_QUALIFIER asEDeclKind::Var, TEXT("Field"), Range(Source, 7, 12));
		auto* Operator = Context.Create<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(
			TEXT("opIndex"), Range(Source, 0, 7));
		auto* Base = Context.Create<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(
			BaseDecl, Range(Source, 0, 6));
		auto* Index = Context.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(
			0, Range(Source, 13, 14));
		auto* Member = Context.Create<AS_NAMESPACE_QUALIFIER asCMemberExpr>(
			Base, MemberDecl, Range(Source, 7, 12), Range(Source, 0, 12));
		auto* Subscript = Context.Create<AS_NAMESPACE_QUALIFIER asCArraySubscriptExpr>(
			Base, TArray<AS_NAMESPACE_QUALIFIER asCExpr*>{Index}, Operator, Range(Source, 0, 15));

		TArray<const AS_NAMESPACE_QUALIFIER asCASTNode*> Children;
		TArray<AS_NAMESPACE_QUALIFIER asSASTCrossReference> References;
		CHECK(AS_NAMESPACE_QUALIFIER asCASTVisitor::CollectOwningChildren(*Member, Children));
		CHECK(Children.Num() == 1);
		CHECK(Children[0] == Base);
		CHECK(AS_NAMESPACE_QUALIFIER asCASTVisitor::CollectCrossReferences(*Member, References));
		CHECK(References.Num() == 1);
		CHECK(References[0].Kind == (AS_NAMESPACE_QUALIFIER asEASTCrossReferenceKind::MemberDeclaration));
		CHECK(References[0].Target == MemberDecl);

		CHECK(AS_NAMESPACE_QUALIFIER asCASTVisitor::CollectOwningChildren(*Subscript, Children));
		CHECK(Children.Num() == 2);
		CHECK(Children[0] == Base);
		CHECK(Children[1] == Index);
		CHECK(AS_NAMESPACE_QUALIFIER asCASTVisitor::CollectCrossReferences(*Subscript, References));
		CHECK(References.Num() == 1);
		CHECK(References[0].Kind == (AS_NAMESPACE_QUALIFIER asEASTCrossReferenceKind::OperatorFunction));
		CHECK(References[0].Target == Operator);
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.ParameterOwnsDefaultInitializerWhileDefaultUseOnlyReferencesParameter", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Type = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		auto* Initializer = Context.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(
			7, Range(Source, 8, 9));
		CHECK(Initializer->SetExpressionSemantics(
			Type, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		auto* Parameter = Context.Create<AS_NAMESPACE_QUALIFIER asCVarDecl>(
			AS_NAMESPACE_QUALIFIER asEDeclKind::ParmVar, TEXT("Count"), Range(Source, 0, 9));
		CHECK(Parameter->SetResolvedType(Type));
		CHECK(Parameter->SetInitializer(Initializer));
		auto* Use = Context.Create<AS_NAMESPACE_QUALIFIER asCDefaultArgumentExpr>(
			Parameter, Range(Source, 10, 10));
		CHECK(Use->SetExpressionSemantics(
			Type, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));

		TArray<const AS_NAMESPACE_QUALIFIER asCASTNode*> Children;
		CHECK(AS_NAMESPACE_QUALIFIER asCASTVisitor::CollectOwningChildren(*Parameter, Children));
		CHECK(Children.Num() == 1);
		CHECK(Children[0] == Initializer);
		CHECK(AS_NAMESPACE_QUALIFIER asCASTVisitor::CollectOwningChildren(*Use, Children));
		CHECK(Children.Num() == 0);
		TArray<AS_NAMESPACE_QUALIFIER asSASTCrossReference> References;
		CHECK(AS_NAMESPACE_QUALIFIER asCASTVisitor::CollectCrossReferences(*Use, References));
		CHECK(References.Num() == 1);
		CHECK(References[0].Kind == (AS_NAMESPACE_QUALIFIER asEASTCrossReferenceKind::DefaultParameter));
		CHECK(References[0].Target == Parameter);
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.DefaultArgumentUsesReferenceParametersValueForm", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Type = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		AS_NAMESPACE_QUALIFIER asSTypeSyntax Syntax;
		Syntax.NameParts.Add(TEXT("int"));
		Syntax.ComponentRanges.Add(Range(Source, 0, 3));
		Syntax.Range = Range(Source, 0, 3);
		Syntax.bConst = true;
		Syntax.Reference = AS_NAMESPACE_QUALIFIER asETypeReferenceDirection::In;
		auto* Initializer = Context.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(7, Range(Source, 4, 5));
		AS_NAMESPACE_QUALIFIER asCQualType ValueType;
		CHECK(AS_NAMESPACE_QUALIFIER asCQualType::TryCreate(
			Type, AS_NAMESPACE_QUALIFIER asETypeQualifiers::Const, ValueType));
		CHECK(Initializer->SetExpressionQualType(
			ValueType, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		auto* Parameter = Context.Create<AS_NAMESPACE_QUALIFIER asCVarDecl>(
			AS_NAMESPACE_QUALIFIER asEDeclKind::ParmVar, TEXT("Value"), Range(Source, 0, 5));
		CHECK(Parameter->SetTypeSyntax(MoveTemp(Syntax)));
		CHECK(Parameter->SetResolvedType(Type));
		CHECK(Parameter->SetInitializer(Initializer));
		auto* Use = Context.Create<AS_NAMESPACE_QUALIFIER asCDefaultArgumentExpr>(
			Parameter, Range(Source, 6, 7));
		CHECK(Use->SetExpressionQualType(
			ValueType, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));

		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Result;
		CHECK(Context.VerifyAndSeal(Use, Result));
		CHECK(Parameter->GetResolvedQualType().IsReference());
		CHECK_FALSE(Use->GetExpressionQualType().IsReference());
		CHECK(Use->GetExpressionQualType().IsConst());
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.DeferredInitializerMustBeMaterializedBeforeSealing", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Variable = Context.Create<AS_NAMESPACE_QUALIFIER asCVarDecl>(
			AS_NAMESPACE_QUALIFIER asEDeclKind::Var, TEXT("Value"), Range(Source, 0, 9));
		CHECK(Variable->SetResolvedType(
			Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32)));
		CHECK(Variable->SetDeferredInitializerRange(Range(Source, 6, 9)));

		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Result;
		CHECK_FALSE(Context.VerifyAndSeal(Variable, Result));
		CHECK(Result.Status == (AS_NAMESPACE_QUALIFIER asEASTVerificationStatus::InvalidPayload));
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.NullLiteralRequiresAContextualHandleType", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Result;

		AS_NAMESPACE_QUALIFIER asCASTContext InvalidContext(Source);
		auto* Invalid = InvalidContext.Create<AS_NAMESPACE_QUALIFIER asCNullPtrLiteral>(
			Range(Source, 0, 4));
		CHECK(Invalid->SetExpressionSemantics(
			InvalidContext.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32),
			AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		CHECK_FALSE(InvalidContext.VerifyAndSeal(Invalid, Result));
		CHECK(Result.Status == (AS_NAMESPACE_QUALIFIER asEASTVerificationStatus::InvalidPayload));

		AS_NAMESPACE_QUALIFIER asCASTContext ValidContext(Source);
		auto& Registry = ValidContext.GetTypeContext()->GetIdentityRegistry();
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Declaration;
		Declaration.StableScope = TEXT("ast-null");
		Declaration.Name = TEXT("Object");
		Declaration.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Class;
		AS_NAMESPACE_QUALIFIER asSStableKey DeclarationKey;
		CHECK(Registry.InternNominalType(Declaration, DeclarationKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor UseDescriptor;
		UseDescriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Nominal;
		UseDescriptor.Declaration = DeclarationKey;
		AS_NAMESPACE_QUALIFIER asSStableKey UseKey;
		CHECK(Registry.InternTypeUse(UseDescriptor, UseKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		auto* ObjectType = ValidContext.GetNominalType(DeclarationKey, UseKey);
		AS_NAMESPACE_QUALIFIER asCQualType HandleType;
		CHECK(AS_NAMESPACE_QUALIFIER asCQualType::TryCreate(
			ObjectType, AS_NAMESPACE_QUALIFIER asETypeQualifiers::Handle, HandleType));
		auto* Valid = ValidContext.Create<AS_NAMESPACE_QUALIFIER asCNullPtrLiteral>(
			Range(Source, 0, 4));
		CHECK(Valid->SetExpressionQualType(
			HandleType, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		CHECK(ValidContext.VerifyAndSeal(Valid, Result));
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.VerifierRejectsMalformedRecursiveTypeSyntax", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Result;
		AS_NAMESPACE_QUALIFIER asCASTContext CastContext(Source);
		auto* Type = CastContext.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		auto* Operand = CastContext.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(
			1, Range(Source, 0, 1));
		Operand->SetExpressionSemantics(Type, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue);
		AS_NAMESPACE_QUALIFIER asSTypeSyntax ArgumentSyntax;
		ArgumentSyntax.NameParts = {TEXT("int")};
		ArgumentSyntax.ComponentRanges = {Range(Source, 11, 14)};
		ArgumentSyntax.Range = Range(Source, 11, 14);
		AS_NAMESPACE_QUALIFIER asSTypeSyntax CastSyntax;
		CastSyntax.NameParts = {TEXT("Box")};
		CastSyntax.ComponentRanges = {Range(Source, 0, 3)};
		CastSyntax.GenericArguments = {MoveTemp(ArgumentSyntax)};
		CastSyntax.Range = Range(Source, 0, 10);
		auto* Cast = CastContext.Create<AS_NAMESPACE_QUALIFIER asCExplicitCastExpr>(
			Operand, MoveTemp(CastSyntax), Range(Source, 0, 14));
		Cast->SetExpressionSemantics(Type, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue);
		CHECK_FALSE(CastContext.VerifyAndSeal(Cast, Result));
		CHECK(Result.Status == (AS_NAMESPACE_QUALIFIER asEASTVerificationStatus::InvalidPayload));
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.ReferenceBindingCannotMasqueradeAsAnArbitraryImplicitCast", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Int = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		auto* Operand = Context.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(
			1, Range(Source, 0, 1));
		CHECK(Operand->SetExpressionSemantics(
			Int, AS_NAMESPACE_QUALIFIER asEValueCategory::LValue));
		AS_NAMESPACE_QUALIFIER asCQualType ReferenceType;
		CHECK(AS_NAMESPACE_QUALIFIER asCQualType::TryCreate(
			Int, AS_NAMESPACE_QUALIFIER asETypeQualifiers::Reference, ReferenceType));
		auto* Cast = Context.Create<AS_NAMESPACE_QUALIFIER asCImplicitCastExpr>(
			Operand, AS_NAMESPACE_QUALIFIER asEImplicitConversionKind::ReferenceBinding,
			Range(Source, 0, 1));
		CHECK(Cast->SetExpressionQualType(
			ReferenceType, AS_NAMESPACE_QUALIFIER asEValueCategory::LValue));
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Result;
		CHECK_FALSE(Context.VerifyAndSeal(Cast, Result));
		CHECK(Result.Status == (AS_NAMESPACE_QUALIFIER asEASTVerificationStatus::InvalidPayload));
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.VerifierRejectsDuplicateCallArgumentSourceOrdinals", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Result;
		AS_NAMESPACE_QUALIFIER asCASTContext CallContext(Source);
		auto* Int = CallContext.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		AS_NAMESPACE_QUALIFIER asCQualType IntType;
		CHECK(AS_NAMESPACE_QUALIFIER asCQualType::TryCreate(
			Int, AS_NAMESPACE_QUALIFIER asETypeQualifiers::None, IntType));
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Signature;
		Signature.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Callable;
		Signature.ReturnType = Int->GetStableIdentity();
		Signature.Parameters = {
			{Int->GetStableIdentity(), AS_NAMESPACE_QUALIFIER asEParameterPassingMode::Value},
			{Int->GetStableIdentity(), AS_NAMESPACE_QUALIFIER asEParameterPassingMode::Value}};
		AS_NAMESPACE_QUALIFIER asSStableKey SignatureKey;
		CHECK(CallContext.GetTypeContext()->GetIdentityRegistry().InternTypeUse(
				Signature, SignatureKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		auto* FunctionType = CallContext.GetFunctionType(
			IntType, TArray<AS_NAMESPACE_QUALIFIER asCQualType>{IntType, IntType}, SignatureKey);
		auto* Function = CallContext.Create<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(
			TEXT("F"), Range(Source, 0, 1));
		auto* Callee = CallContext.Create<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(
			Function, Range(Source, 0, 1));
		Callee->SetExpressionSemantics(FunctionType, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue);
		auto* Call = CallContext.Create<AS_NAMESPACE_QUALIFIER asCCallExpr>(
			Callee, Range(Source, 0, 15));
		for (int32 Offset : {2, 4})
		{
			auto* Argument = CallContext.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(
				Offset, Range(Source, Offset, Offset + 1));
			Argument->SetExpressionSemantics(Int, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue);
			Call->AddArgument(Argument);
		}
		CHECK(Call->SetArgumentSourceOrdinals({0, 0}));
		Call->SetExpressionSemantics(Int, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue);
		CHECK_FALSE(CallContext.VerifyAndSeal(Call, Result));
		CHECK(Result.Status == (AS_NAMESPACE_QUALIFIER asEASTVerificationStatus::InvalidPayload));
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.VerifierRejectsMissingCallArgumentSourceMapping", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Type = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		AS_NAMESPACE_QUALIFIER asCQualType IntType;
		CHECK(AS_NAMESPACE_QUALIFIER asCQualType::TryCreate(
			Type, AS_NAMESPACE_QUALIFIER asETypeQualifiers::None, IntType));
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Signature;
		Signature.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Callable;
		Signature.ReturnType = Type->GetStableIdentity();
		Signature.Parameters = {{Type->GetStableIdentity(),
			AS_NAMESPACE_QUALIFIER asEParameterPassingMode::Value}};
		AS_NAMESPACE_QUALIFIER asSStableKey SignatureKey;
		CHECK(Context.GetTypeContext()->GetIdentityRegistry().InternTypeUse(
				Signature, SignatureKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		auto* FunctionType = Context.GetFunctionType(
			IntType, TArray<AS_NAMESPACE_QUALIFIER asCQualType>{IntType}, SignatureKey);
		auto* Function = Context.Create<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(
			TEXT("F"), Range(Source, 0, 1));
		auto* Callee = Context.Create<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(
			Function, Range(Source, 0, 1));
		auto* Argument = Context.Create<AS_NAMESPACE_QUALIFIER asCIntegerLiteral>(
			1, Range(Source, 2, 3));
		auto* Call = Context.Create<AS_NAMESPACE_QUALIFIER asCCallExpr>(
			Callee, Range(Source, 0, 4));
		CHECK(Callee->SetExpressionSemantics(
			FunctionType, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		CHECK(Argument->SetExpressionSemantics(
			Type, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		CHECK(Call->AddArgument(Argument));
		CHECK(Call->SetExpressionSemantics(
			Type, AS_NAMESPACE_QUALIFIER asEValueCategory::PRValue));
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Result;
		CHECK_FALSE(Context.VerifyAndSeal(Call, Result));
		CHECK(Result.Status == (AS_NAMESPACE_QUALIFIER asEASTVerificationStatus::InvalidPayload));
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.TypeAliasProjectsAuthoredSyntaxAndSemanticTargetWithoutOwningTheType", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Int = Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		AS_NAMESPACE_QUALIFIER asSTypeSyntax Syntax;
		Syntax.NameParts = {TEXT("int")};
		Syntax.ComponentRanges = {Range(Source, 0, 3)};
		Syntax.Range = Range(Source, 0, 3);
		auto* Alias = Context.Create<AS_NAMESPACE_QUALIFIER asCTypeAliasDecl>(
			TEXT("Count"), MoveTemp(Syntax), Range(Source, 0, 10));
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor;
		Descriptor.StableScope = TEXT("ast-alias");
		Descriptor.Name = TEXT("Count");
		Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Typedef;
		AS_NAMESPACE_QUALIFIER asSStableKey AliasKey;
		CHECK(Context.GetTypeContext()->GetIdentityRegistry().InternNominalType(
				Descriptor, AliasKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Alias->SetStableIdentity(AliasKey));
		CHECK(Alias->SetResolvedAliasedType(Int));
		CHECK(Alias->SetAccess(AS_NAMESPACE_QUALIFIER asEAccessSpecifier::Private));

		TArray<const AS_NAMESPACE_QUALIFIER asCASTNode*> Children;
		TArray<AS_NAMESPACE_QUALIFIER asSASTSemanticTypeReference> Semantic;
		CHECK(AS_NAMESPACE_QUALIFIER asCASTVisitor::CollectOwningChildren(*Alias, Children));
		CHECK(Children.Num() == 0);
		CHECK(AS_NAMESPACE_QUALIFIER asCASTVisitor::CollectSemanticTypeReferences(*Alias, Semantic));
		CHECK(Semantic.Num() == 1);
		CHECK(Semantic[0].Kind == (AS_NAMESPACE_QUALIFIER asEASTSemanticTypeReferenceKind::AliasedType));
		CHECK(Semantic[0].Type.GetType() == Int);

		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Verification;
		CHECK(Context.VerifyAndSeal(Alias, Verification));
		AS_NAMESPACE_QUALIFIER asCASTProjection Projection;
		FString Error;
		CHECK(AS_NAMESPACE_QUALIFIER asCASTProjection::Build(Context, Alias, Projection, Error));
		CHECK(Projection.GetRecords().Num() == 1);
		const auto& Record = Projection.GetRecords()[0];
		CHECK(Record.Declaration.bPresent);
		CHECK(Record.Declaration.Access == (AS_NAMESPACE_QUALIFIER asEAccessSpecifier::Private));
		const auto* Payload = Record.TryGetPayload<AS_NAMESPACE_QUALIFIER asSASTTypeAliasDeclPayload>();
		REQUIRE(Payload != nullptr);
		CHECK(Payload->Name == FString(TEXT("Count")));
		CHECK(Payload->TypeSyntax.Spelling == FString(TEXT("int")));
		CHECK(Record.SemanticReferences[0].Kind == (AS_NAMESPACE_QUALIFIER asEASTSemanticTypeReferenceKind::AliasedType));
		CHECK(Record.SemanticReferences[0].TypeIdentity == Int->GetStableIdentity());
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.VerifierRejectsUnknownRecordModifierBits", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		auto* Record = Context.Create<AS_NAMESPACE_QUALIFIER asCRecordDecl>(
			TEXT("R"), Range(Source, 0, 10));
		CHECK(Record->SetModifiers(
			static_cast<AS_NAMESPACE_QUALIFIER asERecordModifiers>(0x80)));
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Result;
		CHECK_FALSE(Context.VerifyAndSeal(Record, Result));
		CHECK(Result.Status == (AS_NAMESPACE_QUALIFIER asEASTVerificationStatus::InvalidPayload));
	}

	TEST_CASE("AngelscriptCore.AST.ASTTraversal.VerifierRejectsQualifiedTypeAliasTargets", "[AST][ASTTraversal]")
	{
		auto Source = Snapshot();
		AS_NAMESPACE_QUALIFIER asCASTContext Context(Source);
		AS_NAMESPACE_QUALIFIER asSTypeSyntax Syntax;
		Syntax.NameParts = {TEXT("int")};
		Syntax.ComponentRanges = {Range(Source, 0, 3)};
		Syntax.Range = Range(Source, 0, 3);
		Syntax.bConst = true;
		auto* Alias = Context.Create<AS_NAMESPACE_QUALIFIER asCTypeAliasDecl>(
			TEXT("Count"), MoveTemp(Syntax), Range(Source, 0, 10));
		CHECK(Alias->SetResolvedAliasedType(
			Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32)));
		AS_NAMESPACE_QUALIFIER asSASTVerificationResult Result;
		CHECK_FALSE(Context.VerifyAndSeal(Alias, Result));
		CHECK(Result.Status == (AS_NAMESPACE_QUALIFIER asEASTVerificationStatus::InvalidPayload));
	}

}
