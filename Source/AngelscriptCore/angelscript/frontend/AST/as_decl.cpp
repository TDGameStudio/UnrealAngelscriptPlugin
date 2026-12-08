#include "frontend/AST/as_decl.h"
#include "frontend/AST/as_attr.h"
#include "frontend/AST/as_ast_context.h"

BEGIN_AS_NAMESPACE

asCQualType asCTypeAliasDecl::GetResolvedQualType() const
	{
		asCQualType Result;
		asETypeQualifiers Qualifiers = TypeSyntax.bConst ? asETypeQualifiers::Const : asETypeQualifiers::None;
		if (TypeSyntax.bHandle) Qualifiers = Qualifiers | asETypeQualifiers::Handle | asETypeQualifiers::Nullable;
		if (TypeSyntax.Reference != asETypeReferenceDirection::None) Qualifiers = Qualifiers | asETypeQualifiers::Reference;
		asCQualType::TryCreate(AliasedType, Qualifiers, Result);
		return Result;
	}

	FString asCNamedDecl::GetSemanticKey() const
	{
		if (!GetStableIdentity().IsZero()) return GetStableIdentity().ToHexString();
		FStringView LogicalSourceKey;
		if (GetOwnerContext()) GetOwnerContext()->GetSources().TryGetLogicalSourceKey(GetSourceRange().Begin.FileID, LogicalSourceKey);
		return FString::Printf(TEXT("source-decl:%s:%s:%u:%u"), *FString(LogicalSourceKey), *GetName(),
			GetSourceRange().Begin.ByteOffset, GetSourceRange().End.ByteOffset);
	}

	bool asCDecl::AddAttr(asCAttr* Attr)
	{
		if (!CanMutate() || !Attr || !Attr->AllowsTarget(GetKind())) return false;
		Attrs.Add(Attr);
		return true;
	}

	bool asCNamedDecl::classof(const asCASTNode* Node)
	{
		if (!asCDecl::classof(Node)) return false;
		const asEDeclKind Kind = static_cast<asEDeclKind>(Node->GetRawKind());
		if (Kind == asEDeclKind::TypeAlias) return true;
		return Kind == asEDeclKind::Namespace || Kind == asEDeclKind::Record || Kind == asEDeclKind::EnumConstant || Kind == asEDeclKind::Function || Kind == asEDeclKind::Var || Kind == asEDeclKind::ParmVar || Kind == asEDeclKind::Delegate || Kind == asEDeclKind::Event;
	}

	bool asCDeclContext::AddDecl(asCDecl* Decl)
	{
		if ((Owner && !Owner->CanMutate()) || !Decl || Decl->GetDeclContext()) return false;
		Decl->SetDeclContext(this);
		Decls.Add(Decl);
		if (asCNamedDecl::classof(Decl))
		{
			asCNamedDecl* Named = static_cast<asCNamedDecl*>(Decl);
			LookupTable.FindOrAdd(Named->GetName()).Add(Decl);
		}
		return true;
	}

	TConstArrayView<asCDecl*> asCDeclContext::Lookup(const FString& Name) const
	{
		if (const TArray<asCDecl*>* Found = LookupTable.Find(Name)) return MakeArrayView(*Found);
		return {};
	}

	void asCDeclContext::UpdateLookupName(asCDecl* Decl, const FString& OldName, const FString& NewName)
	{
		if (OldName == NewName || !Decl)
		{
			return;
		}
		if (TArray<asCDecl*>* OldBucket = LookupTable.Find(OldName))
		{
			OldBucket->Remove(Decl);
			if (OldBucket->IsEmpty())
			{
				LookupTable.Remove(OldName);
			}
		}
		LookupTable.FindOrAdd(NewName).AddUnique(Decl);
	}

	bool asCNamedDecl::SetName(FString InName)
	{
		if (!CanMutate())
		{
			return false;
		}
		const FString OldName = MoveTemp(Name);
		Name = MoveTemp(InName);
		if (asCDeclContext* Context = GetDeclContext())
		{
			Context->UpdateLookupName(this, OldName, Name);
		}
		return true;
	}

	bool asCFunctionDecl::AddParameter(asCVarDecl* Parameter)
	{
		if (!CanMutate() || !Parameter || Parameter->GetKind() != asEDeclKind::ParmVar || !AddDecl(Parameter)) return false;
		Parameters.Add(Parameter);
		return true;
	}

	bool asCCallableTypeDecl::AddParameter(asCVarDecl* Parameter)
	{
		if (!CanMutate() || !Parameter || Parameter->GetKind() != asEDeclKind::ParmVar || !AddDecl(Parameter)) return false;
		Parameters.Add(Parameter);
		return true;
	}

END_AS_NAMESPACE
