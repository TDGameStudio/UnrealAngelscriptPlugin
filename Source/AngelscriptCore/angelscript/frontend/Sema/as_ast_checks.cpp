/*
   Maintained Unreal AngelScript fork — pluggable clang-tidy style AST static checks.
*/

#include "frontend/Sema/as_ast_checks.h"

#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_attr.h"
#include "frontend/AST/as_decl.h"
#include "frontend/AST/as_expr.h"
#include "frontend/AST/as_stmt.h"

#include "Containers/Set.h"

BEGIN_AS_NAMESPACE

namespace ASTChecksPrivate
{
	static bool IsTerminatingStmt(const asCStmt* Stmt)
	{
		if (Stmt == nullptr)
		{
			return false;
		}
		const asEStmtKind Kind = Stmt->GetKind();
		return Kind == asEStmtKind::Return
			|| Kind == asEStmtKind::Break
			|| Kind == asEStmtKind::Continue;
	}

	static const asCExpr* StripParens(const asCExpr* Expr)
	{
		const asCExpr* Cur = Expr;
		while (Cur != nullptr && Cur->GetKind() == asEStmtKind::ParenExpr)
		{
			Cur = static_cast<const asCParenExpr*>(Cur)->GetSubExpr();
		}
		return Cur;
	}

	static bool IsEmptyBodyStmt(const asCStmt* Stmt)
	{
		if (Stmt == nullptr)
		{
			return false;
		}
		if (Stmt->GetKind() == asEStmtKind::NullStmt)
		{
			return true;
		}
		if (Stmt->GetKind() == asEStmtKind::Compound)
		{
			const TConstArrayView<asCStmt*> Stmts = static_cast<const asCCompoundStmt*>(Stmt)->GetStatements();
			if (Stmts.IsEmpty())
			{
				return true;
			}
			return Stmts.Num() == 1 && Stmts[0] != nullptr && Stmts[0]->GetKind() == asEStmtKind::NullStmt;
		}
		return false;
	}

	static bool IsKnownLargeValueType(FStringView TypeSpelling)
	{
		const FString Trimmed = FString(TypeSpelling).TrimStartAndEnd();
		if (Trimmed.IsEmpty() || Trimmed.Contains(TEXT("&")) || Trimmed.Contains(TEXT("@")))
		{
			return false;
		}
		static const TCHAR* KnownLargeTypes[] = {
			TEXT("FTransform"),
			TEXT("FHitResult"),
			TEXT("FMatrix"),
			TEXT("FBox"),
			TEXT("FBoxSphereBounds"),
			TEXT("FString"),
			TEXT("FText"),
		};
		for (const TCHAR* Name : KnownLargeTypes)
		{
			if (Trimmed.Equals(Name, ESearchCase::CaseSensitive))
			{
				return true;
			}
		}
		return Trimmed.StartsWith(TEXT("TArray<"), ESearchCase::CaseSensitive)
			|| Trimmed.StartsWith(TEXT("TMap<"), ESearchCase::CaseSensitive)
			|| Trimmed.StartsWith(TEXT("TSet<"), ESearchCase::CaseSensitive)
			|| Trimmed.StartsWith(TEXT("array<"), ESearchCase::CaseSensitive);
	}

	class FUnreachableStatementCheck final : public asIASTCheck
	{
	public:
		const TCHAR* GetName() const override { return TEXT("correctness.unreachable-statement"); }

		void RunCheck(const asCCompilationSession& Session, asCDiagnosticFragment& Fragment) const override
		{
			for (const asCASTNode* Node : Session.GetASTContext().GetNodes())
			{
				const asCCompoundStmt* Compound = dyn_cast<asCCompoundStmt>(Node);
				if (Compound == nullptr)
				{
					continue;
				}
				const TConstArrayView<asCStmt*> Stmts = Compound->GetStatements();
				const asCStmt* Terminator = nullptr;
				for (const asCStmt* Stmt : Stmts)
				{
					if (Terminator != nullptr)
					{
						if (Stmt != nullptr && Stmt->GetSourceRange().IsOrdered())
						{
							asCDiagnostic Diag = Fragment.Diag(
								Stmt->GetSourceRange(),
								static_cast<asUINT>(asEDiagnosticCatalogID::UnreachableStatement));
							if (Terminator->GetSourceRange().IsOrdered())
							{
								Diag << Terminator->GetSourceRange();
							}
						}
						break;
					}
					if (IsTerminatingStmt(Stmt))
					{
						Terminator = Stmt;
					}
				}
			}
		}
	};

	class FEmptyControlFlowBodyCheck final : public asIASTCheck
	{
	public:
		const TCHAR* GetName() const override { return TEXT("correctness.empty-control-flow-body"); }

		void RunCheck(const asCCompilationSession& Session, asCDiagnosticFragment& Fragment) const override
		{
			for (const asCASTNode* Node : Session.GetASTContext().GetNodes())
			{
				if (const asCIfStmt* IfStmt = dyn_cast<asCIfStmt>(Node))
				{
					if (IsEmptyBodyStmt(IfStmt->GetThen()) && IfStmt->GetThen()->GetSourceRange().IsOrdered())
					{
						Fragment.Diag(
							IfStmt->GetThen()->GetSourceRange(),
							static_cast<asUINT>(asEDiagnosticCatalogID::EmptyControlFlowBody))
							<< FStringView(TEXT("if"));
					}
				}
				else if (const asCWhileStmt* WhileStmt = dyn_cast<asCWhileStmt>(Node))
				{
					if (IsEmptyBodyStmt(WhileStmt->GetBody()) && WhileStmt->GetBody()->GetSourceRange().IsOrdered())
					{
						Fragment.Diag(
							WhileStmt->GetBody()->GetSourceRange(),
							static_cast<asUINT>(asEDiagnosticCatalogID::EmptyControlFlowBody))
							<< FStringView(TEXT("while"));
					}
				}
				else if (const asCForStmt* ForStmt = dyn_cast<asCForStmt>(Node))
				{
					if (IsEmptyBodyStmt(ForStmt->GetBody()))
					{
						const asCSourceRange Range = ForStmt->GetBody()->GetSourceRange().IsOrdered()
							? ForStmt->GetBody()->GetSourceRange()
							: (ForStmt->GetHeaderRange().IsOrdered() ? ForStmt->GetHeaderRange() : ForStmt->GetSourceRange());
						if (Range.IsOrdered())
						{
							Fragment.Diag(
								Range,
								static_cast<asUINT>(asEDiagnosticCatalogID::EmptyControlFlowBody))
								<< FStringView(TEXT("for"));
						}
					}
				}
			}
		}
	};

	class FConstantBranchConditionCheck final : public asIASTCheck
	{
	public:
		const TCHAR* GetName() const override { return TEXT("correctness.constant-branch-condition"); }

		void RunCheck(const asCCompilationSession& Session, asCDiagnosticFragment& Fragment) const override
		{
			for (const asCASTNode* Node : Session.GetASTContext().GetNodes())
			{
				if (const asCIfStmt* IfStmt = dyn_cast<asCIfStmt>(Node))
				{
					if (const asCBooleanLiteral* Lit = dyn_cast<asCBooleanLiteral>(StripParens(IfStmt->GetCondition())))
					{
						if (Lit->GetSourceRange().IsOrdered())
						{
							Fragment.Diag(
								Lit->GetSourceRange(),
								static_cast<asUINT>(asEDiagnosticCatalogID::ConstantBranchCondition))
								<< FStringView(TEXT("if"))
								<< FStringView(Lit->GetValue() ? TEXT("true") : TEXT("false"));
						}
					}
				}
				else if (const asCWhileStmt* WhileStmt = dyn_cast<asCWhileStmt>(Node))
				{
					if (const asCBooleanLiteral* Lit = dyn_cast<asCBooleanLiteral>(StripParens(WhileStmt->GetCondition())))
					{
						if (!Lit->GetValue() && Lit->GetSourceRange().IsOrdered())
						{
							Fragment.Diag(
								Lit->GetSourceRange(),
								static_cast<asUINT>(asEDiagnosticCatalogID::ConstantBranchCondition))
								<< FStringView(TEXT("while"))
								<< FStringView(TEXT("false"));
						}
					}
				}
			}
		}
	};

	class FLargeValueParameterByValueCheck final : public asIASTCheck
	{
	public:
		const TCHAR* GetName() const override { return TEXT("performance.large-value-parameter-by-value"); }

		void RunCheck(const asCCompilationSession& Session, asCDiagnosticFragment& Fragment) const override
		{
			for (const asCASTNode* Node : Session.GetASTContext().GetNodes())
			{
				const asCVarDecl* Var = dyn_cast<asCVarDecl>(Node);
				if (Var == nullptr || Var->GetKind() != asEDeclKind::ParmVar)
				{
					continue;
				}
				const FString& TypeSpelling = Var->GetTypeSpelling();
				if (!IsKnownLargeValueType(TypeSpelling))
				{
					continue;
				}
				const asCSourceRange Range = Var->GetTypeSyntax().IsValid()
					? Var->GetTypeSyntax().Range
					: Var->GetSourceRange();
				if (!Range.IsOrdered())
				{
					continue;
				}
				const FString CleanType = TypeSpelling.TrimStartAndEnd();
				const FString Suggested = FString::Printf(TEXT("const %s&"), *CleanType);
				asCDiagnostic Diag = Fragment.Diag(
					Range,
					static_cast<asUINT>(asEDiagnosticCatalogID::LargeValueParameterByValue));
				Diag << FStringView(Var->GetName()) << FStringView(CleanType);
				Diag << asSDiagnosticFixIt::FromText(Range, Suggested);
			}
		}
	};
	class FUncheckedCastDereferenceCheck final : public asIASTCheck
	{
	public:
		const TCHAR* GetName() const override { return TEXT("unreal.unchecked-cast-dereference"); }

		static const asCExpr* StripParensAndImplicitCasts(const asCExpr* Expr)
		{
			const asCExpr* Cur = Expr;
			while (Cur != nullptr)
			{
				if (Cur->GetKind() == asEStmtKind::ParenExpr)
				{
					Cur = static_cast<const asCParenExpr*>(Cur)->GetSubExpr();
				}
				else if (Cur->GetKind() == asEStmtKind::ImplicitCastExpr)
				{
					Cur = static_cast<const asCImplicitCastExpr*>(Cur)->GetOperand();
				}
				else
				{
					break;
				}
			}
			return Cur;
		}

		static bool IsPrimitiveTypeName(const FString& Name)
		{
			return Name.Equals(TEXT("bool"), ESearchCase::CaseSensitive)
				|| Name.Equals(TEXT("int"), ESearchCase::CaseSensitive)
				|| Name.Equals(TEXT("int8"), ESearchCase::CaseSensitive)
				|| Name.Equals(TEXT("int16"), ESearchCase::CaseSensitive)
				|| Name.Equals(TEXT("int32"), ESearchCase::CaseSensitive)
				|| Name.Equals(TEXT("int64"), ESearchCase::CaseSensitive)
				|| Name.Equals(TEXT("uint"), ESearchCase::CaseSensitive)
				|| Name.Equals(TEXT("uint8"), ESearchCase::CaseSensitive)
				|| Name.Equals(TEXT("uint16"), ESearchCase::CaseSensitive)
				|| Name.Equals(TEXT("uint32"), ESearchCase::CaseSensitive)
				|| Name.Equals(TEXT("uint64"), ESearchCase::CaseSensitive)
				|| Name.Equals(TEXT("float"), ESearchCase::CaseSensitive)
				|| Name.Equals(TEXT("float32"), ESearchCase::CaseSensitive)
				|| Name.Equals(TEXT("float64"), ESearchCase::CaseSensitive)
				|| Name.Equals(TEXT("double"), ESearchCase::CaseSensitive);
		}

		void RunCheck(const asCCompilationSession& Session, asCDiagnosticFragment& Fragment) const override
		{
			for (const asCASTNode* Node : Session.GetASTContext().GetNodes())
			{
				const asCMemberExpr* Member = dyn_cast<asCMemberExpr>(Node);
				if (Member == nullptr || !Member->GetSourceRange().IsOrdered())
				{
					continue;
				}
				const asCExplicitCastExpr* CastExpr = dyn_cast<asCExplicitCastExpr>(
					StripParensAndImplicitCasts(Member->GetBase()));
				if (CastExpr == nullptr)
				{
					continue;
				}
				const FString TargetType = CastExpr->GetTypeSyntax().GetQualifiedName();
				if (TargetType.IsEmpty() || IsPrimitiveTypeName(TargetType))
				{
					continue;
				}
				asCDiagnostic Diag = Fragment.Diag(
					Member->GetSourceRange(),
					static_cast<asUINT>(asEDiagnosticCatalogID::UncheckedCastDereference));
				Diag << FStringView(TargetType);
				if (CastExpr->GetSourceRange().IsOrdered())
				{
					Diag << CastExpr->GetSourceRange();
				}
			}
		}
	};

	static bool HasAnnotationFlag(TConstArrayView<asSAnnotationArgument> Args, const TCHAR* FlagName)
	{
		for (const asSAnnotationArgument& Arg : Args)
		{
			if (Arg.Name.Equals(FlagName, ESearchCase::IgnoreCase))
			{
				return true;
			}
			if (Arg.Kind == asEAnnotationValueKind::Group && HasAnnotationFlag(MakeArrayView(Arg.Arguments), FlagName))
			{
				return true;
			}
		}
		return false;
	}

	static bool FunctionHasAnnotationFlag(const asCFunctionDecl* Func, const TCHAR* FlagName)
	{
		if (Func == nullptr)
		{
			return false;
		}
		for (const asCAttr* Attr : Func->GetAttrs())
		{
			if (const asCAnnotationAttr* Ann = dyn_cast<asCAnnotationAttr>(Attr))
			{
				if (HasAnnotationFlag(Ann->GetArguments(), FlagName))
				{
					return true;
				}
			}
		}
		return false;
	}

	class FUnusedLocalVariableCheck final : public asIASTCheck
	{
	public:
		const TCHAR* GetName() const override { return TEXT("unused.local-variable"); }

		void RunCheck(const asCCompilationSession& Session, asCDiagnosticFragment& Fragment) const override
		{
			const TConstArrayView<asCASTNode*> Nodes = Session.GetASTContext().GetNodes();
			TSet<const asCDecl*> ReferencedDecls;
			ReferencedDecls.Reserve(Nodes.Num() / 4);

			for (const asCASTNode* Node : Nodes)
			{
				if (const asCDeclRefExpr* Ref = dyn_cast<asCDeclRefExpr>(Node))
				{
					if (const asCDecl* Target = Ref->GetDecl())
					{
						ReferencedDecls.Add(Target);
					}
				}
			}

			for (const asCASTNode* Node : Nodes)
			{
				const asCDeclStmt* DeclStmt = dyn_cast<asCDeclStmt>(Node);
				if (DeclStmt == nullptr)
				{
					continue;
				}
				const asCVarDecl* Var = dyn_cast<asCVarDecl>(DeclStmt->GetDeclaration());
				if (Var == nullptr || Var->GetKind() != asEDeclKind::Var || Var->IsInvalid())
				{
					continue;
				}
				const FString& Name = Var->GetName();
				if (Name.IsEmpty() || Name.StartsWith(TEXT("_")) || ReferencedDecls.Contains(Var))
				{
					continue;
				}
				if (Var->GetSourceRange().IsOrdered())
				{
					Fragment.Diag(
						Var->GetSourceRange(),
						static_cast<asUINT>(asEDiagnosticCatalogID::UnusedName))
						<< FStringView(Name);
				}
			}
		}
	};

	class FDeprecatedFunctionCallCheck final : public asIASTCheck
	{
	public:
		const TCHAR* GetName() const override { return TEXT("deprecated.function-call"); }

		void RunCheck(const asCCompilationSession& Session, asCDiagnosticFragment& Fragment) const override
		{
			for (const asCASTNode* Node : Session.GetASTContext().GetNodes())
			{
				const asCCallExpr* Call = dyn_cast<asCCallExpr>(Node);
				if (Call == nullptr || !Call->GetSourceRange().IsOrdered())
				{
					continue;
				}
				const asCFunctionDecl* CalleeFunc = nullptr;
				if (const asCDeclRefExpr* Ref = dyn_cast<asCDeclRefExpr>(Call->GetCallee()))
				{
					CalleeFunc = dyn_cast<asCFunctionDecl>(Ref->GetDecl());
				}
				else if (const asCMemberExpr* Member = dyn_cast<asCMemberExpr>(Call->GetCallee()))
				{
					CalleeFunc = dyn_cast<asCFunctionDecl>(Member->GetMember());
				}
				if (CalleeFunc == nullptr)
				{
					continue;
				}
				if (FunctionHasAnnotationFlag(CalleeFunc, TEXT("DeprecatedFunction"))
					|| FunctionHasAnnotationFlag(CalleeFunc, TEXT("Deprecated")))
				{
					Fragment.Diag(
						Call->GetSourceRange(),
						static_cast<asUINT>(asEDiagnosticCatalogID::DeprecatedFunctionCall));
				}
			}
		}
	};

	class FNodiscardCallResultUnusedCheck final : public asIASTCheck
	{
	public:
		const TCHAR* GetName() const override { return TEXT("unused.nodiscard-call-result"); }

		void RunCheck(const asCCompilationSession& Session, asCDiagnosticFragment& Fragment) const override
		{
			for (const asCASTNode* Node : Session.GetASTContext().GetNodes())
			{
				const asCCompoundStmt* Compound = dyn_cast<asCCompoundStmt>(Node);
				if (Compound == nullptr)
				{
					continue;
				}
				for (const asCStmt* Stmt : Compound->GetStatements())
				{
					const asCCallExpr* Call = dyn_cast<asCCallExpr>(Stmt);
					if (Call == nullptr || !Call->GetSourceRange().IsOrdered())
					{
						continue;
					}
					const asCFunctionDecl* CalleeFunc = nullptr;
					if (const asCDeclRefExpr* Ref = dyn_cast<asCDeclRefExpr>(Call->GetCallee()))
					{
						CalleeFunc = dyn_cast<asCFunctionDecl>(Ref->GetDecl());
					}
					else if (const asCMemberExpr* Member = dyn_cast<asCMemberExpr>(Call->GetCallee()))
					{
						CalleeFunc = dyn_cast<asCFunctionDecl>(Member->GetMember());
					}
					if (CalleeFunc == nullptr)
					{
						continue;
					}
					if (FunctionHasAnnotationFlag(CalleeFunc, TEXT("BlueprintPure"))
						|| FunctionHasAnnotationFlag(CalleeFunc, TEXT("Nodiscard")))
					{
						Fragment.Diag(
							Call->GetSourceRange(),
							static_cast<asUINT>(asEDiagnosticCatalogID::NodiscardCallResultUnused));
					}
				}
			}
		}
	};

	class FExpensiveCallInTickCheck final : public asIASTCheck
	{
	public:
		const TCHAR* GetName() const override { return TEXT("unreal.expensive-call-in-tick"); }

		static bool IsTickFunctionName(const FString& Name)
		{
			return Name.Equals(TEXT("Tick"), ESearchCase::CaseSensitive)
				|| Name.Equals(TEXT("ReceiveTick"), ESearchCase::CaseSensitive);
		}

		static bool IsExpensiveApiName(const FString& Name)
		{
			static const TCHAR* ExpensiveApis[] = {
				TEXT("GetAllActorsOfClass"),
				TEXT("GetAllActorsWithTag"),
				TEXT("GetAllActorsWithInterface"),
				TEXT("LoadObject"),
				TEXT("LoadClass"),
				TEXT("CollectGarbage"),
			};
			for (const TCHAR* Api : ExpensiveApis)
			{
				if (Name.Equals(Api, ESearchCase::CaseSensitive))
				{
					return true;
				}
			}
			return false;
		}

		void RunCheck(const asCCompilationSession& Session, asCDiagnosticFragment& Fragment) const override
		{
			TArray<const asCFunctionDecl*> TickFunctions;
			for (const asCASTNode* Node : Session.GetASTContext().GetNodes())
			{
				if (const asCFunctionDecl* Func = dyn_cast<asCFunctionDecl>(Node))
				{
					if (IsTickFunctionName(Func->GetName()) && Func->GetSourceRange().IsOrdered())
					{
						TickFunctions.Add(Func);
					}
				}
			}
			if (TickFunctions.IsEmpty())
			{
				return;
			}

			for (const asCASTNode* Node : Session.GetASTContext().GetNodes())
			{
				const asCCallExpr* Call = dyn_cast<asCCallExpr>(Node);
				if (Call == nullptr || !Call->GetSourceRange().IsOrdered())
				{
					continue;
				}
				const asCDeclRefExpr* CalleeRef = dyn_cast<asCDeclRefExpr>(Call->GetCallee());
				const asCNamedDecl* CalleeDecl = CalleeRef != nullptr ? dyn_cast<asCNamedDecl>(CalleeRef->GetDecl()) : nullptr;
				if (CalleeDecl == nullptr || !IsExpensiveApiName(CalleeDecl->GetName()))
				{
					continue;
				}
				const asCSourceRange CallRange = Call->GetSourceRange();
				for (const asCFunctionDecl* TickFunc : TickFunctions)
				{
					const asCSourceRange FuncRange = TickFunc->GetSourceRange();
					if (CallRange.Begin.FileID == FuncRange.Begin.FileID
						&& CallRange.Begin.ByteOffset >= FuncRange.Begin.ByteOffset
						&& CallRange.End.ByteOffset <= FuncRange.End.ByteOffset)
					{
						Fragment.Diag(
							CallRange,
							static_cast<asUINT>(asEDiagnosticCatalogID::ExpensiveCallInTick))
							<< FStringView(CalleeDecl->GetName())
							<< FStringView(TickFunc->GetName());
						break;
					}
				}
			}
		}
	};
}

void asCASTCheckRunner::AddCheck(TUniquePtr<asIASTCheck> Check)
{
	if (Check.IsValid())
	{
		Checks.Add(MoveTemp(Check));
	}
}

void asCASTCheckRunner::AddDefaultAICodeChecks()
{
	AddCheck(MakeUnique<ASTChecksPrivate::FUnusedLocalVariableCheck>());
	AddCheck(MakeUnique<ASTChecksPrivate::FDeprecatedFunctionCallCheck>());
	AddCheck(MakeUnique<ASTChecksPrivate::FNodiscardCallResultUnusedCheck>());
	AddCheck(MakeUnique<ASTChecksPrivate::FUnreachableStatementCheck>());
	AddCheck(MakeUnique<ASTChecksPrivate::FEmptyControlFlowBodyCheck>());
	AddCheck(MakeUnique<ASTChecksPrivate::FConstantBranchConditionCheck>());
	AddCheck(MakeUnique<ASTChecksPrivate::FUncheckedCastDereferenceCheck>());
	AddCheck(MakeUnique<ASTChecksPrivate::FLargeValueParameterByValueCheck>());
	AddCheck(MakeUnique<ASTChecksPrivate::FExpensiveCallInTickCheck>());
}

bool asCASTCheckRunner::Run(
	const asCCompilationSession& Session,
	asCDiagnosticsEngine& Diagnostics) const
{
	if (Checks.IsEmpty())
	{
		return true;
	}
	asCDiagnosticFragment Fragment = Diagnostics.CreateFragment(TEXT("static-check"));
	for (const TUniquePtr<asIASTCheck>& Check : Checks)
	{
		if (Check.IsValid())
		{
			Check->RunCheck(Session, Fragment);
		}
	}
	return Diagnostics.Submit(MoveTemp(Fragment));
}

END_AS_NAMESPACE
