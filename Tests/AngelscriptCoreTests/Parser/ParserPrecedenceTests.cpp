#include "TestHarness.h"

#include "NativeEngineTestSupport.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/Parser/as_parser.h"

namespace
{
using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;

AS_NAMESPACE_QUALIFIER asCExpr* ReturnExpr(const FSessionRun& Run)
{
	auto* Body = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Run.Function(TEXT("F"))->GetBody());
	auto* Return = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body->GetStatements().Last());
	return Return ? Return->GetValue() : nullptr;
}
}

TEST_CASE("AngelscriptCore.Parser.ParserPrecedence.AddRootHasMultiplyOnTheRight", "[Parser][ParserPrecedence]")
{
	const FString Source = TEXT("int F(int A){ return A + 2 * 3; }");
	FSessionRun Run({{TEXT("AddMul.as"), Source}});
	asCParser Parser(Run.Session->GetSema());
	(void)Parser;
	REQUIRE(Run.ResolveDeclarations());
	REQUIRE(Run.Session->AnalyzeBodies(1));
	auto* Add = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCBinaryOperator>(ReturnExpr(Run));
	REQUIRE(Add != nullptr);
	CHECK(Add->GetOperator() == AS_NAMESPACE_QUALIFIER asEBinaryOperator::Add);
	auto* Multiply = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCBinaryOperator>(Add->GetRight());
	REQUIRE(Multiply != nullptr);
	CHECK(Multiply->GetOperator() == AS_NAMESPACE_QUALIFIER asEBinaryOperator::Multiply);
	CHECK(Add->GetOperatorRange().Begin.ByteOffset == static_cast<asUINT>(Source.Find(TEXT("+"))));
	CHECK(Add->GetOperatorRange().Length() == asUINT(1));
	CHECK(Multiply->GetOperatorRange().Begin.ByteOffset == static_cast<asUINT>(Source.Find(TEXT("*"))));
	CHECK(Multiply->GetOperatorRange().Length() == asUINT(1));
	CHECK(AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(Add->GetLeft()) != nullptr);
}

TEST_CASE("AngelscriptCore.Parser.ParserPrecedence.ParenthesizedAddHasMultiplyRoot", "[Parser][ParserPrecedence]")
{
	const FString Source = TEXT("int F(int A){ return (A + 2) * 3; }");
	FSessionRun Run({{TEXT("ParenMul.as"), Source}});
	asCParser Parser(Run.Session->GetSema());
	(void)Parser;
	REQUIRE(Run.ResolveDeclarations());
	REQUIRE(Run.Session->AnalyzeBodies(1));
	auto* Multiply = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCBinaryOperator>(ReturnExpr(Run));
	REQUIRE(Multiply != nullptr);
	CHECK(Multiply->GetOperator() == AS_NAMESPACE_QUALIFIER asEBinaryOperator::Multiply);
	auto* Paren = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCParenExpr>(Multiply->GetLeft());
	REQUIRE(Paren != nullptr);
	auto* Add = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCBinaryOperator>(Paren->GetSubExpr());
	REQUIRE(Add != nullptr);
	CHECK(Add->GetOperator() == AS_NAMESPACE_QUALIFIER asEBinaryOperator::Add);
	CHECK(Multiply->GetOperatorRange().Begin.ByteOffset == static_cast<asUINT>(Source.Find(TEXT("*"))));
	CHECK(Add->GetOperatorRange().Begin.ByteOffset == static_cast<asUINT>(Source.Find(TEXT("+"))));
}
