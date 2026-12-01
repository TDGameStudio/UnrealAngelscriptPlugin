#include "TestHarness.h"
#include "NativeEngineTestSupport.h"

#include "as_builder.h"
#include "frontend/Basic/as_diagnostics.h"
#include "frontend/Basic/as_verify_diagnostic_consumer.h"
#include "frontend/Sema/as_ast_checks.h"

#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Policies/PrettyJsonPrintPolicy.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace SyntaxMatrixPrivate
{
	struct FMatrixCase
	{
		const TCHAR* Name;
		const TCHAR* Source;
		AS_NAMESPACE_QUALIFIER asEBuilderStage TargetStage;
		asUINT ExpectedID;
		const TCHAR* ExpectedHeaderPart;
		const TCHAR* ExpectedAdvicePart;
	};

	static void VerifyCase(const FMatrixCase& Case)
	{
		AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
		Options.StableScope = Case.Name;
		AS_NAMESPACE_QUALIFIER asCBuilder Builder(
			AngelscriptNativeEngineTest::MakeSourceList(Case.Name, Case.Source),
			Options);
		Builder.RunThrough(Case.TargetStage);

		const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Result =
			Builder.CaptureDiagnosticResult();
		const AS_NAMESPACE_QUALIFIER asCDiagnosticRenderer Renderer;
		const FString Rendered = Renderer.FormatAllClang(*Result);

		INFO("Case: " << TCHAR_TO_UTF8(Case.Name) << "\nRendered:\n" << TCHAR_TO_UTF8(*Rendered));
		REQUIRE(Result->GetVisibleGroups().Num() >= 1);

		bool bFoundExpectedId = false;
		for (const AS_NAMESPACE_QUALIFIER asSDiagnosticGroup& Group : Result->GetVisibleGroups())
		{
			if (Group.Primary.DiagnosticID == Case.ExpectedID)
			{
				bFoundExpectedId = true;
				break;
			}
		}
		CHECK(bFoundExpectedId);
		CHECK(Rendered.Contains(Case.ExpectedHeaderPart));
		CHECK(Rendered.Contains(TEXT("^")));
		CHECK(Rendered.Contains(TEXT(" | ")));
		if (Case.ExpectedAdvicePart != nullptr && Case.ExpectedAdvicePart[0] != TEXT('\0'))
		{
			CHECK(Rendered.Contains(TEXT("help: ")));
			CHECK(Rendered.Contains(Case.ExpectedAdvicePart));
		}
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.SyntaxMatrix.LexerErrorsWithAdvice", "[Diagnostics][SyntaxMatrix]")
{
	const SyntaxMatrixPrivate::FMatrixCase Cases[] = {
		{
			TEXT("Lex_UnterminatedString.as"),
			TEXT("void F() { FString S = \"hello;\n}\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::Lexed,
			1005,
			TEXT("error[AS1005]: unterminated string"),
			TEXT("close the string literal")
		},
		{
			TEXT("Lex_UnterminatedBlockComment.as"),
			TEXT("void F() { /* never closed\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::Lexed,
			1006,
			TEXT("error[AS1006]: unterminated block comment"),
			TEXT("close the block comment with '*/'")
		},
	};

	for (const SyntaxMatrixPrivate::FMatrixCase& Case : Cases)
	{
		SyntaxMatrixPrivate::VerifyCase(Case);
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.SyntaxMatrix.PreprocessorErrorsWithAdvice", "[Diagnostics][SyntaxMatrix]")
{
	const SyntaxMatrixPrivate::FMatrixCase Cases[] = {
		{
			TEXT("PP_UnknownFlag.as"),
			TEXT("#if UNKNOWN_MY_FLAG\nvoid F() {}\n#endif\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed,
			2001,
			TEXT("error[AS2001]: unknown preprocessor flag 'UNKNOWN_MY_FLAG'"),
			TEXT("PreprocessorFlags")
		},
		{
			TEXT("PP_UnexpectedElif.as"),
			TEXT("#elif EDITOR\nvoid F() {}\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed,
			2003,
			TEXT("error[AS2003]: unexpected #elif"),
			TEXT("paired with an opening '#if'")
		},
		{
			TEXT("PP_UnexpectedElse.as"),
			TEXT("#else\nvoid F() {}\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed,
			2004,
			TEXT("error[AS2004]: unexpected #else"),
			TEXT("paired with an opening '#if'")
		},
		{
			TEXT("PP_UnexpectedEndif.as"),
			TEXT("#endif\nvoid F() {}\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed,
			2005,
			TEXT("error[AS2005]: unexpected #endif"),
			TEXT("paired with an opening '#if'")
		},
		{
			TEXT("PP_MissingEndif.as"),
			TEXT("#if !UNKNOWN_NEVER\nvoid F() {}\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed,
			2008,
			TEXT("error[AS2008]: missing #endif"),
			TEXT("matching '#endif'")
		},
		{
			TEXT("PP_UnsupportedInclude.as"),
			TEXT("#include \"Other.as\"\nvoid F() {}\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed,
			2014,
			TEXT("error[AS2014]: unsupported #include"),
			TEXT("does not use '#include'")
		},
	};

	for (const SyntaxMatrixPrivate::FMatrixCase& Case : Cases)
	{
		SyntaxMatrixPrivate::VerifyCase(Case);
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.SyntaxMatrix.DeclarationAndAnnotationSyntax", "[Diagnostics][SyntaxMatrix]")
{
	const SyntaxMatrixPrivate::FMatrixCase Cases[] = {
		{
			TEXT("Decl_RemovedAsset.as"),
			TEXT("class A { asset MyMesh of UStaticMesh; }\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsCollected,
			3004,
			TEXT("error[AS3004]: removed asset syntax"),
			TEXT("UPROPERTY()")
		},
		{
			TEXT("Decl_RemovedImport.as"),
			TEXT("import void Foo() from \"Other\";\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsCollected,
			3005,
			TEXT("error[AS3005]: removed import syntax"),
			TEXT("discovered automatically")
		},
		{
			TEXT("Decl_AnnotationNeedsParens.as"),
			TEXT("UCLASS\nclass A {}\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsCollected,
			3103,
			TEXT("error[AS3103]: annotation requires parentheses"),
			TEXT("UPROPERTY()")
		},
		{
			TEXT("Decl_EnumSeparator.as"),
			TEXT("enum EColor { Red Blue }\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsCollected,
			3113,
			TEXT("error[AS3113]: expected ',' or '}' after enumerator"),
			TEXT("separate enum entries")
		},
		{
			TEXT("Decl_TypeAliasMissingSemi.as"),
			TEXT("typedef int MyInt\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsCollected,
			3141,
			TEXT("error[AS3141]: expected ';' after type alias"),
			TEXT("trailing ';'")
		},
	};

	for (const SyntaxMatrixPrivate::FMatrixCase& Case : Cases)
	{
		SyntaxMatrixPrivate::VerifyCase(Case);
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.SyntaxMatrix.ExpressionAndCastSyntax", "[Diagnostics][SyntaxMatrix]")
{
	const SyntaxMatrixPrivate::FMatrixCase Cases[] = {
		{
			TEXT("Expr_CastMissingAngle.as"),
			TEXT("void F(int X) { Cast<int(X); }\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed,
			3106,
			TEXT("error[AS3106]: expected '>' after cast type"),
			TEXT("Cast<AMyActor>(Obj)")
		},
		{
			TEXT("Expr_ConditionalMissingColon.as"),
			TEXT("int F(bool B) { return B ? 1; }\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed,
			3110,
			TEXT("error[AS3110]: expected ':' in conditional"),
			TEXT("condition ? trueExpr : falseExpr")
		},
		{
			TEXT("Expr_ParenMissingClose.as"),
			TEXT("int F(int A) { return (A + 1; }\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed,
			3139,
			TEXT("error[AS3139]: expected ')' after expression"),
			TEXT("matching ')'")
		},
		{
			TEXT("Expr_QualifiedMissingComponent.as"),
			TEXT("void F() { Math:: ; }\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed,
			3140,
			TEXT("error[AS3140]: expected name after '::'"),
			TEXT("Namespace::Symbol")
		},
		{
			TEXT("Expr_CallTrailingComma.as"),
			TEXT("void G(int A) {}\nvoid F() { G(1, ); }\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed,
			3105,
			TEXT("error[AS3105]: trailing comma in call"),
			TEXT("remove the trailing ','")
		},
	};

	for (const SyntaxMatrixPrivate::FMatrixCase& Case : Cases)
	{
		SyntaxMatrixPrivate::VerifyCase(Case);
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.SyntaxMatrix.StatementAndControlFlowSyntax", "[Diagnostics][SyntaxMatrix]")
{
	const SyntaxMatrixPrivate::FMatrixCase Cases[] = {
		{
			TEXT("Stmt_BreakMissingSemi.as"),
			TEXT("void F() { while (true) { break } }\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed,
			3203,
			TEXT("error[AS3203]: expected ';' after break"),
			TEXT("trailing ';'")
		},
		{
			TEXT("Stmt_ContinueMissingSemi.as"),
			TEXT("void F() { while (true) { continue } }\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed,
			3204,
			TEXT("error[AS3204]: expected ';' after continue"),
			TEXT("trailing ';'")
		},
		{
			TEXT("Stmt_DoMissingWhile.as"),
			TEXT("void F() { do { int A = 1; } }\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed,
			3206,
			TEXT("error[AS3206]: expected 'while' after do body"),
			TEXT("while (condition);")
		},
		{
			TEXT("Stmt_FallthroughOutsideSwitch.as"),
			TEXT("void F() { fallthrough; }\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed,
			3208,
			TEXT("error[AS3208]: fallthrough is only valid inside switch"),
			TEXT("only valid inside a 'switch'")
		},
		{
			TEXT("Stmt_LocalMissingSemi.as"),
			TEXT("void F() { int X = 1 }\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed,
			3221,
			TEXT("error[AS3221]: expected ';' after local declaration"),
			TEXT("trailing ';'")
		},
		{
			TEXT("Stmt_ReturnMissingSemi.as"),
			TEXT("int F() { return 1 }\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed,
			3235,
			TEXT("error[AS3235]: expected ';' after return"),
			TEXT("trailing ';'")
		},
		{
			TEXT("Stmt_SwitchMissingBrace.as"),
			TEXT("void F(int X) { switch (X) case 1: break; }\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed,
			3239,
			TEXT("error[AS3239]: expected '{' after switch"),
			TEXT("wrap the block body")
		},
		{
			TEXT("Stmt_SwitchLabelOutsideSwitch.as"),
			TEXT("void F() { case 1: break; }\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed,
			3238,
			TEXT("error[AS3238]: case or default outside switch"),
			TEXT("only valid inside a 'switch'")
		},
		{
			TEXT("Stmt_UnbalancedFunctionBraces.as"),
			TEXT("void F() { if (true) { int X = 1; }\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsCollected,
			3144,
			TEXT("error[AS3144]: malformed declaration"),
			TEXT("braces '{ ... }'")
		},
	};

	for (const SyntaxMatrixPrivate::FMatrixCase& Case : Cases)
	{
		SyntaxMatrixPrivate::VerifyCase(Case);
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.SyntaxMatrix.SemanticAndExpensiveTickCheck", "[Diagnostics][SyntaxMatrix][StaticCheck]")
{
	const SyntaxMatrixPrivate::FMatrixCase SemCases[] = {
		{
			TEXT("Sem_InheritanceCycle.as"),
			TEXT("class A : B {}\nclass B : A {}\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved,
			4406,
			TEXT("error[AS4406]: inheritance cycle"),
			TEXT("circular base-class")
		},
		{
			TEXT("Sem_IncompatibleReturn.as"),
			TEXT("struct S {}\nint F() { S V; return V; }\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed,
			4421,
			TEXT("error[AS4421]: incompatible return value"),
			TEXT("expression type matches")
		},
		{
			TEXT("Sem_UnresolvedCall.as"),
			TEXT("void F() { NoSuchFunc(1, 2); }\n"),
			AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed,
			4424,
			TEXT("error[AS4424]: unresolved call 'NoSuchFunc'"),
			TEXT("available overloads")
		},
	};

	for (const SyntaxMatrixPrivate::FMatrixCase& Case : SemCases)
	{
		SyntaxMatrixPrivate::VerifyCase(Case);
	}

	// Verify AS8006 ExpensiveCallInTick check + help advice via VerifyDiagnosticConsumer.
	const FString TickSource = TEXT(
		"void GetAllActorsOfClass() {}\n"
		"class AMyActor\n"
		"{\n"
		"\tvoid Tick(float DeltaSeconds)\n"
		"\t{\n"
		"\t\tGetAllActorsOfClass(); // expected-warning[AS8006] {{potentially expensive call 'GetAllActorsOfClass' inside 'Tick'}}\n"
		"\t}\n"
		"}\n");

	AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
	Options.StableScope = TEXT("ExpensiveTickCheckTest");
	AS_NAMESPACE_QUALIFIER asCBuilder Builder(
		AngelscriptNativeEngineTest::MakeSourceList(TEXT("TickAudit.as"), TickSource),
		Options);
	REQUIRE(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::ASTVerified));
	REQUIRE(Builder.GetCompilationSession() != nullptr);

	AS_NAMESPACE_QUALIFIER asCASTCheckRunner Runner;
	Runner.AddDefaultAICodeChecks();
	REQUIRE(Runner.Run(
		*Builder.GetCompilationSession(),
		Builder.GetCompilationSession()->GetDiagnosticsEngine()));

	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Result =
		Builder.CaptureDiagnosticResult();
	AS_NAMESPACE_QUALIFIER asCVerifyDiagnosticConsumer Verifier;
	Verifier.HandleDiagnosticResult(*Result);
	INFO(TCHAR_TO_UTF8(*Verifier.FormatReport()));
	CHECK(Verifier.Passed());

	const AS_NAMESPACE_QUALIFIER asCDiagnosticRenderer Renderer;
	const FString Rendered = Renderer.FormatAllClang(*Result);
	CHECK(Rendered.Contains(TEXT("warning[AS8006][-Wunreal]")));
	CHECK(Rendered.Contains(TEXT("help: cache the lookup in BeginPlay")));
}

TEST_CASE("AngelscriptCore.Diagnostics.SyntaxMatrix.ExportShowcaseData", "[.showcase]")
{
	struct FShowcaseSpec
	{
		const TCHAR* Category;
		const TCHAR* Title;
		const TCHAR* FileName;
		const TCHAR* Source;
		AS_NAMESPACE_QUALIFIER asEBuilderStage TargetStage;
		bool bRunAIChecks;
	};

	const FShowcaseSpec Specs[] = {
		// ── Lexer (1xxx) ──
		{ TEXT("Lexer"), TEXT("非法 Unicode 标识符 (AS1002)"), TEXT("Lex_UnicodeIdent.as"),
		  TEXT("void Heal()\n{\n\tint 当前血量 = 100;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::Lexed, false },
		{ TEXT("Lexer"), TEXT("非法字符 (AS1004)"), TEXT("Lex_UnexpectedChar.as"),
		  TEXT("void Run()\n{\n\tint X = `bad;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::Lexed, false },
		{ TEXT("Lexer"), TEXT("未闭合字符串 (AS1005)"), TEXT("Lex_UnterminatedString.as"),
		  TEXT("void Greet()\n{\n\tFString Msg = \"Hello AngelScript;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::Lexed, false },
		{ TEXT("Lexer"), TEXT("未闭合块注释 (AS1006)"), TEXT("Lex_UnterminatedComment.as"),
		  TEXT("void Update()\n{\n\t/* TODO: finish calculation\n\tint X = 1;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::Lexed, false },

		// ── Preprocessor (2xxx) ──
		{ TEXT("Preprocessor"), TEXT("未知预处理标志 (AS2001)"), TEXT("PP_UnknownFlag.as"),
		  TEXT("#if ENABLE_MY_FEATURE\nvoid Run() {}\n#endif\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed, false },
		{ TEXT("Preprocessor"), TEXT("条件表达式格式错误 (AS2002)"), TEXT("PP_MalformedCond.as"),
		  TEXT("#if\nvoid Run() {}\n#endif\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed, false },
		{ TEXT("Preprocessor"), TEXT("孤立 #elif (AS2003)"), TEXT("PP_UnexpectedElif.as"),
		  TEXT("#elif EDITOR\nvoid Run() {}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed, false },
		{ TEXT("Preprocessor"), TEXT("孤立 #else (AS2004)"), TEXT("PP_UnexpectedElse.as"),
		  TEXT("#else\nvoid Run() {}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed, false },
		{ TEXT("Preprocessor"), TEXT("孤立 #endif (AS2005)"), TEXT("PP_UnexpectedEndif.as"),
		  TEXT("#endif\nvoid Run() {}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed, false },
		{ TEXT("Preprocessor"), TEXT("#else 后出现 #elif (AS2006)"), TEXT("PP_ElifAfterElse.as"),
		  TEXT("#if !UNKNOWN_A\nvoid A() {}\n#else\nvoid B() {}\n#elif !UNKNOWN_B\nvoid C() {}\n#endif\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed, false },
		{ TEXT("Preprocessor"), TEXT("重复 #else (AS2007)"), TEXT("PP_DuplicateElse.as"),
		  TEXT("#if !UNKNOWN_A\nvoid A() {}\n#else\nvoid B() {}\n#else\nvoid C() {}\n#endif\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed, false },
		{ TEXT("Preprocessor"), TEXT("缺少 #endif (AS2008)"), TEXT("PP_MissingEndif.as"),
		  TEXT("#if !UNKNOWN_NEVER\nvoid Run() {}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed, false },
		{ TEXT("Preprocessor"), TEXT("不支持的预处理指令 (AS2009)"), TEXT("PP_UnsupportedDir.as"),
		  TEXT("#pragma once\nvoid Run() {}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed, false },
		{ TEXT("Preprocessor"), TEXT("不支持 #include (AS2014)"), TEXT("PP_UnsupportedInclude.as"),
		  TEXT("#include \"PlayerActor.as\"\nvoid Run() {}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed, false },

		// ── Declarations & Annotations (30xx–31xx) ──
		{ TEXT("Syntax: Decl"), TEXT("已移除 asset 语法 (AS3004)"), TEXT("Decl_RemovedAsset.as"),
		  TEXT("class APlayer\n{\n\tasset HeroMesh of UStaticMesh;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsCollected, false },
		{ TEXT("Syntax: Decl"), TEXT("已移除 import 语法 (AS3005)"), TEXT("Decl_RemovedImport.as"),
		  TEXT("import void SpawnEnemy() from \"Combat\";\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsCollected, false },
		{ TEXT("Syntax: Decl"), TEXT("注解后缺少声明 (AS3102)"), TEXT("Decl_AnnotationNoDecl.as"),
		  TEXT("UPROPERTY()\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsCollected, false },
		{ TEXT("Syntax: Decl"), TEXT("注解缺少括号 (AS3103)"), TEXT("Decl_AnnotationParens.as"),
		  TEXT("UCLASS\nclass AEnemy\n{\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsCollected, false },
		{ TEXT("Syntax: Decl"), TEXT("枚举项缺少逗号或 '}' (AS3113)"), TEXT("Decl_EnumSeparator.as"),
		  TEXT("enum ETeam\n{\n\tRed\n\tBlue\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsCollected, false },
		{ TEXT("Syntax: Decl"), TEXT("枚举初始化缺少表达式 (AS3114)"), TEXT("Decl_EnumInitMissing.as"),
		  TEXT("enum ETeam { Red = }\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsCollected, false },
		{ TEXT("Syntax: Decl"), TEXT("typedef 缺少分号 (AS3141)"), TEXT("Decl_TypeAliasSemi.as"),
		  TEXT("typedef int FEntityId\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsCollected, false },
		{ TEXT("Syntax: Decl"), TEXT("未闭合注解括号 (AS3142)"), TEXT("Decl_UnterminatedAttr.as"),
		  TEXT("UPROPERTY(EditAnywhere\nint Health;\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsCollected, false },
		{ TEXT("Syntax: Decl"), TEXT("花括号不平衡 / 声明格式错误 (AS3144)"), TEXT("Decl_UnbalancedBraces.as"),
		  TEXT("void Broken()\n{\n\tif (true) { int X = 1;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsCollected, false },

		// ── Expressions & Cast (31xx) ──
		{ TEXT("Syntax: Expr"), TEXT("函数调用多余尾逗号 (AS3105)"), TEXT("Expr_TrailingComma.as"),
		  TEXT("void Apply(int A) {}\nvoid Run()\n{\n\tApply(42, );\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Expr"), TEXT("Cast 缺少闭合 '>' (AS3106)"), TEXT("Expr_CastMissingAngle.as"),
		  TEXT("void Inspect(int Obj)\n{\n\tCast<int(Obj);\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Expr"), TEXT("Cast 缺少操作数 (AS3107)"), TEXT("Expr_CastMissingOp.as"),
		  TEXT("void Inspect()\n{\n\tCast<int>();\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Expr"), TEXT("Cast 缺少 ')' (AS3108)"), TEXT("Expr_CastMissingParen.as"),
		  TEXT("void Inspect(int Obj)\n{\n\tCast<int>(Obj;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Expr"), TEXT("Cast 缺少目标类型 (AS3109)"), TEXT("Expr_CastNoTarget.as"),
		  TEXT("void Inspect(int Obj)\n{\n\tCast<>(Obj);\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Expr"), TEXT("三目运算符缺少 ':' (AS3110)"), TEXT("Expr_TernaryNoColon.as"),
		  TEXT("int Pick(bool bFlag)\n{\n\treturn bFlag ? 10;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Expr"), TEXT("三目运算符缺少假分支 (AS3111)"), TEXT("Expr_TernaryNoFalse.as"),
		  TEXT("int Pick(bool bFlag)\n{\n\treturn bFlag ? 10 : ;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Expr"), TEXT("二元运算符缺少右操作数 (AS3135)"), TEXT("Expr_MissingBinaryOp.as"),
		  TEXT("int Calc(int A)\n{\n\treturn A + ;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Expr"), TEXT("括号表达式缺少 ')' (AS3139)"), TEXT("Expr_ParenMissingClose.as"),
		  TEXT("int Calc(int A)\n{\n\treturn (A + 1;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Expr"), TEXT("'::' 后缺少名称 (AS3140)"), TEXT("Expr_QualifiedMissing.as"),
		  TEXT("void Run()\n{\n\tMath:: ;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },

		// ── Statements & Control Flow (32xx) ──
		{ TEXT("Syntax: Stmt"), TEXT("break 缺少分号 (AS3203)"), TEXT("Stmt_BreakNoSemi.as"),
		  TEXT("void Loop()\n{\n\twhile (true) { break }\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Stmt"), TEXT("continue 缺少分号 (AS3204)"), TEXT("Stmt_ContinueNoSemi.as"),
		  TEXT("void Loop()\n{\n\twhile (true) { continue }\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Stmt"), TEXT("default 后缺少 ':' (AS3205)"), TEXT("Stmt_DefaultNoColon.as"),
		  TEXT("void SwitchBad(int X)\n{\n\tswitch (X) { default break; }\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Stmt"), TEXT("do 后缺少 while (AS3206)"), TEXT("Stmt_DoNoWhile.as"),
		  TEXT("void Loop()\n{\n\tdo { int A = 1; }\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Stmt"), TEXT("switch 外部使用 fallthrough (AS3208)"), TEXT("Stmt_FallthroughOut.as"),
		  TEXT("void BadFlow()\n{\n\tfallthrough;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Stmt"), TEXT("for 缺少 '(' (AS3212)"), TEXT("Stmt_ForNoOpenParen.as"),
		  TEXT("void Loop()\n{\n\tfor int I = 0; I < 10; ++I) {}\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Stmt"), TEXT("局部变量声明缺少分号 (AS3221)"), TEXT("Stmt_LocalNoSemi.as"),
		  TEXT("void Compute()\n{\n\tint Health = 100\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Stmt"), TEXT("return 语句缺少分号 (AS3235)"), TEXT("Stmt_ReturnNoSemi.as"),
		  TEXT("int GetScore()\n{\n\treturn 99\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Stmt"), TEXT("switch 外部使用 case (AS3238)"), TEXT("Stmt_CaseOutside.as"),
		  TEXT("void Bad()\n{\n\tcase 1: break;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Stmt"), TEXT("switch 缺少 '{' (AS3239)"), TEXT("Stmt_SwitchNoBrace.as"),
		  TEXT("void Bad(int X)\n{\n\tswitch (X) case 1: break;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },

		// ── Semantics (4xxx) ──
		{ TEXT("Semantic"), TEXT("未解析标识符 (AS4003)"), TEXT("Sem_UnresolvedIdent.as"),
		  TEXT("void Heal()\n{\n\tint Current = MissingHealth;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Semantic"), TEXT("未知类型 (AS4004)"), TEXT("Sem_UnknownType.as"),
		  TEXT("NoSuchWeaponType EquippedWeapon;\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved, false },
		{ TEXT("Semantic"), TEXT("重复声明 (AS4005)"), TEXT("Sem_DuplicateDecl.as"),
		  TEXT("class AHero {}\nclass AHero {}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved, false },
		{ TEXT("Semantic"), TEXT("枚举除零错误 (AS4401)"), TEXT("Sem_EnumDivZero.as"),
		  TEXT("enum EBad { Zero = 10 / 0 }\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved, false },
		{ TEXT("Semantic"), TEXT("循环继承 (AS4406)"), TEXT("Sem_InheritanceCycle.as"),
		  TEXT("class Alpha : Beta {}\nclass Beta : Alpha {}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved, false },
		{ TEXT("Semantic"), TEXT("覆盖 final 方法 (AS4412)"), TEXT("Sem_OverrideFinal.as"),
		  TEXT("class Base { void Step() final {} }\nclass Derived : Base { void Step() override {} }\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::DeclarationsResolved, false },
		{ TEXT("Semantic"), TEXT("赋值类型不兼容 (AS4420)"), TEXT("Sem_IncompatAssign.as"),
		  TEXT("struct FData { int V; }\nvoid Run()\n{\n\tint X = 0;\n\tFData D;\n\tX = D;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Semantic"), TEXT("返回值类型不兼容 (AS4421)"), TEXT("Sem_IncompatReturn.as"),
		  TEXT("struct FPayload { int Code; }\nint GetValue()\n{\n\tFPayload P;\n\treturn P;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Semantic"), TEXT("局部初始化类型不兼容 (AS4422)"), TEXT("Sem_IncompatLocalInit.as"),
		  TEXT("struct FPayload { int Code; }\nvoid Run()\n{\n\tFPayload P;\n\tint X = P;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Semantic"), TEXT("未解析函数调用 (AS4424)"), TEXT("Sem_UnresolvedCall.as"),
		  TEXT("void Start()\n{\n\tSpawnBossActor(1, 2);\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Semantic"), TEXT("循环外使用 break (AS4428)"), TEXT("Sem_BreakOutside.as"),
		  TEXT("void Bad()\n{\n\tbreak;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Semantic"), TEXT("循环外使用 continue (AS4429)"), TEXT("Sem_ContinueOutside.as"),
		  TEXT("void Bad()\n{\n\tcontinue;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Semantic"), TEXT("重复局部变量名 (AS4430)"), TEXT("Sem_DupLocal.as"),
		  TEXT("void Bad()\n{\n\tint Score = 1;\n\tint Score = 2;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Semantic"), TEXT("条件表达式必须为 bool (AS4431)"), TEXT("Sem_CondRequiresBool.as"),
		  TEXT("struct FItem {}\nvoid Bad()\n{\n\tFItem It;\n\tif (It) {}\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Semantic"), TEXT("给非左值赋值 (AS4432)"), TEXT("Sem_AssignRValue.as"),
		  TEXT("void Bad()\n{\n\t1 + 2 = 3;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Semantic"), TEXT("重复 switch case 值 (AS4435)"), TEXT("Sem_DupCase.as"),
		  TEXT("void Bad(int X)\n{\n\tswitch (X)\n\t{\n\tcase 1: break;\n\tcase 1: break;\n\t}\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Semantic"), TEXT("auto 缺少初始化表达式 (AS4447)"), TEXT("Sem_AutoNoInit.as"),
		  TEXT("void Bad()\n{\n\tauto X;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },

		// ── Preprocessor #restrict (2010–2013) ──
		{ TEXT("Preprocessor"), TEXT("#restrict 操作名非法 (AS2010)"), TEXT("PP_RestrictOp.as"),
		  TEXT("#restrict badop allow Game.*\nint A = 1;\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed, false },
		{ TEXT("Preprocessor"), TEXT("#restrict 策略名非法 (AS2011)"), TEXT("PP_RestrictPolicy.as"),
		  TEXT("#restrict usage deny Game.*\nint A = 1;\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed, false },
		{ TEXT("Preprocessor"), TEXT("#restrict 缺少匹配模式 (AS2012)"), TEXT("PP_RestrictPattern.as"),
		  TEXT("#restrict usage allow\nint A = 1;\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed, false },
		{ TEXT("Preprocessor"), TEXT("#restrict 多余参数 (AS2013)"), TEXT("PP_RestrictExtra.as"),
		  TEXT("#restrict usage allow Foo Bar\nint A = 1;\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::Preprocessed, false },

		// ── Additional Parser Decl / Expr / Stmt (31xx / 32xx) ──
		{ TEXT("Syntax: Decl"), TEXT("枚举不支持指定底层类型 (AS3115)"), TEXT("Decl_EnumUnderlying.as"),
		  TEXT("enum EMode : uint8 { Idle, Walk }\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Decl"), TEXT("枚举项缺少名称 (AS3112)"), TEXT("Decl_EnumNameExpected.as"),
		  TEXT("enum EBad { = 1 }\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Decl"), TEXT("access 策略不允许注解 (AS3101)"), TEXT("Decl_AccessAnnotation.as"),
		  TEXT("class Foo\n{\n\tUPROPERTY()\n\taccess Internal = private;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Decl"), TEXT("类成员声明缺少名称 (AS3134)"), TEXT("Decl_MemberNoName.as"),
		  TEXT("class Foo\n{\n\tint ;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Decl"), TEXT("类 default 语句语法错误 (AS3126)"), TEXT("Decl_BadClassDefault.as"),
		  TEXT("class Foo\n{\n\tint Health;\n\tdefault = 1;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Decl"), TEXT("typedef 别名语法错误 (AS3133)"), TEXT("Decl_BadTypedef.as"),
		  TEXT("typedef int ;\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Decl"), TEXT("函数参数列表意外 Token (AS3246)"), TEXT("Decl_ParamToken.as"),
		  TEXT("void Foo(int A int B) {}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Expr"), TEXT("Cast 缺少目标类型 (AS3109)"), TEXT("Expr_CastTarget.as"),
		  TEXT("void Bad(int X)\n{\n\tauto Y = Cast<>(X);\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Expr"), TEXT("Cast 缺少操作数 (AS3107)"), TEXT("Expr_CastOperand.as"),
		  TEXT("void Bad()\n{\n\tauto Y = Cast<int>();\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Expr"), TEXT("一元运算符缺少操作数 (AS3137)"), TEXT("Expr_UnaryMissing.as"),
		  TEXT("void Bad()\n{\n\tint X = !;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Expr"), TEXT("下标不支持命名参数 (AS3138)"), TEXT("Expr_NamedSubscript.as"),
		  TEXT("void Bad(int A)\n{\n\tint X = A[Index = 0];\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Expr"), TEXT("列表初始化缺少逗号 (AS3118)"), TEXT("Expr_ListComma.as"),
		  TEXT("void Bad()\n{\n\tauto A = { 1 2 };\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Expr"), TEXT("列表初始化未闭合 (AS3119)"), TEXT("Expr_ListUnclosed.as"),
		  TEXT("void Bad()\n{\n\tauto A = { 1, 2;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Stmt"), TEXT("fallthrough 缺少分号 (AS3207)"), TEXT("Stmt_FallthroughSemi.as"),
		  TEXT("void Bad(int X)\n{\n\tswitch (X)\n\t{\n\tcase 1: fallthrough\n\tcase 2: break;\n\t}\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Stmt"), TEXT("for 头部缺少右括号 (AS3209)"), TEXT("Stmt_ForRParen.as"),
		  TEXT("void Bad()\n{\n\tfor (int I = 0; I < 5; ++I {}\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Stmt"), TEXT("foreach 缺少冒号 (AS3217)"), TEXT("Stmt_ForeachColon.as"),
		  TEXT("void Bad(int Arr)\n{\n\tforeach (int V Arr) {}\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Stmt"), TEXT("switch 分支内局部变量需加作用域 (AS3237)"), TEXT("Stmt_SwitchVarScope.as"),
		  TEXT("void Bad(int X)\n{\n\tswitch (X)\n\t{\n\tcase 1:\n\t\tint Local = 1;\n\t\tbreak;\n\t}\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Syntax: Stmt"), TEXT("switch 缺少任何 case/default 子句 (AS3240)"), TEXT("Stmt_SwitchEmpty.as"),
		  TEXT("void Bad(int X)\n{\n\tswitch (X) {}\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },

		// ── Additional Sema: Typo, Enum, Inheritance, Override, Switch, Foreach (42xx / 44xx / 6002) ──
		{ TEXT("Semantic"), TEXT("Clang 风格拼写纠错 + FixIt 建议 (AS4003 + AS6002)"), TEXT("Sem_DidYouMean.as"),
		  TEXT("int CalcDamage()\n{\n\tint PlayerHealth = 100;\n\treturn PlyerHelth;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Semantic"), TEXT("枚举值循环依赖 (AS4405)"), TEXT("Sem_EnumCycle.as"),
		  TEXT("enum EBad\n{\n\tA = B,\n\tB = A,\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Semantic"), TEXT("重复继承同一基类/接口 (AS4408)"), TEXT("Sem_DupBase.as"),
		  TEXT("interface IFoo {}\nclass CBar : IFoo, IFoo {}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Semantic"), TEXT("禁止多类继承 (AS4410)"), TEXT("Sem_MultiObjectBase.as"),
		  TEXT("class A {}\nclass B {}\nclass C : A, B {}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Semantic"), TEXT("接口只能继承接口 (AS4411)"), TEXT("Sem_IfaceNeedsIface.as"),
		  TEXT("class A {}\ninterface IB : A {}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Semantic"), TEXT("override 返回类型不匹配 (AS4413)"), TEXT("Sem_OverrideRet.as"),
		  TEXT("class Base { int Get() { return 1; } }\nclass Derived : Base { float Get() override { return 1.0f; } }\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Semantic"), TEXT("override 未重写任何基类方法 (AS4414)"), TEXT("Sem_NotOverride.as"),
		  TEXT("class Base { int Get() { return 1; } }\nclass Derived : Base { int Missing() override { return 1; } }\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Semantic"), TEXT("const 变量不可自增 (AS4433)"), TEXT("Sem_ConstInc.as"),
		  TEXT("void Bad()\n{\n\tconst int X = 1;\n\t++X;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Semantic"), TEXT("switch 重复 default 与非法 fallthrough (AS4436/4437/4438)"), TEXT("Sem_SwitchRules.as"),
		  TEXT("int Bad(int X)\n{\n\tswitch (X)\n\t{\n\tcase 1:\n\t\tfallthrough;\n\t\tX = 2;\n\t\tbreak;\n\tdefault:\n\t\tbreak;\n\tdefault:\n\t\tfallthrough;\n\t}\n\treturn X;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("Semantic"), TEXT("foreach 目标不可迭代 (AS4440)"), TEXT("Sem_ForeachNonIter.as"),
		  TEXT("void Bad()\n{\n\tint NotArray = 42;\n\tforeach (int V : NotArray) {}\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },

		// ── Warnings & AI Static Checks (42xx / 8xxx) ──
		{ TEXT("AI Static Check"), TEXT("switch 遗漏枚举分支警告 (AS4206)"), TEXT("Warn_SwitchEnum.as"),
		  TEXT("enum EColor { Red, Green, Blue }\nint Pick(EColor C)\n{\n\tswitch (C)\n\t{\n\tcase EColor::Red: return 1;\n\t}\n\treturn 0;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("AI Static Check"), TEXT("局部变量可能未初始化警告 (AS4207)"), TEXT("Warn_UninitLocal.as"),
		  TEXT("int ReadUninit(bool bFlag)\n{\n\tint Value;\n\tif (bFlag) { Value = 10; }\n\treturn Value;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("AI Static Check"), TEXT("隐式 switch fallthrough 警告 (AS4203)"), TEXT("Warn_Fallthrough.as"),
		  TEXT("int Grade(int X)\n{\n\tint R = 0;\n\tswitch (X)\n\t{\n\tcase 1:\n\t\tR = 10;\n\tcase 2:\n\t\tR = 20;\n\t\tbreak;\n\t}\n\treturn R;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, true },
		{ TEXT("AI Static Check"), TEXT("未使用的局部变量警告 (AS4201)"), TEXT("Warn_UnusedLocal.as"),
		  TEXT("int Calc()\n{\n\tint UnusedTemp = 42;\n\tint _Ignored = 0;\n\treturn 1;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, true },
		{ TEXT("AI Static Check"), TEXT("调用已弃用 UFUNCTION 警告 (AS4204)"), TEXT("Warn_DeprecatedCall.as"),
		  TEXT("class AHelper\n{\n\tUFUNCTION(meta = (DeprecatedFunction))\n\tvoid OldApi() {}\n\tvoid Test() { OldApi(); }\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, true },
		{ TEXT("AI Static Check"), TEXT("忽略 BlueprintPure/Nodiscard 返回值警告 (AS4205)"), TEXT("Warn_Nodiscard.as"),
		  TEXT("class AHelper\n{\n\tUFUNCTION(BlueprintPure)\n\tint GetScore() const { return 10; }\n\tvoid Test() { GetScore(); }\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, true },
		{ TEXT("AI Static Check"), TEXT("内层变量遮蔽外层变量 (AS4208)"), TEXT("Warn_ShadowVar.as"),
		  TEXT("int Calc()\n{\n\tint Health = 100;\n\tif (Health > 0)\n\t{\n\t\tint Health = 50;\n\t\treturn Health;\n\t}\n\treturn Health;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, false },
		{ TEXT("AI Static Check"), TEXT("AI 体检：未判空 Cast<T> 直接解引用 + 空 for 分号 (AS8004/AS8002)"), TEXT("AI_UncheckedCast.as"),
		  TEXT("class Base {}\nclass Derived : Base { int Score = 0; }\nint ReadUnsafe(Base@ Obj)\n{\n\tfor (int I = 0; I < 3; ++I);\n\treturn Cast<Derived@>(Obj).Score;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::BodiesAnalyzed, true },
		{ TEXT("AI Static Check"), TEXT("AI 体检综合：大值传参 + 恒真条件 + 空分支 + 死代码 (AS8001/8002/8003/8005)"), TEXT("AI_AuditSample.as"),
		  TEXT("struct FTransform { float X; }\nint ApplyPose(FTransform Pose)\n{\n\tif (true)\n\t{}\n\treturn 1;\n\tint Dead = 2;\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::ASTVerified, true },
		{ TEXT("AI Static Check"), TEXT("AI 体检：Tick 内高开销调用 (AS8006)"), TEXT("AI_TickExpensive.as"),
		  TEXT("void GetAllActorsOfClass() {}\nclass AEnemyActor\n{\n\tvoid Tick(float DeltaSeconds)\n\t{\n\t\tGetAllActorsOfClass();\n\t}\n}\n"),
		  AS_NAMESPACE_QUALIFIER asEBuilderStage::ASTVerified, true },
	};

	const AS_NAMESPACE_QUALIFIER asCDiagnosticRenderer Renderer;
	TArray<TSharedPtr<FJsonValue>> Items;

	for (const FShowcaseSpec& Spec : Specs)
	{
		AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
		Options.StableScope = Spec.FileName;
		AS_NAMESPACE_QUALIFIER asCBuilder Builder(
			AngelscriptNativeEngineTest::MakeSourceList(Spec.FileName, Spec.Source),
			Options);
		Builder.RunThrough(Spec.TargetStage);

		if (Spec.bRunAIChecks && Builder.GetCompilationSession() != nullptr)
		{
			AS_NAMESPACE_QUALIFIER asCASTCheckRunner Runner;
			Runner.AddDefaultAICodeChecks();
			Runner.Run(*Builder.GetCompilationSession(), Builder.GetCompilationSession()->GetDiagnosticsEngine());
		}

		const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Result =
			Builder.CaptureDiagnosticResult();

		TSharedRef<FJsonObject> Item = MakeShared<FJsonObject>();
		Item->SetStringField(TEXT("category"), Spec.Category);
		Item->SetStringField(TEXT("title"), Spec.Title);
		Item->SetStringField(TEXT("file"), Spec.FileName);
		Item->SetStringField(TEXT("source"), Spec.Source);
		Item->SetStringField(TEXT("clangText"), Renderer.FormatAllClang(*Result));
		Item->SetStringField(TEXT("json"), Renderer.SerializeJson(*Result));
		Item->SetNumberField(TEXT("groupCount"), Result->GetVisibleGroups().Num());
		Items.Add(MakeShared<FJsonValueObject>(Item));
	}

	TArray<TSharedPtr<FJsonValue>> CatalogEntries;
	for (const AS_NAMESPACE_QUALIFIER asSDiagnosticCatalogDescriptor& Desc : AS_NAMESPACE_QUALIFIER asGetDiagnosticCatalog())
	{
		TSharedRef<FJsonObject> CatObj = MakeShared<FJsonObject>();
		CatObj->SetNumberField(TEXT("id"), Desc.ID);
		CatObj->SetStringField(TEXT("name"), Desc.Name);
		CatObj->SetNumberField(TEXT("stage"), static_cast<double>(Desc.Stage));
		CatObj->SetNumberField(TEXT("severity"), static_cast<double>(Desc.DefaultSeverity));
		CatObj->SetStringField(TEXT("group"), AS_NAMESPACE_QUALIFIER asDiagnosticWarningGroupName(Desc.WarningGroup));
		CatObj->SetStringField(TEXT("format"), Desc.Format);
		const TCHAR* Advice = AS_NAMESPACE_QUALIFIER asFindDiagnosticAdvice(Desc.ID);
		CatObj->SetStringField(TEXT("advice"), Advice ? Advice : TEXT(""));
		CatalogEntries.Add(MakeShared<FJsonValueObject>(CatObj));
	}

	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetNumberField(TEXT("catalogTotal"), CatalogEntries.Num());
	Root->SetArrayField(TEXT("catalog"), CatalogEntries);
	Root->SetArrayField(TEXT("items"), Items);

	FString OutputJson;
	const TSharedRef<TJsonWriter<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>> Writer =
		TJsonWriterFactory<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>::Create(&OutputJson);
	REQUIRE(FJsonSerializer::Serialize(Root, Writer));

	const FString OutPath = TEXT("D:/Workspace/AngelscriptProject/Saved/AgentTemp/clang-diagnostics-showcase/data.json");
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(OutPath), true);
	REQUIRE(FFileHelper::SaveStringToFile(OutputJson, *OutPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));
}
