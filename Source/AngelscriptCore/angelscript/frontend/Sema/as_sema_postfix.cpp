#include "as_unreal_runtime_hooks.h"
#include "frontend/Sema/as_sema.h"
#include "as_native_default_argument.h"
#include "frontend/Basic/as_string_literal_text.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_type_context.h"
#include "frontend/Parser/as_type_syntax.h"
#include "as_scriptfunction.h"
#include "as_datatype.h"
#include "as_typeinfo.h"
#include "as_property.h"
#include "as_namespace.h"
#include "Containers/Set.h"

BEGIN_AS_NAMESPACE

namespace asPostfixSema
	{
		bool SameType(const asCType* Left, const asCType* Right)
		{
			return Left && Right && (Left == Right || (Left->HasStableIdentity() && Left->GetStableIdentity() == Right->GetStableIdentity()));
		}
		bool Enum(const asCType* Type)
		{
			const asCNominalType* Nominal = dyn_cast<asCNominalType>(Type);
			asSNominalTypeDescriptor Descriptor;
			return Nominal && Nominal->GetOwnerContext()
				&& Nominal->GetOwnerContext()->GetTypeContext()->GetIdentityRegistry().ResolveNominalType(Nominal->GetDeclarationIdentity(), Descriptor) == asETypeIdentityStatus::Succeeded
				&& Descriptor.Kind == asETypeDeclKind::Enum;
		}
		bool Numeric(const asCType* Type)
		{
			const asCBuiltinType* Builtin = dyn_cast<asCBuiltinType>(Type);
			return Enum(Type) || (Builtin && Builtin->GetPrimitive() != asEPrimitiveType::Void && Builtin->GetPrimitive() != asEPrimitiveType::Bool);
		}
		bool Integral(const asCType* Type)
		{
			const asCBuiltinType* Builtin = dyn_cast<asCBuiltinType>(Type);
			return Enum(Type) || (Numeric(Type) && Builtin->GetPrimitive() != asEPrimitiveType::Float32 && Builtin->GetPrimitive() != asEPrimitiveType::Float64);
		}
		asCQualType ValueType(asCQualType Type)
		{
			asCQualType Value;
			asCQualType::TryCreateRaw(Type.GetType(), static_cast<uint8>(Type.GetQualifiers()) & ~static_cast<uint8>(asETypeQualifiers::Reference), Value);
			return Value;
		}
	}

	asEReferenceTypeRelation asCSema::GetReferenceTypeRelation(asCQualType From, asCQualType To) const
	{
		if (!From.IsHandle() || !To.IsHandle() || !ReferenceTypeRelationLookup) return asEReferenceTypeRelation::Unrelated;
		auto Key = [](const asCType* Type)
		{
			if (const auto* Nominal = dyn_cast<asCNominalType>(Type)) return Nominal->GetDeclarationIdentity();
			if (const auto* Generic = dyn_cast<asCGenericType>(Type)) return Generic->GetStableIdentity();
			return asSStableKey{};
		};
		return ReferenceTypeRelationLookup(Key(From.GetType()), Key(To.GetType()));
	}

	bool asCSema::IsReferenceUpcast(asCQualType From, asCQualType To) const
	{
		if (From.IsConst() && !To.IsConst()) return false;
		const auto Relation = GetReferenceTypeRelation(From, To);
		return Relation == asEReferenceTypeRelation::Same || Relation == asEReferenceTypeRelation::Upcast;
	}

	bool asCSema::IsObjectHandleBinding(asCQualType From, asCQualType To) const
	{
		if (!From.IsValid() || !To.IsValid() || From.IsHandle() || !To.IsHandle() || To.IsReference()
			|| (From.IsConst() && !To.IsConst())) return false;
		const asCType* Type = From.GetType();
		if (const auto* Generic = dyn_cast<asCGenericType>(Type)) Type = Generic->GetTemplateType();
		const auto* Nominal = dyn_cast<asCNominalType>(Type);
		asSNominalTypeDescriptor Descriptor;
		if (!Nominal || Context.GetTypeContext()->GetIdentityRegistry().ResolveNominalType(
			Nominal->GetDeclarationIdentity(), Descriptor) != asETypeIdentityStatus::Succeeded
			|| Descriptor.Kind != asETypeDeclKind::Class) return false;
		asCQualType Handle;
		const uint8 Qualifiers = (static_cast<uint8>(From.GetQualifiers()) & static_cast<uint8>(asETypeQualifiers::Const))
			| static_cast<uint8>(asETypeQualifiers::Handle);
		return asCQualType::TryCreateRaw(From.GetType(), Qualifiers, Handle)
			&& IsReferenceUpcast(Handle, Handle)
			&& (asPostfixSema::SameType(From.GetType(), To.GetType()) || IsReferenceUpcast(Handle, To));
	}

	asCExpr* asCSema::ReadHandleSlotValue(asCExpr* Value)
	{
		if (!Value || !Value->IsReadOnly() || !asCanReadMutableHandleSlot(Value)) return Value;
		const asCQualType Actual = Value->GetExpressionQualType();
		asCQualType ReadType;
		const uint8 Qualifiers = static_cast<uint8>(Actual.GetQualifiers())
			& ~static_cast<uint8>(asETypeQualifiers::Const)
			& ~static_cast<uint8>(asETypeQualifiers::Reference);
		if (!asCQualType::TryCreateRaw(Actual.GetType(), Qualifiers, ReadType)) return Value;
		auto* Read = Context.Create<asCImplicitCastExpr>(Value, asEImplicitConversionKind::LValueToRValue, Value->GetSourceRange());
		Read->SetExpressionQualType(ReadType, asEValueCategory::PRValue);
		return Read;
	}

	asCExpr* asCSema::ConvertTo(asCExpr* Value, asCQualType Target)
	{
		if (!Value || !Target.IsValid()) return nullptr;
		if (Target.IsHandle() && !Target.IsReference()) Value = ReadHandleSlotValue(Value);
		if (asCInitListExpr* List = dyn_cast<asCInitListExpr>(Value)) return ConvertInitList(*List, Target);
		if (asCNullPtrLiteral* Null = dyn_cast<asCNullPtrLiteral>(Value))
		{
			// Native value wrappers may explicitly register an implicit handle constructor.
			if (!Target.IsHandle()) return ConvertUserDefined(Value, Target, false);
			const asCQualType Type = asPostfixSema::ValueType(Target);
			Null->SetExpressionQualType(Type, asEValueCategory::PRValue);
			auto* Conversion = Context.Create<asCImplicitCastExpr>(Null, asEImplicitConversionKind::NullToHandle, Null->GetSourceRange());
			Conversion->SetExpressionQualType(Type, asEValueCategory::PRValue);
			return Conversion;
		}
		const asCQualType Actual = Value->GetExpressionQualType();
		if (!Actual.IsValid()) return nullptr;
		if (Target.IsReference() && !Target.IsHandle() && Actual.IsHandle()
			&& asPostfixSema::SameType(Actual.GetType(), Target.GetType())
			&& (!Actual.IsConst() || Target.IsConst()))
		{
			asCExpr* Receiver = Value;
			while (auto* Paren = dyn_cast<asCParenExpr>(Receiver)) Receiver = Paren->GetSubExpr();
			if (isa<asCThisExpr>(Receiver))
			{
				asCQualType Reference;
				asETypeQualifiers Qualifiers = asETypeQualifiers::Reference;
				if (Actual.IsConst()) Qualifiers = Qualifiers | asETypeQualifiers::Const;
				asCQualType::TryCreate(Actual.GetType(), Qualifiers, Reference);
				auto* Binding = Context.Create<asCImplicitCastExpr>(Receiver, asEImplicitConversionKind::ReferenceBinding, Value->GetSourceRange());
				Binding->SetExpressionQualType(Reference, asEValueCategory::LValue);
				return Binding;
			}
		}
		if (IsObjectHandleBinding(Actual, Target))
		{
			asCQualType Handle = Target;
			if (!asPostfixSema::SameType(Actual.GetType(), Target.GetType()))
				asCQualType::TryCreateRaw(Actual.GetType(), (static_cast<uint8>(Actual.GetQualifiers())
					& static_cast<uint8>(asETypeQualifiers::Const)) | static_cast<uint8>(asETypeQualifiers::Handle), Handle);
			auto* Binding = Context.Create<asCImplicitCastExpr>(Value, asEImplicitConversionKind::ObjectToHandle, Value->GetSourceRange());
			Binding->SetExpressionQualType(Handle, asEValueCategory::PRValue);
			return asPostfixSema::SameType(Actual.GetType(), Target.GetType()) ? Binding : ConvertTo(Binding, Target);
		}
		if (!Target.IsReference() && !asPostfixSema::SameType(Actual.GetType(), Target.GetType()) && IsReferenceUpcast(Actual, Target))
		{
			auto* Cast = Context.Create<asCImplicitCastExpr>(Value, asEImplicitConversionKind::CheckedReference, Value->GetSourceRange());
			Cast->SetExpressionQualType(Target, asEValueCategory::PRValue); return Cast;
		}
		if (!asPostfixSema::SameType(Actual.GetType(), Target.GetType()) || Actual.IsHandle() != Target.IsHandle())
			if (asCExpr* UserConversion = ConvertUserDefined(Value, Target, false)) return UserConversion;
		if (Actual.IsHandle() != Target.IsHandle()) return nullptr;
		if (Target.IsReference() && !Target.IsConst() && (Value->GetValueCategory() != asEValueCategory::LValue || Value->IsReadOnly())) return nullptr;
		if (asPostfixSema::SameType(Actual.GetType(), Target.GetType()))
		{
			if (Actual.IsHandle() && Actual.IsConst() && !Target.IsConst()) return nullptr;
			return Value;
		}
		if (Target.IsHandle() || Target.IsReference()) return nullptr;
		return ConvertTo(Value, Target.GetType());
	}

	asCRecordDecl* asCSema::ResolveRecord(const asCType* Type) const
	{
		if (const asCGenericType* Generic = dyn_cast<asCGenericType>(Type)) Type = Generic->GetTemplateType();
		const asCNominalType* Nominal = dyn_cast<asCNominalType>(Type);
		return Nominal && NominalDeclLookup ? dyn_cast<asCRecordDecl>(NominalDeclLookup(Nominal->GetDeclarationIdentity())) : nullptr;
	}

	asCExpr* asCSema::ActOnThis(bool bImplicit, asCSourceRange Range)
	{
		if (asCVarDecl* Receiver = GetExternalImplicitReceiver())
		{
			// This is still a global function: preserve its explicit parameter's
			// storage, qualifiers and identity instead of inventing a method slot.
			auto* Reference = Context.Create<asCDeclRefExpr>(Receiver, Range);
			Reference->SetExpressionQualType(Receiver->GetResolvedQualType(), asEValueCategory::LValue);
			return Reference;
		}
		asCRecordDecl* Record = GetCurrentRecord();
		if (!Record || Record->GetDeclaredTypeKind() == asETypeDeclKind::Enum)
			return ActOnRecoveryExpression(Range, TEXT("this-outside-instance-context"));
		asSStableTypeUseDescriptor Use;
		Use.Kind = asETypeUseKind::Nominal; Use.Declaration = Record->GetStableIdentity();
		asSStableKey Key;
		if (Context.GetTypeContext()->GetIdentityRegistry().InternTypeUse(Use, Key) != asETypeIdentityStatus::Succeeded)
			return ActOnRecoveryExpression(Range, TEXT("invalid-this-type"));
		asCFunctionDecl* Function = GetCurrentFunction();
		asETypeQualifiers Qualifiers = asETypeQualifiers::Handle;
		if (Function && Function->IsConstMethod()) Qualifiers = Qualifiers | asETypeQualifiers::Const;
		asCQualType Type;
		asCQualType::TryCreate(Context.GetNominalType(Use.Declaration, Key), Qualifiers, Type);
		auto* This = Context.Create<asCThisExpr>(Record, bImplicit, Range);
		This->SetExpressionQualType(Type, asEValueCategory::PRValue);
		return This;
	}

	void asCSema::LookupMembers(asCRecordDecl* Record, const FString& Name, TArray<asCDecl*>& Out, int32 Depth) const
	{
		if (!Record || Depth > 64) return;
		const TConstArrayView<asCDecl*> Direct = Record->Lookup(Name);
		if (!Direct.IsEmpty()) { Out.Append(Direct.GetData(), Direct.Num()); return; }
		for (asCType* Base : Record->GetResolvedBases()) LookupMembers(ResolveRecord(Base), Name, Out, Depth + 1);
	}

	asCQualType QualTypeFromHost(asCASTContext& Context, const asCDataType& Type);

	asSExternalProperty asCSema::ResolveExternalProperty(const asCType* Type, const FString& Name, int32 Depth) const
	{
		if (!Type || !ExternalPropertyLookup || Depth > 64) return {};
		if (const auto* Generic = dyn_cast<asCGenericType>(Type))
		{
			if (NativeTemplateInstanceEnsurer) NativeTemplateInstanceEnsurer(*Generic);
			asSExternalProperty InstanceProp = ExternalPropertyLookup(Generic->GetStableIdentity(), Name);
			if (InstanceProp.Property) return InstanceProp;
			Type = Generic->GetTemplateType();
		}
		const auto* Nominal = dyn_cast<asCNominalType>(Type);
		if (!Nominal) return {};
		if (asCRecordDecl* Record = ResolveRecord(Type))
		{
			// Source members hide base members even when the base belongs to a frozen graph.
			if (!Record->Lookup(Name).IsEmpty()) return {};
			for (asCType* Base : Record->GetResolvedBases())
			{
				auto Result = ResolveExternalProperty(Base, Name, Depth + 1);
				if (Result.Property) return Result;
			}
			return {};
		}
		return ExternalPropertyLookup(Nominal->GetDeclarationIdentity(), Name);
	}

	asCExpr* asCSema::ActOnMember(asCExpr* Base, FString Name, asCSourceRange NameRange, asCSourceRange Range)
	{
		Base = ReadHandleSlotValue(Base);
		TArray<asCDecl*> Members;
		if (Base) LookupMembers(ResolveRecord(Base->GetExpressionType()), Name, Members);
		if (Members.IsEmpty() && Base)
		{
			const asSExternalProperty External = ResolveExternalProperty(Base->GetExpressionType(), Name);
			if (const asCObjectProperty* Property = External.Property)
			{
				asCRecordDecl* Caller = GetCurrentRecord();
				const bool bOwner = Caller && Caller->GetStableIdentity() == External.OwnerKey;
				bool bDerived = bOwner;
				if (Caller) for (asCType* Parent : Caller->GetResolvedBases())
					if (ResolveExternalProperty(Parent, Name).Key == External.Key) bDerived = true;
				if ((Property->isPrivate && !bOwner) || (Property->isProtected && !bDerived))
					return ActOnInaccessibleProperty(Name, Property->isPrivate ? asEAccessSpecifier::Private : asEAccessSpecifier::Protected,
						bDerived && !bOwner, MoveTemp(NameRange), MoveTemp(Range));
				const bool bDefaultsContext = IsEditDefaultsContext();
				if (Property->accessSpecifier || (!Property->Readable() && !(bDefaultsContext && Property->Editable())))
					return ActOnRecoveryExpression(Range, TEXT("inaccessible-member"));
				const asCQualType Type = QualTypeFromHost(Context, Property->type);
				if (!Type.IsValid()) return ActOnRecoveryExpression(Range, TEXT("unresolved-external-property-type"));
				auto* Result = Context.Create<asCMemberExpr>(Base, Property, External.Key, Name, NameRange, Range);
				Result->SetExpressionQualType(Type, asEValueCategory::LValue);
				const bool bCanWrite = bDefaultsContext ? Property->Editable() : Property->Writeable();
				if (Base->IsReadOnly() || !bCanWrite) Result->SetReadOnly(true);
				return Result;
			}
		}
		if (Members.Num() != 1)
			return ActOnRecoveryExpression(Range, FString::Printf(TEXT("unresolved-member:%s"), *Name));
		asCNamedDecl* Member = dyn_cast<asCNamedDecl>(Members[0]);
		if (!CanAccessMember(Member)) return ActOnInaccessibleMember(Member, MoveTemp(NameRange), MoveTemp(Range));
		asCVarDecl* Variable = dyn_cast<asCVarDecl>(Member);
		asCFunctionDecl* Function = dyn_cast<asCFunctionDecl>(Member);
		if (!Variable && !Function) return ActOnRecoveryExpression(Range, TEXT("member-is-not-a-value"));
		auto* Result = Context.Create<asCMemberExpr>(Base, Member, NameRange, Range);
		asCQualType Type;
		if (Variable) Type = Variable->GetResolvedQualType();
		else asCQualType::TryCreate(Function->GetResolvedSignature(), asETypeQualifiers::None, Type);
		Result->SetExpressionQualType(Type, Variable ? asEValueCategory::LValue : asEValueCategory::PRValue);
		const asSMemberAccess Access = GetMemberAccess(Member);
		if (Variable && (Base->IsReadOnly() || (!Access.Write && !(Access.Edit && IsEditDefaultsContext())))) Result->SetReadOnly(true);
		return Result;
	}

	asCFunctionDecl* asCSema::ResolveCall(TConstArrayView<asCDecl*> Candidates, TConstArrayView<asSParsedCallArgument> Arguments,
		TArray<asCExpr*>& OutArguments, TArray<int32>& OutOrdinals, asCSourceRange Range, bool bPreferNonConstOnTie, asCFunctionDecl** OutContextRejected)
	{
		if (OutContextRejected) *OutContextRejected = nullptr;
		asSCallAssessmentRequest Request;
		Request.ScriptCandidates.Append(Candidates.GetData(), Candidates.Num());
		Request.Range = Range;
		Request.Mode = asECallAssessmentMode::Complete;
		Request.bPreferNonConstOnTie = bPreferNonConstOnTie;
		for (const asSParsedCallArgument& Argument : Arguments)
		{
			asSCallArgumentFact Fact;
			Fact.Name = Argument.Name;
			Fact.Value = Argument.Value;
			Request.Arguments.Add(Fact);
		}
		const asSCallAssessment Assessment = AssessCall(Request);
		asCFunctionDecl* Best = Assessment.SelectedScript();
		if (!Best || Assessment.bAmbiguous)
		{
			// Defer reporting until member/mixin/native fallbacks also fail.
			if (OutContextRejected && !Assessment.bAmbiguous)
				for (const asSCandidateAssessment& Candidate : Assessment.Candidates)
					if (Candidate.Rejection == asECandidateRejection::ContextRejected)
					{ *OutContextRejected = Candidate.ScriptFunction; break; }
			return nullptr;
		}
		if (!CheckCallContext(*Best, Range)) return nullptr;
		OutOrdinals = Assessment.Selected()->FormalToSource;
		for (int32 Index = 0; Index < OutOrdinals.Num(); ++Index)
		{
			asCVarDecl* Parameter = Best->GetParameters()[Index];
			asCExpr* Value = nullptr;
			if (OutOrdinals[Index] == INDEX_NONE)
			{
				auto* Default = Context.Create<asCDefaultArgumentExpr>(Parameter, Range);
				Default->SetExpressionQualType(asPostfixSema::ValueType(Parameter->GetResolvedQualType()), asEValueCategory::PRValue);
				Value = Default;
			}
			else
			{
				asCQualType Target = Parameter->GetResolvedQualType();
				if (Parameter->GetTypeSyntax().Reference == asETypeReferenceDirection::In) Target = asPostfixSema::ValueType(Target);
				Value = ConvertTo(Arguments[OutOrdinals[Index]].Value, Target);
			}
			if (!Value) return nullptr;
			OutArguments.Add(Value);
		}
		if ((static_cast<uint16>(Best->GetModifiers()) & static_cast<uint16>(asEFunctionModifiers::Deprecated)) != 0)
			ReportBodyWarning(Range, TEXT("deprecated-function-call"));
		return Best;
	}

	asEPrimitiveType PrimitiveFromToken(eTokenType Token)
	{
		switch (Token)
		{
		case ttBool: return asEPrimitiveType::Bool;
		case ttInt8: return asEPrimitiveType::Int8;
		case ttInt16: return asEPrimitiveType::Int16;
		case ttInt: return asEPrimitiveType::Int32;
		case ttInt64: return asEPrimitiveType::Int64;
		case ttUInt8: return asEPrimitiveType::UInt8;
		case ttUInt16: return asEPrimitiveType::UInt16;
		case ttUInt: return asEPrimitiveType::UInt32;
		case ttUInt64: return asEPrimitiveType::UInt64;
		case ttFloat32: return asEPrimitiveType::Float32;
		case ttFloat64: case ttDouble: return asEPrimitiveType::Float64;
		case ttFloat: return asEPrimitiveType::Float32;
		case ttVoid: return asEPrimitiveType::Void;
		default: return asEPrimitiveType::Invalid;
		}
	}

	bool FormalMatchesExpr(const asCDataType& Formal, const asCExpr& Value)
	{
		const asCType* Actual = Value.GetExpressionType();
		if (!Actual) return false;
		if (asCTypeInfo* Info = Formal.GetTypeInfo())
		{
			if (const auto* Generic = dyn_cast<asCGenericType>(Actual)) return Generic->GetStableIdentity() == Info->GetStableKey();
			const auto* Nominal = dyn_cast<asCNominalType>(Actual);
			return Nominal && Nominal->GetDeclarationIdentity() == Info->GetStableKey();
		}
		const auto* Builtin = dyn_cast<asCBuiltinType>(Actual);
		const asEPrimitiveType Primitive = PrimitiveFromToken(Formal.GetTokenType());
		return Builtin && Primitive != asEPrimitiveType::Invalid && Builtin->GetPrimitive() == Primitive;
	}

	asETypeQualifiers QualifiersFromHost(const asCDataType& Type)
	{
		asETypeQualifiers Qualifiers = asETypeQualifiers::None;
		if (Type.IsReadOnly()) Qualifiers = Qualifiers | asETypeQualifiers::Const;
		if (Type.IsReference()) Qualifiers = Qualifiers | asETypeQualifiers::Reference;
		if (Type.IsObjectHandle()) Qualifiers = Qualifiers | asETypeQualifiers::Handle;
		return Qualifiers;
	}

	asCQualType QualTypeFromHost(asCASTContext& Context, const asCDataType& Type)
	{
		return asCallAssessment::QualTypeFromHost(Context, Type);
	}

	const asSExternalCallable* asCSema::ResolveExternalCall(TConstArrayView<asSExternalCallable> Candidates,
		TConstArrayView<asSParsedCallArgument> Arguments, TArray<asCExpr*>& OutArguments,
		TArray<int32>& OutOrdinals, asCSourceRange Range, bool bPreferNonConstOnTie)
	{
		asSCallAssessmentRequest Request;
		Request.HostCandidates.Append(Candidates.GetData(), Candidates.Num());
		Request.bPreferNonConstOnTie = bPreferNonConstOnTie;
		Request.Range = Range;
		Request.Mode = asECallAssessmentMode::Complete;
		for (const asSParsedCallArgument& Argument : Arguments)
		{
			asSCallArgumentFact Fact;
			Fact.Name = Argument.Name;
			Fact.Value = Argument.Value;
			Request.Arguments.Add(Fact);
		}
		const asSCallAssessment Assessment = AssessCall(Request);
		if (!Assessment.Selected() || Assessment.bAmbiguous)
		{
			for (const asSCandidateAssessment& Candidate : Assessment.Candidates)
			{
				if (Candidate.Rejection == asECandidateRejection::UnsupportedDefault)
				{
					ReportBodyError(Range, TEXT("unsupported-default"));
					break;
				}
			}
			return nullptr;
		}
		const asSExternalCallable* Best = nullptr;
		for (const asSExternalCallable& Candidate : Candidates)
		{
			if (Candidate.Function == Assessment.Selected()->HostCallable.Function
				&& Candidate.Key == Assessment.Selected()->HostCallable.Key)
			{
				Best = &Candidate;
				break;
			}
		}
		if (!Best) return nullptr;
		OutOrdinals = Assessment.Selected()->FormalToSource;
		for (int32 Index = 0; Index < OutOrdinals.Num(); ++Index)
		{
			if (OutOrdinals[Index] == INDEX_NONE)
			{
				asSNativeDefaultArgument Value;
				if (Best->Function && !asResolveNativeDefaultArgument(*Best->Function, Index, Value)) return nullptr;
				if (!Best->Function && (!Best->ParameterHasDefault.IsValidIndex(Index) || !Best->ParameterHasDefault[Index])) return nullptr;
				auto* Default = Context.Create<asCDefaultArgumentExpr>(Best->Function, Best->Key, Index, Range);
				const asCQualType Formal = Best->Function ? QualTypeFromHost(Context, Best->Function->parameterTypes[Index]) : Best->Signature->GetParameterTypes()[Index];
				Default->SetExpressionQualType(asPostfixSema::ValueType(Formal), asEValueCategory::PRValue);
				OutArguments.Add(Default);
				continue;
			}
			asCExpr* Argument = Arguments[OutOrdinals[Index]].Value;
			const auto Mode = !Best->Function ? Best->Signature->GetParameterPassingModes()[Index] : asEParameterPassingMode::Value;
			const asETypeModifiers Flags = Best->Function ? (Index < static_cast<int32>(Best->Function->inOutFlags.GetLength())
				? Best->Function->inOutFlags[Index] : asTM_NONE) : Mode == asEParameterPassingMode::In ? asTM_INREF
				: Mode == asEParameterPassingMode::Out ? asTM_OUTREF : Mode == asEParameterPassingMode::InOut ? asTM_INOUTREF : asTM_NONE;
			if ((Flags == asTM_OUTREF || Flags == asTM_INOUTREF)
				&& (Argument->GetValueCategory() != asEValueCategory::LValue || Argument->IsReadOnly()))
			{
				return nullptr;
			}
			if (Best->Function && Best->Function->parameterTypes[Index].GetTokenType() == ttQuestion)
			{
				OutArguments.Add(Argument); // Keep the actual type for the native reference's type-id argument.
				continue;
			}
			asCQualType Target = Best->Function ? QualTypeFromHost(Context, Best->Function->parameterTypes[Index]) : Best->Signature->GetParameterTypes()[Index];
			if (Flags == asTM_INREF) Target = asPostfixSema::ValueType(Target);
			asCExpr* Value = ConvertTo(Argument, Target);
			if (!Value) return nullptr;
			OutArguments.Add(Value);
		}
		return Best;
	}

	asCType* asCSema::ResolveClassValueType(asCExpr* ClassValue) const
	{
		asCType* ResultClass = nullptr;
		auto& Registry = Context.GetTypeContext()->GetIdentityRegistry();
		TSet<const asCExpr*> Seen;
		while (ClassValue && !Seen.Contains(ClassValue))
		{
			Seen.Add(ClassValue);
			if (const auto* Paren = dyn_cast<asCParenExpr>(ClassValue)) { ClassValue = Paren->GetSubExpr(); continue; }
			if (const auto* Cast = dyn_cast<asCImplicitCastExpr>(ClassValue)) { ClassValue = Cast->GetOperand(); continue; }
			// Only compiler-inserted constructors erase their source class constraint.
			if (const auto* Construct = dyn_cast<asCConstructExpr>(ClassValue); Construct
				&& Construct->GetTypeSyntax().NameParts.IsEmpty() && Construct->GetArguments().Num() == 1)
			{ ClassValue = Construct->GetArguments()[0]; continue; }
			// Native immutable class cells have a stable class identity independent
			// of the shared UObject wrapper used for their physical storage.
			if (const auto* Ref = dyn_cast<asCDeclRefExpr>(ClassValue); Ref && Ref->GetExternalGlobal() && BodyTypeLookup)
			{
				const auto* Global = Ref->GetExternalGlobal();
				FString Name(UTF8_TO_TCHAR(Global->name.AddressOf()));
				const auto* Info = Global->type.GetTypeInfo();
				if (Global->IsNativeDeclaration() && Global->type.IsReadOnly() && Global->GetDefinitions()->IsFrozen()
					&& Info && FCStringAnsi::Strcmp(Info->GetName(), "TSubclassOf") == 0 && Name.RemoveFromStart(TEXT("__StaticType_")))
				{
					const FString Namespace = Global->nameSpace ? UTF8_TO_TCHAR(Global->nameSpace->name.AddressOf()) : TEXT("");
					ResultClass = BodyTypeLookup(Namespace.IsEmpty() ? Name : Namespace + TEXT("::") + Name);
				}
			}
			if (!ResultClass)
			if (const auto* Generic = dyn_cast<asCGenericType>(ClassValue->GetExpressionType()))
			{
				const auto* Template = dyn_cast<asCNominalType>(Generic->GetTemplateType());
				asSNominalTypeDescriptor TemplateDescriptor;
				if (Template && Registry.ResolveNominalType(Template->GetDeclarationIdentity(), TemplateDescriptor) == asETypeIdentityStatus::Succeeded
					&& TemplateDescriptor.NamespacePath.IsEmpty() && TemplateDescriptor.Name == TEXT("TSubclassOf") && Generic->GetArguments().Num() == 1)
					ResultClass = Generic->GetArguments()[0].GetType();
			}
			if (!ResultClass)
				if (const auto* Call = dyn_cast<asCCallExpr>(ClassValue); Call && Call->GetArguments().IsEmpty())
				{
					if (const auto* Member = dyn_cast<asCMemberExpr>(Call->GetCallee()); Member && Member->GetExternalFunction()
						&& Member->GetExternalFunction()->funcType == asFUNC_SYSTEM
						&& (Member->GetExternalFunction()->name == "opImplConv" || Member->GetExternalFunction()->name == "opImplCast"))
					{ ClassValue = Member->GetBase(); continue; }
					const auto* Ref = dyn_cast<asCDeclRefExpr>(Call->GetCallee());
					const auto* Getter = Ref ? Ref->GetExternalFunction() : nullptr;
					if (Getter && Getter->funcType == asFUNC_SYSTEM && Getter->name == "StaticClass" && Getter->GetParamCount() == 0
						&& Getter->returnType.GetTypeInfo() && FCStringAnsi::Strcmp(Getter->returnType.GetTypeInfo()->GetName(), "UClass") == 0
						&& *Getter->GetNamespace() && BodyTypeLookup)
						ResultClass = BodyTypeLookup(UTF8_TO_TCHAR(Getter->GetNamespace()));
				}
			break;
		}
		return ResultClass;
	}

	asCExpr* asCSema::ActOnExternalCall(const asSExternalCallable& Callable, TArray<asCExpr*> Converted,
		TArray<int32> Ordinals, asCSourceRange Range, asCExpr* Receiver, asCSourceRange MemberRange)
	{
		asCQualType Return = Callable.Function ? QualTypeFromHost(Context, Callable.Function->returnType) : Callable.Signature->GetReturnType();
		if (!Return.IsValid()) return ActOnRecoveryExpression(Range, TEXT("unresolved-host-return"));
		asSFunctionIdentityDescriptor Descriptor;
		asCFunctionType* SignatureType = Callable.Signature;
		if (!SignatureType)
		{
			auto& Registry = Context.GetTypeContext()->GetIdentityRegistry();
			if (Registry.ResolveFunction(Callable.Key, Descriptor) != asETypeIdentityStatus::Succeeded)
				return ActOnRecoveryExpression(Range, TEXT("unresolved-host-identity"));
			asSStableTypeUseDescriptor Signature;
			Signature.Kind = asETypeUseKind::Callable;
			Signature.ReturnType = Descriptor.ReturnType;
			Signature.Parameters = Descriptor.Parameters;
			asSStableKey SignatureKey;
			if (Registry.InternTypeUse(Signature, SignatureKey) != asETypeIdentityStatus::Succeeded)
				return ActOnRecoveryExpression(Range, TEXT("unresolved-host-signature"));
			TArray<asCQualType> ParameterTypes;
			TArray<asEParameterPassingMode> Modes;
			for (const auto& Parameter : Descriptor.Parameters)
			{
				asSStableTypeUseDescriptor Use;
				if (Registry.ResolveTypeUse(Parameter.Type, Use) != asETypeIdentityStatus::Succeeded
					|| Use.Kind != asETypeUseKind::Primitive)
					return ActOnRecoveryExpression(Range, TEXT("unresolved-host-parameter"));
				asETypeQualifiers Qualifiers = asETypeQualifiers::None;
				if ((static_cast<uint16>(Use.Qualifiers) & static_cast<uint16>(asETypeUseQualifiers::Const)) != 0)
					Qualifiers = Qualifiers | asETypeQualifiers::Const;
				if ((static_cast<uint16>(Use.Qualifiers) & static_cast<uint16>(asETypeUseQualifiers::Reference)) != 0
					|| Parameter.PassingMode != asEParameterPassingMode::Value)
					Qualifiers = Qualifiers | asETypeQualifiers::Reference;
				if ((static_cast<uint16>(Use.Qualifiers) & static_cast<uint16>(asETypeUseQualifiers::Handle)) != 0)
					Qualifiers = Qualifiers | asETypeQualifiers::Handle;
				asCQualType ParameterType;
				asCQualType::TryCreate(Context.GetBuiltinType(Use.Primitive), Qualifiers, ParameterType);
				ParameterTypes.Add(ParameterType);
				Modes.Add(Parameter.PassingMode);
			}
			SignatureType = Context.GetFunctionType(Return, MoveTemp(ParameterTypes), SignatureKey, MoveTemp(Modes));
		}
		if (!SignatureType) return ActOnRecoveryExpression(Range, TEXT("unresolved-host-signature"));
		asCExpr* Callee = Receiver
			? static_cast<asCExpr*>(Context.Create<asCMemberExpr>(Receiver, Callable.Function, Callable.Key,
				Callable.Function ? FString(UTF8_TO_TCHAR(Callable.Function->name.AddressOf())) : Callable.QualifiedName.RightChop(Callable.QualifiedName.Find(TEXT("::"), ESearchCase::CaseSensitive, ESearchDir::FromEnd) + 2), MemberRange, Range))
			: static_cast<asCExpr*>(Context.Create<asCDeclRefExpr>(Callable.Function, Callable.Key, Range));
		Callee->SetExpressionSemantics(SignatureType, asEValueCategory::PRValue);

		// Preserve the callee's canonical native ABI; specialize this call's result.
		if (Callable.Function && Callable.Function->determinesOutputTypeArgumentIndex >= 0
			&& Return.IsHandle() && !Return.IsReference())
		{
			const int32 Index = Callable.Function->determinesOutputTypeArgumentIndex;
			asCExpr* ClassValue = Converted.IsValidIndex(Index) ? Converted[Index] : nullptr;
			asCType* ResultClass = ResolveClassValueType(ClassValue);
			auto& Registry = Context.GetTypeContext()->GetIdentityRegistry();
			if (ResultClass)
			{
				const auto* Nominal = dyn_cast<asCNominalType>(ResultClass);
				asSNominalTypeDescriptor ClassDescriptor; asCQualType Determined;
				if (!Nominal || Registry.ResolveNominalType(Nominal->GetDeclarationIdentity(), ClassDescriptor) != asETypeIdentityStatus::Succeeded
					|| ClassDescriptor.Kind != asETypeDeclKind::Class
					|| !asCQualType::TryCreateRaw(ResultClass, static_cast<uint8>(Return.GetQualifiers()), Determined)
					|| !IsReferenceUpcast(Determined, Return))
					return ActOnRecoveryExpression(Range, TEXT("invalid-determined-output-type"));
				Return = Determined;
			}
		}

		auto* Call = Context.Create<asCCallExpr>(Callee, Range);
		for (asCExpr* Value : Converted) Call->AddArgument(Value);
		Call->SetArgumentSourceOrdinals(MoveTemp(Ordinals));
		Call->SetExpressionQualType(Return, Return.IsReference() ? asEValueCategory::LValue : asEValueCategory::PRValue);
		return Call;
	}

	asCExpr* asCSema::ActOnCallWithArguments(FString Name, TArray<asSParsedCallArgument> Arguments, asCSourceRange Range)
	{
		if (asCExpr* Builtin = TryActOnFormatCall(Name, Arguments, Range))
		{
			return Builtin;
		}
		if (asCRecordDecl* Record = GetCurrentRecord(); Record && Name.StartsWith(TEXT("Super::")))
		{
			const FString MemberName = Name.RightChop(7);
			asCType* BaseType = nullptr;
			for (asCType* Candidate : Record->GetResolvedBases())
			{
				const auto* Nominal = dyn_cast<asCNominalType>(Candidate);
				asSNominalTypeDescriptor Descriptor;
				if (Nominal && Context.GetTypeContext()->GetIdentityRegistry().ResolveNominalType(Nominal->GetDeclarationIdentity(), Descriptor)
					== asETypeIdentityStatus::Succeeded && Descriptor.Kind == asETypeDeclKind::Class)
				{
					BaseType = Candidate;
					break;
				}
			}
			if (!BaseType || MemberName.IsEmpty() || MemberName.Contains(TEXT("::")))
				return ActOnRecoveryExpression(Range, FString::Printf(TEXT("unresolved-call:%s"), *Name));
			asCExpr* Receiver = ActOnThis(true, Range);
			asETypeQualifiers Qualifiers = asETypeQualifiers::Handle;
			if (Receiver->IsReadOnly()) Qualifiers = Qualifiers | asETypeQualifiers::Const;
			asCQualType Target;
			if (!asCQualType::TryCreate(BaseType, Qualifiers, Target) || !(Receiver = ConvertTo(Receiver, Target)))
				return ActOnRecoveryExpression(Range, FString::Printf(TEXT("unresolved-call:%s"), *Name));
            // Explicit base calls select the authored event implementation
            // before its wrapper, preserving the maintained UE source contract.
            const FString ImplementationName = MemberName + TEXT("_Implementation");
            TArray<asCDecl*> Implementations;
            LookupMembers(ResolveRecord(BaseType), ImplementationName, Implementations);
            Implementations.RemoveAll([this, Receiver](asCDecl* Decl)
            {
                const auto* Function = dyn_cast<asCFunctionDecl>(Decl);
                return !CanAccessMember(Decl) || (Receiver->IsReadOnly() && Function && !Function->IsConstMethod());
            });
            TArray<asCExpr*> Converted;
            TArray<int32> Ordinals;
            if (asCFunctionDecl* Implementation = ResolveCall(Implementations, Arguments, Converted, Ordinals, Range, !Receiver->IsReadOnly()))
            {
                auto* Callee = Context.Create<asCMemberExpr>(Receiver, Implementation, Range, Range);
                Callee->SetExpressionSemantics(Implementation->GetResolvedSignature(), asEValueCategory::PRValue);
                auto* Call = Context.Create<asCCallExpr>(Callee, Range);
                for (asCExpr* Value : Converted) Call->AddArgument(Value);
                Call->SetArgumentSourceOrdinals(MoveTemp(Ordinals));
                const asCQualType Return = Implementation->GetResolvedSignature()->GetReturnType();
                Call->SetExpressionQualType(Return, Return.IsReference() ? asEValueCategory::LValue : asEValueCategory::PRValue);
                return Call;
            }
			return ActOnMemberCall(Receiver, MemberName, MoveTemp(Arguments), Range, Range);
		}
		asCVarDecl* Variable = nullptr;
		for (int32 Index = BodyScopes.Num() - 1; !Variable && Index >= 0; --Index) Variable = BodyScopes[Index].FindRef(Name);
		if (!Variable && CurrentBody && CurrentBody->GetWorkItem().Function)
			for (asCVarDecl* Parameter : CurrentBody->GetWorkItem().Function->GetParameters())
				if (Parameter->GetName() == Name) { Variable = Parameter; break; }
		if (!Variable && BodyLookup)
		{
			const auto Found = BodyLookup(Name);
			if (Found.Num() == 1) Variable = dyn_cast<asCVarDecl>(Found[0]);
		}
		if (Variable) return ActOnIndirectCall(ActOnDeclReference(Name, Range), MoveTemp(Arguments), Range);
		if (GetCurrentRecord() && !Name.Contains(TEXT("::")))
		{
			TArray<asCDecl*> Members;
			LookupMembers(GetCurrentRecord(), Name, Members);
			if (!Members.IsEmpty() || (ExternalMemberCallableLookup
				&& !ExternalMemberCallableLookup(GetCurrentRecord()->GetStableIdentity(), Name).IsEmpty()))
				return ActOnMemberCall(ActOnThis(true, Range), Name, MoveTemp(Arguments), Range, Range);
		}
		TArray<asCExpr*> Converted;
		TArray<int32> Ordinals;
		TArray<asCDecl*> GlobalCandidates;
		if (BodyLookup)
			for (asCDecl* Candidate : BodyLookup(Name))
				if (auto* FunctionCandidate = dyn_cast<asCFunctionDecl>(Candidate))
					if ((static_cast<uint16>(FunctionCandidate->GetModifiers()) & static_cast<uint16>(asEFunctionModifiers::Mixin)) == 0) GlobalCandidates.Add(Candidate);
		asCFunctionDecl* ContextRejected = nullptr;
		asCFunctionDecl* Function = ResolveCall(GlobalCandidates, Arguments, Converted, Ordinals, Range, false, &ContextRejected);
		if (!Function && GetCurrentRecord())
			if (asCExpr* MixinCall = TryActOnMixinCall(nullptr, Name, Arguments, Range)) return MixinCall;
		if (!Function && ExternalCallableLookup)
		{
			TArray<asCExpr*> HostConverted;
			TArray<int32> HostOrdinals;
			if (const asSExternalCallable* Host = ResolveExternalCall(ExternalCallableLookup(Name), Arguments, HostConverted, HostOrdinals, Range))
				return ActOnExternalCall(*Host, MoveTemp(HostConverted), MoveTemp(HostOrdinals), Range);
		}
		if (!Function)
		{
			if (ContextRejected) CheckCallContext(*ContextRejected, Range);
			return ActOnRecoveryExpression(Range, FString::Printf(TEXT("unresolved-call:%s"), *Name));
		}
		auto* Callee = Context.Create<asCDeclRefExpr>(Function, Range);
		Callee->SetExpressionSemantics(Function->GetResolvedSignature(), asEValueCategory::PRValue);
		auto* Call = Context.Create<asCCallExpr>(Callee, Range);
		for (asCExpr* Value : Converted) Call->AddArgument(Value);
		Call->SetArgumentSourceOrdinals(MoveTemp(Ordinals));
		const asCQualType Return = Function->GetResolvedSignature()->GetReturnType();
		Call->SetExpressionQualType(Return, Return.IsReference() ? asEValueCategory::LValue : asEValueCategory::PRValue);
		return Call;
	}

	asCCallableTypeDecl* CallableDeclFromExpr(asCExpr* Base, const asFNominalDeclLookup& NominalDeclLookup)
	{
		if (!Base || !NominalDeclLookup) return nullptr;
		const auto* Nominal = dyn_cast<asCNominalType>(Base->GetExpressionType());
		if (!Nominal) return nullptr;
		return dyn_cast<asCCallableTypeDecl>(NominalDeclLookup(Nominal->GetDeclarationIdentity()));
	}

	bool CallableSignaturePrefixMatches(const asCFunctionDecl& Function, const asCCallableTypeDecl& Callable)
	{
		const asCFunctionType* Wanted = Callable.GetResolvedSignature();
		const asCFunctionType* Have = Function.GetResolvedSignature();
		if (!Wanted || !Have || Have->GetParameterTypes().Num() < Wanted->GetParameterTypes().Num()) return false;
		if (!asPostfixSema::SameType(Wanted->GetReturnType().GetType(), Have->GetReturnType().GetType())) return false;
		for (int32 Index = 0; Index < Wanted->GetParameterTypes().Num(); ++Index)
		{
			if (!asPostfixSema::SameType(Wanted->GetParameterTypes()[Index].GetType(), Have->GetParameterTypes()[Index].GetType()))
				return false;
		}
		return true;
	}

	bool CallablePayloadIsStackRef(const asCFunctionDecl& Function, int32 Index)
	{
		if (Index < Function.GetParameters().Num())
		{
			const asCVarDecl* Parameter = Function.GetParameters()[Index];
			if (Parameter->GetTypeSyntax().Reference != asETypeReferenceDirection::None) return true;
			if (Parameter->GetResolvedQualType().IsReference()) return true;
		}
		const asCFunctionType* Have = Function.GetResolvedSignature();
		return Have && Index < Have->GetParameterTypes().Num() && Have->GetParameterTypes()[Index].IsReference();
	}

	asCFunctionType* CallableStoreSignature(asCASTContext& Context, TConstArrayView<asCQualType> PayloadTypes,
		asEPrimitiveType ReturnPrimitive = asEPrimitiveType::Void)
	{
		asCQualType ReturnType;
		if (!asCQualType::TryCreate(Context.GetBuiltinType(ReturnPrimitive), asETypeQualifiers::None, ReturnType))
			return nullptr;
		auto& Registry = Context.GetTypeContext()->GetIdentityRegistry();
		asSStableTypeUseDescriptor Descriptor;
		Descriptor.Kind = asETypeUseKind::Callable;
		if (ReturnType.GetStableIdentity(Registry, Descriptor.ReturnType) != asETypeIdentityStatus::Succeeded)
			return nullptr;
		TArray<asCQualType> Parameters;
		TArray<asEParameterPassingMode> Modes;
		for (const asCQualType& Payload : PayloadTypes)
		{
			asSStableParameter Parameter;
			if (Payload.GetStableIdentity(Registry, Parameter.Type) != asETypeIdentityStatus::Succeeded)
				return nullptr;
			Parameter.PassingMode = asEParameterPassingMode::Value;
			Descriptor.Parameters.Add(Parameter);
			Parameters.Add(Payload);
			Modes.Add(asEParameterPassingMode::Value);
		}
		asSStableKey Key;
		if (Registry.InternTypeUse(Descriptor, Key) != asETypeIdentityStatus::Succeeded)
			return nullptr;
		return Context.GetFunctionType(ReturnType, MoveTemp(Parameters), Key, MoveTemp(Modes));
	}

	asCFunctionDecl* SelectCallableBindTarget(asCExpr* Value, const FString& TargetName,
		const asCCallableTypeDecl& Callable, const asFBodyNameLookup& BodyLookup,
		int32 PayloadCount, bool& bEscapingStackRef)
	{
		bEscapingStackRef = false;
		TArray<asCDecl*> Candidates;
		if (Value)
		{
			if (const auto* Reference = dyn_cast<asCDeclRefExpr>(Value))
				if (asCDecl* Decl = Reference->GetDecl()) Candidates.Add(Decl);
		}
		else if (BodyLookup)
		{
			for (asCDecl* Decl : BodyLookup(TargetName)) Candidates.Add(Decl);
		}
		asCFunctionDecl* Selected = nullptr;
		for (asCDecl* Decl : Candidates)
		{
			auto* Function = dyn_cast<asCFunctionDecl>(Decl);
			if (!Function || !CallableSignaturePrefixMatches(*Function, Callable)) continue;
			const asCFunctionType* Have = Function->GetResolvedSignature();
			const asCFunctionType* Wanted = Callable.GetResolvedSignature();
			if (!Have || !Wanted) continue;
			if (Have->GetParameterTypes().Num() != Wanted->GetParameterTypes().Num() + PayloadCount) continue;
			bool bStackRef = false;
			for (int32 Index = Wanted->GetParameterTypes().Num(); Index < Have->GetParameterTypes().Num(); ++Index)
			{
				if (CallablePayloadIsStackRef(*Function, Index))
				{
					bStackRef = true;
					break;
				}
			}
			if (bStackRef)
			{
				bEscapingStackRef = true;
				continue;
			}
			if (Selected) return nullptr;
			Selected = Function;
		}
		return Selected;
	}

	bool asCSema::UsesBareCallableTarget(asCExpr* Receiver, const FString& Name) const
	{
		if (!CallableDeclFromExpr(Receiver, NominalDeclLookup)) return false;
		return Name == TEXT("Bind") || Name == TEXT("Add") || Name == TEXT("Create")
			|| Name == TEXT("BindDynamic") || Name == TEXT("AddDynamic") || Name == TEXT("BindUFunction");
	}

	asCExpr* asCSema::ActOnMemberCall(asCExpr* Base, FString Name, TArray<asSParsedCallArgument> Arguments, asCSourceRange NameRange, asCSourceRange Range)
	{
		Base = ReadHandleSlotValue(Base);
		if (asCCallableTypeDecl* Callable = CallableDeclFromExpr(Base, NominalDeclLookup))
		{
			if (Name == TEXT("IsBound"))
			{
				if (!Arguments.IsEmpty())
					return ActOnRecoveryExpression(Range, TEXT("signature-mismatch"));
				asCFunctionType* StoreSignature = CallableStoreSignature(Context, {}, asEPrimitiveType::Bool);
				if (!StoreSignature) return ActOnRecoveryExpression(Range, TEXT("signature-mismatch"));
				auto* Member = Context.Create<asCMemberExpr>(Base, Callable, NameRange, Range);
				Member->SetExpressionSemantics(StoreSignature, asEValueCategory::PRValue);
				auto* Call = Context.Create<asCCallExpr>(Member, Range);
				Call->SetCallableOperation(Name);
				Call->SetArgumentSourceOrdinals({});
				asCQualType BoolType;
				asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Bool), asETypeQualifiers::None, BoolType);
				Call->SetExpressionQualType(BoolType, asEValueCategory::PRValue);
				return Call;
			}
			if (Name == TEXT("Execute") || Name == TEXT("Broadcast"))
				return ActOnIndirectCall(Base, MoveTemp(Arguments), Range);
			if (Name == TEXT("ExecuteIfBound"))
			{
				asCExpr* Call = ActOnIndirectCall(Base, MoveTemp(Arguments), Range);
				if (asCCallExpr* Indirect = dyn_cast<asCCallExpr>(Call))
				{
					Indirect->SetCallableOperation(Name);
				}
				return Call;
			}
			if (Name == TEXT("BindDynamic") || Name == TEXT("AddDynamic") || Name == TEXT("BindUFunction"))
			{
				auto FunctionHasUFunction = [](const asCFunctionDecl& Function) -> bool
				{
					for (const asCAttr* Attr : Function.GetAttrs())
					{
						if (!Attr) continue;
						if (const asCAnnotationAttr* Annotation = dyn_cast<asCAnnotationAttr>(Attr))
						{
							if (Annotation->GetAnnotationKind() == asEAnnotationKind::UFunction) return true;
						}
						if (const asCFlagAttr* Flag = dyn_cast<asCFlagAttr>(Attr))
						{
							if (Flag->GetName().Equals(TEXT("UFUNCTION"), ESearchCase::IgnoreCase)) return true;
						}
					}
					return false;
				};
				if (Arguments.Num() == 2)
				{
					asCExpr* Object = Arguments[0].Value;
					if (!Object && !Arguments[0].Name.IsEmpty())
						Object = ActOnDeclReference(Arguments[0].Name, Arguments[0].NameRange);
					asCExpr* FunctionName = Arguments[1].Value;
					if (!FunctionName && !Arguments[1].Name.IsEmpty())
						FunctionName = ActOnDeclReference(Arguments[1].Name, Arguments[1].NameRange);
					const asCQualType ObjectType = Object ? Object->GetExpressionQualType() : asCQualType{};
					const asCQualType NameType = FunctionName ? FunctionName->GetExpressionQualType() : asCQualType{};
					if (!Object || !FunctionName || !ObjectType.IsValid() || !NameType.IsValid())
						return ActOnRecoveryExpression(Range, TEXT("signature-mismatch"));
					const bool bAdd = Name == TEXT("AddDynamic") && Callable->IsMulticast();
					TArray<asCQualType> StoreArgs;
					StoreArgs.Add(ObjectType);
					StoreArgs.Add(NameType);
					asCFunctionType* StoreSignature = CallableStoreSignature(
						Context, StoreArgs, bAdd ? asEPrimitiveType::UInt64 : asEPrimitiveType::Void);
					if (!StoreSignature)
					{
						asCQualType Dummy;
						if (asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::UInt64), asETypeQualifiers::None, Dummy))
						{
							StoreArgs[0] = Dummy;
							StoreArgs[1] = Dummy;
							StoreSignature = CallableStoreSignature(
								Context, StoreArgs, bAdd ? asEPrimitiveType::UInt64 : asEPrimitiveType::Void);
						}
					}
					if (!StoreSignature) return ActOnRecoveryExpression(Range, TEXT("signature-mismatch"));
					auto* Member = Context.Create<asCMemberExpr>(Base, Callable, NameRange, Range);
					Member->SetExpressionSemantics(StoreSignature, asEValueCategory::PRValue);
					auto* Call = Context.Create<asCCallExpr>(Member, Range);
					Call->SetCallableOperation(bAdd ? TEXT("AddDynamic") : TEXT("BindUFunction"));
					Call->AddArgument(Object);
					Call->AddArgument(FunctionName);
					Call->SetArgumentSourceOrdinals({0, 1});
					asCQualType ResultType;
					asCQualType::TryCreate(
						Context.GetBuiltinType(bAdd ? asEPrimitiveType::UInt64 : asEPrimitiveType::Void),
						asETypeQualifiers::None, ResultType);
					Call->SetExpressionQualType(ResultType, asEValueCategory::PRValue);
					return Call;
				}
				if (Name == TEXT("BindUFunction"))
					return ActOnRecoveryExpression(Range, TEXT("signature-mismatch"));
				FString TargetName;
				asCExpr* TargetValue = nullptr;
				if (Arguments.Num() >= 1)
				{
					TargetValue = Arguments[0].Value;
					TargetName = Arguments[0].Name;
				}
				bool bEscapingStackRef = false;
				asCFunctionDecl* Selected = SelectCallableBindTarget(
					TargetValue, TargetName, *Callable, BodyLookup, 0, bEscapingStackRef);
				if (!Selected)
				{
					return ActOnRecoveryExpression(Range,
						bEscapingStackRef ? TEXT("escaping-stack-ref-payload") : TEXT("signature-mismatch"));
				}
				if (!FunctionHasUFunction(*Selected))
					return ActOnRecoveryExpression(Range, TEXT("bind-requires-ufunction"));
				const bool bAdd = Name == TEXT("AddDynamic") && Callable->IsMulticast();
				asCFunctionType* StoreSignature = CallableStoreSignature(
					Context, TConstArrayView<asCQualType>(), bAdd ? asEPrimitiveType::UInt64 : asEPrimitiveType::Void);
				if (!StoreSignature) return ActOnRecoveryExpression(Range, TEXT("signature-mismatch"));
				auto* Member = Context.Create<asCMemberExpr>(Base, Selected, NameRange, Range);
				Member->SetExpressionSemantics(StoreSignature, asEValueCategory::PRValue);
				auto* Call = Context.Create<asCCallExpr>(Member, Range);
				Call->SetCallableOperation(bAdd ? TEXT("Add") : TEXT("Bind"));
				Call->SetArgumentSourceOrdinals({});
				asCQualType ResultType;
				asCQualType::TryCreate(
					Context.GetBuiltinType(bAdd ? asEPrimitiveType::UInt64 : asEPrimitiveType::Void),
					asETypeQualifiers::None, ResultType);
				Call->SetExpressionQualType(ResultType, asEValueCategory::PRValue);
				return Call;
			}
			if (Name == TEXT("Remove"))
			{
				asCQualType HandleType;
				if (!asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::UInt64), asETypeQualifiers::None, HandleType))
					return ActOnRecoveryExpression(Range, TEXT("signature-mismatch"));
				if (Arguments.Num() != 1 || !Arguments[0].Value)
					return ActOnRecoveryExpression(Range, TEXT("signature-mismatch"));
				asCExpr* Handle = ConvertTo(Arguments[0].Value, HandleType);
				if (!Handle) return ActOnRecoveryExpression(Range, TEXT("signature-mismatch"));
				asCFunctionType* StoreSignature = CallableStoreSignature(Context, MakeArrayView(&HandleType, 1));
				if (!StoreSignature) return ActOnRecoveryExpression(Range, TEXT("signature-mismatch"));
				auto* Member = Context.Create<asCMemberExpr>(Base, Callable, NameRange, Range);
				Member->SetExpressionSemantics(StoreSignature, asEValueCategory::PRValue);
				auto* Call = Context.Create<asCCallExpr>(Member, Range);
				Call->SetCallableOperation(Name);
				Call->AddArgument(Handle);
				Call->SetArgumentSourceOrdinals({0});
				asCQualType VoidType;
				asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Void), asETypeQualifiers::None, VoidType);
				Call->SetExpressionQualType(VoidType, asEValueCategory::PRValue);
				return Call;
			}
			if (Name == TEXT("Clear") || Name == TEXT("RemoveAll"))
			{
				asCFunctionType* StoreSignature = CallableStoreSignature(Context, {});
				if (!StoreSignature) return ActOnRecoveryExpression(Range, TEXT("signature-mismatch"));
				auto* Member = Context.Create<asCMemberExpr>(Base, Callable, NameRange, Range);
				Member->SetExpressionSemantics(StoreSignature, asEValueCategory::PRValue);
				auto* Call = Context.Create<asCCallExpr>(Member, Range);
				Call->SetCallableOperation(Name);
				Call->SetArgumentSourceOrdinals({});
				asCQualType VoidType;
				asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Void), asETypeQualifiers::None, VoidType);
				Call->SetExpressionQualType(VoidType, asEValueCategory::PRValue);
				return Call;
			}
			if (Name == TEXT("Bind") || Name == TEXT("Add") || Name == TEXT("Create"))
			{
				FString TargetName;
				asCExpr* TargetValue = nullptr;
				TArray<asCExpr*> PayloadValues;
				if (Arguments.Num() >= 1)
				{
					TargetValue = Arguments[0].Value;
					TargetName = Arguments[0].Name;
				}
				for (int32 Index = 1; Index < Arguments.Num(); ++Index)
				{
					if (!Arguments[Index].Value) return ActOnRecoveryExpression(Range, TEXT("signature-mismatch"));
					PayloadValues.Add(Arguments[Index].Value);
				}
				bool bEscapingStackRef = false;
				asCFunctionDecl* Selected = SelectCallableBindTarget(
					TargetValue, TargetName, *Callable, BodyLookup, PayloadValues.Num(), bEscapingStackRef);
				if (!Selected)
				{
					return ActOnRecoveryExpression(Range,
						bEscapingStackRef ? TEXT("escaping-stack-ref-payload") : TEXT("signature-mismatch"));
				}
				const asCFunctionType* Have = Selected->GetResolvedSignature();
				const asCFunctionType* Wanted = Callable->GetResolvedSignature();
				if (!Have || !Wanted) return ActOnRecoveryExpression(Range, TEXT("signature-mismatch"));
				TArray<asCQualType> PayloadTypes;
				TArray<asCExpr*> Converted;
				TArray<int32> Ordinals;
				const int32 Prefix = Wanted->GetParameterTypes().Num();
				for (int32 Index = 0; Index < PayloadValues.Num(); ++Index)
				{
					const asCQualType Formal = Have->GetParameterTypes()[Prefix + Index];
					if (Formal.IsReference() || CallablePayloadIsStackRef(*Selected, Prefix + Index))
						return ActOnRecoveryExpression(Range, TEXT("escaping-stack-ref-payload"));
					asCExpr* Value = ConvertTo(PayloadValues[Index], Formal);
					if (!Value) return ActOnRecoveryExpression(Range, TEXT("signature-mismatch"));
					PayloadTypes.Add(Formal);
					Converted.Add(Value);
					Ordinals.Add(Index);
				}
				const bool bHandleResult = Name == TEXT("Add") && Callable->IsMulticast();
				asCFunctionType* StoreSignature = CallableStoreSignature(
					Context, PayloadTypes, bHandleResult ? asEPrimitiveType::UInt64 : asEPrimitiveType::Void);
				if (!StoreSignature) return ActOnRecoveryExpression(Range, TEXT("signature-mismatch"));
				auto* Member = Context.Create<asCMemberExpr>(Base, Selected, NameRange, Range);
				Member->SetExpressionSemantics(StoreSignature, asEValueCategory::PRValue);
				auto* Call = Context.Create<asCCallExpr>(Member, Range);
				Call->SetCallableOperation(Name);
				for (asCExpr* Value : Converted) Call->AddArgument(Value);
				Call->SetArgumentSourceOrdinals(MoveTemp(Ordinals));
				asCQualType ResultType;
				asCQualType::TryCreate(
					Context.GetBuiltinType(bHandleResult ? asEPrimitiveType::UInt64 : asEPrimitiveType::Void),
					asETypeQualifiers::None, ResultType);
				Call->SetExpressionQualType(ResultType, asEValueCategory::PRValue);
				return Call;
			}
		}
		TArray<asCDecl*> Candidates;
		if (Base) LookupMembers(ResolveRecord(Base->GetExpressionType()), Name, Candidates);
		Candidates.RemoveAll([this](asCDecl* Decl) { return !CanAccessMember(Decl); });
		if (Base && Base->IsReadOnly()) Candidates.RemoveAll([](asCDecl* Decl) { const auto* Function = dyn_cast<asCFunctionDecl>(Decl); return Function && !Function->IsConstMethod(); });
		TArray<asCExpr*> Converted;
		TArray<int32> Ordinals;
		asCFunctionDecl* ContextRejected = nullptr;
		asCFunctionDecl* Function = ResolveCall(Candidates, Arguments, Converted, Ordinals, Range, Base && !Base->IsReadOnly(), &ContextRejected);
		if (!Function)
			if (asCExpr* MixinCall = TryActOnMixinCall(Base, Name, Arguments, Range)) return MixinCall;
		if (!Function)
			if (asCExpr* External = TryActOnExternalMemberCall(Base, Name, Arguments, Range, NameRange)) return External;
		if (!Function)
		{
			if (ContextRejected) CheckCallContext(*ContextRejected, Range);
			return ActOnRecoveryExpression(Range, FString::Printf(TEXT("unresolved-member-call:%s"), *Name));
		}
		auto* Callee = Context.Create<asCMemberExpr>(Base, Function, NameRange, Range);
		Callee->SetExpressionSemantics(Function->GetResolvedSignature(), asEValueCategory::PRValue);
		auto* Call = Context.Create<asCCallExpr>(Callee, Range);
		for (asCExpr* Value : Converted) Call->AddArgument(Value);
		Call->SetArgumentSourceOrdinals(MoveTemp(Ordinals));
		const asCQualType Return = Function->GetResolvedSignature()->GetReturnType();
		Call->SetExpressionQualType(Return, Return.IsReference() ? asEValueCategory::LValue : asEValueCategory::PRValue);
		return Call;
	}

	asCExpr* asCSema::TryActOnExternalMemberCall(asCExpr* Base, const FString& Name,
		TConstArrayView<asSParsedCallArgument> Arguments, asCSourceRange Range, asCSourceRange MemberRange)
	{
		if (!Base || (!ExternalCallableLookup && !ExternalMemberCallableLookup)) return nullptr;
		const asCType* Type = Base->GetExpressionType();
		asSStableKey Owner;
		if (const auto* Generic = dyn_cast<asCGenericType>(Type))
		{
			if (NativeTemplateInstanceEnsurer && !NativeTemplateInstanceEnsurer(*Generic)) return ActOnRecoveryExpression(Range, TEXT("native-template-instance-unavailable"));
			Owner = Generic->GetStableIdentity();
			Type = Generic->GetTemplateType();
		}
		const auto* Nominal = dyn_cast<asCNominalType>(Type);
		if (!Nominal) return nullptr;
		if (Owner.IsZero()) Owner = Nominal->GetDeclarationIdentity();
		asSNominalTypeDescriptor Descriptor;
		if (Context.GetTypeContext()->GetIdentityRegistry().ResolveNominalType(Nominal->GetDeclarationIdentity(), Descriptor)
			!= asETypeIdentityStatus::Succeeded) return nullptr;
		TArray<asSExternalCallable> Candidates;
        if (ExternalCallableLookup)
            for (const auto& Candidate : ExternalCallableLookup(Descriptor.Name + TEXT("::") + Name))
                if (Candidate.OwnerKey == Owner && (!Base->IsReadOnly() || Candidate.bConstMethod)) Candidates.Add(Candidate);
        if (Candidates.IsEmpty() && ExternalMemberCallableLookup)
            for (const auto& Candidate : ExternalMemberCallableLookup(Owner, Name))
                if (!Base->IsReadOnly() || Candidate.bConstMethod) Candidates.Add(Candidate);
		TArray<asCExpr*> Converted;
		TArray<int32> Ordinals;
        if (const auto* Selected = ResolveExternalCall(Candidates, Arguments, Converted, Ordinals, Range, !Base->IsReadOnly()))
        {
            if (Selected->OwnerKey != Owner)
            {
                asSStableTypeUseDescriptor Use;
                Use.Kind = asETypeUseKind::Nominal; Use.Declaration = Selected->OwnerKey;
                asSStableKey Key;
                if (Context.GetTypeContext()->GetIdentityRegistry().InternTypeUse(Use, Key) != asETypeIdentityStatus::Succeeded)
                    return nullptr;
                asETypeQualifiers Qualifiers = asETypeQualifiers::Handle;
                if (Base->GetExpressionQualType().IsConst()) Qualifiers = Qualifiers | asETypeQualifiers::Const;
                asCQualType Target;
                if (!asCQualType::TryCreate(Context.GetNominalType(Use.Declaration, Key), Qualifiers, Target)
                    || !(Base = ConvertTo(Base, Target)))
                    return nullptr;
            }
            return ActOnExternalCall(*Selected, MoveTemp(Converted), MoveTemp(Ordinals), Range, Base, MemberRange);
        }
		return nullptr;
	}

	asCExpr* asCSema::TryActOnMixinCall(asCExpr* Base, const FString& Name, TConstArrayView<asSParsedCallArgument> Arguments, asCSourceRange Range)
	{
		if (!BodyLookup) return nullptr;
		TArray<asCDecl*> Candidates;
		for (asCDecl* Candidate : BodyLookup(Name))
			if (auto* Function = dyn_cast<asCFunctionDecl>(Candidate))
				if ((static_cast<uint16>(Function->GetModifiers()) & static_cast<uint16>(asEFunctionModifiers::Mixin)) != 0) Candidates.Add(Candidate);
		if (Candidates.IsEmpty()) return nullptr;
		if (!Base) Base = ActOnThis(true, Range);
		if (!Base || Base->IsInvalid()) return nullptr;
		asCExpr* Receiver = Base;
		if (isa<asCThisExpr>(Base))
		{
			asCQualType ObjectReference;
			asETypeQualifiers Qualifiers = asETypeQualifiers::Reference;
			if (Base->IsReadOnly()) Qualifiers = Qualifiers | asETypeQualifiers::Const;
			asCQualType::TryCreate(Base->GetExpressionType(), Qualifiers, ObjectReference);
			auto* Binding = Context.Create<asCImplicitCastExpr>(Base, asEImplicitConversionKind::ReferenceBinding, Base->GetSourceRange());
			Binding->SetExpressionQualType(ObjectReference, asEValueCategory::LValue); Receiver = Binding;
		}
		TArray<asSParsedCallArgument> WithReceiver;
		WithReceiver.Add({Receiver, {}, {}});
		WithReceiver.Append(Arguments.GetData(), Arguments.Num());
		TArray<asCExpr*> Converted; TArray<int32> Ordinals;
		asCFunctionDecl* Function = ResolveCall(Candidates, WithReceiver, Converted, Ordinals, Range);
		if (!Function) return nullptr;
		auto* Callee = Context.Create<asCDeclRefExpr>(Function, Range);
		Callee->SetExpressionSemantics(Function->GetResolvedSignature(), asEValueCategory::PRValue);
		auto* Call = Context.Create<asCCallExpr>(Callee, Range);
		for (asCExpr* Argument : Converted) Call->AddArgument(Argument);
		Call->SetArgumentSourceOrdinals(MoveTemp(Ordinals));
		const asCQualType Return = Function->GetResolvedSignature()->GetReturnType();
		Call->SetExpressionQualType(Return, Return.IsReference() ? asEValueCategory::LValue : asEValueCategory::PRValue);
		return Call;
	}

	asCExpr* asCSema::ActOnIndirectCall(asCExpr* Callee, TArray<asSParsedCallArgument> Arguments, asCSourceRange Range)
	{
		asCFunctionType* Signature = Callee ? dyn_cast<asCFunctionType>(Callee->GetExpressionType()) : nullptr;
		if (!Signature && Callee && NominalDeclLookup)
		{
			if (asCNominalType* Nominal = dyn_cast<asCNominalType>(Callee->GetExpressionType()))
				if (auto* Callable = dyn_cast<asCCallableTypeDecl>(NominalDeclLookup(Nominal->GetDeclarationIdentity()))) Signature = Callable->GetResolvedSignature();
		}
		if (!Signature || Signature->GetParameterTypes().Num() != Arguments.Num())
			return ActOnRecoveryExpression(Range, TEXT("invalid-indirect-call-signature"));
		auto* Call = Context.Create<asCCallExpr>(Callee, Range);
		for (int32 Index = 0; Index < Arguments.Num(); ++Index)
		{
			if (!Arguments[Index].Name.IsEmpty()) return ActOnRecoveryExpression(Range, TEXT("named-argument-requires-declaration"));
			asCQualType Target = Signature->GetParameterTypes()[Index];
			if (Signature->GetParameterPassingModes()[Index] == asEParameterPassingMode::In) Target = asPostfixSema::ValueType(Target);
			asCExpr* Converted = ConvertTo(Arguments[Index].Value, Target);
			if (!Converted) return ActOnRecoveryExpression(Range, TEXT("incompatible-indirect-call-argument"));
			Call->AddArgument(Converted);
		}
		TArray<int32> Ordinals;
		for (int32 Index = 0; Index < Arguments.Num(); ++Index) Ordinals.Add(Index);
		Call->SetArgumentSourceOrdinals(MoveTemp(Ordinals));
		const asCQualType Return = Signature->GetReturnType();
		Call->SetExpressionQualType(Return, Return.IsReference() ? asEValueCategory::LValue : asEValueCategory::PRValue);
		return Call;
	}

	asCExpr* asCSema::ActOnSubscript(asCExpr* Base, TArray<asCExpr*> Arguments, asCSourceRange Range)
	{
		Base = ReadHandleSlotValue(Base);
		if (!Base || Arguments.IsEmpty()) return ActOnRecoveryExpression(Range, TEXT("invalid-subscript"));
		asCQualType Element;
		asCFunctionDecl* Operator = nullptr;
		if (asCGenericType* Generic = dyn_cast<asCGenericType>(Base->GetExpressionType()); Generic && Generic->GetArguments().Num() == 1)
		{
			asCNominalType* Nominal = dyn_cast<asCNominalType>(Generic->GetTemplateType());
			asSNominalTypeDescriptor Descriptor;
			if (Nominal && Context.GetTypeContext()->GetIdentityRegistry().ResolveNominalType(Nominal->GetDeclarationIdentity(), Descriptor) == asETypeIdentityStatus::Succeeded
				&& Descriptor.Name == TEXT("array") && Arguments.Num() == 1 && asPostfixSema::Integral(Arguments[0]->GetExpressionType()))
				Element = Generic->GetArguments()[0];
		}
		if (!Element.IsValid())
		{
			TArray<asCDecl*> Candidates;
			LookupMembers(ResolveRecord(Base->GetExpressionType()), TEXT("opIndex"), Candidates);
			if (Base->IsReadOnly()) Candidates.RemoveAll([](asCDecl* Decl) { const auto* Function = dyn_cast<asCFunctionDecl>(Decl); return Function && !Function->IsConstMethod(); });
			TArray<asSParsedCallArgument> Parsed;
			for (asCExpr* Value : Arguments) Parsed.Add({Value, {}, {}});
			TArray<asCExpr*> Converted;
			TArray<int32> Ordinals;
			Operator = ResolveCall(Candidates, Parsed, Converted, Ordinals, Range, !Base->IsReadOnly());
			if (!Operator)
			{
				if (asCExpr* External = TryActOnExternalMemberCall(Base, TEXT("opIndex"), Parsed, Range, Range)) return External;
				return ActOnRecoveryExpression(Range, TEXT("unresolved-index-operator"));
			}
			Element = Operator->GetResolvedSignature()->GetReturnType();
			Arguments = MoveTemp(Converted);
		}
		auto* Index = Context.Create<asCArraySubscriptExpr>(Base, MoveTemp(Arguments), Operator, Range);
		Index->SetExpressionQualType(Element, !Operator || Element.IsReference() ? asEValueCategory::LValue : asEValueCategory::PRValue);
		if (Base->IsReadOnly()) Index->SetReadOnly(true);
		return Index;
	}

	asCExpr* asCSema::ActOnExplicitCast(asSTypeSyntax TypeSyntax, asCExpr* Operand, asCSourceRange Range)
	{
		const asCQualType Target = ResolveBodyType(TypeSyntax);
		if (!Target.IsValid() || !Operand) return ActOnRecoveryExpression(Range, TEXT("invalid-cast-target"));
		const asCQualType Actual = Operand->GetExpressionQualType();
		if (!asPostfixSema::SameType(Target.GetType(), Actual.GetType()) || Target.IsHandle() != Actual.IsHandle())
		{
			if (asCExpr* Converted = ConvertUserDefined(Operand, Target, true))
			{
				auto* Cast = Context.Create<asCExplicitCastExpr>(Converted, MoveTemp(TypeSyntax), Range);
				Cast->SetExpressionQualType(Target, Target.IsReference() ? asEValueCategory::LValue : asEValueCategory::PRValue);
				return Cast;
			}
		}
		bool bCompatible = asPostfixSema::SameType(Target.GetType(), Actual.GetType())
			|| (asPostfixSema::Numeric(Target.GetType()) && asPostfixSema::Numeric(Actual.GetType()))
			|| (!Target.IsReference() && GetReferenceTypeRelation(Actual, Target) != asEReferenceTypeRelation::Unrelated);
		if (dyn_cast<asCNullPtrLiteral>(Operand) && Target.IsHandle())
		{
			Operand->SetExpressionQualType(asPostfixSema::ValueType(Target), asEValueCategory::PRValue);
			bCompatible = true;
		}
		if (!bCompatible || (!dyn_cast<asCNullPtrLiteral>(Operand) && Target.IsHandle() != Actual.IsHandle())
			|| (Actual.IsHandle() && Actual.IsConst() && !Target.IsConst())
			|| (Target.IsReference() && (Operand->GetValueCategory() != asEValueCategory::LValue || (!Target.IsConst() && Operand->IsReadOnly()))))
			return ActOnRecoveryExpression(Range, TEXT("incompatible-explicit-cast"));
		auto* Cast = Context.Create<asCExplicitCastExpr>(Operand, MoveTemp(TypeSyntax), Range);
		Cast->SetExpressionQualType(Target, Target.IsReference() ? asEValueCategory::LValue : asEValueCategory::PRValue);
		return Cast;
	}

	asCExpr* asCSema::ActOnConstruct(asSTypeSyntax TypeSyntax, TArray<asSParsedCallArgument> Arguments, asCSourceRange Range)
	{
		const asCQualType Type = ResolveBodyType(TypeSyntax);
		if (!Type.IsValid() || Type.IsHandle() || Type.IsReference()) return ActOnRecoveryExpression(Range, TEXT("invalid-construction-type"));
		if (asPostfixSema::Enum(Type.GetType()))
		{
			if (Arguments.Num() != 1 || !Arguments[0].Name.IsEmpty())
				return ActOnRecoveryExpression(Range, TEXT("invalid-enum-construction"));
			return ActOnExplicitCast(MoveTemp(TypeSyntax), Arguments[0].Value, Range);
		}
		TArray<asCExpr*> Converted;
		TArray<int32> Ordinals;
		asCFunctionDecl* Constructor = nullptr;
		asCScriptFunction* ExternalConstructor = nullptr;
		asSStableKey ExternalConstructorKey;
		if (asCBuiltinType* Builtin = dyn_cast<asCBuiltinType>(Type.GetType()))
		{
			if (Builtin->GetPrimitive() == asEPrimitiveType::Void || Arguments.Num() != 1
				|| !Arguments[0].Name.IsEmpty()) return ActOnRecoveryExpression(Range, TEXT("invalid-primitive-construction"));
			asCExpr* Value = ConvertUserDefined(Arguments[0].Value, Type, true);
			if (!Value) Value = ConvertTo(Arguments[0].Value, Type);
			if (!Value) return ActOnRecoveryExpression(Range, TEXT("incompatible-primitive-construction"));
			Converted.Add(Value);
		}
		else
		{
			asCRecordDecl* Record = ResolveRecord(Type.GetType());
			if (!Record)
			{
				const asCType* OwnerType = Type.GetType();
				asSStableKey Owner;
				if (const auto* Generic = dyn_cast<asCGenericType>(OwnerType))
				{
					if (NativeTemplateInstanceEnsurer && !NativeTemplateInstanceEnsurer(*Generic)) return ActOnRecoveryExpression(Range, TEXT("native-template-instance-unavailable"));
					Owner = Generic->GetStableIdentity();
					OwnerType = Generic->GetTemplateType();
				}
				const auto* Nominal = dyn_cast<asCNominalType>(OwnerType);
				asSNominalTypeDescriptor Descriptor;
				if (!Nominal || !ExternalCallableLookup
					|| Context.GetTypeContext()->GetIdentityRegistry().ResolveNominalType(Nominal->GetDeclarationIdentity(), Descriptor) != asETypeIdentityStatus::Succeeded)
					return ActOnRecoveryExpression(Range, TEXT("missing-construction-definition"));
				if (Owner.IsZero()) Owner = Nominal->GetDeclarationIdentity();
				// Fold explicit FName("literal") into compile-time static FName lookup (__STATIC_NAME(Id)).
				if (Descriptor.NamespacePath.IsEmpty() && Descriptor.Name == TEXT("FName")
					&& Arguments.Num() == 1 && Arguments[0].Name.IsEmpty())
				{
					if (const auto* StringLiteral = Arguments[0].Value ? dyn_cast<asCStringLiteral>(Arguments[0].Value) : nullptr)
					{
						if (const auto InternFn = asGetUnrealRuntimeHooks().InternStaticName)
						{
							if (!ExternalCallableLookup(TEXT("__STATIC_NAME")).IsEmpty())
							{
								asCIntegerLiteral* IdLiteral = nullptr;
								if (DeferredStaticNames)
								{
									IdLiteral = ActOnIntegerLiteral(0, Range);
									DeferredStaticNames->Add({ IdLiteral, StringLiteral->GetValue() });
								}
								else
								{
									IdLiteral = ActOnIntegerLiteral(InternFn(StringLiteral->GetValue()), Range);
								}
								TArray<asCExpr*> StaticArgs;
								StaticArgs.Add(IdLiteral);
								StaticArgs.Add(StringLiteral->GetValue().IsEmpty()
									? ActOnStringLiteral(TEXT("\"None\""), Range)
									: Arguments[0].Value);
								if (asCExpr* Folded = ActOnCall(TEXT("__STATIC_NAME"), MoveTemp(StaticArgs), Range);
									Folded && !Folded->IsInvalid())
								{
									return Folded;
								}
							}
						}
					}
				}
				TArray<asSExternalCallable> Constructors;
				for (const auto& Candidate : ExternalCallableLookup(Descriptor.Name + TEXT("::") + Descriptor.Name))
					if (Candidate.OwnerKey == Owner
						&& (Candidate.Function ? Candidate.Function->GetDeclarationKind() : Candidate.DeclarationKind) == asEFunctionIdentityKind::Constructor) Constructors.Add(Candidate);
				const asSExternalCallable* Selected = ResolveExternalCall(Constructors, Arguments, Converted, Ordinals, Range);
				if (!Selected) return ActOnRecoveryExpression(Range, TEXT("no-matching-constructor"));
				ExternalConstructor = Selected->Function; ExternalConstructorKey = Selected->Key;
			}
			else
			{
			TArray<asCDecl*> Candidates;

			LookupMembers(Record, Record->GetName(), Candidates);
			const bool SameTypeCopy = Arguments.Num() == 1 && Arguments[0].Name.IsEmpty()
				&& asPostfixSema::SameType(Arguments[0].Value->GetExpressionType(), Type.GetType());
			bool OnlyImplicitDefault = !Candidates.IsEmpty();
			for (asCDecl* Candidate : Candidates)
			{
				auto* Function = dyn_cast<asCFunctionDecl>(Candidate);
				OnlyImplicitDefault &= Function && Function->GetFunctionKind() == asEFunctionKind::Constructor
					&& Function->GetParameters().IsEmpty() && !Function->HasDeferredBody()
					&& (uint16(Function->GetModifiers()) & uint16(asEFunctionModifiers::Generated)) != 0;
			}
			if (SameTypeCopy && OnlyImplicitDefault) Converted.Add(Arguments[0].Value);
			else if (!Candidates.IsEmpty())
			{
				Constructor = ResolveCall(Candidates, Arguments, Converted, Ordinals, Range);
				if (!Constructor) return ActOnRecoveryExpression(Range, TEXT("unresolved-constructor"));
			}
			else if (Arguments.Num() == 1 && Arguments[0].Name.IsEmpty() && asPostfixSema::SameType(Arguments[0].Value->GetExpressionType(), Type.GetType()))
				Converted.Add(Arguments[0].Value);
			else if (Arguments.Num() == 1 && Arguments[0].Name.IsEmpty())
			{
				asCExpr* Value = ConvertUserDefined(Arguments[0].Value, Type, true);
				if (!Value) return ActOnRecoveryExpression(Range, TEXT("no-matching-constructor"));
				Converted.Add(Value);
			}
			else if (!Arguments.IsEmpty()) return ActOnRecoveryExpression(Range, TEXT("no-matching-constructor"));
			}
		}
		auto* Construction = Context.Create<asCConstructExpr>(MoveTemp(TypeSyntax), MoveTemp(Converted), Constructor, Range);
		if (Ordinals.Num() != Construction->GetArguments().Num())
		{
			Ordinals.Reset();
			for (int32 Index = 0; Index < Construction->GetArguments().Num(); ++Index) Ordinals.Add(Index);
		}
		if (ExternalConstructor && !Construction->SetExternalConstructor(ExternalConstructor, ExternalConstructorKey))
			return ActOnRecoveryExpression(Range, TEXT("invalid-host-constructor"));
		if (!ExternalConstructor && !ExternalConstructorKey.IsZero() && !Construction->SetExternalConstructorIdentity(ExternalConstructorKey))
			return ActOnRecoveryExpression(Range, TEXT("invalid-host-constructor-identity"));
		Construction->SetArgumentSourceOrdinals(MoveTemp(Ordinals));
		Construction->SetExpressionQualType(Type, asEValueCategory::PRValue);
		return Construction;
	}

	asCNullPtrLiteral* asCSema::ActOnNullLiteral(asCSourceRange Range)
	{
		return Context.Create<asCNullPtrLiteral>(MoveTemp(Range));
	}

	bool asCSema::FinishExpressionStatement(asCExpr* Expression)
	{
		if (!Expression || !Expression->GetExpressionQualType().IsValid())
		{
			ReportBodyError(Expression ? Expression->GetSourceRange() : asCSourceRange{}, TEXT("expression-requires-contextual-type"));
			return false;
		}
		asCExpr* RootExpression = Expression;
		while (auto* Paren = dyn_cast<asCParenExpr>(RootExpression)) RootExpression = Paren->GetSubExpr();
		if (auto* Call = dyn_cast<asCCallExpr>(RootExpression))
		{
			asCFunctionDecl* Function = nullptr;
			if (auto* Reference = dyn_cast<asCDeclRefExpr>(Call->GetCallee())) Function = dyn_cast<asCFunctionDecl>(Reference->GetDecl());
			else if (auto* Member = dyn_cast<asCMemberExpr>(Call->GetCallee())) Function = dyn_cast<asCFunctionDecl>(Member->GetMember());
			const asCBuiltinType* Builtin = dyn_cast<asCBuiltinType>(Call->GetExpressionType());
			if (Function && !(Builtin && Builtin->GetPrimitive() == asEPrimitiveType::Void)
				&& (static_cast<uint16>(Function->GetModifiers()) & static_cast<uint16>(asEFunctionModifiers::NoDiscard)) != 0)
				ReportBodyWarning(Expression->GetSourceRange(), TEXT("nodiscard-call-result-unused"));
		}
		else if (auto* Construction = dyn_cast<asCConstructExpr>(RootExpression))
		{
			bool bNoDiscard = false;
			if (const auto* ScriptConstructor = Construction->GetConstructor())
				bNoDiscard = (static_cast<uint16>(ScriptConstructor->GetModifiers()) & static_cast<uint16>(asEFunctionModifiers::NoDiscard)) != 0;
			else if (const auto* NativeConstructor = Construction->GetExternalConstructor())
				bNoDiscard = NativeConstructor->traits.GetTrait(asTRAIT_NODISCARD);
			else if (!Construction->GetExternalConstructorIdentity().IsZero())
			{
				asSFunctionIdentityDescriptor Identity;
				if (Context.GetTypeContext()->GetIdentityRegistry().ResolveFunction(Construction->GetExternalConstructorIdentity(), Identity) == asETypeIdentityStatus::Succeeded)
					bNoDiscard = (static_cast<uint16>(Identity.DefinitionModifiers) & static_cast<uint16>(asEFunctionDefinitionModifiers::NoDiscard)) != 0;
			}
			if (bNoDiscard) ReportBodyWarning(Expression->GetSourceRange(), TEXT("nodiscard-call-result-unused"));
		}
		return !Expression->IsInvalid();
	}

	asCExpr* asCSema::ActOnStringLiteral(FString Spelling, asCSourceRange Range)
	{
		const bool bTriple = Spelling.Len() >= 6 && Spelling[0] == Spelling[1] && Spelling[1] == Spelling[2];
		const auto& Options = Context.GetTypeContext()->GetOptions();
		const bool bCharacter = Options.UseCharacterLiterals && !bTriple && !Spelling.IsEmpty() && Spelling[0] == TEXT('\'');
		FString Value;
		TOptional<uint32> FirstCharacter;
		if (const TCHAR* Error = asDecodeStringLiteralText(Spelling, Value, bCharacter ? &FirstCharacter : nullptr))
			return ActOnRecoveryExpression(Range, Error);
		if (bCharacter)
		{
			if (!FirstCharacter.IsSet()) return ActOnRecoveryExpression(Range, TEXT("invalid-character-literal"));
			uint32 Code = FirstCharacter.GetValue();
			if (Code >= 0xD800 && Code <= 0xDFFF)
			{
				const uint32 Low = Value.Len() > 1 ? static_cast<uint32>(Value[1]) : 0;
				if (Code > 0xDBFF || Low < 0xDC00 || Low > 0xDFFF)
					return ActOnRecoveryExpression(Range, TEXT("invalid-character-literal"));
				Code = 0x10000 + ((Code - 0xD800) << 10) + (Low - 0xDC00);
			}
			auto* Literal = Context.Create<asCIntegerLiteral>(Code, Range);
			Literal->SetExpressionSemantics(Context.GetBuiltinType(asEPrimitiveType::UInt32), asEValueCategory::PRValue);
			return Literal;
		}
		const FString& TypeName = Options.StringLiteralTypeName;
		asCType* Type = BodyTypeLookup ? BodyTypeLookup(TypeName) : nullptr;
		if (!Type) return ActOnRecoveryExpression(Range, TEXT("missing-string-literal-provider"));
		auto* Literal = Context.Create<asCStringLiteral>(MoveTemp(Value), Range);
		Literal->SetExpressionSemantics(Type, asEValueCategory::PRValue);
		return Literal;
	}

END_AS_NAMESPACE
