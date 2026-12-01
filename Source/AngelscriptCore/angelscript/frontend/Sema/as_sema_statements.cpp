#include "frontend/Sema/as_sema.h"

#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_attr.h"
#include "frontend/Sema/as_constant_evaluator.h"

#include "Containers/Set.h"

BEGIN_AS_NAMESPACE

namespace
	{
		asCQualType StatementValueType(asCQualType Type)
		{
			asCQualType Result;
			asCQualType::TryCreateRaw(Type.GetType(),
				static_cast<uint8>(Type.GetQualifiers()) & ~static_cast<uint8>(asETypeQualifiers::Reference),
				Result);
			return Result;
		}

		bool StatementSameType(asCQualType Left, asCQualType Right)
		{
			if (!Left.IsValid() || !Right.IsValid()) return false;
			if (Left.GetType() == Right.GetType()) return true;
			return Left.GetType()->HasStableIdentity() && Right.GetType()->HasStableIdentity()
				&& Left.GetType()->GetStableIdentity() == Right.GetType()->GetStableIdentity();
		}

		bool StatementIsNumeric(asCQualType Type)
		{
			const auto* Builtin = dyn_cast<asCBuiltinType>(Type.GetType());
			return Builtin && Builtin->GetPrimitive() > asEPrimitiveType::Bool
				&& Builtin->GetPrimitive() <= asEPrimitiveType::Float64;
		}

		bool StatementIsBool(asCQualType Type)
		{
			const auto* Builtin = dyn_cast<asCBuiltinType>(Type.GetType());
			return Builtin && Builtin->GetPrimitive() == asEPrimitiveType::Bool;
		}

		bool StatementCanInitialize(asCQualType Target, asCQualType Source)
		{
			if (!Target.IsValid() || !Source.IsValid() || Target.IsHandle() != Source.IsHandle()) return false;
			if (Target.IsReference() && !Target.IsConst()
				&& (!Source.IsReference() || Source.IsConst())) return false;
			if (StatementSameType(StatementValueType(Target), StatementValueType(Source)))
			{
				if (Source.IsConst() && !Target.IsConst()) return false;
				return true;
			}
			return !Target.IsReference() && !Target.IsHandle()
				&& StatementIsNumeric(Target) && StatementIsNumeric(Source);
		}

		asCQualType StatementResolveForeachAuto(const asSTypeSyntax& Syntax, asCQualType Produced)
		{
			if (!Produced.IsValid() || Syntax.NameParts.Num() != 1 || Syntax.NameParts[0] != TEXT("auto")
				|| Syntax.bGlobal || !Syntax.GenericArguments.IsEmpty() || !Syntax.ArrayDimensions.IsEmpty()
				|| (Syntax.bHandle && !Produced.IsHandle())) return {};
			uint8 Qualifiers = static_cast<uint8>(Produced.GetQualifiers())
				& ~static_cast<uint8>(asETypeQualifiers::Reference);
			if (!Produced.IsHandle()) Qualifiers &= ~static_cast<uint8>(asETypeQualifiers::Const);
			if (Syntax.bConst) Qualifiers |= static_cast<uint8>(asETypeQualifiers::Const);
			if (Syntax.Reference != asETypeReferenceDirection::None)
				Qualifiers |= static_cast<uint8>(asETypeQualifiers::Reference);
			asCQualType Result;
			asCQualType::TryCreateRaw(Produced.GetType(), Qualifiers, Result);
			return Result;
		}

		bool StatementIsTerminator(const asCStmt* Statement)
		{
			return isa<asCBreakStmt>(Statement) || isa<asCContinueStmt>(Statement)
				|| isa<asCReturnStmt>(Statement) || isa<asCFallthroughStmt>(Statement);
		}
	}

	asCReturnStmt* asCSema::ActOnReturn(asCExpr* Value, asCSourceRange Range)
	{
		asCFunctionDecl* Function = CurrentBody ? CurrentBody->GetWorkItem().Function : nullptr;
		asCType* ReturnType = Function ? Function->GetResolvedReturnType() : nullptr;
		const asCBuiltinType* Builtin = dyn_cast<asCBuiltinType>(ReturnType);
		const bool bVoid = Builtin && Builtin->GetPrimitive() == asEPrimitiveType::Void;
		bool bValid = ReturnType && (bVoid ? Value == nullptr : Value != nullptr);
		if (bValid && Value)
		{
			asCExpr* Converted = ConvertTo(Value, Function->GetResolvedSignature()->GetReturnType());
			bValid = Converted != nullptr;
			if (Converted) Value = Converted;
		}
		asCReturnStmt* Return = Context.Create<asCReturnStmt>(Value, Range, Function);
		if (!bValid)
		{
			Return->MarkInvalid();
			const bool bValueAlreadyInvalid = Value != nullptr
				&& (Value->IsInvalid() || Value->GetKind() == asEStmtKind::RecoveryExpr);
			if (!bValueAlreadyInvalid)
			{
				ReportBodyError(Range, TEXT("incompatible-return-value"));
			}
		}
		return Return;
	}

	asCCompoundStmt* asCSema::ActOnCompound(TArray<asCStmt*> Statements, asCSourceRange Range)
	{
		asCCompoundStmt* Compound = Context.Create<asCCompoundStmt>(MoveTemp(Range));
		for (asCStmt* Statement : Statements) Compound->AddStatement(Statement);
		return Compound;
	}

	void asCSema::PushBodyScope()
	{
		BodyScopes.AddDefaulted();
	}

	void asCSema::PopBodyScope()
	{
		if (!BodyScopes.IsEmpty()) BodyScopes.Pop();
	}

	asCDeclStmt* asCSema::ActOnLocalVariable(FString TypeName, FString Name, asCExpr* Initializer, asCSourceRange Range)
	{
		asSTypeSyntax Type;
		Type.NameParts.Add(MoveTemp(TypeName));
		Type.ComponentRanges.Add(Range);
		Type.Range = Range;
		return ActOnLocalVariable(MoveTemp(Type), MoveTemp(Name), Initializer, MoveTemp(Range));
	}

	asCDeclStmt* asCSema::ActOnLocalVariable(asSTypeSyntax TypeSyntax, FString Name, asCExpr* Initializer, asCSourceRange Range, bool bAutoConstRef, asCSourceRange ModifierRange)
	{
		asCVarDecl* Declaration = Context.Create<asCVarDecl>(asEDeclKind::Var, Name, Range);
		const FString TypeName = (TypeSyntax.bGlobal ? TEXT("::") : TEXT("")) + TypeSyntax.GetQualifiedName();
		const bool bAuto = TypeSyntax.NameParts.Num() == 1 && TypeSyntax.NameParts[0] == TEXT("auto");
		asCQualType ResolvedType = bAuto
			? ResolveAutoVariableType(TypeSyntax, Initializer) : ResolveBodyType(TypeSyntax);
		if (bAutoConstRef)
		{
			// Retain the generated modifier and its source range as a typed flag attribute.
			// The ordinary authored type syntax and the AST codec format stay unchanged.
			Declaration->AddAttr(Context.Create<asCFlagAttr>(TEXT("__auto_constref_type"), ModifierRange, asEAttrTarget::Variable));
			if (ResolvedType.IsValid() && !ResolvedType.IsReference())
			{
				bool bEnum = false;
				if (const auto* Nominal = dyn_cast<asCNominalType>(ResolvedType.GetType()))
				{
					asSNominalTypeDescriptor Descriptor;
					bEnum = Context.GetTypeContext()->GetIdentityRegistry().ResolveNominalType(Nominal->GetDeclarationIdentity(), Descriptor) == asETypeIdentityStatus::Succeeded && Descriptor.Kind == asETypeDeclKind::Enum;
				}
				auto Qualifiers = ResolvedType.GetQualifiers() | asETypeQualifiers::Const;
				if (!isa<asCBuiltinType>(ResolvedType.GetType()) && !bEnum && !ResolvedType.IsHandle()
					&& GetReferenceTypeRelation(ResolvedType, ResolvedType) == asEReferenceTypeRelation::Unrelated)
					Qualifiers = Qualifiers | asETypeQualifiers::Reference;
				asCQualType::TryCreate(ResolvedType.GetType(), Qualifiers, ResolvedType);
			}
		}
		Declaration->SetTypeSyntax(MoveTemp(TypeSyntax));
		asCType* Type = ResolvedType.GetType();
		const asCBuiltinType* Builtin = dyn_cast<asCBuiltinType>(Type);
		if (!Type || (Builtin && Builtin->GetPrimitive() == asEPrimitiveType::Void))
		{
			Declaration->SetResolvedType(Context.Create<asCErrorType>());
			Declaration->MarkInvalid();
			ReportBodyError(Range, bAuto ? TEXT("invalid-auto-initializer")
				: Type ? FString::Printf(TEXT("invalid-local-type:%s"), *TypeName)
				: FString::Printf(TEXT("unresolved-local-type:%s"), *TypeName));
		}
		else
		{

			Declaration->SetResolvedQualType(ResolvedType);
			if (!Initializer && !Builtin && !ResolvedType.IsHandle() && !ResolvedType.IsReference() && ResolveRecord(Type))
			{
				Initializer = ActOnConstruct(Declaration->GetTypeSyntax(), {}, Range);
				if (!Initializer || isa<asCRecoveryExpr>(Initializer)) Declaration->MarkInvalid();
			}
			if (Initializer && !Declaration->IsInvalid())
			{
				asCExpr* Converted = ConvertTo(Initializer, ResolvedType);
				if (Converted) Initializer = Converted;
				else
				{
					Declaration->MarkInvalid();
					if (!Initializer->IsInvalid() && !isa<asCRecoveryExpr>(Initializer))
					{
						ReportBodyError(Range, TEXT("incompatible-local-initializer"));
					}
				}
			}
		}
		if (!BodyScopes.IsEmpty() && BodyScopes.Last().Contains(Name))
		{
			Declaration->MarkInvalid();
			ReportBodyError(Range, FString::Printf(TEXT("duplicate-local:%s"), *Name));
		}
		else if (!Declaration->IsInvalid() && !Name.IsEmpty() && !Name.StartsWith(TEXT("__")))
		{
			bool bShadowsOuter = false;
			for (int32 ScopeIndex = 0; !bShadowsOuter && ScopeIndex + 1 < BodyScopes.Num(); ++ScopeIndex)
			{
				bShadowsOuter = BodyScopes[ScopeIndex].Contains(Name);
			}
			if (!bShadowsOuter && CurrentBody && CurrentBody->GetWorkItem().Function)
			{
				for (const asCVarDecl* Parameter : CurrentBody->GetWorkItem().Function->GetParameters())
				{
					if (Parameter && Parameter->GetName() == Name)
					{
						bShadowsOuter = true;
						break;
					}
				}
			}
			if (!bShadowsOuter && BodyLookup)
			{
				for (const asCDecl* Found : BodyLookup(Name))
				{
					if (isa<asCVarDecl>(Found))
					{
						bShadowsOuter = true;
						break;
					}
				}
			}
			if (!bShadowsOuter)
			{
				if (asCRecordDecl* Record = GetCurrentRecord())
				{
					TArray<asCDecl*> Members;
					LookupMembers(Record, Name, Members);
					for (const asCDecl* Member : Members)
					{
						if (isa<asCVarDecl>(Member))
						{
							bShadowsOuter = true;
							break;
						}
					}
				}
			}
			if (bShadowsOuter)
			{
				ReportBodyWarning(Range, asEDiagnosticCatalogID::ShadowedVariable, Name);
			}
		}
		if (!Declaration->IsInvalid() && !BodyScopes.IsEmpty()) BodyScopes.Last().Add(Name, Declaration);
		return Context.Create<asCDeclStmt>(Declaration, Initializer, MoveTemp(Range));
	}

	asCWhileStmt* asCSema::ActOnWhileStart(asCExpr* Condition, asCSourceRange Range)
	{
		const bool bValid = CheckCondition(Condition);
		asCWhileStmt* Result = Context.Create<asCWhileStmt>(Condition, nullptr, MoveTemp(Range));
		if (!bValid) Result->MarkInvalid();
		return Result;
	}

	asCIfStmt* asCSema::ActOnIf(asCExpr* Condition, asCStmt* Then, asCStmt* Else, asCSourceRange Range)
	{
		const bool bValid = CheckCondition(Condition);
		asCIfStmt* Result = Context.Create<asCIfStmt>(Condition, Then, Else, Range);
		if (!bValid || !Then) Result->MarkInvalid();
		return Result;
	}

	asCForStmt* asCSema::ActOnForStart(
		TArray<asCStmt*> Initializers,
		asCExpr* Condition,
		TArray<asCExpr*> Increments,
		asCSourceRange HeaderRange)
	{
		const bool bValid = !Condition || CheckCondition(Condition);
		asCForStmt* Result = Context.Create<asCForStmt>(MoveTemp(Initializers), Condition,
			MoveTemp(Increments), nullptr, HeaderRange, HeaderRange);
		if (!bValid) Result->MarkInvalid();
		return Result;
	}

	asCDoStmt* asCSema::ActOnDoStart(asCSourceRange Range)
	{
		return Context.Create<asCDoStmt>(nullptr, nullptr, MoveTemp(Range));
	}

	asCNullStmt* asCSema::ActOnNullStatement(asCSourceRange Range)
	{
		return Context.Create<asCNullStmt>(MoveTemp(Range));
	}

	asCWhileStmt* asCSema::ActOnWhileFinish(asCWhileStmt* While, asCStmt* Body)
	{
		if (!While || !While->SetBody(Body))
		{
			if (CurrentBody) CurrentBody->MarkError(TEXT("invalid-while-body"));
			return nullptr;
		}
		return While;
	}

	asCSwitchStmt* asCSema::ActOnSwitchStart(asCExpr* Selector, asCSourceRange HeaderRange)
	{
		asCSwitchStmt* Result = Context.Create<asCSwitchStmt>(Selector, HeaderRange, HeaderRange);
		bool bValid = Selector != nullptr;
		if (const auto* Builtin = Selector ? dyn_cast<asCBuiltinType>(Selector->GetExpressionType()) : nullptr)
		{
			bValid = Builtin->GetPrimitive() >= asEPrimitiveType::Int8
				&& Builtin->GetPrimitive() <= asEPrimitiveType::UInt64;
		}
		else if (const auto* Nominal = Selector ? dyn_cast<asCNominalType>(Selector->GetExpressionType()) : nullptr)
		{
			asSNominalTypeDescriptor Descriptor;
			bValid = Context.GetTypeContext()->GetIdentityRegistry().ResolveNominalType(
				Nominal->GetDeclarationIdentity(), Descriptor) == asETypeIdentityStatus::Succeeded
				&& Descriptor.Kind == asETypeDeclKind::Enum;
		}
		else bValid = false;
		if (!bValid)
		{
			Result->MarkInvalid();
			ReportBodyError(Selector ? Selector->GetSourceRange() : HeaderRange,
				TEXT("switch-requires-integral-or-enum"));
		}
		return Result;
	}

	asCCaseStmt* asCSema::ActOnCase(
		asCSwitchStmt& Switch,
		asCExpr* Label,
		asCSourceRange KeywordRange,
		asCSourceRange ColonRange)
	{
		asCCaseStmt* Result = Context.Create<asCCaseStmt>(&Switch, Label, KeywordRange, ColonRange,
			asCSourceRange{KeywordRange.Begin, ColonRange.End});
		const asSIntegralConstantEvaluation Evaluation = Label
			? asEvaluateIntegralConstant(*Label) : asSIntegralConstantEvaluation{};
		uint64 Converted = 0;
		if (!Label || !Switch.GetSelector()
			|| Evaluation.Status != asEConstantEvaluationStatus::Succeeded
			|| !asTryConvertIntegralConstant(Evaluation, Switch.GetSelector()->GetExpressionQualType(), Converted)
			|| !Result->SetResolvedValueBits(Converted))
		{
			Result->MarkInvalid();
			ReportBodyError(Label ? Label->GetSourceRange() : ColonRange,
				Evaluation.Status == asEConstantEvaluationStatus::Succeeded
					? TEXT("case-type-mismatch") : TEXT("case-requires-integral-constant"));
		}
		Switch.AddClause(Result);
		return Result;
	}

	asCDefaultStmt* asCSema::ActOnDefault(
		asCSwitchStmt& Switch,
		asCSourceRange KeywordRange,
		asCSourceRange ColonRange)
	{
		asCDefaultStmt* Result = Context.Create<asCDefaultStmt>(&Switch, KeywordRange, ColonRange,
			asCSourceRange{KeywordRange.Begin, ColonRange.End});
		Switch.AddClause(Result);
		return Result;
	}

	asCFallthroughStmt* asCSema::ActOnFallthrough(asCSourceRange Range)
	{
		return Context.Create<asCFallthroughStmt>(nullptr, MoveTemp(Range));
	}

	bool asCSema::FinishSwitch(asCSwitchStmt& Switch)
	{
		TSet<uint64> Values;
		int32 DefaultCount = 0;
		bool bValid = !Switch.IsInvalid();
		for (int32 ClauseIndex = 0; ClauseIndex < Switch.GetClauses().Num(); ++ClauseIndex)
		{
			asCSwitchClause* Clause = Switch.GetClauses()[ClauseIndex];
			if (asCCaseStmt* Case = dyn_cast<asCCaseStmt>(Clause))
			{
				if (!Case->HasResolvedValue() || Values.Contains(Case->GetResolvedValueBits()))
				{
					bValid = false;
					ReportBodyError(Case->GetSourceRange(), TEXT("duplicate-case-value"));
				}
				else Values.Add(Case->GetResolvedValueBits());
			}
			else if (++DefaultCount > 1)
			{
				bValid = false;
				ReportBodyError(Clause->GetSourceRange(), TEXT("duplicate-default"));
			}
			const TConstArrayView<asCStmt*> Statements = Clause->GetStatements();
			if (!Statements.IsEmpty())
			{
				for (int32 StatementIndex = 0; StatementIndex + 1 < Statements.Num(); ++StatementIndex)
				{
					if (const asCFallthroughStmt* Fallthrough = dyn_cast<asCFallthroughStmt>(Statements[StatementIndex]))
					{
						bValid = false;
						ReportBodyError(Fallthrough->GetSourceRange(), TEXT("fallthrough-must-terminate-case"));
					}
				}
				if (const asCFallthroughStmt* Fallthrough = dyn_cast<asCFallthroughStmt>(Statements.Last()))
				{
					if (ClauseIndex + 1 >= Switch.GetClauses().Num()
						|| Fallthrough->GetTarget() != Switch.GetClauses()[ClauseIndex + 1])
					{
						bValid = false;
						ReportBodyError(Fallthrough->GetSourceRange(), TEXT("fallthrough-from-last-case"));
					}
				}
				else if (ClauseIndex + 1 < Switch.GetClauses().Num()
					&& !StatementIsTerminator(Statements.Last()))
				{
					ReportBodyWarning(Statements.Last()->GetSourceRange(), TEXT("implicit-case-fallthrough"));
				}
			}
		}
		if (Switch.GetClauses().IsEmpty())
		{
			bValid = false;
			ReportBodyError(Switch.GetSourceRange(), TEXT("empty-switch"));
		}
		if (bValid && DefaultCount == 0 && Switch.GetSelector() && NominalDeclLookup)
		{
			if (const auto* Nominal = dyn_cast<asCNominalType>(Switch.GetSelector()->GetExpressionType()))
			{
				asSNominalTypeDescriptor Descriptor;
				if (Context.GetTypeContext()->GetIdentityRegistry().ResolveNominalType(
					Nominal->GetDeclarationIdentity(), Descriptor) == asETypeIdentityStatus::Succeeded
					&& Descriptor.Kind == asETypeDeclKind::Enum)
				{
					if (const auto* EnumDecl = dyn_cast<asCRecordDecl>(
						NominalDeclLookup(Nominal->GetDeclarationIdentity())))
					{
						TArray<FString> MissingCases;
						TSet<uint64> SeenMissingValues;
						for (const asCDecl* Member : EnumDecl->GetDecls())
						{
							const auto* Constant = dyn_cast<asCEnumConstantDecl>(Member);
							if (!Constant || !Constant->HasResolvedValue())
							{
								continue;
							}
							asSIntegralConstantEvaluation Eval;
							Eval.Status = asEConstantEvaluationStatus::Succeeded;
							Eval.Bits = static_cast<uint64>(Constant->GetValue());
							Eval.BitWidth = 64;
							Eval.bSigned = true;
							uint64 Converted = 0;
							if (!asTryConvertIntegralConstant(Eval, Switch.GetSelector()->GetExpressionQualType(), Converted))
							{
								continue;
							}
							if (!Values.Contains(Converted) && !SeenMissingValues.Contains(Converted))
							{
								SeenMissingValues.Add(Converted);
								MissingCases.Add(Constant->GetName());
							}
						}
						if (!MissingCases.IsEmpty())
						{
							ReportBodyWarning(
								Switch.GetSourceRange(),
								asEDiagnosticCatalogID::SwitchMissingEnumCases,
								FString::Join(MissingCases, TEXT(", ")));
						}
					}
				}
			}
		}
		if (!bValid) Switch.MarkInvalid();
		return bValid;
	}

	bool asCSema::TryActOnNativeContainerForeach(const asSParsedForeachVariable& Value,
		const asSParsedForeachVariable& Key, asCExpr* RangeExpression,
		asCSourceRange HeaderRange, asSNativeForeachLowering& Out)
	{
		const auto* Generic = RangeExpression ? dyn_cast<asCGenericType>(RangeExpression->GetExpressionType()) : nullptr;
		const auto* Template = Generic ? dyn_cast<asCNominalType>(Generic->GetTemplateType()) : nullptr;
		asSNominalTypeDescriptor NativeType;
		if (!Template
			|| Context.GetTypeContext()->GetIdentityRegistry().ResolveNominalType(Template->GetDeclarationIdentity(), NativeType) != asETypeIdentityStatus::Succeeded
			|| !NativeType.NamespacePath.IsEmpty()) return false;
		const bool bMap = NativeType.Name == TEXT("TMap");
		if ((!bMap && NativeType.Name != TEXT("TArray") && NativeType.Name != TEXT("TSet"))
			|| Generic->GetArguments().Num() != (bMap ? 2 : 1)) return false;
		// Reuse the owning native iterator, including its mutation and const rules.
		// Existing typed declaration/for nodes retain the normal codec and cleanup path.
		Out.Outer = ActOnCompound({}, HeaderRange);
		const FString Stem = FString::Printf(TEXT("__as_native_foreach_%u_%d"), HeaderRange.Begin.ByteOffset, BodyScopes.Num());
		auto AutoType = [&]() { asSTypeSyntax Type; Type.NameParts.Add(TEXT("auto")); Type.ComponentRanges.Add(HeaderRange); Type.Range = HeaderRange; return Type; };
		auto Ref = [&](asCDeclStmt* Statement)
		{
			auto* Expression = Context.Create<asCDeclRefExpr>(Statement->GetDeclaration(), HeaderRange);
			Expression->SetExpressionQualType(Statement->GetDeclaration()->GetResolvedQualType(), asEValueCategory::LValue);
			return Expression;
		};
		asCExpr* Receiver = RangeExpression;
		if (RangeExpression->GetValueCategory() != asEValueCategory::LValue)
		{
			auto Type = AutoType(); Type.bConst = RangeExpression->GetExpressionQualType().IsConst();
			auto* Range = ActOnLocalVariable(MoveTemp(Type), Stem + TEXT("_range"), RangeExpression, HeaderRange);
			Out.Outer->AddStatement(Range); Receiver = Ref(Range);
		}
		asCExpr* IteratorValue = ActOnMemberCall(Receiver, TEXT("Iterator"), {}, HeaderRange, HeaderRange);
		if (!IteratorValue || IteratorValue->IsInvalid()) { Out.Outer->MarkInvalid(); return true; }
		auto* Iterator = ActOnLocalVariable(AutoType(), Stem + TEXT("_iterator"), IteratorValue, HeaderRange);
		Out.Outer->AddStatement(Iterator);
		asCExpr* Condition = ActOnMember(Ref(Iterator), TEXT("CanProceed"), HeaderRange, HeaderRange);
		TArray<asCExpr*> Increments;
		if (Key.IsValid() && !bMap)
		{
			auto* Counter = ActOnLocalVariable(TEXT("int"), Stem + TEXT("_index"), ActOnIntegerLiteral(0, HeaderRange), HeaderRange);
			Out.Outer->AddStatement(Counter);
			Out.IterationStatements.Add(ActOnLocalVariable(Key.Type, Key.Name, Ref(Counter), HeaderRange));
			asCExpr* Increment = ActOnUnary(asEUnaryOperator::PostIncrement, Ref(Counter), HeaderRange, HeaderRange);
			FinishExpressionStatement(Increment); Increments.Add(Increment);
		}
		if (bMap)
		{
			asCExpr* Advance = ActOnMemberCall(Ref(Iterator), TEXT("Proceed"), {}, HeaderRange, HeaderRange);
			FinishExpressionStatement(Advance); Out.IterationStatements.Add(Advance);
			if (Key.IsValid())
			{
				asCExpr* MapKey = ActOnMemberCall(Ref(Iterator), TEXT("GetKey"), {}, HeaderRange, HeaderRange);
				Out.IterationStatements.Add(ActOnLocalVariable(Key.Type, Key.Name, MapKey, HeaderRange));
			}
		}
		asCExpr* Element = ActOnMemberCall(Ref(Iterator), bMap ? TEXT("GetValue") : TEXT("Proceed"), {}, HeaderRange, HeaderRange);
		Out.IterationStatements.Add(ActOnLocalVariable(Value.Type, Value.Name, Element, HeaderRange));
		Out.Loop = ActOnForStart({}, Condition, MoveTemp(Increments), HeaderRange);
		return true;
	}

	asCForeachStmt* asCSema::ActOnForeachStart(
		asSParsedForeachVariable Value,
		asSParsedForeachVariable Key,
		asCExpr* RangeExpression,
		asCSourceRange HeaderRange,
		asCSourceRange ColonRange)
	{
		asSForeachProtocol Protocol;
		Protocol.ContainerType = RangeExpression ? RangeExpression->GetExpressionQualType() : asCQualType{};
		asCRecordDecl* Record = RangeExpression ? ResolveRecord(RangeExpression->GetExpressionType()) : nullptr;
		const bool bConstReceiver = RangeExpression && RangeExpression->IsReadOnly();
		bool bAmbiguous = false;
		auto Select = [&](const TCHAR* Name, auto&& Accept) -> asCFunctionDecl*
		{
			TArray<asCDecl*> Candidates;
			LookupMembers(Record, Name, Candidates);
			asCFunctionDecl* Best = nullptr;
			int32 BestScore = MAX_int32;
			bAmbiguous = false;
			for (asCDecl* CandidateDecl : Candidates)
			{
				asCFunctionDecl* Candidate = dyn_cast<asCFunctionDecl>(CandidateDecl);
				if (!Candidate || Candidate->IsInvalid() || !Candidate->GetResolvedSignature()
					|| !CanAccessMember(Candidate) || (bConstReceiver && !Candidate->IsConstMethod())
					|| !Accept(*Candidate)) continue;
				const int32 Score = !bConstReceiver && Candidate->IsConstMethod() ? 1 : 0;
				if (Score < BestScore) { Best = Candidate; BestScore = Score; bAmbiguous = false; }
				else if (Score == BestScore) bAmbiguous = true;
			}
			return bAmbiguous ? nullptr : Best;
		};
		auto ReportProtocolFailure = [&](const TCHAR* Name)
		{
			ReportBodyError(HeaderRange, FString::Printf(TEXT("foreach-%s-%s"), Name,
				bAmbiguous ? TEXT("ambiguous") : TEXT("not-found")));
		};

		if (Record)
		{
			Protocol.BeginFunction = Select(TEXT("opForBegin"), [](const asCFunctionDecl& Function)
			{
				const asCFunctionType* Signature = Function.GetResolvedSignature();
				const auto* Return = Signature ? dyn_cast<asCBuiltinType>(Signature->GetReturnType().GetType()) : nullptr;
				return Signature && Signature->GetParameterTypes().IsEmpty()
					&& (!Return || Return->GetPrimitive() != asEPrimitiveType::Void);
			});
			if (!Protocol.BeginFunction) ReportProtocolFailure(TEXT("begin"));
		}
		else ReportBodyError(HeaderRange, TEXT("foreach-range-not-iterable"));

		if (Protocol.BeginFunction)
			Protocol.IteratorType = StatementValueType(Protocol.BeginFunction->GetResolvedSignature()->GetReturnType());
		auto IteratorParameter = [&](const asCFunctionDecl& Function)
		{
			const asCFunctionType* Signature = Function.GetResolvedSignature();
			if (!Signature || Signature->GetParameterTypes().Num() != 1
				|| Signature->GetParameterPassingModes().Num() != 1
				|| !StatementSameType(StatementValueType(Signature->GetParameterTypes()[0]), Protocol.IteratorType)) return false;
			const asEParameterPassingMode Mode = Signature->GetParameterPassingModes()[0];
			return Mode == asEParameterPassingMode::Value || Mode == asEParameterPassingMode::In;
		};
		if (Protocol.IteratorType.IsValid())
		{
			Protocol.EndFunction = Select(TEXT("opForEnd"), [&](const asCFunctionDecl& Function)
			{
				return IteratorParameter(Function) && StatementIsBool(Function.GetResolvedSignature()->GetReturnType());
			});
			if (!Protocol.EndFunction) ReportProtocolFailure(TEXT("end"));
			Protocol.NextFunction = Select(TEXT("opForNext"), IteratorParameter);
			if (!Protocol.NextFunction) ReportProtocolFailure(TEXT("next"));
			Protocol.ValueFunction = Select(TEXT("opForValue"), IteratorParameter);
			if (!Protocol.ValueFunction) ReportProtocolFailure(TEXT("value"));
			if (Key.IsValid())
			{
				Protocol.KeyFunction = Select(TEXT("opForKey"), IteratorParameter);
				if (!Protocol.KeyFunction) ReportProtocolFailure(TEXT("key"));
			}
		}

		auto CreateVariable = [&](asSParsedForeachVariable Parsed, asCQualType Produced) -> asCDeclStmt*
		{
			asCVarDecl* Declaration = Context.Create<asCVarDecl>(asEDeclKind::Var, Parsed.Name, Parsed.Range);
			const bool bAuto = Parsed.Type.NameParts.Num() == 1 && Parsed.Type.NameParts[0] == TEXT("auto");
			const asCQualType Resolved = bAuto
				? StatementResolveForeachAuto(Parsed.Type, Produced) : ResolveBodyType(Parsed.Type);
			Declaration->SetTypeSyntax(MoveTemp(Parsed.Type));
			if (Resolved.IsValid()) Declaration->SetResolvedQualType(Resolved);
			else Declaration->SetResolvedType(Context.Create<asCErrorType>());
			if (!Resolved.IsValid() || !StatementCanInitialize(Declaration->GetResolvedQualType(), Produced))
			{
				Declaration->MarkInvalid();
				if (!Resolved.IsValid() || Produced.IsValid())
				{
					ReportBodyError(Parsed.Range, TEXT("foreach-variable-conversion-failed"));
				}
			}
			if (!BodyScopes.IsEmpty() && BodyScopes.Last().Contains(Parsed.Name))
			{
				Declaration->MarkInvalid();
				ReportBodyError(Parsed.Range, FString::Printf(TEXT("duplicate-local:%s"), *Parsed.Name));
			}
			if (!Declaration->IsInvalid() && !BodyScopes.IsEmpty()) BodyScopes.Last().Add(Parsed.Name, Declaration);
			return Context.Create<asCDeclStmt>(Declaration, nullptr, Parsed.Range);
		};

		const asCQualType ValueResult = Protocol.ValueFunction
			? Protocol.ValueFunction->GetResolvedSignature()->GetReturnType() : asCQualType{};
		asCDeclStmt* ValueStatement = CreateVariable(MoveTemp(Value), ValueResult);
		asCDeclStmt* KeyStatement = nullptr;
		if (Key.IsValid())
		{
			const asCQualType KeyResult = Protocol.KeyFunction
				? Protocol.KeyFunction->GetResolvedSignature()->GetReturnType() : asCQualType{};
			KeyStatement = CreateVariable(MoveTemp(Key), KeyResult);
		}
		asCForeachStmt* Result = Context.Create<asCForeachStmt>(ValueStatement, KeyStatement,
			RangeExpression, MoveTemp(Protocol), HeaderRange, ColonRange, HeaderRange);
		if (!Record || !Result->GetProtocol().BeginFunction || !Result->GetProtocol().EndFunction
			|| !Result->GetProtocol().NextFunction || !Result->GetProtocol().ValueFunction
			|| (KeyStatement && !Result->GetProtocol().KeyFunction)
			|| ValueStatement->GetDeclaration()->IsInvalid()
			|| (KeyStatement && KeyStatement->GetDeclaration()->IsInvalid())) Result->MarkInvalid();
		return Result;
	}

	asCStmt* asCSema::ActOnBreak(asCSourceRange Range)
	{
		for (int32 Index = ControlTargets.Num() - 1; Index >= 0; --Index)
			if (ControlTargets[Index].bBreakable)
				return Context.Create<asCBreakStmt>(ControlTargets[Index].Target, MoveTemp(Range));
		return ActOnRecoveryStatement(MoveTemp(Range), TEXT("break-outside-control"));
	}

	void asCSema::PushControlTarget(asCStmt* Target, bool bContinuable)
	{
		if (Target) ControlTargets.Add({Target, true, bContinuable});
	}

	void asCSema::PopControlTarget()
	{
		if (!ControlTargets.IsEmpty()) ControlTargets.Pop();
	}

	asCStmt* asCSema::ActOnContinue(asCSourceRange Range)
	{
		for (int32 Index = ControlTargets.Num() - 1; Index >= 0; --Index)
			if (ControlTargets[Index].bContinuable)
				return Context.Create<asCContinueStmt>(ControlTargets[Index].Target, MoveTemp(Range));
		return ActOnRecoveryStatement(MoveTemp(Range), TEXT("continue-outside-control"));
	}

	void asCSema::ReportBodyWarning(const asCSourceRange& Range, FString Message)
	{
		if (!DiagnosticFragment) return;
		asUINT ID = asDiagnosticIdFromSemanticReason(Message);
		if (ID == 0) ID = static_cast<asUINT>(asEDiagnosticCatalogID::GenericStatement);
		asSDiagnosticGroup Group;
		Group.Primary.DiagnosticID = ID;
		Group.Primary.Severity = asEDiagnosticSeverity::Warning;
		Group.Primary.PrimaryRange = Range;
		Group.Primary.bHasLocation = Range.IsOrdered() || Range.Begin.IsValid();
		Group.Primary.Arguments.Add(asSDiagnosticArgument::FromText(Message));
		DiagnosticFragment->ReportGroup(MoveTemp(Group));
	}

	void asCSema::ReportBodyWarning(const asCSourceRange& Range, asEDiagnosticCatalogID CatalogID, FString Argument)
	{
		if (!DiagnosticFragment) return;
		asSDiagnosticGroup Group;
		Group.Primary.DiagnosticID = static_cast<asUINT>(CatalogID);
		Group.Primary.Severity = asEDiagnosticSeverity::Warning;
		Group.Primary.PrimaryRange = Range;
		Group.Primary.bHasLocation = Range.IsOrdered() || Range.Begin.IsValid();
		if (!Argument.IsEmpty())
		{
			Group.Primary.Arguments.Add(asSDiagnosticArgument::FromText(MoveTemp(Argument)));
		}
		DiagnosticFragment->ReportGroup(MoveTemp(Group));
	}

	void asCSema::CheckUninitializedLocals(const asCStmt* Body)
	{
		if (!Body || !DiagnosticFragment) return;

		auto IsTrackedUninitializedType = [this](asCQualType QualType) -> bool
		{
			if (!QualType.IsValid() || QualType.IsHandle() || QualType.IsReference()) return false;
			const asCType* Type = QualType.GetType();
			if (!Type) return false;
			if (const auto* Builtin = dyn_cast<asCBuiltinType>(Type))
			{
				return Builtin->GetPrimitive() != asEPrimitiveType::Void;
			}
			if (const auto* Nominal = dyn_cast<asCNominalType>(Type))
			{
				asSNominalTypeDescriptor Descriptor;
				return Context.GetTypeContext()->GetIdentityRegistry().ResolveNominalType(
					Nominal->GetDeclarationIdentity(), Descriptor) == asETypeIdentityStatus::Succeeded
					&& Descriptor.Kind == asETypeDeclKind::Enum;
			}
			return false;
		};

		auto UnwrapDeclRef = [](const asCExpr* Expr) -> const asCDeclRefExpr*
		{
			while (Expr)
			{
				if (const auto* Paren = dyn_cast<asCParenExpr>(Expr))
				{
					Expr = Paren->GetSubExpr();
					continue;
				}
				if (const auto* Cast = dyn_cast<asCImplicitCastExpr>(Expr))
				{
					Expr = Cast->GetOperand();
					continue;
				}
				return dyn_cast<asCDeclRefExpr>(Expr);
			}
			return nullptr;
		};

		auto IsOutReferenceParam = [](const asCCallExpr* Call, int32 ArgIndex) -> bool
		{
			const asCExpr* Callee = Call ? Call->GetCallee() : nullptr;
			if (const auto* Ref = dyn_cast<asCDeclRefExpr>(Callee))
			{
				if (const auto* Fn = dyn_cast<asCFunctionDecl>(Ref->GetDecl()))
				{
					if (ArgIndex >= 0 && ArgIndex < Fn->GetParameters().Num())
					{
						const asCQualType ParamType = Fn->GetParameters()[ArgIndex]->GetResolvedQualType();
						return ParamType.IsReference() && !ParamType.IsConst();
					}
				}
				if (const asCScriptFunction* ExtFn = Ref->GetExternalFunction())
				{
					return ArgIndex >= 0 && static_cast<asUINT>(ArgIndex) < ExtFn->inOutFlags.GetLength()
						&& (ExtFn->inOutFlags[ArgIndex] & asTM_OUTREF) != 0;
				}
			}
			else if (const auto* Member = dyn_cast<asCMemberExpr>(Callee))
			{
				if (const auto* Fn = dyn_cast<asCFunctionDecl>(Member->GetMember()))
				{
					if (ArgIndex >= 0 && ArgIndex < Fn->GetParameters().Num())
					{
						const asCQualType ParamType = Fn->GetParameters()[ArgIndex]->GetResolvedQualType();
						return ParamType.IsReference() && !ParamType.IsConst();
					}
				}
				if (const asCScriptFunction* ExtFn = Member->GetExternalFunction())
				{
					return ArgIndex >= 0 && static_cast<asUINT>(ArgIndex) < ExtFn->inOutFlags.GetLength()
						&& (ExtFn->inOutFlags[ArgIndex] & asTM_OUTREF) != 0;
				}
			}
			return false;
		};

		TSet<const asCVarDecl*> Warned;
		TFunction<void(const asCExpr*, TSet<const asCVarDecl*>&)> WalkExpr;
		TFunction<void(const asCStmt*, TSet<const asCVarDecl*>&)> WalkStmt;

		WalkExpr = [&](const asCExpr* Expr, TSet<const asCVarDecl*>& Uninitialized)
		{
			if (!Expr) return;
			if (const auto* Ref = dyn_cast<asCDeclRefExpr>(Expr))
			{
				if (const auto* Var = dyn_cast<asCVarDecl>(Ref->GetDecl()))
				{
					if (Uninitialized.Contains(Var) && !Warned.Contains(Var))
					{
						Warned.Add(Var);
						ReportBodyWarning(Ref->GetSourceRange(), asEDiagnosticCatalogID::UninitializedLocalVariable, Var->GetName());
					}
				}
				return;
			}
			if (const auto* Bin = dyn_cast<asCBinaryOperator>(Expr))
			{
				if (Bin->GetOperator() == asEBinaryOperator::Assign)
				{
					WalkExpr(Bin->GetRight(), Uninitialized);
					if (const asCDeclRefExpr* LhsRef = UnwrapDeclRef(Bin->GetLeft()))
					{
						if (const auto* Var = dyn_cast<asCVarDecl>(LhsRef->GetDecl()))
						{
							Uninitialized.Remove(Var);
							return;
						}
					}
					WalkExpr(Bin->GetLeft(), Uninitialized);
					return;
				}
				WalkExpr(Bin->GetLeft(), Uninitialized);
				WalkExpr(Bin->GetRight(), Uninitialized);
				return;
			}
			if (const auto* Unary = dyn_cast<asCUnaryOperator>(Expr))
			{
				WalkExpr(Unary->GetOperand(), Uninitialized);
				return;
			}
			if (const auto* Paren = dyn_cast<asCParenExpr>(Expr))
			{
				WalkExpr(Paren->GetSubExpr(), Uninitialized);
				return;
			}
			if (const auto* Cond = dyn_cast<asCConditionalOperator>(Expr))
			{
				WalkExpr(Cond->GetCondition(), Uninitialized);
				TSet<const asCVarDecl*> TrueSet = Uninitialized;
				TSet<const asCVarDecl*> FalseSet = Uninitialized;
				WalkExpr(Cond->GetTrueExpr(), TrueSet);
				WalkExpr(Cond->GetFalseExpr(), FalseSet);
				Uninitialized = MoveTemp(TrueSet);
				Uninitialized.Append(FalseSet);
				return;
			}
			if (const auto* Call = dyn_cast<asCCallExpr>(Expr))
			{
				WalkExpr(Call->GetCallee(), Uninitialized);
				const TConstArrayView<asCExpr*> Args = Call->GetArguments();
				for (int32 ArgIdx = 0; ArgIdx < Args.Num(); ++ArgIdx)
				{
					if (IsOutReferenceParam(Call, ArgIdx))
					{
						if (const asCDeclRefExpr* ArgRef = UnwrapDeclRef(Args[ArgIdx]))
						{
							if (const auto* Var = dyn_cast<asCVarDecl>(ArgRef->GetDecl()))
							{
								Uninitialized.Remove(Var);
								continue;
							}
						}
					}
					WalkExpr(Args[ArgIdx], Uninitialized);
				}
				return;
			}
			if (const auto* Member = dyn_cast<asCMemberExpr>(Expr))
			{
				WalkExpr(Member->GetBase(), Uninitialized);
				return;
			}
			if (const auto* Subscript = dyn_cast<asCArraySubscriptExpr>(Expr))
			{
				WalkExpr(Subscript->GetBase(), Uninitialized);
				for (const asCExpr* Arg : Subscript->GetArguments()) WalkExpr(Arg, Uninitialized);
				return;
			}
			if (const auto* Cast = dyn_cast<asCExplicitCastExpr>(Expr))
			{
				WalkExpr(Cast->GetOperand(), Uninitialized);
				return;
			}
			if (const auto* ImpCast = dyn_cast<asCImplicitCastExpr>(Expr))
			{
				WalkExpr(ImpCast->GetOperand(), Uninitialized);
				return;
			}
			if (const auto* UserConv = dyn_cast<asCUserConversionExpr>(Expr))
			{
				WalkExpr(UserConv->GetOperand(), Uninitialized);
				return;
			}
			if (const auto* Construct = dyn_cast<asCConstructExpr>(Expr))
			{
				for (const asCExpr* Arg : Construct->GetArguments()) WalkExpr(Arg, Uninitialized);
				return;
			}
			if (const auto* InitList = dyn_cast<asCInitListExpr>(Expr))
			{
				for (const asCExpr* Elem : InitList->GetElements()) WalkExpr(Elem, Uninitialized);
				return;
			}
		};

		WalkStmt = [&](const asCStmt* Stmt, TSet<const asCVarDecl*>& Uninitialized)
		{
			if (!Stmt) return;
			if (const auto* Expr = dyn_cast<asCExpr>(Stmt))
			{
				WalkExpr(Expr, Uninitialized);
				return;
			}
			if (const auto* Compound = dyn_cast<asCCompoundStmt>(Stmt))
			{
				for (const asCStmt* Child : Compound->GetStatements()) WalkStmt(Child, Uninitialized);
				return;
			}
			if (const auto* DeclStmt = dyn_cast<asCDeclStmt>(Stmt))
			{
				WalkExpr(DeclStmt->GetInitializer(), Uninitialized);
				const asCVarDecl* Var = DeclStmt->GetDeclaration();
				if (Var && !DeclStmt->GetInitializer() && !Var->IsInvalid()
					&& !Var->GetName().StartsWith(TEXT("__"))
					&& IsTrackedUninitializedType(Var->GetResolvedQualType()))
				{
					Uninitialized.Add(Var);
				}
				return;
			}
			if (const auto* Group = dyn_cast<asCDeclGroupStmt>(Stmt))
			{
				for (const asCStmt* Child : Group->GetDeclarations()) WalkStmt(Child, Uninitialized);
				return;
			}
			if (const auto* Ret = dyn_cast<asCReturnStmt>(Stmt))
			{
				WalkExpr(Ret->GetValue(), Uninitialized);
				return;
			}
			if (const auto* If = dyn_cast<asCIfStmt>(Stmt))
			{
				WalkExpr(If->GetCondition(), Uninitialized);
				TSet<const asCVarDecl*> ThenSet = Uninitialized;
				WalkStmt(If->GetThen(), ThenSet);
				if (If->GetElse())
				{
					TSet<const asCVarDecl*> ElseSet = Uninitialized;
					WalkStmt(If->GetElse(), ElseSet);
					Uninitialized = MoveTemp(ThenSet);
					Uninitialized.Append(ElseSet);
				}
				return;
			}
			if (const auto* While = dyn_cast<asCWhileStmt>(Stmt))
			{
				WalkExpr(While->GetCondition(), Uninitialized);
				TSet<const asCVarDecl*> BodySet = Uninitialized;
				WalkStmt(While->GetBody(), BodySet);
				return;
			}
			if (const auto* Do = dyn_cast<asCDoStmt>(Stmt))
			{
				WalkStmt(Do->GetBody(), Uninitialized);
				WalkExpr(Do->GetCondition(), Uninitialized);
				return;
			}
			if (const auto* For = dyn_cast<asCForStmt>(Stmt))
			{
				for (const asCStmt* Init : For->GetInitializers()) WalkStmt(Init, Uninitialized);
				WalkExpr(For->GetCondition(), Uninitialized);
				TSet<const asCVarDecl*> BodySet = Uninitialized;
				WalkStmt(For->GetBody(), BodySet);
				for (const asCExpr* Inc : For->GetIncrements()) WalkExpr(Inc, BodySet);
				return;
			}
			if (const auto* Foreach = dyn_cast<asCForeachStmt>(Stmt))
			{
				WalkExpr(Foreach->GetRangeExpression(), Uninitialized);
				TSet<const asCVarDecl*> BodySet = Uninitialized;
				WalkStmt(Foreach->GetBody(), BodySet);
				return;
			}
			if (const auto* Switch = dyn_cast<asCSwitchStmt>(Stmt))
			{
				WalkExpr(Switch->GetSelector(), Uninitialized);
				bool bHasDefault = false;
				TSet<const asCVarDecl*> Merged;
				bool bFirstClause = true;
				for (const asCSwitchClause* Clause : Switch->GetClauses())
				{
					if (isa<asCDefaultStmt>(Clause)) bHasDefault = true;
					TSet<const asCVarDecl*> ClauseSet = Uninitialized;
					for (const asCStmt* ClauseStmt : Clause->GetStatements()) WalkStmt(ClauseStmt, ClauseSet);
					if (bFirstClause) { Merged = MoveTemp(ClauseSet); bFirstClause = false; }
					else { Merged.Append(ClauseSet); }
				}
				if (bHasDefault) Uninitialized = MoveTemp(Merged);
				return;
			}
			if (const auto* ClassDef = dyn_cast<asCClassDefaultStmt>(Stmt))
			{
				WalkStmt(ClassDef->GetStatement(), Uninitialized);
				return;
			}
		};

		TSet<const asCVarDecl*> Uninitialized;
		WalkStmt(Body, Uninitialized);
	}

	asCRecoveryExpr* asCSema::ActOnRecoveryExpression(asCSourceRange Range, FString Message)
	{
		if (const asUINT Mapped = asDiagnosticIdFromSyntaxReason(Message))
		{
			ReportSyntax(Range, Message, Mapped);
		}
		else
		{
			ReportBodyError(Range, Message);
		}
		return Context.Create<asCRecoveryExpr>(Context.Create<asCErrorType>(), MoveTemp(Range));
	}

	asCRecoveryStmt* asCSema::ActOnRecoveryStatement(asCSourceRange Range, FString Message)
	{
		if (const asUINT Mapped = asDiagnosticIdFromSyntaxReason(Message))
		{
			ReportSyntax(Range, Message, Mapped);
		}
		else
		{
			ReportBodyError(Range, Message);
		}
		return Context.Create<asCRecoveryStmt>(MoveTemp(Range));
	}

END_AS_NAMESPACE
