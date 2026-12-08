#include "frontend/Sema/as_sema.h"

#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_attr.h"
#include "frontend/AST/as_type_context.h"
#include "as_property.h"
#include "as_typeinfo.h"
#include "Containers/Set.h"
#include "Containers/StringConv.h"
#include <charconv>
#include <cmath>

BEGIN_AS_NAMESPACE

asCSema::asCSema(asCASTContext& InContext, asCDiagnosticsEngine& InDiagnostics, FString InStableScope)
		: Context(InContext), Diagnostics(InDiagnostics), StableScope(MoveTemp(InStableScope)) {}

	void asCSema::BeginFragment(asCDeclarationFragment& Fragment)
	{
		CurrentFragment = &Fragment; ContextStack.Reset();
		DiagnosticFragment = MakeUnique<asCDiagnosticFragment>(Diagnostics.CreateFragment(Fragment.GetLogicalSourceKey()));
	}

	void asCSema::EndFragment()
	{
		if (DiagnosticFragment) Diagnostics.Submit(MoveTemp(*DiagnosticFragment));
		DiagnosticFragment.Reset(); CurrentFragment = nullptr; ContextStack.Reset();
	}

	bool asCSema::Attach(asCDecl* Decl, TConstArrayView<asCAttr*> Attrs)
	{
		if (!Decl || !CurrentFragment) return false;
		for (asCAttr* Attr : Attrs)
		{
			bool bTargetValid = Attr && Attr->AllowsTarget(Decl->GetKind());
			if (const asCAnnotationAttr* Annotation = dyn_cast<asCAnnotationAttr>(Attr))
			{
				const auto ValidateArguments = [&](auto&& Self, TConstArrayView<asSAnnotationArgument> Arguments) -> bool
				{
					bool bValid = true;
					for (const asSAnnotationArgument& Argument : Arguments)
					{
						if (Argument.Name.Equals(TEXT("BlueprintGetter"), ESearchCase::IgnoreCase)
							|| Argument.Name.Equals(TEXT("BlueprintSetter"), ESearchCase::IgnoreCase))
						{
							bValid = false;
							if (DiagnosticFragment)
							{
								asSDiagnosticRecord Record;
								Record.DiagnosticID = 3002;
								Record.Severity = asEDiagnosticSeverity::Error;
								Record.PrimaryRange = Argument.Range;
								Record.PrimaryRange.End = Record.PrimaryRange.Begin;
								Record.PrimaryRange.End.ByteOffset += static_cast<asUINT>(Argument.Name.Len());
								Record.Arguments.Add(asSDiagnosticArgument::FromText(TEXT("blueprint-accessor-metadata-removed")));
								Record.Arguments.Add(asSDiagnosticArgument::FromText(Argument.Name));
								DiagnosticFragment->Report(MoveTemp(Record));
							}
						}
						if (!Self(Self, Argument.Arguments)) bValid = false;
					}
					return bValid;
				};
				if (!ValidateArguments(ValidateArguments, Annotation->GetArguments()))
				{
					Decl->MarkInvalid();
					CurrentFragment->MarkError();
					continue;
				}
				if (const asCRecordDecl* Record = dyn_cast<asCRecordDecl>(Decl))
				{
					if (Annotation->GetAnnotationKind() == asEAnnotationKind::UClass) bTargetValid &= Record->GetDeclaredTypeKind() == asETypeDeclKind::Class;
					if (Annotation->GetAnnotationKind() == asEAnnotationKind::UStruct) bTargetValid &= Record->GetDeclaredTypeKind() == asETypeDeclKind::Struct;
					if (Annotation->GetAnnotationKind() == asEAnnotationKind::UEnum) bTargetValid &= Record->GetDeclaredTypeKind() == asETypeDeclKind::Enum;
				}
			}
			if (!bTargetValid)
			{
				Decl->MarkInvalid();
				CurrentFragment->MarkError();
				ReportSyntax(
					Attr ? Attr->GetSourceRange() : Decl->GetSourceRange(),
					TEXT("invalid-attribute-target"),
					static_cast<asUINT>(asEDiagnosticCatalogID::InvalidAttributeTarget));
				continue;
			}
			Decl->AddAttr(Attr);
		}
		if (ContextStack.IsEmpty()) return CurrentFragment->AddTopLevelDecl(Decl);
		return ContextStack.Last()->AddDecl(Decl);
	}

	asCNamespaceDecl* asCSema::ActOnNamespace(FString Name, asCSourceRange Range, TConstArrayView<asCAttr*> Attrs)
	{
		auto* Decl = Context.Create<asCNamespaceDecl>(MoveTemp(Name), MoveTemp(Range)); Attach(Decl, Attrs); return Decl;
	}

	asCTypeAliasDecl* asCSema::ActOnTypeAlias(FString Name, asSTypeSyntax Type, asCSourceRange Range, TConstArrayView<asCAttr*> Attrs)
	{
		auto* Decl = Context.Create<asCTypeAliasDecl>(MoveTemp(Name), MoveTemp(Type), MoveTemp(Range));
		Attach(Decl, Attrs); return Decl;
	}

	asCRecordDecl* asCSema::ActOnRecord(FString Name, asCSourceRange Range, asETypeDeclKind DeclaredTypeKind, TConstArrayView<FString> Bases, TConstArrayView<asCAttr*> Attrs)
	{
		auto* Decl = Context.Create<asCRecordDecl>(MoveTemp(Name), MoveTemp(Range), DeclaredTypeKind);
		for (const FString& Base : Bases) Decl->AddUnresolvedBase(Base);
		// Identity is assigned once the declaration barrier has established its
		// complete lexical namespace and nominal owner.
		Attach(Decl, Attrs); return Decl;
	}

	asCEnumConstantDecl* asCSema::ActOnEnumConstant(
		FString Name,
		int64 Value,
		bool bExplicitValue,
		asCSourceRange Range,
		TConstArrayView<asCAttr*> Attrs)
	{
		auto* Decl = Context.Create<asCEnumConstantDecl>(MoveTemp(Name), Value, bExplicitValue, MoveTemp(Range));
		Attach(Decl, Attrs);
		return Decl;
	}

	asCFunctionDecl* asCSema::ActOnFunction(FString Name, FString ReturnType, asCSourceRange Range, asCSourceRange DeferredBody, TConstArrayView<asCAttr*> Attrs)
	{
		auto* Decl = Context.Create<asCFunctionDecl>(MoveTemp(Name), MoveTemp(Range)); Decl->SetReturnTypeSpelling(MoveTemp(ReturnType));
		if (DeferredBody.IsOrdered()) Decl->SetDeferredBodyRange(MoveTemp(DeferredBody)); Attach(Decl, Attrs); return Decl;
	}

	asCCallableTypeDecl* asCSema::ActOnCallableType(bool bMulticast, asECallableFlavor Flavor, FString Name, asSTypeSyntax ReturnType,
		asCSourceRange Range, TConstArrayView<asCAttr*> Attrs)
	{
		asCCallableTypeDecl* Decl = bMulticast
			? static_cast<asCCallableTypeDecl*>(Context.Create<asCEventDecl>(MoveTemp(Name), MoveTemp(Range)))
			: static_cast<asCCallableTypeDecl*>(Context.Create<asCDelegateDecl>(MoveTemp(Name), MoveTemp(Range)));
		Decl->SetReturnTypeSyntax(MoveTemp(ReturnType));
		Decl->SetFlavor(Flavor);
		Attach(Decl, Attrs);
		return Decl;
	}

	asCVarDecl* asCSema::ActOnVariable(FString Name, FString Type, bool bParameter, asCSourceRange Range, TConstArrayView<asCAttr*> Attrs)
	{
		auto* Decl = Context.Create<asCVarDecl>(bParameter ? asEDeclKind::ParmVar : asEDeclKind::Var, MoveTemp(Name), MoveTemp(Range)); Decl->SetTypeSpelling(MoveTemp(Type));
		if (bParameter && !ContextStack.IsEmpty() && ContextStack.Last()->GetOwnerDecl() && ContextStack.Last()->GetOwnerDecl()->GetKind() == asEDeclKind::Function)
		{
			for (asCAttr* Attr : Attrs)
			{
				if (Attr && Attr->AllowsTarget(Decl->GetKind())) Decl->AddAttr(Attr);
				else { Decl->MarkInvalid(); if (CurrentFragment) CurrentFragment->MarkError(); }
			}
			static_cast<asCFunctionDecl*>(ContextStack.Last()->GetOwnerDecl())->AddParameter(Decl);
		}
		else if (bParameter && !ContextStack.IsEmpty() && asCCallableTypeDecl::classof(ContextStack.Last()->GetOwnerDecl()))
		{
			static_cast<asCCallableTypeDecl*>(ContextStack.Last()->GetOwnerDecl())->AddParameter(Decl);
		}
		else
			Attach(Decl, Attrs);
		return Decl;
	}

	asCDiagnostic asCSema::Diag(const asCSourceRange& Range, asUINT ID)
	{
		if (!DiagnosticFragment)
		{
			return asCDiagnostic();
		}
		return DiagnosticFragment->Diag(Range, ID);
	}

	void asCSema::ReportSyntax(const asCSourceRange& Range, FString Message, asUINT DiagnosticID)
	{
		bExpressionErrors = true;
		if (CurrentInitializer)
		{
			CurrentInitializer->MarkInvalid();
		}
		if (CurrentBody)
		{
			CurrentBody->MarkError(Message);
		}
		if (!DiagnosticFragment || DiagnosticID == 0)
		{
			return;
		}
		asSDiagnosticGroup Group;
		Group.Primary.DiagnosticID = DiagnosticID;
		Group.Primary.Severity = asEDiagnosticSeverity::Error;
		Group.Primary.PrimaryRange = Range;
		Group.Primary.bHasLocation = Range.IsOrdered() || Range.Begin.IsValid();
		if (!Message.IsEmpty())
		{
			Group.Primary.Arguments.Add(asSDiagnosticArgument::FromText(Message));
		}
		if (Message.Contains(TEXT("missing-semicolon")) && Context.GetSources().IsValidRange(Range))
		{
			asSDiagnosticFixAlternative Fix;
			Fix.Title = TEXT("insert semicolon");
			asSSourceEdit Edit;
			FStringView Key;
			uint64 Revision = 0;
			if (Context.GetSources().TryGetLogicalSourceKey(Range.End.FileID, Key)
				&& Context.GetSources().TryGetContentRevision(Range.End.FileID, Revision))
			{
				Edit.LogicalSourceKey = FString(Key);
				Edit.ExpectedRevision = Revision;
				Edit.Range = Context.GetSources().MakeRange(Range.End.FileID, Range.End.ByteOffset, Range.End.ByteOffset);
				Edit.ReplacementUtf8 = { ';' };
				Fix.SourceEdits.Add(MoveTemp(Edit));
				Group.Fixes.Add(MoveTemp(Fix));
			}
		}
		DiagnosticFragment->ReportGroup(MoveTemp(Group));
	}

	asCRecoveryDecl* asCSema::ActOnRecovery(asCSourceRange Range, FString Message, asUINT DiagnosticID)
	{
		auto* Decl = Context.Create<asCRecoveryDecl>(Range); if (CurrentFragment) CurrentFragment->MarkError(); Attach(Decl, {});
		if (DiagnosticID == 3001 || DiagnosticID == 0)
		{
			if (const asUINT Mapped = asDiagnosticIdFromSyntaxReason(Message))
			{
				DiagnosticID = Mapped;
			}
			else if (DiagnosticID == 0)
			{
				return Decl;
			}
		}
		ReportSyntax(Range, MoveTemp(Message), DiagnosticID);
		return Decl;
	}

	void asCSema::DiagnoseRemovedFeature(asERemovedLanguageFeature Feature, asCSourceRange Range)
	{
		const TCHAR* Name = asRemovedLanguageFeatureName(Feature);
		if (CurrentFragment) CurrentFragment->MarkError();
		if (CurrentBody) CurrentBody->MarkError(Name);
		if (CurrentInitializer) CurrentInitializer->MarkInvalid();
		bExpressionErrors = true;
		if (DiagnosticFragment)
		{
			asSDiagnosticRecord Record;
			Record.DiagnosticID = asRemovedLanguageFeatureDiagnostic;
			Record.Severity = asEDiagnosticSeverity::Error;
			Record.PrimaryRange = Range;
			Record.Arguments.Add(asSDiagnosticArgument::FromText(Name));
			DiagnosticFragment->Report(MoveTemp(Record));
		}
	}

	asCAnnotationAttr* asCSema::CreateAnnotation(asEAnnotationKind Kind, TArray<asSAnnotationArgument> Arguments, asCSourceRange Range)
	{
		asEAttrTarget Target = asEAttrTarget::Record;
		if (Kind == asEAnnotationKind::UFunction) Target = asEAttrTarget::Function;
		else if (Kind == asEAnnotationKind::UProperty || Kind == asEAnnotationKind::UParam) Target = asEAttrTarget::Variable;
		else if (Kind == asEAnnotationKind::UMeta) Target = asEAttrTarget::EnumConstant;
		return Context.Create<asCAnnotationAttr>(Kind, MoveTemp(Arguments), MoveTemp(Range), Target);
	}

	asCFlagAttr* asCSema::CreateAnnotation(FString Name, asCSourceRange Range)
	{
		asEAttrTarget Target = asEAttrTarget::Any;
		if (Name.Equals(TEXT("UFUNCTION"), ESearchCase::IgnoreCase)) Target = asEAttrTarget::Function;
		else if (Name.Equals(TEXT("UPROPERTY"), ESearchCase::IgnoreCase)) Target = asEAttrTarget::Variable;
		else if (Name.Equals(TEXT("UCLASS"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("USTRUCT"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("UENUM"), ESearchCase::IgnoreCase)) Target = asEAttrTarget::Record;
		return Context.Create<asCFlagAttr>(MoveTemp(Name), MoveTemp(Range), Target);
	}

	asCStringAttr* asCSema::CreateStringAnnotation(FString Name, FString Value, asCSourceRange Range)
	{
		return Context.Create<asCStringAttr>(MoveTemp(Name), MoveTemp(Value), MoveTemp(Range), asEAttrTarget::Any);
	}

	void asCSema::BeginBody(
		asCBodyFragment& Fragment,
		asFBodyNameLookup InLookup,
		asFBodyTypeLookup InTypeLookup,
		asFStructuredTypeLookup InStructuredLookup,
		asFNominalDeclLookup InNominalLookup, asFBodyInputLookup InBodyInputLookup, asFListInitializationLookup InListLookup,
		asFExternalCallableLookup InExternalLookup, asFExternalPropertyLookup InPropertyLookup, asFExternalGlobalLookup InGlobalLookup)
	{
		CurrentBody = &Fragment;
		BodyLookup = MoveTemp(InLookup);
		BodyTypeLookup = MoveTemp(InTypeLookup);
		StructuredTypeLookup = MoveTemp(InStructuredLookup);
		NominalDeclLookup = MoveTemp(InNominalLookup);
		BodyInputLookup = MoveTemp(InBodyInputLookup);
		ListInitializationLookup = MoveTemp(InListLookup);
		ExternalCallableLookup = MoveTemp(InExternalLookup);
		ExternalPropertyLookup = MoveTemp(InPropertyLookup);
		ExternalGlobalLookup = MoveTemp(InGlobalLookup);
		CurrentInitializer = nullptr;
		bExpressionErrors = false;
		BodyScopes.Reset();
		ControlTargets.Reset();
		NextLocalOrdinal = 0;
		IncompleteMemberBase = nullptr;
		IncompleteCallName.Reset();
		IncompleteCallArguments.Reset();
		ExpectedTypeName.Reset();
		bIncompleteArgumentIsInitList = false;
		bLiveCursorScopeNoted = false;
		LiveCursorScopes.Reset();
		AccessCaller = nullptr;
		FString FragmentKey = Fragment.GetWorkItem().StableFunctionKey.ToHexString();
		if (FragmentKey.IsEmpty() || Fragment.GetWorkItem().StableFunctionKey.IsZero())
		{
			FragmentKey = TEXT("body");
		}
		DiagnosticFragment = MakeUnique<asCDiagnosticFragment>(
			Diagnostics.CreateFragment(FragmentKey));
		if (CurrentBody && CurrentBody->GetWorkItem().Function)
		{
			if (asCRecordDecl* Record = GetCurrentRecord())
			{
				for (const asCVarDecl* Parameter : CurrentBody->GetWorkItem().Function->GetParameters())
				{
					if (!Parameter || Parameter->GetName().IsEmpty() || Parameter->GetName().StartsWith(TEXT("__")))
					{
						continue;
					}
					TArray<asCDecl*> Members;
					LookupMembers(Record, Parameter->GetName(), Members);
					for (const asCDecl* Member : Members)
					{
						if (isa<asCVarDecl>(Member))
						{
							ReportBodyWarning(Parameter->GetSourceRange(), asEDiagnosticCatalogID::ShadowedVariable, Parameter->GetName());
							break;
						}
					}
				}
			}
		}
	}

	void asCSema::EndBody()
	{
		if (CurrentBody && CurrentBody->GetBody() && !CurrentBody->HasErrors())
		{
			CheckUninitializedLocals(CurrentBody->GetBody());
		}
		if (DiagnosticFragment) Diagnostics.Submit(MoveTemp(*DiagnosticFragment));
		DiagnosticFragment.Reset();
		BodyLookup = {};
		BodyTypeLookup = {};
		StructuredTypeLookup = {};
		NominalDeclLookup = {};
		BodyInputLookup = {};
		ExternalCallableLookup = {};
		ExternalPropertyLookup = {};
		ExternalGlobalLookup = {};
		BodyScopes.Reset();
		ControlTargets.Reset();
		CurrentBody = nullptr;
		IncompleteMemberBase = nullptr;
		IncompleteCallName.Reset();
		IncompleteCallArguments.Reset();
		ExpectedTypeName.Reset();
		bIncompleteArgumentIsInitList = false;
		bLiveCursorScopeNoted = false;
		LiveCursorScopes.Reset();
	}

	void asCSema::NoteIncompleteMember(asCExpr* Base)
	{
		IncompleteMemberBase = Base;
	}

	void asCSema::NoteIncompleteCall(FString Name, TArray<asSParsedCallArgument> Arguments)
	{
		if (!IncompleteCallName.IsEmpty())
		{
			return;
		}
		IncompleteCallName = MoveTemp(Name);
		IncompleteCallArguments = MoveTemp(Arguments);
	}

	void asCSema::NoteIncompleteInitList()
	{
		bIncompleteArgumentIsInitList = true;
	}

	void asCSema::NoteLiveCursorScope()
	{
		if (bLiveCursorScopeNoted)
		{
			return;
		}
		bLiveCursorScopeNoted = true;
		LiveCursorScopes = BodyScopes;
	}

	void asCSema::NoteExpectedReturnType()
	{
		if (!ExpectedTypeName.IsEmpty())
		{
			return;
		}
		if (const asCFunctionDecl* Function = GetCurrentFunction())
		{
			ExpectedTypeName = Function->GetReturnTypeSpelling();
		}
	}

	void asCSema::CollectVisibleLocalSymbols(TArray<FString>& OutNames, TArray<FString>& OutTypeNames) const
	{
		const TArray<TMap<FString, asCVarDecl*>>& Scopes = bLiveCursorScopeNoted ? LiveCursorScopes : BodyScopes;
		for (int32 ScopeIndex = Scopes.Num() - 1; ScopeIndex >= 0; --ScopeIndex)
		{
			for (const TPair<FString, asCVarDecl*>& Entry : Scopes[ScopeIndex])
			{
				if (Entry.Key.IsEmpty() || OutNames.Contains(Entry.Key))
				{
					continue;
				}
				OutNames.Add(Entry.Key);
				OutTypeNames.Add(Entry.Value ? Entry.Value->GetTypeSpelling() : FString());
			}
		}
	}


	void asCSema::BeginInitializer(asCVarDecl& Declaration, asFBodyNameLookup InLookup, asFBodyTypeLookup InTypeLookup,
		asFStructuredTypeLookup InStructuredLookup, asFNominalDeclLookup InNominalLookup, asFBodyInputLookup InBodyInputLookup, asFListInitializationLookup InListLookup,
		asFExternalCallableLookup InExternalLookup, asFExternalPropertyLookup InPropertyLookup, asFExternalGlobalLookup InGlobalLookup)
	{
		BeginInitializerContext(Declaration, MoveTemp(InLookup), MoveTemp(InTypeLookup), MoveTemp(InStructuredLookup), MoveTemp(InNominalLookup), MoveTemp(InBodyInputLookup), MoveTemp(InListLookup), MoveTemp(InExternalLookup), MoveTemp(InPropertyLookup), MoveTemp(InGlobalLookup));
	}

	void asCSema::BeginConstantInitializer(asCEnumConstantDecl& Declaration, asFBodyNameLookup InLookup, asFBodyTypeLookup InTypeLookup,
		asFStructuredTypeLookup InStructuredLookup, asFNominalDeclLookup InNominalLookup)
	{
		BeginInitializerContext(Declaration, MoveTemp(InLookup), MoveTemp(InTypeLookup), MoveTemp(InStructuredLookup), MoveTemp(InNominalLookup));
	}

	void asCSema::BeginInitializerContext(asCNamedDecl& Declaration, asFBodyNameLookup InLookup, asFBodyTypeLookup InTypeLookup,
		asFStructuredTypeLookup InStructuredLookup, asFNominalDeclLookup InNominalLookup, asFBodyInputLookup InBodyInputLookup, asFListInitializationLookup InListLookup,
		asFExternalCallableLookup InExternalLookup, asFExternalPropertyLookup InPropertyLookup, asFExternalGlobalLookup InGlobalLookup)
	{
		CurrentBody = nullptr;
		CurrentInitializer = &Declaration;
		ListInitializationLookup = MoveTemp(InListLookup);
		BodyInputLookup = MoveTemp(InBodyInputLookup);
		ExternalCallableLookup = MoveTemp(InExternalLookup);
		ExternalPropertyLookup = MoveTemp(InPropertyLookup);
		ExternalGlobalLookup = MoveTemp(InGlobalLookup);
		bExpressionErrors = false;
		BodyLookup = MoveTemp(InLookup);
		BodyTypeLookup = MoveTemp(InTypeLookup);
		StructuredTypeLookup = MoveTemp(InStructuredLookup);
		NominalDeclLookup = MoveTemp(InNominalLookup);
		BodyScopes.Reset();
		ControlTargets.Reset();
		DiagnosticFragment = MakeUnique<asCDiagnosticFragment>(Diagnostics.CreateFragment(Declaration.GetSemanticKey()));
	}

	bool asCSema::EndInitializer()
	{
		const bool bSucceeded = !bExpressionErrors;
		if (DiagnosticFragment) Diagnostics.Submit(MoveTemp(*DiagnosticFragment));
		DiagnosticFragment.Reset();
		CurrentInitializer = nullptr;
		BodyLookup = {}; BodyTypeLookup = {}; StructuredTypeLookup = {}; NominalDeclLookup = {};
		BodyInputLookup = {};
		ExternalCallableLookup = {};
		ExternalPropertyLookup = {};
		ExternalGlobalLookup = {};
		return bSucceeded;
	}

	bool asCSema::ActOnInitializer(asCVarDecl& Declaration, asCExpr* Value)
	{
		if (Declaration.GetTypeSyntax().NameParts.Num() == 1 && Declaration.GetTypeSyntax().NameParts[0] == TEXT("auto"))
		{
			const asCQualType Inferred = ResolveAutoVariableType(Declaration.GetTypeSyntax(), Value);
			if (!Inferred.IsValid() || !Declaration.SetResolvedQualType(Inferred))
			{ ReportBodyError(Declaration.GetSourceRange(), TEXT("invalid-auto-initializer")); return false; }
		}
		asCExpr* Converted = ConvertTo(Value, Declaration.GetResolvedQualType());
		if (!Converted)
		{
			ReportBodyError(Declaration.GetDeferredInitializerRange(), TEXT("incompatible-declaration-initializer"));
			return false;
		}
		return Declaration.SetInitializer(Converted) && !bExpressionErrors;
	}

	asCQualType asCSema::ResolveBodyType(const asSTypeSyntax& Syntax) const
	{
		if (StructuredTypeLookup) return StructuredTypeLookup(Syntax);
		asCQualType Result;
		if (!BodyTypeLookup || !Syntax.GenericArguments.IsEmpty() || !Syntax.ArrayDimensions.IsEmpty()) return Result;
		asCType* Type = BodyTypeLookup((Syntax.bGlobal ? TEXT("::") : TEXT("")) + Syntax.GetQualifiedName());
		asETypeQualifiers Qualifiers = Syntax.bConst ? asETypeQualifiers::Const : asETypeQualifiers::None;
		if (Syntax.bHandle) Qualifiers = Qualifiers | asETypeQualifiers::Handle | asETypeQualifiers::Nullable;
		if (Syntax.Reference != asETypeReferenceDirection::None) Qualifiers = Qualifiers | asETypeQualifiers::Reference;
		asCQualType::TryCreate(Type, Qualifiers, Result);
		return Result;
	}

	asCVarDecl* asCSema::GetExternalImplicitReceiver() const
	{
		asCFunctionDecl* Function = GetCurrentFunction();
		if (!Function || (static_cast<uint16>(Function->GetModifiers())
			& static_cast<uint16>(asEFunctionModifiers::ExternalImplicitThis)) == 0)
			return nullptr;
		if (Function->GetDeclContext() && isa<asCRecordDecl>(Function->GetDeclContext()->GetOwnerDecl()))
			return nullptr;
		const auto Parameters = Function->GetParameters();
		if (Parameters.IsEmpty()) return nullptr;
		asCRecordDecl* Record = ResolveRecord(Parameters[0]->GetResolvedType());
		return Record && Record->GetDeclaredTypeKind() != asETypeDeclKind::Enum ? Parameters[0] : nullptr;
	}

	asCRecordDecl* asCSema::GetCurrentRecord() const
	{
		for (int32 Index = ContextStack.Num() - 1; Index >= 0; --Index)
			if (asCRecordDecl* Record = dyn_cast<asCRecordDecl>(ContextStack[Index]->GetOwnerDecl())) return Record;
		if (asCFunctionDecl* Function = GetCurrentFunction())
		{
			if (Function->GetDeclContext())
				if (asCRecordDecl* Record = dyn_cast<asCRecordDecl>(Function->GetDeclContext()->GetOwnerDecl())) return Record;
		}
		if (CurrentInitializer && CurrentInitializer->GetDeclContext())
			return dyn_cast<asCRecordDecl>(CurrentInitializer->GetDeclContext()->GetOwnerDecl());
		if (asCVarDecl* Receiver = GetExternalImplicitReceiver())
			return ResolveRecord(Receiver->GetResolvedType());
		return nullptr;
	}

	asCFunctionDecl* asCSema::GetCurrentFunction() const
	{
		if (CurrentBody) return CurrentBody->GetWorkItem().Function;
		if (AccessCaller) return AccessCaller;
		if (CurrentInitializer && CurrentInitializer->GetDeclContext())
			return dyn_cast<asCFunctionDecl>(CurrentInitializer->GetDeclContext()->GetOwnerDecl());
		return nullptr;
	}

	void asCSema::AttachTypoSuggestions(asSDiagnosticGroup& Group, const asCSourceRange& Range, const FString& Written)
	{
		TMap<FString, asCVarDecl*> Visible;
		for (const TMap<FString, asCVarDecl*>& Scope : BodyScopes)
		{
			for (const TPair<FString, asCVarDecl*>& Entry : Scope)
			{
				if (!Entry.Key.IsEmpty()) Visible.Add(Entry.Key, Entry.Value);
			}
		}
		if (CurrentBody && CurrentBody->GetWorkItem().Function)
		{
			for (asCVarDecl* Parameter : CurrentBody->GetWorkItem().Function->GetParameters())
			{
				if (Parameter && !Parameter->GetName().IsEmpty()) Visible.Add(Parameter->GetName(), Parameter);
			}
		}
		TArray<FString> Matches;
		const int32 MaxDistance = Written.Len() >= 5 ? 2 : 1;
		int32 BestDistance = MaxDistance + 1;
		for (const TPair<FString, asCVarDecl*>& Candidate : Visible)
		{
			if (Candidate.Key.Equals(Written, ESearchCase::CaseSensitive)) continue;
			int32 Distance = MaxDistance + 1;
			if (Candidate.Key.Equals(Written, ESearchCase::IgnoreCase))
			{
				Distance = 1;
			}
			else
			{
				const int32 LengthDelta = FMath::Abs(Candidate.Key.Len() - Written.Len());
				if (LengthDelta > MaxDistance) continue;
				TArray<int32> Previous;
				TArray<int32> Current;
				Previous.SetNum(Written.Len() + 1);
				Current.SetNum(Written.Len() + 1);
				for (int32 Column = 0; Column <= Written.Len(); ++Column) Previous[Column] = Column;
				for (int32 Row = 1; Row <= Candidate.Key.Len(); ++Row)
				{
					Current[0] = Row;
					for (int32 Column = 1; Column <= Written.Len(); ++Column)
					{
						const int32 Cost = FChar::ToLower(Candidate.Key[Row - 1]) == FChar::ToLower(Written[Column - 1]) ? 0 : 1;
						Current[Column] = FMath::Min3(Current[Column - 1] + 1, Previous[Column] + 1, Previous[Column - 1] + Cost);
					}
					Swap(Previous, Current);
				}
				Distance = Previous[Written.Len()];
			}
			if (Distance > MaxDistance || Distance > BestDistance) continue;
			if (Distance < BestDistance)
			{
				BestDistance = Distance;
				Matches.Reset();
			}
			Matches.Add(Candidate.Key);
		}
		Matches.Sort();
		for (const FString& Match : Matches)
		{
			asSDiagnosticRecord Note;
			Note.DiagnosticID = static_cast<asUINT>(asEDiagnosticCatalogID::DidYouMean);
			Note.Severity = asEDiagnosticSeverity::Note;
			asCVarDecl* Declaration = Visible.FindRef(Match);
			const asCSourceRange NoteRange = Declaration ? Declaration->GetSourceRange() : Range;
			Note.PrimaryRange = NoteRange;
			Note.bHasLocation = NoteRange.IsOrdered() || NoteRange.Begin.IsValid();
			Note.Arguments.Add(asSDiagnosticArgument::FromText(Match));
			Group.Notes.Add(MoveTemp(Note));
		}
		if (Matches.Num() != 1 || !Context.GetSources().IsValidRange(Range)) return;
		asSDiagnosticFixAlternative Fix;
		Fix.Title = FString::Printf(TEXT("replace with %s"), *Matches[0]);
		asSSourceEdit Edit;
		FStringView Key;
		uint64 Revision = 0;
		if (Context.GetSources().TryGetLogicalSourceKey(Range.Begin.FileID, Key)
			&& Context.GetSources().TryGetContentRevision(Range.Begin.FileID, Revision))
		{
			Edit.LogicalSourceKey = FString(Key);
			Edit.ExpectedRevision = Revision;
			Edit.Range = Range;
			TConstArrayView<uint8> Original;
			if (Context.GetSources().TryGetBytes(Range, Original))
			{
				Edit.ExpectedOriginalUtf8.Append(Original.GetData(), Original.Num());
			}
			const FTCHARToUTF8 Converted(*Matches[0]);
			Edit.ReplacementUtf8.Append(reinterpret_cast<const uint8*>(Converted.Get()), Converted.Length());
			Fix.SourceEdits.Add(MoveTemp(Edit));
			Group.Fixes.Add(MoveTemp(Fix));
		}
	}

	void asCSema::ReportBodyError(const asCSourceRange& Range, FString Message, TConstArrayView<asSDiagnosticRecord> Notes)
	{
		bExpressionErrors = true;
		if (CurrentInitializer) CurrentInitializer->MarkInvalid();
		if (CurrentBody) CurrentBody->MarkError(Message);
		if (!DiagnosticFragment) return;
		asUINT ID = asDiagnosticIdFromSemanticReason(Message);
		if (ID == 0) ID = static_cast<asUINT>(asEDiagnosticCatalogID::GenericSemantic);
		asSDiagnosticGroup Group;
		Group.Primary.DiagnosticID = ID;
		Group.Primary.Severity = asEDiagnosticSeverity::Error;
		Group.Primary.PrimaryRange = Range;
		Group.Primary.bHasLocation = Range.IsOrdered() || Range.Begin.IsValid();
		FString Argument = Message;
		if (Message.StartsWith(TEXT("unresolved-reference:")))
		{
			Argument = Message.Mid(21);
			AttachTypoSuggestions(Group, Range, Argument);
		}
		else if (Message.StartsWith(TEXT("unresolved-call:"))) Argument = Message.Mid(16);
		else if (Message.StartsWith(TEXT("duplicate-local:"))) Argument = Message.Mid(16);
		Group.Primary.Arguments.Add(asSDiagnosticArgument::FromText(Argument));
		Group.Notes.Append(Notes.GetData(), Notes.Num());
		DiagnosticFragment->ReportGroup(MoveTemp(Group));
	}

	asCIntegerLiteral* asCSema::ActOnIntegerLiteral(int64 Value, asCSourceRange Range)
	{
		asCIntegerLiteral* Literal = Context.Create<asCIntegerLiteral>(Value, MoveTemp(Range));
		Literal->SetExpressionSemantics(Context.GetBuiltinType(asEPrimitiveType::Int32), asEValueCategory::PRValue);
		return Literal;
	}

	asCExpr* asCSema::TryActOnTypeValue(const FString& Name, asCSourceRange Range)
	{
		asCType* Type = BodyTypeLookup ? BodyTypeLookup(Name) : nullptr;
		const auto* Nominal = dyn_cast<asCNominalType>(Type);
		asSNominalTypeDescriptor Descriptor;
		auto& Registry = Context.GetTypeContext()->GetIdentityRegistry();
		if (!Nominal || Registry.ResolveNominalType(Nominal->GetDeclarationIdentity(), Descriptor) != asETypeIdentityStatus::Succeeded
			|| Descriptor.Kind != asETypeDeclKind::Class) return nullptr;
		auto NamedType = [&](const asCType* Candidate, const TCHAR* Wanted)
		{
			if (const auto* Generic = dyn_cast<asCGenericType>(Candidate)) Candidate = Generic->GetTemplateType();
			const auto* N = dyn_cast<asCNominalType>(Candidate);
			asSNominalTypeDescriptor D;
			return N && Registry.ResolveNominalType(N->GetDeclarationIdentity(), D) == asETypeIdentityStatus::Succeeded && D.Name == Wanted;
		};
		TArray<FString> TypeNames{Name};
		const FString Qualified = (Descriptor.NamespacePath.IsEmpty() ? FString() : FString::Join(Descriptor.NamespacePath, TEXT("::")) + TEXT("::")) + Descriptor.Name;
		TypeNames.AddUnique(Qualified);
		for (const FString& TypeName : TypeNames)
		{
			const int32 Scope = TypeName.Find(TEXT("::"), ESearchCase::CaseSensitive, ESearchDir::FromEnd);
			const FString CellName = (Scope == INDEX_NONE ? FString() : TypeName.Left(Scope + 2))
				+ TEXT("__StaticType_") + (Scope == INDEX_NONE ? TypeName : TypeName.Mid(Scope + 2));
			// Source classes already own a class-value cell. Reference that exact
			// declaration, without looking up another local with its reserved name.
			if (BodyLookup)
			{
				const auto Found = BodyLookup(CellName);
				if (Found.Num() == 1)
					if (auto* Variable = dyn_cast<asCVarDecl>(Found[0]); Variable && NamedType(Variable->GetResolvedType(), TEXT("TSubclassOf")))
					{
						auto* Ref = Context.Create<asCDeclRefExpr>(Variable, Range);
						Ref->SetExpressionQualType(Variable->GetResolvedQualType(), asEValueCategory::LValue);
						return Ref;
					}
			}
			if (ExternalGlobalLookup)
			{
				const auto Found = ExternalGlobalLookup(CellName);
				if (!Found.bAmbiguous && Found.Property)
				{
					const asCQualType Q = asCallAssessment::QualTypeFromHost(Context, Found.Property->type);
					if (Q.IsValid() && NamedType(Q.GetType(), TEXT("TSubclassOf")))
					{
						auto* Ref = Context.Create<asCDeclRefExpr>(Found.Property, Found.Property->GetStableKey(), Range);
						Ref->SetExpressionQualType(Q, asEValueCategory::LValue);
						return Ref;
					}
				}
			}
			// Native reflected classes expose a frozen, zero-argument class getter.
			if (ExternalCallableLookup)
				for (const auto& Getter : ExternalCallableLookup(TypeName + TEXT("::StaticClass")))
				{
					const int32 Count = Getter.Function ? Getter.Function->GetParamCount() : Getter.Signature ? Getter.Signature->GetParameterTypes().Num() : -1;
					const asCQualType Return = Getter.Function ? asCallAssessment::QualTypeFromHost(Context, Getter.Function->returnType) : Getter.Signature ? Getter.Signature->GetReturnType() : asCQualType();
					if (Count == 0 && Return.IsValid() && NamedType(Return.GetType(), TEXT("UClass")))
						return ActOnExternalCall(Getter, {}, {}, Range);
				}
		}
		return nullptr;
	}

	asCExpr* asCSema::ActOnDeclReference(FString Name, asCSourceRange Range)
	{
		asCDecl* Referenced = nullptr;
		for (int32 ScopeIndex = BodyScopes.Num() - 1; !Referenced && ScopeIndex >= 0; --ScopeIndex)
			Referenced = BodyScopes[ScopeIndex].FindRef(Name);
		if (!Referenced && CurrentBody && CurrentBody->GetWorkItem().Function)
		{
			for (asCVarDecl* Parameter : CurrentBody->GetWorkItem().Function->GetParameters())
			{
				if (Parameter->GetName() == Name)
				{
					Referenced = Parameter;
					break;
				}
			}
		}
		if (!Referenced && ExternalGlobalLookup)
		{
			const asSExternalGlobal Found = ExternalGlobalLookup(Name);
			if (Found.bAmbiguous)
			{
				ReportBodyError(Range, FString::Printf(TEXT("unresolved-reference:%s"), *Name));
				return Context.Create<asCRecoveryExpr>(Context.Create<asCErrorType>(), MoveTemp(Range));
			}
			if (Found.Enum)
			{
				const asCQualType Type = asCallAssessment::QualTypeFromHost(Context, asCDataType::CreateType(const_cast<asCEnumType*>(Found.Enum), false));
				if (Type.IsValid())
				{
					auto* Reference = Context.Create<asCDeclRefExpr>(Found.Enum, Found.EnumIndex, Found.EnumIdentity, MoveTemp(Range));
					Reference->SetExpressionQualType(Type, asEValueCategory::PRValue);
					return Reference;
				}
			}
			if (Found.Property)
			{
				const asCQualType Type = asCallAssessment::QualTypeFromHost(Context, Found.Property->type);
				if (Type.IsValid())
				{
					auto* Reference = Context.Create<asCDeclRefExpr>(Found.Property, Found.Property->GetStableKey(), MoveTemp(Range));
					Reference->SetExpressionQualType(Type, asEValueCategory::LValue);
					return Reference;
				}
			}
		}
		if (!Referenced && BodyLookup)
		{
			const TConstArrayView<asCDecl*> Found = BodyLookup(Name);
			if (Found.Num() == 1) Referenced = Found[0];
		}
		if (!Referenced && !Name.Contains(TEXT("::")))
		{
			TArray<asCDecl*> Members;
			LookupMembers(GetCurrentRecord(), Name, Members);
			if (Members.Num() == 1) Referenced = Members[0];
		}
		if (!Referenced && !Name.Contains(TEXT("::")) && ExternalPropertyLookup)
			if (asCRecordDecl* Record = GetCurrentRecord())
				for (asCType* Base : Record->GetResolvedBases())
					if (ResolveExternalProperty(Base, Name).Property)
						return ActOnMember(ActOnThis(true, Range), Name, Range, Range);
		if (!Referenced || isa<asCRecordDecl>(Referenced) || isa<asCTypeAliasDecl>(Referenced))
			if (asCExpr* TypeValue = TryActOnTypeValue(Name, Range)) return TypeValue;
		if (!Referenced)
		{
			ReportBodyError(Range, FString::Printf(TEXT("unresolved-reference:%s"), *Name));
			return Context.Create<asCRecoveryExpr>(Context.Create<asCErrorType>(), MoveTemp(Range));
		}

		if (Referenced->GetDeclContext() && dyn_cast<asCRecordDecl>(Referenced->GetDeclContext()->GetOwnerDecl())
			&& !isa<asCEnumConstantDecl>(Referenced))
			return ActOnMember(ActOnThis(true, Range), Name, Range, Range);
		asCDeclRefExpr* Reference = Context.Create<asCDeclRefExpr>(Referenced, MoveTemp(Range));
		asCType* Type = nullptr;
		asEValueCategory Category = asEValueCategory::LValue;
		if (asCVarDecl* Variable = dyn_cast<asCVarDecl>(Referenced))
		{
			Type = Variable->GetResolvedType();
			Reference->SetExpressionQualType(Variable->GetResolvedQualType(), Category);
			return Reference;
		}
		else if (asCFunctionDecl* Function = dyn_cast<asCFunctionDecl>(Referenced))
		{
			Type = Function->GetResolvedSignature();
			Category = asEValueCategory::PRValue;
		}
		else if (asCEnumConstantDecl* Constant = dyn_cast<asCEnumConstantDecl>(Referenced))
		{
			asCRecordDecl* Owner = Constant->GetDeclContext() ? dyn_cast<asCRecordDecl>(Constant->GetDeclContext()->GetOwnerDecl()) : nullptr;
			asSStableTypeUseDescriptor Use;
			Use.Kind = asETypeUseKind::Nominal;
			Use.Declaration = Owner ? Owner->GetStableIdentity() : asSStableKey{};
			asSStableKey Key;
			if (Owner && Owner->GetDeclaredTypeKind() == asETypeDeclKind::Enum
				&& Context.GetTypeContext()->GetIdentityRegistry().InternTypeUse(Use, Key) == asETypeIdentityStatus::Succeeded)
				Type = Context.GetNominalType(Use.Declaration, Key);
			Category = asEValueCategory::PRValue;
		}
		if (!Type) Type = Context.Create<asCErrorType>();
		Reference->SetExpressionSemantics(Type, Category);
		return Reference;
	}

	namespace
	{
		bool SameBodyType(const asCType* Left, const asCType* Right)
		{
			if (Left == Right) return true;
			if (!Left || !Right || Left->GetKind() != Right->GetKind()) return false;
			if (const asCBuiltinType* LeftBuiltin = dyn_cast<asCBuiltinType>(Left))
			{
				const asCBuiltinType* RightBuiltin = dyn_cast<asCBuiltinType>(Right);
				return RightBuiltin && LeftBuiltin->GetPrimitive() == RightBuiltin->GetPrimitive();
			}
			return Left->HasStableIdentity() && Right->HasStableIdentity() &&
				Left->GetStableIdentity() == Right->GetStableIdentity();
		}

		bool IsEnumBodyType(const asCType* Type)
		{
			const asCNominalType* Nominal = dyn_cast<asCNominalType>(Type);
			asSNominalTypeDescriptor Descriptor;
			return Nominal && Nominal->GetOwnerContext()
				&& Nominal->GetOwnerContext()->GetTypeContext()->GetIdentityRegistry().ResolveNominalType(Nominal->GetDeclarationIdentity(), Descriptor) == asETypeIdentityStatus::Succeeded
				&& Descriptor.Kind == asETypeDeclKind::Enum;
		}

		bool IsNumericBodyType(const asCType* Type)
		{
			const asCBuiltinType* Builtin = dyn_cast<asCBuiltinType>(Type);
			return IsEnumBodyType(Type) || (Builtin && Builtin->GetPrimitive() != asEPrimitiveType::Void && Builtin->GetPrimitive() != asEPrimitiveType::Bool);
		}

		bool IsBoolBodyType(const asCType* Type)
		{
			const asCBuiltinType* Builtin = dyn_cast<asCBuiltinType>(Type);
			return Builtin && Builtin->GetPrimitive() == asEPrimitiveType::Bool;
		}

		bool IsIntegralBodyType(const asCType* Type)
		{
			const asCBuiltinType* Builtin = dyn_cast<asCBuiltinType>(Type);
			return IsEnumBodyType(Type) || (IsNumericBodyType(Type) && Builtin->GetPrimitive() != asEPrimitiveType::Float32
				&& Builtin->GetPrimitive() != asEPrimitiveType::Float64);
		}

		asEPrimitiveType CommonNumericPrimitive(const asCType* Left, const asCType* Right)
		{
			const asEPrimitiveType A = IsEnumBodyType(Left) ? asEPrimitiveType::Int32 : cast<asCBuiltinType>(Left)->GetPrimitive();
			const asEPrimitiveType B = IsEnumBodyType(Right) ? asEPrimitiveType::Int32 : cast<asCBuiltinType>(Right)->GetPrimitive();
			for (asEPrimitiveType Wide : {asEPrimitiveType::Float64, asEPrimitiveType::Float32,
				asEPrimitiveType::UInt64, asEPrimitiveType::Int64, asEPrimitiveType::UInt32})
				if (A == Wide || B == Wide) return Wide;
			return asEPrimitiveType::Int32;
		}

		bool IsAssignment(asEBinaryOperator Operator)
		{
			return Operator >= asEBinaryOperator::Assign;
		}

		bool RequiresIntegral(asEBinaryOperator Operator)
		{
			switch (Operator)
			{
			case asEBinaryOperator::ShiftLeft: case asEBinaryOperator::ShiftRight: case asEBinaryOperator::ShiftRightArithmetic:
			case asEBinaryOperator::BitwiseAnd: case asEBinaryOperator::BitwiseXor: case asEBinaryOperator::BitwiseOr:
			case asEBinaryOperator::ShiftLeftAssign: case asEBinaryOperator::ShiftRightAssign: case asEBinaryOperator::ShiftRightArithmeticAssign:
			case asEBinaryOperator::BitwiseAndAssign: case asEBinaryOperator::BitwiseXorAssign: case asEBinaryOperator::BitwiseOrAssign:
				return true;
			default: return false;
			}
		}
	}

	asCExpr* asCSema::ActOnNumericLiteral(FString Spelling, asCSourceRange Range)
	{
		// A pp-number is deliberately more permissive than a language literal.
		// Like Clang's NumericLiteralParser, validate the entire token, then
		// select a representable type; never silently truncate a valid prefix.
		auto Invalid = [&]() -> asCExpr*
		{
			return ActOnRecoveryExpression(Range, FString::Printf(TEXT("invalid-numeric-literal:%s"), *Spelling));
		};
		int32 Radix = 10;
		int32 Index = 0;
		bool bBased = false;
		if (Spelling.Len() >= 2 && Spelling[0] == TEXT('0'))
		{
			switch (Spelling[1])
			{
			case TEXT('x'): case TEXT('X'): Radix = 16; bBased = true; break;
			case TEXT('b'): case TEXT('B'): Radix = 2; bBased = true; break;
			case TEXT('o'): case TEXT('O'): Radix = 8; bBased = true; break;
			case TEXT('d'): case TEXT('D'): Radix = 10; bBased = true; break;
			default: break;
			}
			if (bBased) Index = 2;
		}
		const bool bFloating = !bBased && (Spelling.Contains(TEXT(".")) || Spelling.Contains(TEXT("e")) || Spelling.Contains(TEXT("E")));
		if (bFloating)
		{
			bool bFloat32 = Spelling.EndsWith(TEXT("f"), ESearchCase::IgnoreCase);
			const int32 End = Spelling.Len() - (bFloat32 ? 1 : 0);
			int32 Digits = 0;
			while (Index < End && Spelling[Index] >= TEXT('0') && Spelling[Index] <= TEXT('9')) { ++Digits; ++Index; }
			if (Index < End && Spelling[Index] == TEXT('.'))
			{
				++Index;
				while (Index < End && Spelling[Index] >= TEXT('0') && Spelling[Index] <= TEXT('9')) { ++Digits; ++Index; }
			}
			if (Digits == 0) return Invalid();
			if (Index < End && (Spelling[Index] == TEXT('e') || Spelling[Index] == TEXT('E')))
			{
				++Index;
				if (Index < End && (Spelling[Index] == TEXT('+') || Spelling[Index] == TEXT('-'))) ++Index;
				const int32 ExponentBegin = Index;
				while (Index < End && Spelling[Index] >= TEXT('0') && Spelling[Index] <= TEXT('9')) ++Index;
				if (Index == ExponentBegin) return Invalid();
			}
			if (Index != End) return Invalid();
			FTCHARToUTF8 Bytes(*Spelling, End);
			double Value = 0.0;
			const std::from_chars_result Parsed = std::from_chars(Bytes.Get(), Bytes.Get() + Bytes.Length(), Value);
			if (Parsed.ec != std::errc() || Parsed.ptr != Bytes.Get() + Bytes.Length() || !std::isfinite(Value)) return Invalid();
			if (bFloat32)
			{
				const float Narrow = static_cast<float>(Value);
				if (!std::isfinite(Narrow)) return Invalid();
				Value = static_cast<double>(Narrow);
			}
			asCFloatingLiteral* Literal = Context.Create<asCFloatingLiteral>(Value, Range);
			Literal->SetExpressionSemantics(Context.GetBuiltinType(bFloat32 ? asEPrimitiveType::Float32 : asEPrimitiveType::Float64), asEValueCategory::PRValue);
			return Literal;
		}
		if (Index >= Spelling.Len()) return Invalid();
		uint64 Value = 0;
		for (; Index < Spelling.Len(); ++Index)
		{
			const TCHAR Character = Spelling[Index];
			const int32 Digit = Character >= TEXT('0') && Character <= TEXT('9') ? Character - TEXT('0')
				: Character >= TEXT('a') && Character <= TEXT('f') ? Character - TEXT('a') + 10
				: Character >= TEXT('A') && Character <= TEXT('F') ? Character - TEXT('A') + 10 : -1;
			if (Digit < 0 || Digit >= Radix || Value > (MAX_uint64 - static_cast<uint64>(Digit)) / static_cast<uint64>(Radix)) return Invalid();
			Value = Value * static_cast<uint64>(Radix) + static_cast<uint64>(Digit);
		}
		const asEPrimitiveType Primitive = bBased
			? (Value <= MAX_uint32 ? asEPrimitiveType::UInt32 : asEPrimitiveType::UInt64)
			: Value <= MAX_int32 ? asEPrimitiveType::Int32
			: Value <= static_cast<uint64>(MAX_int64) ? asEPrimitiveType::Int64 : asEPrimitiveType::UInt64;
		asCIntegerLiteral* Literal = Context.Create<asCIntegerLiteral>(static_cast<int64>(Value), Range);
		Literal->SetExpressionSemantics(Context.GetBuiltinType(Primitive), asEValueCategory::PRValue);
		return Literal;
	}

	asCBooleanLiteral* asCSema::ActOnBooleanLiteral(bool Value, asCSourceRange Range)
	{
		asCBooleanLiteral* Literal = Context.Create<asCBooleanLiteral>(Value, MoveTemp(Range));
		Literal->SetExpressionSemantics(Context.GetBuiltinType(asEPrimitiveType::Bool), asEValueCategory::PRValue);
		return Literal;
	}

	asCExpr* asCSema::ConvertTo(asCExpr* Value, asCType* Type)
	{
		if (!Value || !Type) return nullptr;
		if (SameBodyType(Value->GetExpressionType(), Type)) return Value;
		asCQualType Target;
		asCQualType::TryCreate(Type, asETypeQualifiers::None, Target);
		if (asCExpr* UserConversion = ConvertUserDefined(Value, Target, false)) return UserConversion;
		if (IsEnumBodyType(Type)) return nullptr; // numeric-to-enum requires an explicit cast
		if (!IsNumericBodyType(Value->GetExpressionType()) || !IsNumericBodyType(Type)) return nullptr;
        // Numeric casts consume a value. A reference returned by a native
        // accessor must first be represented as an explicit lvalue-to-rvalue read.
        if (Value->GetExpressionQualType().IsReference())
        {
            if (Value->GetValueCategory() != asEValueCategory::LValue) return nullptr;
            auto* Read = Context.Create<asCImplicitCastExpr>(Value, asEImplicitConversionKind::LValueToRValue, Value->GetSourceRange());
            Read->SetExpressionSemantics(Value->GetExpressionType(), asEValueCategory::PRValue);
            Value = Read;
        }
		asCImplicitCastExpr* Conversion = Context.Create<asCImplicitCastExpr>(Value, asEImplicitConversionKind::Numeric, Value->GetSourceRange());
		Conversion->SetExpressionSemantics(Type, asEValueCategory::PRValue);
		return Conversion;
	}

	asCExpr* asCSema::ActOnParen(asCExpr* SubExpr, asCSourceRange Range)
	{
		if (!SubExpr) return ActOnRecoveryExpression(Range, TEXT("missing-parenthesized-expression"));
		asCParenExpr* Result = Context.Create<asCParenExpr>(SubExpr, Range);
		Result->SetExpressionQualType(SubExpr->GetExpressionQualType(), SubExpr->GetValueCategory());
		Result->SetReadOnly(SubExpr->IsReadOnly());
		return Result;
	}

	asCExpr* asCSema::ActOnUnary(asEUnaryOperator Operator, asCExpr* Operand, asCSourceRange OperatorRange, asCSourceRange Range)
	{
		if (!Operand) return ActOnRecoveryExpression(Range, TEXT("missing-unary-operand"));
		if (Operator == asEUnaryOperator::LogicalNot && !CheckCondition(Operand))
			return ActOnRecoveryExpression(Range, TEXT("invalid-unary-operand-type"));
		asCType* Type = Operand->GetExpressionType();
		if (Operator == asEUnaryOperator::Minus && !IsNumericBodyType(Type))
		{
			TArray<asCDecl*> Members;
			LookupMembers(ResolveRecord(Type), TEXT("opNeg"), Members);
			asCExpr* Call = !Members.IsEmpty() ? ActOnMemberCall(Operand, TEXT("opNeg"), {}, OperatorRange, Range)
				: TryActOnExternalMemberCall(Operand, TEXT("opNeg"), {}, Range, OperatorRange);
			if (Call) return Call;
		}
		const bool bIncrement = Operator >= asEUnaryOperator::PreIncrement;
		if (Operator == asEUnaryOperator::LogicalNot ? !IsBoolBodyType(Type)
			: Operator == asEUnaryOperator::BitwiseNot ? !IsIntegralBodyType(Type) : !IsNumericBodyType(Type))
			return ActOnRecoveryExpression(Range, TEXT("invalid-unary-operand-type"));
		if (bIncrement && (Operand->GetValueCategory() != asEValueCategory::LValue || Operand->IsReadOnly()))
			return ActOnRecoveryExpression(Range, TEXT("increment-requires-modifiable-lvalue"));
		if (!bIncrement && IsIntegralBodyType(Type))
		{
			Type = Context.GetBuiltinType(CommonNumericPrimitive(Type, Context.GetBuiltinType(asEPrimitiveType::Int32)));
			Operand = ConvertTo(Operand, Type);
		}
		asCUnaryOperator* Result = Context.Create<asCUnaryOperator>(Operator, Operand, OperatorRange, Range);
		const bool bPreIncrement = Operator == asEUnaryOperator::PreIncrement || Operator == asEUnaryOperator::PreDecrement;
		Result->SetExpressionSemantics(Type, bPreIncrement ? asEValueCategory::LValue : asEValueCategory::PRValue);
		return Result;
	}

	asCExpr* asCSema::ActOnBinary(asEBinaryOperator Operator, asCExpr* Left, asCExpr* Right, asCSourceRange OperatorRange, asCSourceRange Range)
	{
		if (!Left || !Right) return ActOnRecoveryExpression(Range, TEXT("missing-binary-operand"));
		if (Left->IsInvalid() || isa<asCRecoveryExpr>(Left) || Right->IsInvalid() || isa<asCRecoveryExpr>(Right))
		{
			return Context.Create<asCRecoveryExpr>(Context.Create<asCErrorType>(), MoveTemp(Range));
		}
		if (Operator == asEBinaryOperator::Add)
		{
			if (const auto* LeftStr = dyn_cast<asCStringLiteral>(Left))
			{
				if (const auto* RightStr = dyn_cast<asCStringLiteral>(Right))
				{
					return MakeFoldedStringLiteral(LeftStr->GetValue() + RightStr->GetValue(), MoveTemp(Range));
				}
			}
		}
		asCType* LeftType = Left->GetExpressionType();
		asCType* RightType = Right->GetExpressionType();
		const bool bAssignment = IsAssignment(Operator);
		const bool bLogical = Operator == asEBinaryOperator::LogicalAnd || Operator == asEBinaryOperator::LogicalOr || Operator == asEBinaryOperator::LogicalXor;
		const bool bEquality = Operator == asEBinaryOperator::Equal || Operator == asEBinaryOperator::NotEqual;
		const bool bComparison = bEquality || Operator == asEBinaryOperator::Less || Operator == asEBinaryOperator::Greater
			|| Operator == asEBinaryOperator::LessEqual || Operator == asEBinaryOperator::GreaterEqual;
		if (bAssignment && (Left->GetValueCategory() != asEValueCategory::LValue || Left->IsReadOnly()))
			return ActOnRecoveryExpression(Range, TEXT("assignment-requires-modifiable-lvalue"));
		// Use the existing member-call resolver and lowering for overloaded
		// value operators; argument conversions, const access and ownership stay shared.
		// A value may compare against an object handle. Handle receivers retain
		// identity comparison below rather than dispatching value equality.
		// The configured string type exposes ordering in source. Other native
		// types can provide opCmp for containers without exposing these operators.
		// Source records expose their authored opCmp through relational operators.
		const bool bStringOrdering = bComparison && !bEquality && LeftType && BodyTypeLookup
			&& !Left->GetExpressionQualType().IsHandle()
			&& SameBodyType(LeftType, BodyTypeLookup(Context.GetTypeContext()->GetOptions().StringLiteralTypeName));
		const bool bOrderingOverload = bStringOrdering || (bComparison && !bEquality
			&& !Left->GetExpressionQualType().IsHandle() && ResolveRecord(LeftType));
		const TCHAR* Overload = nullptr;
		switch (Operator)
		{
		case asEBinaryOperator::Assign:
			if (!Left->GetExpressionQualType().IsHandle()) Overload = TEXT("opAssign");
			break;
		case asEBinaryOperator::Add: Overload = TEXT("opAdd"); break;
		case asEBinaryOperator::Subtract: Overload = TEXT("opSub"); break;
		case asEBinaryOperator::Multiply: Overload = TEXT("opMul"); break;
		case asEBinaryOperator::Divide: Overload = TEXT("opDiv"); break;
		case asEBinaryOperator::Modulo: Overload = TEXT("opMod"); break;
		case asEBinaryOperator::AddAssign: Overload = TEXT("opAddAssign"); break;
		case asEBinaryOperator::SubtractAssign: Overload = TEXT("opSubAssign"); break;
		case asEBinaryOperator::MultiplyAssign: Overload = TEXT("opMulAssign"); break;
		case asEBinaryOperator::DivideAssign: Overload = TEXT("opDivAssign"); break;
		case asEBinaryOperator::ModuloAssign: Overload = TEXT("opModAssign"); break;
		case asEBinaryOperator::Equal:
		case asEBinaryOperator::NotEqual:
			if (!Left->GetExpressionQualType().IsHandle()) Overload = TEXT("opEquals");
			break;
		default:
			if (bOrderingOverload) Overload = TEXT("opCmp");
			break;
		}
		if (Overload)
		{
			asSParsedCallArgument Argument; Argument.Value = Right;
			TArray<asCDecl*> Members;
			LookupMembers(ResolveRecord(LeftType), Overload, Members);
			const asSParsedCallArgument Arguments[] = {Argument};
			asCExpr* Call = !Members.IsEmpty() ? ActOnMemberCall(Left, Overload, {Argument}, OperatorRange, Range)
				: TryActOnExternalMemberCall(Left, Overload, MakeArrayView(Arguments), Range, OperatorRange);
			if (Call)
			{
				if (bEquality)
				{
					const auto* Result = dyn_cast<asCBuiltinType>(Call->GetExpressionType());
					if (!Result || Result->GetPrimitive() != asEPrimitiveType::Bool) return ActOnRecoveryExpression(Range, TEXT("equality-operator-requires-bool"));
					if (Operator == asEBinaryOperator::NotEqual) return ActOnUnary(asEUnaryOperator::LogicalNot, Call, OperatorRange, Range);
				}
				if (bOrderingOverload)
				{
					if (!SameBodyType(Call->GetExpressionType(), Context.GetBuiltinType(asEPrimitiveType::Int32)))
						return ActOnRecoveryExpression(Range, bStringOrdering
							? TEXT("string-ordering-operator-requires-int32") : TEXT("ordering-operator-requires-int32"));
					auto* Result = Context.Create<asCBinaryOperator>(Operator, Call, ActOnIntegerLiteral(0, OperatorRange), OperatorRange, Range);
					Result->SetExpressionSemantics(Context.GetBuiltinType(asEPrimitiveType::Bool), asEValueCategory::PRValue);
					return Result;
				}
				return Call;
			}
		}
		// Reversed addition belongs to the right operand. Reuse ordinary member
		// resolution so const access, native callers and return ownership agree.
		if (Operator == asEBinaryOperator::Add)
		{
			asSParsedCallArgument Argument; Argument.Value = Left;
			TArray<asCDecl*> Members;
			LookupMembers(ResolveRecord(RightType), TEXT("opAdd_r"), Members);
			const asSParsedCallArgument Arguments[] = {Argument};
			asCExpr* Call = !Members.IsEmpty() ? ActOnMemberCall(Right, TEXT("opAdd_r"), {Argument}, OperatorRange, Range)
				: TryActOnExternalMemberCall(Right, TEXT("opAdd_r"), MakeArrayView(Arguments), Range, OperatorRange);
			if (Call) return Call;
		}
		asCType* ResultType = LeftType;
		if (Operator == asEBinaryOperator::Assign)
		{
			// Assignment copies into the referred object; it does not bind the source
			// to a mutable reference returned by an indexer or another function.
			asCQualType Target = Left->GetExpressionQualType();
			if (Target.IsReference())
			{
				const uint8 Qualifiers = static_cast<uint8>(Target.GetQualifiers()) & ~static_cast<uint8>(asETypeQualifiers::Reference);
				if (!asCQualType::TryCreateRaw(LeftType, Qualifiers, Target)) return ActOnRecoveryExpression(Range, TEXT("incompatible-assignment"));
			}
			if (asCExpr* Converted = ConvertTo(Right, Target))
				Right = Converted;
			else
			{
				// Native values may accept another type through opAssign without
				// making that type implicitly convertible in other expressions.
				if (!Target.IsHandle())
				{
					asSParsedCallArgument Argument;
					Argument.Value = Right;
					const asSParsedCallArgument Arguments[] = {Argument};
					if (asCExpr* Call = TryActOnExternalMemberCall(Left, TEXT("opAssign"), MakeArrayView(Arguments), Range, OperatorRange))
						return Call;
				}
				return ActOnRecoveryExpression(Range, TEXT("incompatible-assignment"));
			}
		}
		else if (bEquality && (Left->GetExpressionQualType().IsHandle() || Right->GetExpressionQualType().IsHandle()
			|| isa<asCNullPtrLiteral>(Left) || isa<asCNullPtrLiteral>(Right)
			|| (isa<asCParenExpr>(Left) && !LeftType) || (isa<asCParenExpr>(Right) && !RightType)))
		{
			const auto Unwrap = [](asCExpr* Value)
			{ while (auto* Paren = dyn_cast<asCParenExpr>(Value)) Value = Paren->GetSubExpr(); return Value; };
			const auto IsObjectHandle = [&](asCExpr* Value)
			{
				const auto Type = Value->GetExpressionQualType();
				return Type.IsHandle() && GetReferenceTypeRelation(Type, Type) == asEReferenceTypeRelation::Same;
			};
			const auto ValueType = [](asCQualType Type, bool bConst)
			{
				uint8 Flags = static_cast<uint8>(Type.GetQualifiers()) & ~static_cast<uint8>(asETypeQualifiers::Reference);
				if (bConst) Flags |= static_cast<uint8>(asETypeQualifiers::Const);
				asCQualType Value; asCQualType::TryCreateRaw(Type.GetType(), Flags, Value); return Value;
			};
			const bool bLeftNull = isa<asCNullPtrLiteral>(Unwrap(Left));
			const bool bRightNull = isa<asCNullPtrLiteral>(Unwrap(Right));
			const bool bLeftHandle = IsObjectHandle(Left), bRightHandle = IsObjectHandle(Right);
			if (bLeftNull && bRightNull) return ActOnBooleanLiteral(Operator == asEBinaryOperator::Equal, Range);
			else if (bLeftHandle && bRightNull) Right = ConvertTo(Unwrap(Right), ValueType(Left->GetExpressionQualType(), false));
			else if (bRightHandle && bLeftNull) Left = ConvertTo(Unwrap(Left), ValueType(Right->GetExpressionQualType(), false));
			else if (bLeftHandle && bRightHandle)
			{
				const auto A = Left->GetExpressionQualType(), B = Right->GetExpressionQualType();
				const bool bConst = A.IsConst() || B.IsConst();
				if (!SameBodyType(LeftType, RightType))
				{
					if (GetReferenceTypeRelation(A, B) == asEReferenceTypeRelation::Upcast) Left = ConvertTo(Left, ValueType(B, bConst));
					else if (GetReferenceTypeRelation(B, A) == asEReferenceTypeRelation::Upcast) Right = ConvertTo(Right, ValueType(A, bConst));
					else return ActOnRecoveryExpression(Range, TEXT("invalid-binary-operand-types"));
				}
			}
			else return ActOnRecoveryExpression(Range, TEXT("invalid-binary-operand-types"));
			if (!Left || !Right) return ActOnRecoveryExpression(Range, TEXT("invalid-binary-operand-types"));
			ResultType = Context.GetBuiltinType(asEPrimitiveType::Bool);
		}
		else if (bLogical || (bEquality && IsBoolBodyType(LeftType) && IsBoolBodyType(RightType)))
		{
			if (!CheckCondition(Left) || !CheckCondition(Right))
				return ActOnRecoveryExpression(Range, TEXT("logical-operator-requires-bool"));
			ResultType = Context.GetBuiltinType(asEPrimitiveType::Bool);
		}
		else
		{
			if (!IsNumericBodyType(LeftType) || !IsNumericBodyType(RightType)
				|| (RequiresIntegral(Operator) && (!IsIntegralBodyType(LeftType) || !IsIntegralBodyType(RightType))))
				return ActOnRecoveryExpression(Range, TEXT("invalid-binary-operand-types"));
			asCType* Common = Context.GetBuiltinType(CommonNumericPrimitive(LeftType, RightType));
			if (!bAssignment) Left = ConvertTo(Left, Common);
			Right = ConvertTo(Right, bAssignment ? LeftType : Common);
			ResultType = bAssignment ? LeftType : bComparison ? Context.GetBuiltinType(asEPrimitiveType::Bool) : Common;
		}
		asCBinaryOperator* Result = Context.Create<asCBinaryOperator>(Operator, Left, Right, OperatorRange, Range);
		Result->SetExpressionSemantics(ResultType, bAssignment ? asEValueCategory::LValue : asEValueCategory::PRValue);
		return Result;
	}

	bool asCSema::CheckCondition(asCExpr*& Condition)
	{
		if (Condition && IsBoolBodyType(Condition->GetExpressionType())) return true;
		if (Condition && (Condition->IsInvalid() || isa<asCRecoveryExpr>(Condition))) return false;
		asCQualType BoolType;
		asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Bool), asETypeQualifiers::None, BoolType);
		if (asCExpr* Converted = ConvertUserDefined(Condition, BoolType, false)) { Condition = Converted; return true; }
		ReportBodyError(Condition ? Condition->GetSourceRange() : asCSourceRange{}, TEXT("condition-requires-bool"));
		return false;
	}

	asCExpr* asCSema::ActOnConditional(asCExpr* Condition, asCExpr* TrueExpr, asCExpr* FalseExpr, asCSourceRange Range)
	{
		if (!CheckCondition(Condition) || !TrueExpr || !FalseExpr)
			return ActOnRecoveryExpression(Range, TEXT("invalid-conditional-operands"));
		asCQualType TrueQual = TrueExpr->GetExpressionQualType();
		asCQualType FalseQual = FalseExpr->GetExpressionQualType();
		// Null is a value of the other handle branch, rather than a second
		// unrelated nominal type. Keep pointee constness on the common handle.
		if (isa<asCNullPtrLiteral>(FalseExpr) && TrueQual.IsHandle())
		{
			FalseExpr = ConvertTo(FalseExpr, TrueQual);
			if (!FalseExpr) return ActOnRecoveryExpression(Range, TEXT("incompatible-conditional-branches"));
			FalseQual = FalseExpr->GetExpressionQualType();
		}
		else if (isa<asCNullPtrLiteral>(TrueExpr) && FalseQual.IsHandle())
		{
			TrueExpr = ConvertTo(TrueExpr, FalseQual);
			if (!TrueExpr) return ActOnRecoveryExpression(Range, TEXT("incompatible-conditional-branches"));
			TrueQual = TrueExpr->GetExpressionQualType();
		}
		asCType* ResultType = TrueExpr->GetExpressionType();
		if (!SameBodyType(ResultType, FalseExpr->GetExpressionType()) || TrueQual.IsHandle() != FalseQual.IsHandle())
		{
			if (!IsNumericBodyType(ResultType) || !IsNumericBodyType(FalseExpr->GetExpressionType())
				|| TrueQual.IsHandle() || FalseQual.IsHandle())
				return ActOnRecoveryExpression(Range, TEXT("incompatible-conditional-branches"));
			ResultType = Context.GetBuiltinType(CommonNumericPrimitive(ResultType, FalseExpr->GetExpressionType()));
			TrueExpr = ConvertTo(TrueExpr, ResultType);
			FalseExpr = ConvertTo(FalseExpr, ResultType);
			if (!TrueExpr || !FalseExpr) return ActOnRecoveryExpression(Range, TEXT("incompatible-conditional-branches"));
			TrueQual = TrueExpr->GetExpressionQualType();
			FalseQual = FalseExpr->GetExpressionQualType();
		}
		uint8 Qualifiers = static_cast<uint8>(TrueQual.GetQualifiers()) | static_cast<uint8>(FalseQual.GetQualifiers());
		asCQualType ResultQual;
		if (!asCQualType::TryCreateRaw(ResultType, Qualifiers, ResultQual))
			return ActOnRecoveryExpression(Range, TEXT("incompatible-conditional-branches"));
		asCConditionalOperator* Result = Context.Create<asCConditionalOperator>(Condition, TrueExpr, FalseExpr, Range);
		const bool bLValue = TrueExpr->GetValueCategory() == asEValueCategory::LValue && FalseExpr->GetValueCategory() == asEValueCategory::LValue;
		Result->SetExpressionQualType(ResultQual, bLValue ? asEValueCategory::LValue : asEValueCategory::PRValue);
		return Result;
	}


	asCExpr* asCSema::ActOnCall(FString Name, TArray<asCExpr*> Arguments, asCSourceRange Range)
	{
		TArray<asSParsedCallArgument> Parsed;
		for (asCExpr* Value : Arguments) Parsed.Add({Value, {}, {}});
		return ActOnCallWithArguments(MoveTemp(Name), MoveTemp(Parsed), MoveTemp(Range));
	}

END_AS_NAMESPACE
