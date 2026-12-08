/* Maintained Unreal AngelScript fork — typed declaration semantic actions. */
#pragma once

#include "frontend/Basic/as_language_surface.h"

#include "frontend/AST/as_ast_context.h"
#include "frontend/AST/as_attr.h"
#include "frontend/Sema/as_body_fragment.h"
#include "frontend/Sema/as_declaration_fragment.h"
#include "frontend/Basic/as_diagnostics.h"
#include "frontend/Lexer/as_preprocessor.h"
#include "frontend/Sema/as_list_initializer.h"
#include "frontend/Sema/as_external_semantics.h"
#include "frontend/Sema/as_call_assessment.h"

#include "Templates/Function.h"

BEGIN_AS_NAMESPACE

using asFBodyNameLookup = TFunction<TConstArrayView<asCDecl*>(const FString&)>;
	using asFBodyTypeLookup = TFunction<asCType*(const FString&)>;
	using asFStructuredTypeLookup = TFunction<asCQualType(const asSTypeSyntax&)>;
	using asFNominalDeclLookup = TFunction<asCNamedDecl*(const asSStableKey&)>;
	struct asSDirectiveProcessResult;
	using asFBodyInputLookup = TFunction<asSDirectiveProcessResult(const asCSourceRange&)>;
	struct asSDeferredStaticNameFixup { asCIntegerLiteral* IdLiteral = nullptr; FString NameText; };
	using asFExternalPropertyLookup = TFunction<asSExternalProperty(const asSStableKey&, const FString&)>;
	using asFExternalCallableLookup = TFunction<TConstArrayView<asSExternalCallable>(const FString&)>;
	using asFExternalMemberCallableLookup = TFunction<TArray<asSExternalCallable>(const asSStableKey&, const FString&)>;
	using asFExternalGlobalLookup = TFunction<asSExternalGlobal(const FString&)>;

	struct asSParsedCallArgument
	{
		asCExpr* Value = nullptr;
		FString Name;
		asCSourceRange NameRange;
	};

	struct asSParsedForeachVariable
	{
		asSTypeSyntax Type;
		FString Name;
		asCSourceRange Range;
		bool IsValid() const { return Type.IsValid() && !Name.IsEmpty() && Range.IsOrdered(); }
	};

	struct asSNativeForeachLowering
	{
		asCCompoundStmt* Outer = nullptr;
		asCForStmt* Loop = nullptr;
		TArray<asCStmt*> IterationStatements;
	};

	class ANGELSCRIPTCORE_API asCSema
	{
	public:
		asCSema(asCASTContext& InContext, asCDiagnosticsEngine& InDiagnostics, FString InStableScope);
		void BeginFragment(asCDeclarationFragment& Fragment);
		void EndFragment();
		asCNamespaceDecl* ActOnNamespace(FString Name, asCSourceRange Range, TConstArrayView<asCAttr*> Attrs);
		asCAccessSpecifierDecl* ActOnAccessSpecifier(FString Name, asEAccessSpecifier BaseAccess,
			TArray<asSAuthoredAccessPermission> Permissions, asSAccessSpecifierSourceInfo Source, asCSourceRange Range);
		asCTypeAliasDecl* ActOnTypeAlias(FString Name, asSTypeSyntax Type, asCSourceRange Range, TConstArrayView<asCAttr*> Attrs);
		asCRecordDecl* ActOnRecord(FString Name, asCSourceRange Range, asETypeDeclKind DeclaredTypeKind, TConstArrayView<FString> Bases, TConstArrayView<asCAttr*> Attrs);
		asCEnumConstantDecl* ActOnEnumConstant(FString Name, int64 Value, bool bExplicitValue, asCSourceRange Range, TConstArrayView<asCAttr*> Attrs);
		asCFunctionDecl* ActOnFunction(FString Name, FString ReturnType, asCSourceRange Range, asCSourceRange DeferredBody, TConstArrayView<asCAttr*> Attrs);
		asCCallableTypeDecl* ActOnCallableType(bool bMulticast, asECallableFlavor Flavor, FString Name, asSTypeSyntax ReturnType, asCSourceRange Range, TConstArrayView<asCAttr*> Attrs);
		asCVarDecl* ActOnVariable(FString Name, FString Type, bool bParameter, asCSourceRange Range, TConstArrayView<asCAttr*> Attrs);
		asCRecoveryDecl* ActOnRecovery(asCSourceRange Range, FString Message, asUINT DiagnosticID = 3001);
		void DiagnoseRemovedFeature(asERemovedLanguageFeature Feature, asCSourceRange Range);
		asCAnnotationAttr* CreateAnnotation(asEAnnotationKind Kind, TArray<asSAnnotationArgument> Arguments, asCSourceRange Range);
		asCFlagAttr* CreateAnnotation(FString Name, asCSourceRange Range);
		asCStringAttr* CreateStringAnnotation(FString Name, FString Value, asCSourceRange Range);
		void BeginBody(
			asCBodyFragment& Fragment,
			asFBodyNameLookup InLookup,
			asFBodyTypeLookup InTypeLookup,
			asFStructuredTypeLookup InStructuredLookup = {},
			asFNominalDeclLookup InNominalLookup = {}, asFBodyInputLookup InBodyInputLookup = {}, asFListInitializationLookup InListLookup = {},
			asFExternalCallableLookup InExternalLookup = {}, asFExternalPropertyLookup InPropertyLookup = {}, asFExternalGlobalLookup InGlobalLookup = {});
		void EndBody();
		void BeginInitializer(asCVarDecl& Declaration, asFBodyNameLookup InLookup, asFBodyTypeLookup InTypeLookup,
			asFStructuredTypeLookup InStructuredLookup = {}, asFNominalDeclLookup InNominalLookup = {}, asFBodyInputLookup InBodyInputLookup = {}, asFListInitializationLookup InListLookup = {},
			asFExternalCallableLookup InExternalLookup = {}, asFExternalPropertyLookup InPropertyLookup = {}, asFExternalGlobalLookup InGlobalLookup = {});
		void BeginConstantInitializer(asCEnumConstantDecl& Declaration, asFBodyNameLookup InLookup, asFBodyTypeLookup InTypeLookup,
			asFStructuredTypeLookup InStructuredLookup = {}, asFNominalDeclLookup InNominalLookup = {});
		bool EndInitializer();
		bool ActOnInitializer(asCVarDecl& Declaration, asCExpr* Value);
		asCQualType ResolveAutoVariableType(const asSTypeSyntax& Syntax, asCExpr* Initializer);
		asCQualType ResolveBodyType(const asSTypeSyntax& Syntax) const;
		asCRecordDecl* GetCurrentRecord() const;
		asCVarDecl* GetExternalImplicitReceiver() const;
		asCExpr* TryActOnTypeValue(const FString& Name, asCSourceRange Range);
		asCFunctionDecl* GetCurrentFunction() const;
		asCExpr* ActOnThis(bool bImplicit, asCSourceRange Range);
		asCInitListExpr* ActOnInitList(TArray<asCExpr*> Elements, asCSourceRange Range);
		asCValueInitExpr* ActOnValueInit(asCSourceRange Range);
		asCExpr* ActOnStringLiteral(FString Spelling, asCSourceRange Range);
		asCNullPtrLiteral* ActOnNullLiteral(asCSourceRange Range);
		bool FinishExpressionStatement(asCExpr* Expression);
		asCExpr* ActOnMember(asCExpr* Base, FString Name, asCSourceRange NameRange, asCSourceRange Range);
		bool UsesBareCallableTarget(asCExpr* Receiver, const FString& Name) const;
		asCExpr* ActOnMemberCall(asCExpr* Base, FString Name, TArray<asSParsedCallArgument> Arguments, asCSourceRange NameRange, asCSourceRange Range);
		asCExpr* ActOnSubscript(asCExpr* Base, TArray<asCExpr*> Arguments, asCSourceRange Range);
		asCExpr* ActOnExplicitCast(asSTypeSyntax TypeSyntax, asCExpr* Operand, asCSourceRange Range);
		void SetReferenceTypeRelationLookup(asFReferenceTypeRelationLookup Lookup) { ReferenceTypeRelationLookup = MoveTemp(Lookup); }
		void SetDeferredStaticNames(TArray<asSDeferredStaticNameFixup>* InFixups) { DeferredStaticNames = InFixups; }
		void SetNativeTemplateInstanceEnsurer(TFunction<bool(const asCGenericType&)> Ensurer) { NativeTemplateInstanceEnsurer = MoveTemp(Ensurer); }
		void SetExternalMemberCallableLookup(asFExternalMemberCallableLookup Lookup) { ExternalMemberCallableLookup = MoveTemp(Lookup); }
		asEReferenceTypeRelation GetReferenceTypeRelation(asCQualType From, asCQualType To) const;
		bool IsReferenceUpcast(asCQualType From, asCQualType To) const;
		bool IsObjectHandleBinding(asCQualType From, asCQualType To) const;
		asCExpr* ActOnConstruct(asSTypeSyntax TypeSyntax, TArray<asSParsedCallArgument> Arguments, asCSourceRange Range);
		asCExpr* MakeFoldedStringLiteral(const FString& Value, asCSourceRange Range);
		asCExpr* AppendFormatArgumentToBuilder(asCExpr* BuilderChain, asCExpr* Arg, const FString& Specifier, asCSourceRange Range);
		asCExpr* TryActOnFormatCall(const FString& Name, TArray<asSParsedCallArgument>& Arguments, asCSourceRange Range);
		asCStmt* ActOnUnrealLogStatement(
			bool bConditional, asCExpr* CondExpr,
			FString CategoryName, asCSourceRange CategoryRange,
			FString VerbosityName, asCSourceRange VerbosityRange,
			bool bPrintfStyle, asCExpr* FormatExpr,
			TArray<asCExpr*> FormatArgs, asCSourceRange Range);
		asCExpr* ActOnCallWithArguments(FString Name, TArray<asSParsedCallArgument> Arguments, asCSourceRange Range);
		asCExpr* ActOnIndirectCall(asCExpr* Callee, TArray<asSParsedCallArgument> Arguments, asCSourceRange Range);
		asCIntegerLiteral* ActOnIntegerLiteral(int64 Value, asCSourceRange Range);
		asCExpr* ActOnNumericLiteral(FString Spelling, asCSourceRange Range);
		asCBooleanLiteral* ActOnBooleanLiteral(bool Value, asCSourceRange Range);
		asCExpr* ActOnParen(asCExpr* Operand, asCSourceRange Range);
		asCExpr* ActOnUnary(asEUnaryOperator Operator, asCExpr* Operand, asCSourceRange OperatorRange, asCSourceRange Range);
		asCExpr* ActOnBinary(asEBinaryOperator Operator, asCExpr* Left, asCExpr* Right, asCSourceRange OperatorRange, asCSourceRange Range);
		asCExpr* ActOnConditional(asCExpr* Condition, asCExpr* TrueExpr, asCExpr* FalseExpr, asCSourceRange Range);
		bool CheckCondition(asCExpr*& Condition);
		bool IsBodyTypeName(const asSTypeSyntax& Type) const { return ResolveBodyType(Type).IsValid(); }
		asCIfStmt* ActOnIf(asCExpr* Condition, asCStmt* Then, asCStmt* Else, asCSourceRange Range);
		asCForStmt* ActOnForStart(TArray<asCStmt*> Initializers, asCExpr* Condition,
			TArray<asCExpr*> Increments, asCSourceRange HeaderRange);
		asCSwitchStmt* ActOnSwitchStart(asCExpr* Selector, asCSourceRange HeaderRange);
		asCCaseStmt* ActOnCase(asCSwitchStmt& Switch, asCExpr* Label, asCSourceRange KeywordRange,
			asCSourceRange ColonRange);
		asCDefaultStmt* ActOnDefault(asCSwitchStmt& Switch, asCSourceRange KeywordRange,
			asCSourceRange ColonRange);
		bool FinishSwitch(asCSwitchStmt& Switch);
		bool TryActOnNativeContainerForeach(const asSParsedForeachVariable& Value,
			const asSParsedForeachVariable& Key, asCExpr* RangeExpression,
			asCSourceRange HeaderRange, asSNativeForeachLowering& Out);
		asCForeachStmt* ActOnForeachStart(asSParsedForeachVariable Value,
			asSParsedForeachVariable Key, asCExpr* RangeExpression,
			asCSourceRange HeaderRange, asCSourceRange ColonRange);
		asCDoStmt* ActOnDoStart(asCSourceRange Range);
		asCNullStmt* ActOnNullStatement(asCSourceRange Range);
		asCExpr* ActOnDeclReference(FString Name, asCSourceRange Range);
		asCExpr* ActOnCall(FString Name, TArray<asCExpr*> Arguments, asCSourceRange Range);
		asCReturnStmt* ActOnReturn(asCExpr* Value, asCSourceRange Range);
		asCCompoundStmt* ActOnCompound(TArray<asCStmt*> Statements, asCSourceRange Range);
		asCDeclStmt* ActOnLocalVariable(FString TypeName, FString Name, asCExpr* Initializer, asCSourceRange Range);
		asCDeclStmt* ActOnLocalVariable(asSTypeSyntax TypeSyntax, FString Name, asCExpr* Initializer, asCSourceRange Range, bool bAutoConstRef = false, asCSourceRange ModifierRange = {});
		asCWhileStmt* ActOnWhileStart(asCExpr* Condition, asCSourceRange Range);
		asCWhileStmt* ActOnWhileFinish(asCWhileStmt* While, asCStmt* Body);
		asCStmt* ActOnBreak(asCSourceRange Range);
		asCStmt* ActOnContinue(asCSourceRange Range);
		void PushBodyScope();
		void PopBodyScope();
		void PushControlTarget(asCStmt* Target, bool bContinuable = true);
		void PopControlTarget();
		asCRecoveryExpr* ActOnRecoveryExpression(asCSourceRange Range, FString Message);
		asCRecoveryStmt* ActOnRecoveryStatement(asCSourceRange Range, FString Message);
		void ReportSyntax(const asCSourceRange& Range, FString Message, asUINT DiagnosticID);
		void PushContext(asCDeclContext* InContext) { ContextStack.Add(InContext); }
		void PopContext() { if (!ContextStack.IsEmpty()) ContextStack.Pop(); }
		asCASTContext& GetASTContext() const { return Context; }
		asCDiagnostic Diag(const asCSourceRange& Range, asUINT ID);
		asSCallAssessment AssessCall(const asSCallAssessmentRequest& Request) const;
		bool CanAccessMember(const asCDecl* Member) const;
		void SetAccessCaller(asCFunctionDecl* Function, asFNominalDeclLookup Lookup = {})
		{
			AccessCaller = Function;
			if (Lookup)
			{
				NominalDeclLookup = MoveTemp(Lookup);
			}
			else if (!Function && !CurrentBody)
			{
				NominalDeclLookup = {};
			}
		}
		void NoteIncompleteMember(asCExpr* Base);
		void NoteIncompleteCall(FString Name, TArray<asSParsedCallArgument> Arguments);
		void NoteIncompleteInitList();
		void NoteLiveCursorScope();
		void NoteExpectedReturnType();
		void CollectVisibleLocalSymbols(TArray<FString>& OutNames, TArray<FString>& OutTypeNames) const;
		asCExpr* GetIncompleteMemberBase() const { return IncompleteMemberBase; }
		const FString& GetIncompleteCallName() const { return IncompleteCallName; }
		const FString& GetExpectedTypeName() const { return ExpectedTypeName; }
		bool IsIncompleteArgumentInitList() const { return bIncompleteArgumentIsInitList; }
		TConstArrayView<asSParsedCallArgument> GetIncompleteCallArguments() const
		{
			return MakeArrayView(IncompleteCallArguments);
		}
		int32 GetIncompleteCallArgumentCount() const { return IncompleteCallArguments.Num(); }

	private:
		bool Attach(asCDecl* Decl, TConstArrayView<asCAttr*> Attrs);
		void BeginInitializerContext(asCNamedDecl& Declaration, asFBodyNameLookup InLookup, asFBodyTypeLookup InTypeLookup,
			asFStructuredTypeLookup InStructuredLookup, asFNominalDeclLookup InNominalLookup, asFBodyInputLookup InBodyInputLookup = {}, asFListInitializationLookup InListLookup = {},
			asFExternalCallableLookup InExternalLookup = {}, asFExternalPropertyLookup InPropertyLookup = {}, asFExternalGlobalLookup InGlobalLookup = {});
		asCExpr* ConvertInitList(asCInitListExpr& List, asCQualType Target);
		void ReportBodyError(const asCSourceRange& Range, FString Message, TConstArrayView<asSDiagnosticRecord> Notes = {});
		void ReportBodyWarning(const asCSourceRange& Range, FString Message);
		void ReportBodyWarning(const asCSourceRange& Range, asEDiagnosticCatalogID CatalogID, FString Argument);
		void CheckUninitializedLocals(const asCStmt* Body);
		void AttachTypoSuggestions(asSDiagnosticGroup& Group, const asCSourceRange& Range, const FString& Written);
		asCExpr* ConvertTo(asCExpr* Value, asCType* Type);
		asCExpr* ConvertTo(asCExpr* Value, asCQualType Type);
		asCExpr* ReadHandleSlotValue(asCExpr* Value);
		asCType* ResolveClassValueType(asCExpr* Value) const;
		asCRecordDecl* ResolveRecord(const asCType* Type) const;
		struct asSMemberAccess { bool Read = false; bool Write = false; bool Edit = false; };
		asSMemberAccess GetMemberAccess(const asCDecl* Member) const;
		asCRecoveryExpr* ActOnInaccessibleMember(const asCNamedDecl* Member, asCSourceRange NameRange, asCSourceRange Range);
		asCRecoveryExpr* ActOnInaccessibleProperty(const FString& Name, asEAccessSpecifier Access, bool Inherited,
			asCSourceRange NameRange, asCSourceRange Range);
		bool IsEditDefaultsContext() const;
		bool IsConstructionContext() const;
		bool CheckCallContext(const asCFunctionDecl& Function, const asCSourceRange& Range);
		asCFunctionDecl* SelectUserConversion(asCExpr* Value, asCQualType Target, bool bExplicit, bool& bAmbiguous) const;
		bool SelectNativeImplicitConstructor(asCExpr* Value, asCQualType Target, bool& bAmbiguous,
			asSExternalCallable* Out = nullptr) const;
		bool SelectNativeUserConversion(asCExpr* Value, asCQualType Target, bool bExplicit, bool& bAmbiguous,
			asSExternalCallable* Out = nullptr) const;
		asCExpr* ConvertUserDefined(asCExpr* Value, asCQualType Target, bool bExplicit);
		asCExpr* TryActOnMixinCall(asCExpr* Base, const FString& Name, TConstArrayView<asSParsedCallArgument> Arguments, asCSourceRange Range);
		void LookupMembers(asCRecordDecl* Record, const FString& Name, TArray<asCDecl*>& Out, int32 Depth = 0) const;
		asSCandidateAssessment AssessScriptCandidate(asCFunctionDecl* Candidate, const asSCallAssessmentRequest& Request) const;
		asSCandidateAssessment AssessHostCandidate(const asSExternalCallable& Candidate, const asSCallAssessmentRequest& Request) const;
		asSCandidateAssessment AssessIndirectCandidate(asCFunctionType* Signature, const asSCallAssessmentRequest& Request) const;
		asCFunctionDecl* ResolveCall(TConstArrayView<asCDecl*> Candidates, TConstArrayView<asSParsedCallArgument> Arguments,
			TArray<asCExpr*>& OutArguments, TArray<int32>& OutOrdinals, asCSourceRange Range,
			bool bPreferNonConstOnTie = false, asCFunctionDecl** OutContextRejected = nullptr);
		const asSExternalCallable* ResolveExternalCall(TConstArrayView<asSExternalCallable> Candidates,
			TConstArrayView<asSParsedCallArgument> Arguments, TArray<asCExpr*>& OutArguments,
			TArray<int32>& OutOrdinals, asCSourceRange Range, bool bPreferNonConstOnTie = false);
		asCExpr* ActOnExternalCall(const asSExternalCallable& Callable, TArray<asCExpr*> Converted,
			TArray<int32> Ordinals, asCSourceRange Range, asCExpr* Receiver = nullptr, asCSourceRange MemberRange = {});
		asCExpr* TryActOnExternalMemberCall(asCExpr* Base, const FString& Name,
			TConstArrayView<asSParsedCallArgument> Arguments, asCSourceRange Range, asCSourceRange MemberRange);
		asCASTContext& Context;
		asCDiagnosticsEngine& Diagnostics;
		FString StableScope;
		asCDeclarationFragment* CurrentFragment = nullptr;
		TArray<asCDeclContext*> ContextStack;
		TUniquePtr<asCDiagnosticFragment> DiagnosticFragment;
		asCBodyFragment* CurrentBody = nullptr;
		asCNamedDecl* CurrentInitializer = nullptr;
		bool bExpressionErrors = false;
		asFBodyNameLookup BodyLookup;
		asFBodyTypeLookup BodyTypeLookup;
		asFStructuredTypeLookup StructuredTypeLookup;
		asFNominalDeclLookup NominalDeclLookup;
		asFBodyInputLookup BodyInputLookup;
		asFListInitializationLookup ListInitializationLookup;
		asFExternalCallableLookup ExternalCallableLookup;
		asFExternalMemberCallableLookup ExternalMemberCallableLookup;
		asFExternalPropertyLookup ExternalPropertyLookup;
		TArray<asSDeferredStaticNameFixup>* DeferredStaticNames = nullptr;
		asFExternalGlobalLookup ExternalGlobalLookup;
		asFReferenceTypeRelationLookup ReferenceTypeRelationLookup;
		TFunction<bool(const asCGenericType&)> NativeTemplateInstanceEnsurer;
		asSExternalProperty ResolveExternalProperty(const asCType* Type, const FString& Name, int32 Depth = 0) const;
		TArray<TMap<FString, asCVarDecl*>> BodyScopes;
		struct asSControlTarget
		{
			asCStmt* Target = nullptr;
			bool bBreakable = false;
			bool bContinuable = false;
		};
		TArray<asSControlTarget> ControlTargets;
		int32 NextLocalOrdinal = 0;
		asCFunctionDecl* AccessCaller = nullptr;
		asCExpr* IncompleteMemberBase = nullptr;
		FString IncompleteCallName;
		TArray<asSParsedCallArgument> IncompleteCallArguments;
		FString ExpectedTypeName;
		bool bIncompleteArgumentIsInitList = false;
		bool bLiveCursorScopeNoted = false;
		TArray<TMap<FString, asCVarDecl*>> LiveCursorScopes;
	};

END_AS_NAMESPACE
