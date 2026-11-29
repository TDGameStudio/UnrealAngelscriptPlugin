#include "TestHarness.h"

#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_decl.h"
#include "frontend/AST/as_expr.h"
#include "frontend/AST/as_stmt.h"

#include <type_traits>


namespace TypedASTNodeTests
{
	static AS_NAMESPACE_QUALIFIER asCSourceRange Range(asUINT Begin, asUINT End)
	{
		return AS_NAMESPACE_QUALIFIER asCSourceRange(
			AS_NAMESPACE_QUALIFIER asCSourceLocation(7, AS_NAMESPACE_QUALIFIER asCSourceFileID(1), Begin),
			AS_NAMESPACE_QUALIFIER asCSourceLocation(7, AS_NAMESPACE_QUALIFIER asCSourceFileID(1), End));
	}

	TEST_CASE("AngelscriptCore.AST.ASTTypedNodes.ConcreteDeclsExposeOnlyTheirPayload", "[AST][ASTTypedNodes]")
	{
		AS_NAMESPACE_QUALIFIER asCFunctionDecl Function(TEXT("Compute"), Range(10, 30));
		AS_NAMESPACE_QUALIFIER asCVarDecl Parameter(AS_NAMESPACE_QUALIFIER asEDeclKind::ParmVar, TEXT("Value"), Range(18, 23));
		Function.AddParameter(&Parameter);
		Function.SetDeferredBodyRange(Range(24, 30));

		CHECK(Function.GetName() == FString(TEXT("Compute")));
		CHECK(Function.GetParameters().Num() == 1);
		CHECK(Function.HasDeferredBody());
		CHECK(Function.GetKind() == (AS_NAMESPACE_QUALIFIER asEDeclKind::Function));
	}

	TEST_CASE("AngelscriptCore.AST.ASTTypedNodes.DeclContextIsOrthogonalToDeclKind", "[AST][ASTTypedNodes]")
	{
		AS_NAMESPACE_QUALIFIER asCNamespaceDecl Namespace(TEXT("Gameplay"), Range(0, 40));
		AS_NAMESPACE_QUALIFIER asCRecordDecl Record(TEXT("Actor"), Range(5, 35));
		AS_NAMESPACE_QUALIFIER asCVarDecl Field(AS_NAMESPACE_QUALIFIER asEDeclKind::Var, TEXT("Health"), Range(12, 20));
		Namespace.AddDecl(&Record);
		Record.AddDecl(&Field);

		CHECK(Namespace.GetDecls().Num() == 1);
		CHECK(Record.Lookup(TEXT("Health")).Num() == 1);
		CHECK(Field.GetDeclContext() == &Record);
	}

	TEST_CASE("AngelscriptCore.AST.ASTTypedNodes.ExpressionsFollowValueStatementLineage", "[AST][ASTTypedNodes]")
	{
		static_assert(std::is_base_of_v<AS_NAMESPACE_QUALIFIER asCStmt, AS_NAMESPACE_QUALIFIER asCValueStmt>);
		static_assert(std::is_base_of_v<AS_NAMESPACE_QUALIFIER asCValueStmt, AS_NAMESPACE_QUALIFIER asCExpr>);
		static_assert(std::is_base_of_v<AS_NAMESPACE_QUALIFIER asCExpr, AS_NAMESPACE_QUALIFIER asCIntegerLiteral>);
		AS_NAMESPACE_QUALIFIER asCIntegerLiteral Literal(42, Range(1, 3));
		AS_NAMESPACE_QUALIFIER asCStmt* Statement = &Literal;
		CHECK(Statement->GetKind() == (AS_NAMESPACE_QUALIFIER asEStmtKind::IntegerLiteral));
		CHECK(Literal.GetValue() == static_cast<int64>(42));
	}

	TEST_CASE("AngelscriptCore.AST.ASTTypedNodes.ConcreteStatementsRetainOrderedChildren", "[AST][ASTTypedNodes]")
	{
		AS_NAMESPACE_QUALIFIER asCIntegerLiteral Condition(1, Range(3, 4));
		AS_NAMESPACE_QUALIFIER asCReturnStmt ThenBranch(&Condition, Range(5, 12));
		AS_NAMESPACE_QUALIFIER asCIfStmt If(&Condition, &ThenBranch, nullptr, Range(0, 12));
		CHECK(If.GetCondition() == &Condition);
		CHECK(If.GetThen() == &ThenBranch);
		CHECK(If.GetElse() == nullptr);
	}

	TEST_CASE("AngelscriptCore.AST.ASTTypedNodes.CheckedCastsRejectWrongFamiliesAndKinds", "[AST][ASTTypedNodes]")
	{
		AS_NAMESPACE_QUALIFIER asCVarDecl Variable(AS_NAMESPACE_QUALIFIER asEDeclKind::Var, TEXT("Count"), Range(0, 5));
		AS_NAMESPACE_QUALIFIER asCIntegerLiteral Literal(3, Range(6, 7));
		CHECK(AS_NAMESPACE_QUALIFIER isa<AS_NAMESPACE_QUALIFIER asCVarDecl>(&Variable));
		CHECK(AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCFunctionDecl>(&Variable) == nullptr);
		CHECK(AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCDecl>(&Literal) == nullptr);
		CHECK(AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCExpr>(&Literal) == &Literal);
	}

	TEST_CASE("AngelscriptCore.AST.ASTTypedNodes.RepresentativeNodesDoNotCarryUniversalWidePayload", "[AST][ASTTypedNodes]")
	{
		CHECK(sizeof(AS_NAMESPACE_QUALIFIER asCIntegerLiteral) <= 64);
		CHECK(sizeof(AS_NAMESPACE_QUALIFIER asCReturnStmt) <= 64);
		CHECK(sizeof(AS_NAMESPACE_QUALIFIER asCVarDecl) <= 160);
	}

}
