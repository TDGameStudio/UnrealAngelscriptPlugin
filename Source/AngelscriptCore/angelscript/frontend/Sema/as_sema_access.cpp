#include "frontend/Sema/as_sema.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_type_context.h"
#include "Containers/Set.h"

BEGIN_AS_NAMESPACE
namespace asAccessSema
	{
		bool HasModifier(const asCFunctionDecl& Function, asEFunctionModifiers Modifier)
		{
			return (static_cast<uint16>(Function.GetModifiers()) & static_cast<uint16>(Modifier)) != 0;
		}
	}

	bool asCSema::IsEditDefaultsContext() const
	{
		const asCFunctionDecl* Function = GetCurrentFunction();
		if (!Function) return false;
		const FString& Name = Function->GetName();
		return (Function->GetFunctionKind() == asEFunctionKind::Constructor && Function->GetParameters().IsEmpty())
			|| asAccessSema::HasModifier(*Function, asEFunctionModifiers::Defaults)
			|| Name == TEXT("ConstructionScript_Implementation")
			|| Name == TEXT("OnActorModifiedInEditor_Implementation")
			|| Name == TEXT("OnComponentModifiedInEditor_Implementation")
			|| (Context.GetTypeContext()->GetOptions().AllowEditorOnlyAccess && Name.StartsWith(TEXT("Editor_")));
	}

	asCSema::asSMemberAccess asCSema::GetMemberAccess(const asCDecl* Member) const
	{
		if (!Member) return {};
		const asCRecordDecl* Owner = Member->GetDeclContext() ? dyn_cast<asCRecordDecl>(Member->GetDeclContext()->GetOwnerDecl()) : nullptr;
		asCRecordDecl* Caller = GetCurrentRecord();
		if (Owner && Caller == Owner) return {true, true, true};
		const asEAccessSpecifier Base = Member->GetAccess();
		if (Base == asEAccessSpecifier::Public) return {true, true, true};

		TArray<asCRecordDecl*> CallerBases;
		TArray<asCRecordDecl*> Pending;
		if (Caller) Pending.Add(Caller);
		TSet<asCRecordDecl*> Visited;
		while (!Pending.IsEmpty())
		{
			asCRecordDecl* Next = Pending.Pop();
			if (!Next || Visited.Contains(Next)) continue;
			Visited.Add(Next); CallerBases.Add(Next);
			for (asCType* Type : Next->GetResolvedBases()) Pending.Add(ResolveRecord(Type));
		}
		if (Base == asEAccessSpecifier::Protected && Owner && CallerBases.Contains(Owner)) return {true, true, true};
		return {};
	}

	bool asCSema::CanAccessMember(const asCDecl* Member) const
	{
		const asSMemberAccess Access = GetMemberAccess(Member);
		if (Access.Edit && IsEditDefaultsContext()) return true;
		if (!Access.Read) return false;
		const auto* Function = dyn_cast<asCFunctionDecl>(Member);
		return !Function || Access.Write || Function->IsConstMethod();
	}

	asCRecoveryExpr* asCSema::ActOnInaccessibleProperty(const FString& Name, asEAccessSpecifier Access, bool Inherited,
		asCSourceRange NameRange, asCSourceRange Range)
	{
		asSDiagnosticRecord Note;
		Note.DiagnosticID = static_cast<asUINT>(asEDiagnosticCatalogID::PropertyAccessDetail);
		Note.Severity = asEDiagnosticSeverity::Note;
		Note.PrimaryRange = NameRange;
		Note.bHasLocation = NameRange.IsOrdered();
		const TCHAR* Qualifier = Access == asEAccessSpecifier::Protected ? TEXT("protected")
			: Inherited ? TEXT("inherited private") : TEXT("private");
		Note.Arguments.Add(asSDiagnosticArgument::FromText(Qualifier));
		Note.Arguments.Add(asSDiagnosticArgument::FromText(Name));
		ReportBodyError(Range, TEXT("inaccessible-member"), MakeArrayView(&Note, 1));
		return Context.Create<asCRecoveryExpr>(Context.Create<asCErrorType>(), MoveTemp(Range));
	}

	asCRecoveryExpr* asCSema::ActOnInaccessibleMember(const asCNamedDecl* Member, asCSourceRange NameRange, asCSourceRange Range)
	{
		const auto* Variable = dyn_cast<asCVarDecl>(Member);
		if (!Variable
			|| (Variable->GetAccess() != asEAccessSpecifier::Private && Variable->GetAccess() != asEAccessSpecifier::Protected))
			return ActOnRecoveryExpression(MoveTemp(Range), TEXT("inaccessible-member"));
		const auto* Owner = Variable->GetDeclContext() ? dyn_cast<asCRecordDecl>(Variable->GetDeclContext()->GetOwnerDecl()) : nullptr;
		TArray<asCRecordDecl*> Pending;
		TSet<asCRecordDecl*> Visited;
		if (auto* Caller = GetCurrentRecord())
			for (asCType* Base : Caller->GetResolvedBases()) Pending.Add(ResolveRecord(Base));
		bool Inherited = false;
		while (!Pending.IsEmpty())
		{
			auto* Next = Pending.Pop();
			if (!Next || Visited.Contains(Next)) continue;
			if (Next == Owner) { Inherited = true; break; }
			Visited.Add(Next);
			for (asCType* Base : Next->GetResolvedBases()) Pending.Add(ResolveRecord(Base));
		}
		return ActOnInaccessibleProperty(Variable->GetName(), Variable->GetAccess(), Inherited, MoveTemp(NameRange), MoveTemp(Range));
	}

	bool asCSema::IsConstructionContext() const
	{
		const asCFunctionDecl* Caller = GetCurrentFunction();
		const asCRecordDecl* Record = GetCurrentRecord();
		return Caller && Caller->GetFunctionKind() == asEFunctionKind::Constructor
			&& Record && Record->GetDeclaredTypeKind() == asETypeDeclKind::Class;
	}

	bool asCSema::CheckCallContext(const asCFunctionDecl& Function, const asCSourceRange& Range)
	{
		if (!CanAccessMember(&Function)) { ReportBodyError(Range, TEXT("inaccessible-function")); return false; }
		if (asAccessSema::HasModifier(Function, asEFunctionModifiers::Defaults) && !IsEditDefaultsContext())
		{ ReportBodyError(Range, TEXT("defaults-only-call-outside-defaults")); return false; }
		if (IsConstructionContext() && asAccessSema::HasModifier(Function, asEFunctionModifiers::UnsafeDuringConstruction))
		{ ReportBodyError(Range, TEXT("unsafe-call-during-construction")); return false; }
		return true;
	}
END_AS_NAMESPACE
