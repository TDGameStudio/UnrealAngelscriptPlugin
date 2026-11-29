/* Maintained Unreal AngelScript fork — non-mutating call candidate assessment. */
#include "frontend/Sema/as_call_assessment.h"

#include "as_native_default_argument.h"
#include "frontend/Sema/as_sema.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_type_context.h"
#include "as_scriptfunction.h"
#include "as_datatype.h"
#include "as_typeinfo.h"
#include "as_objecttype.h"

BEGIN_AS_NAMESPACE

namespace asCallAssessment
{
	bool SameType(const asCType* Left, const asCType* Right)
	{
		return Left && Right && (Left == Right
			|| (Left->HasStableIdentity() && Left->GetStableIdentity() == Right->GetStableIdentity()));
	}

	bool Enum(const asCType* Type)
	{
		const asCNominalType* Nominal = dyn_cast<asCNominalType>(Type);
		asSNominalTypeDescriptor Descriptor;
		return Nominal && Nominal->GetOwnerContext()
			&& Nominal->GetOwnerContext()->GetTypeContext()->GetIdentityRegistry().ResolveNominalType(
				Nominal->GetDeclarationIdentity(), Descriptor) == asETypeIdentityStatus::Succeeded
			&& Descriptor.Kind == asETypeDeclKind::Enum;
	}

	bool Numeric(const asCType* Type)
	{
		const asCBuiltinType* Builtin = dyn_cast<asCBuiltinType>(Type);
		return Enum(Type) || (Builtin && Builtin->GetPrimitive() != asEPrimitiveType::Void
			&& Builtin->GetPrimitive() != asEPrimitiveType::Bool);
	}

	asCQualType ValueType(asCQualType Type)
	{
		asCQualType Value;
		asCQualType::TryCreateRaw(
			Type.GetType(),
			static_cast<uint8>(Type.GetQualifiers()) & ~static_cast<uint8>(asETypeQualifiers::Reference),
			Value);
		return Value;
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
		case ttFloat64:
		case ttDouble: return asEPrimitiveType::Float64;
		case ttFloat: return asEPrimitiveType::Float32;
		case ttVoid: return asEPrimitiveType::Void;
		default: return asEPrimitiveType::Invalid;
		}
	}

	asETypeQualifiers QualifiersFromHost(const asCDataType& Type)
	{
		asETypeQualifiers Qualifiers = asETypeQualifiers::None;
		if (Type.IsReadOnly() || Type.IsHandleToConst()) Qualifiers = Qualifiers | asETypeQualifiers::Const;
		if (Type.IsReference()) Qualifiers = Qualifiers | asETypeQualifiers::Reference;
		if (Type.IsObjectHandle()) Qualifiers = Qualifiers | asETypeQualifiers::Handle;
		return Qualifiers;
	}

	asCQualType QualTypeFromHost(asCASTContext& Context, const asCDataType& Type)
	{
		asCQualType Result;
		const asETypeQualifiers Qualifiers = QualifiersFromHost(Type);
		if (Type.GetTokenType() == ttQuestion)
		{
			asCQualType::TryCreate(Context.GetWildcardType(), Qualifiers, Result);
			return Result;
		}
		if (asCTypeInfo* Info = Type.GetTypeInfo())
		{
			if (const asCObjectType* Object = CastToObjectType(Info); Object && Object->GetTemplateDefinition())
			{
				const asCQualType Template = QualTypeFromHost(Context, asCDataType::CreateType(Object->GetTemplateDefinition(), false));
				if (!Template.IsValid()) return {};
				TArray<asCQualType> Arguments;
				for (asUINT Index = 0; Index < Object->templateSubTypes.GetLength(); ++Index)
				{
					const asCQualType Argument = QualTypeFromHost(Context, Object->templateSubTypes[Index]);
					if (!Argument.IsValid()) return {};
					Arguments.Add(Argument);
				}
				asCType* Generic = Context.GetGenericType(Template.GetType(), MoveTemp(Arguments), Object->GetStableKey());
				asCQualType::TryCreate(Generic, Qualifiers, Result);
				return Result;
			}
			asSStableTypeUseDescriptor Use;
			Use.Kind = asETypeUseKind::Nominal;
			Use.Declaration = Info->GetStableKey();
			asSStableKey Key;
			if (Context.GetTypeContext()->GetIdentityRegistry().InternTypeUse(Use, Key) != asETypeIdentityStatus::Succeeded)
			{
				return {};
			}
			asCQualType::TryCreate(Context.GetNominalType(Use.Declaration, Key), Qualifiers, Result);
			return Result;
		}
		const asEPrimitiveType Primitive = PrimitiveFromToken(Type.GetTokenType());
		if (Primitive == asEPrimitiveType::Invalid)
		{
			return {};
		}
		asCQualType::TryCreate(Context.GetBuiltinType(Primitive), Qualifiers, Result);
		return Result;
	}

	asCQualType ActualType(const asSCallArgumentFact& Fact)
	{
		return Fact.Value ? Fact.Value->GetExpressionQualType() : Fact.QualType;
	}

	asEValueCategory ActualCategory(const asSCallArgumentFact& Fact)
	{
		return Fact.Value ? Fact.Value->GetValueCategory() : Fact.ValueCategory;
	}

	bool ActualReadOnly(const asSCallArgumentFact& Fact)
	{
		return Fact.Value ? Fact.Value->IsReadOnly() : Fact.bReadOnly;
	}

	bool IsNull(const asSCallArgumentFact& Fact)
	{
		return Fact.bNull || (Fact.Value && dyn_cast<asCNullPtrLiteral>(Fact.Value));
	}

	bool IsInitList(const asSCallArgumentFact& Fact)
	{
		return Fact.bInitList || (Fact.Value && isa<asCInitListExpr>(Fact.Value));
	}

	void Reject(asSCandidateAssessment& Out, asECandidateRejection Reason)
	{
		Out.bViable = false;
		Out.Rejection = Reason;
	}
}

asSCandidateAssessment asCSema::AssessScriptCandidate(
	asCFunctionDecl* Candidate,
	const asSCallAssessmentRequest& Request) const
{
	asSCandidateAssessment Out;
	Out.ScriptFunction = Candidate;
	if (!Candidate || Candidate->IsInvalid() || !Candidate->GetResolvedSignature())
	{
		asCallAssessment::Reject(Out, asECandidateRejection::InvalidCandidate);
		return Out;
	}
	if (!CanAccessMember(Candidate))
	{
		asCallAssessment::Reject(Out, asECandidateRejection::AccessDenied);
		return Out;
	}
	if (((static_cast<uint16>(Candidate->GetModifiers()) & static_cast<uint16>(asEFunctionModifiers::Defaults)) != 0)
		&& !IsEditDefaultsContext())
	{
		asCallAssessment::Reject(Out, asECandidateRejection::ContextRejected);
		return Out;
	}
	if (IsConstructionContext()
		&& (static_cast<uint16>(Candidate->GetModifiers())
			& static_cast<uint16>(asEFunctionModifiers::UnsafeDuringConstruction)) != 0)
	{
		asCallAssessment::Reject(Out, asECandidateRejection::ContextRejected);
		return Out;
	}

	const auto Parameters = Candidate->GetParameters();
	Out.FormalToSource.Init(INDEX_NONE, Parameters.Num());
	Out.FormalSlots.Init(asEArgumentSlotKind::Unbound, Parameters.Num());
	Out.AuthoredToFormal.Init(INDEX_NONE, Request.Arguments.Num());
	int32 NextPositional = 0;
	int32 Score = 0;
	bool bSawNamed = false;
	for (int32 SourceIndex = 0; SourceIndex < Request.Arguments.Num(); ++SourceIndex)
	{
		const asSCallArgumentFact& Fact = Request.Arguments[SourceIndex];
		if (Fact.bUnknownFuture)
		{
			if (NextPositional < Parameters.Num()
				&& Out.FormalSlots[NextPositional] == asEArgumentSlotKind::Unbound)
			{
				Out.FormalSlots[NextPositional] = asEArgumentSlotKind::UnknownFuture;
				Out.AuthoredToFormal[SourceIndex] = NextPositional;
				++NextPositional;
			}
			continue;
		}
		int32 ParameterIndex = INDEX_NONE;
		if (!Fact.Name.IsEmpty())
		{
			bSawNamed = true;
			for (int32 Index = 0; Index < Parameters.Num(); ++Index)
			{
				if (Parameters[Index]->GetName() == Fact.Name)
				{
					ParameterIndex = Index;
					break;
				}
			}
			if (ParameterIndex == INDEX_NONE)
			{
				asCallAssessment::Reject(Out, asECandidateRejection::UnknownNamedArgument);
				return Out;
			}
		}
		else if (!bSawNamed)
		{
			ParameterIndex = NextPositional++;
		}
		else
		{
			asCallAssessment::Reject(Out, asECandidateRejection::PositionalAfterNamed);
			return Out;
		}
		if (!Out.FormalToSource.IsValidIndex(ParameterIndex))
		{
			asCallAssessment::Reject(Out, asECandidateRejection::TooManyArguments);
			return Out;
		}
		if (Out.FormalToSource[ParameterIndex] != INDEX_NONE)
		{
			asCallAssessment::Reject(Out, asECandidateRejection::DuplicateNamedArgument);
			return Out;
		}
		Out.FormalToSource[ParameterIndex] = SourceIndex;
		Out.FormalSlots[ParameterIndex] = asEArgumentSlotKind::Supplied;
		Out.AuthoredToFormal[SourceIndex] = ParameterIndex;

		const asCQualType Formal = Parameters[ParameterIndex]->GetResolvedQualType();
		const asETypeReferenceDirection Direction = Parameters[ParameterIndex]->GetTypeSyntax().Reference;
		if (asCallAssessment::IsInitList(Fact))
		{
			asSListInitialization Contract;
			if (!ListInitializationLookup || !ListInitializationLookup(Formal, Contract))
			{
				asCallAssessment::Reject(Out, asECandidateRejection::IncompatibleArgument);
				return Out;
			}
			++Score;
			continue;
		}
		if (asCallAssessment::IsNull(Fact))
		{
			if (!Formal.IsHandle()
				|| Direction == asETypeReferenceDirection::Out
				|| Direction == asETypeReferenceDirection::InOut)
			{
				asCallAssessment::Reject(Out, asECandidateRejection::IncompatibleArgument);
				return Out;
			}
			++Score;
			continue;
		}
		const asCQualType Actual = asCallAssessment::ActualType(Fact);
		if (!Actual.IsValid())
		{
			asCallAssessment::Reject(Out, asECandidateRejection::IncompatibleArgument);
			return Out;
		}
		if ((Direction == asETypeReferenceDirection::None || Direction == asETypeReferenceDirection::In)
			&& (!asCallAssessment::SameType(Actual.GetType(), Formal.GetType())
				|| Formal.IsHandle() != Actual.IsHandle()))
		{
			if (IsReferenceUpcast(Actual, Formal) || IsObjectHandleBinding(Actual, Formal)) { ++Score; continue; }
			bool bAmbiguousConversion = false;
			if (Request.bAllowUserConversions && Fact.Value
				&& (SelectUserConversion(Fact.Value, asCallAssessment::ValueType(Formal), false, bAmbiguousConversion)
					|| (!bAmbiguousConversion && SelectNativeUserConversion(Fact.Value, asCallAssessment::ValueType(Formal), false, bAmbiguousConversion))
					|| (!bAmbiguousConversion && SelectNativeImplicitConstructor(Fact.Value, asCallAssessment::ValueType(Formal), bAmbiguousConversion))))
			{
				Score += 2;
				continue;
			}
			if (bAmbiguousConversion)
			{
				asCallAssessment::Reject(Out, asECandidateRejection::AmbiguousConversion);
				return Out;
			}
		}
		if (Formal.IsHandle() != Actual.IsHandle())
		{
			asCallAssessment::Reject(Out, asECandidateRejection::IncompatibleArgument);
			return Out;
		}
		if ((Direction == asETypeReferenceDirection::Out || Direction == asETypeReferenceDirection::InOut)
			&& (asCallAssessment::ActualCategory(Fact) != asEValueCategory::LValue
				|| asCallAssessment::ActualReadOnly(Fact)
				|| !asCallAssessment::SameType(Actual.GetType(), Formal.GetType())))
		{
			asCallAssessment::Reject(Out, asECandidateRejection::IncompatibleArgument);
			return Out;
		}
		if (Actual.IsHandle() && Actual.IsConst() && !Formal.IsConst())
		{
			asCallAssessment::Reject(Out, asECandidateRejection::IncompatibleArgument);
			return Out;
		}
		if (asCallAssessment::SameType(Actual.GetType(), Formal.GetType()))
		{
			continue;
		}
		if (!Actual.IsHandle() && asCallAssessment::Numeric(Actual.GetType()) && asCallAssessment::Numeric(Formal.GetType()))
		{
			++Score;
			continue;
		}
		asCallAssessment::Reject(Out, asECandidateRejection::IncompatibleArgument);
		return Out;
	}

	for (int32 Index = 0; Index < Parameters.Num(); ++Index)
	{
		if (Out.FormalSlots[Index] != asEArgumentSlotKind::Unbound)
		{
			continue;
		}
		if (Request.Mode == asECallAssessmentMode::Incomplete)
		{
			Out.FormalSlots[Index] = asEArgumentSlotKind::UnknownFuture;
			continue;
		}
		if (Parameters[Index]->HasDeferredInitializer() && !Parameters[Index]->IsInvalid())
		{
			Out.FormalSlots[Index] = asEArgumentSlotKind::Defaulted;
			continue;
		}
		asCallAssessment::Reject(Out, asECandidateRejection::MissingRequiredArgument);
		return Out;
	}

	Out.bViable = true;
	Out.Score = Score;
	return Out;
}

asSCandidateAssessment asCSema::AssessHostCandidate(
	const asSExternalCallable& Candidate,
	const asSCallAssessmentRequest& Request) const
{
	asSCandidateAssessment Out;
	Out.HostCallable = Candidate;
	asCScriptFunction* Function = Candidate.Function;
	if ((Function && (!Function->GetDefinitions() || Function->GetStableKey() != Candidate.Key))
		|| (!Function && (!Candidate.Signature || Candidate.Key.IsZero()
			|| Candidate.ParameterNames.Num() != Candidate.Signature->GetParameterTypes().Num()
			|| (!Candidate.ParameterHasDefault.IsEmpty() && Candidate.ParameterHasDefault.Num() != Candidate.ParameterNames.Num()))))
	{
		asCallAssessment::Reject(Out, asECandidateRejection::InvalidCandidate);
		return Out;
	}
	const int32 ParameterCount = Function ? static_cast<int32>(Function->parameterTypes.GetLength()) : Candidate.Signature->GetParameterTypes().Num();
	Out.FormalToSource.Init(INDEX_NONE, ParameterCount);
	Out.FormalSlots.Init(asEArgumentSlotKind::Unbound, ParameterCount);
	Out.AuthoredToFormal.Init(INDEX_NONE, Request.Arguments.Num());
	int32 NextPositional = 0;
	int32 Score = 0;
	bool bSawNamed = false;
	for (int32 SourceIndex = 0; SourceIndex < Request.Arguments.Num(); ++SourceIndex)
	{
		const asSCallArgumentFact& Fact = Request.Arguments[SourceIndex];
		if (Fact.bUnknownFuture)
		{
			if (NextPositional < ParameterCount
				&& Out.FormalSlots[NextPositional] == asEArgumentSlotKind::Unbound)
			{
				Out.FormalSlots[NextPositional] = asEArgumentSlotKind::UnknownFuture;
				Out.AuthoredToFormal[SourceIndex] = NextPositional;
				++NextPositional;
			}
			continue;
		}
		int32 ParameterIndex = INDEX_NONE;
		if (!Fact.Name.IsEmpty())
		{
			bSawNamed = true;
			for (int32 Index = 0; Index < ParameterCount; ++Index)
			{
				if (Function ? Function->parameterNames[Index] == TCHAR_TO_UTF8(*Fact.Name) : Candidate.ParameterNames[Index] == Fact.Name)
				{
					ParameterIndex = Index;
					break;
				}
			}
			if (ParameterIndex == INDEX_NONE)
			{
				asCallAssessment::Reject(Out, asECandidateRejection::UnknownNamedArgument);
				return Out;
			}
		}
		else if (!bSawNamed)
		{
			ParameterIndex = NextPositional++;
		}
		else
		{
			asCallAssessment::Reject(Out, asECandidateRejection::PositionalAfterNamed);
			return Out;
		}
		if (!Out.FormalToSource.IsValidIndex(ParameterIndex))
		{
			asCallAssessment::Reject(Out, asECandidateRejection::TooManyArguments);
			return Out;
		}
		if (Out.FormalToSource[ParameterIndex] != INDEX_NONE)
		{
			asCallAssessment::Reject(Out, asECandidateRejection::DuplicateNamedArgument);
			return Out;
		}
		Out.FormalToSource[ParameterIndex] = SourceIndex;
		Out.FormalSlots[ParameterIndex] = asEArgumentSlotKind::Supplied;
		Out.AuthoredToFormal[SourceIndex] = ParameterIndex;

		const auto Mode = !Function ? Candidate.Signature->GetParameterPassingModes()[ParameterIndex] : asEParameterPassingMode::Value;
		const asETypeModifiers Flags = Function ? (ParameterIndex < static_cast<int32>(Function->inOutFlags.GetLength())
			? Function->inOutFlags[ParameterIndex] : asTM_NONE) : Mode == asEParameterPassingMode::In ? asTM_INREF
			: Mode == asEParameterPassingMode::Out ? asTM_OUTREF : Mode == asEParameterPassingMode::InOut ? asTM_INOUTREF : asTM_NONE;
		if ((Flags == asTM_OUTREF || Flags == asTM_INOUTREF)
			&& (asCallAssessment::ActualCategory(Fact) != asEValueCategory::LValue
				|| asCallAssessment::ActualReadOnly(Fact)))
		{
			asCallAssessment::Reject(Out, asECandidateRejection::IncompatibleArgument);
			return Out;
		}

		if (!Function)
		{
			const asCQualType Formal = Candidate.Signature->GetParameterTypes()[ParameterIndex];
			const asCQualType Actual = asCallAssessment::ActualType(Fact);
			const bool bSame = Actual.IsValid() && asCallAssessment::SameType(Actual.GetType(), Formal.GetType())
				&& Actual.IsHandle() == Formal.IsHandle();
			const bool bUpcast = Flags != asTM_OUTREF && Flags != asTM_INOUTREF && IsReferenceUpcast(Actual, Formal);
			const bool bNull = asCallAssessment::IsNull(Fact) && Formal.IsHandle() && Flags != asTM_OUTREF && Flags != asTM_INOUTREF;
			const bool bObjectBinding = Flags != asTM_OUTREF && Flags != asTM_INOUTREF
				&& IsObjectHandleBinding(Actual, asCallAssessment::ValueType(Formal));
			const bool bNumeric = Flags != asTM_OUTREF && Flags != asTM_INOUTREF && Actual.IsValid() && Formal.IsValid()
				&& !Actual.IsHandle() && !Formal.IsHandle() && asCallAssessment::Numeric(Actual.GetType()) && asCallAssessment::Numeric(Formal.GetType());
			bool bUserConversion = false;
			if (!bSame && !bUpcast && !bNull && !bObjectBinding && !bNumeric
				&& Request.bAllowUserConversions && Fact.Value && Flags != asTM_OUTREF && Flags != asTM_INOUTREF)
			{
				bool bAmbiguousConversion = false;
				const auto ValueType = asCallAssessment::ValueType(Formal);
				bUserConversion = SelectUserConversion(Fact.Value, ValueType, false, bAmbiguousConversion)
					|| (!bAmbiguousConversion && SelectNativeUserConversion(Fact.Value, ValueType, false, bAmbiguousConversion))
					|| (!bAmbiguousConversion && SelectNativeImplicitConstructor(Fact.Value, ValueType, bAmbiguousConversion));
				if (bAmbiguousConversion)
				{ asCallAssessment::Reject(Out, asECandidateRejection::AmbiguousConversion); return Out; }
			}
			if ((!bSame && !bUpcast && !bNull && !bObjectBinding && !bNumeric && !bUserConversion)
				|| (Actual.IsHandle() && Actual.IsConst() && !Formal.IsConst()))
			{ asCallAssessment::Reject(Out, asECandidateRejection::IncompatibleArgument); return Out; }
			Score += bSame ? 0 : bUserConversion ? 2 : 1;
			continue;
		}
		if (Function->parameterTypes[ParameterIndex].GetTokenType() == ttQuestion)
		{
			const asCQualType Actual = asCallAssessment::ActualType(Fact);
			const auto* Builtin = Actual.IsValid() ? dyn_cast<asCBuiltinType>(Actual.GetType()) : nullptr;
			if (!Function->parameterTypes[ParameterIndex].IsReference() || !Actual.IsValid()
				|| asCallAssessment::IsNull(Fact) || (Builtin && Builtin->GetPrimitive() == asEPrimitiveType::Void))
			{
				asCallAssessment::Reject(Out, asECandidateRejection::IncompatibleArgument);
				return Out;
			}
			Score += 3; // Prefer a matching concrete overload over a wildcard reference.
			continue;
		}
		if (asCallAssessment::IsNull(Fact))
		{
			const asCQualType Formal = asCallAssessment::QualTypeFromHost(Context, Function->parameterTypes[ParameterIndex]);
			if (!Formal.IsValid() || !Formal.IsHandle() || Flags == asTM_OUTREF || Flags == asTM_INOUTREF)
			{
				asCallAssessment::Reject(Out, asECandidateRejection::IncompatibleArgument);
				return Out;
			}
			++Score;
			continue;
		}

		const asCQualType NumericFormal = asCallAssessment::QualTypeFromHost(Context, Function->parameterTypes[ParameterIndex]);
		const asCQualType NumericActual = asCallAssessment::ActualType(Fact);
		if (Flags != asTM_OUTREF && Flags != asTM_INOUTREF && NumericActual.IsValid() && NumericFormal.IsValid()
			&& !NumericActual.IsHandle() && !NumericFormal.IsHandle()
			&& !asCallAssessment::SameType(NumericActual.GetType(), NumericFormal.GetType())
			&& asCallAssessment::Numeric(NumericActual.GetType()) && asCallAssessment::Numeric(NumericFormal.GetType()))
		{ ++Score; continue; }

		bool bMatches = false;
		if (Fact.Value)
		{
			const asCType* Actual = Fact.Value->GetExpressionType();
			if (asCTypeInfo* Info = Function->parameterTypes[ParameterIndex].GetTypeInfo())
			{
				if (const auto* Generic = dyn_cast<asCGenericType>(Actual)) bMatches = Generic->GetStableIdentity() == Info->GetStableKey();
				else
				{
					const auto* Nominal = dyn_cast<asCNominalType>(Actual);
					bMatches = Nominal && Nominal->GetDeclarationIdentity() == Info->GetStableKey();
				}
			}
			else
			{
				const auto* Builtin = dyn_cast<asCBuiltinType>(Actual);
				const asEPrimitiveType Primitive = asCallAssessment::PrimitiveFromToken(
					Function->parameterTypes[ParameterIndex].GetTokenType());
				bMatches = Builtin && Primitive != asEPrimitiveType::Invalid && Builtin->GetPrimitive() == Primitive;
			}
			if (!bMatches)
			{
				asCQualType Formal = asCallAssessment::QualTypeFromHost(Context, Function->parameterTypes[ParameterIndex]);
				if (Flags != asTM_OUTREF && Flags != asTM_INOUTREF && IsReferenceUpcast(asCallAssessment::ActualType(Fact), Formal))
				{ ++Score; continue; }
				bool bAmbiguousConversion = false;
				if (Request.bAllowUserConversions && Formal.IsValid()
					&& (SelectUserConversion(Fact.Value, asCallAssessment::ValueType(Formal), false, bAmbiguousConversion)
						|| (!bAmbiguousConversion && SelectNativeUserConversion(Fact.Value, asCallAssessment::ValueType(Formal), false, bAmbiguousConversion))
					|| (!bAmbiguousConversion && SelectNativeImplicitConstructor(Fact.Value, asCallAssessment::ValueType(Formal), bAmbiguousConversion))))
				{
					Score += 2;
					continue;
				}
				if (bAmbiguousConversion)
				{
					asCallAssessment::Reject(Out, asECandidateRejection::AmbiguousConversion);
					return Out;
				}
				asCallAssessment::Reject(Out, asECandidateRejection::IncompatibleArgument);
				return Out;
			}
		}
		else
		{
			asCQualType Formal = asCallAssessment::QualTypeFromHost(Context, Function->parameterTypes[ParameterIndex]);
			const asCQualType Actual = Fact.QualType;
			if (!Formal.IsValid() || !Actual.IsValid()
				|| !asCallAssessment::SameType(Actual.GetType(), Formal.GetType()))
			{
				asCallAssessment::Reject(Out, asECandidateRejection::IncompatibleArgument);
				return Out;
			}
		}
	}

	for (int32 Index = 0; Index < ParameterCount; ++Index)
	{
		if (Out.FormalSlots[Index] != asEArgumentSlotKind::Unbound)
		{
			continue;
		}
		if (!Function && Candidate.ParameterHasDefault.IsValidIndex(Index) && Candidate.ParameterHasDefault[Index])
		{
			const auto Mode = Candidate.Signature->GetParameterPassingModes()[Index];
			if (Mode == asEParameterPassingMode::Out || Mode == asEParameterPassingMode::InOut)
			{
				asCallAssessment::Reject(Out, asECandidateRejection::UnsupportedDefault);
				return Out;
			}
			Out.FormalSlots[Index] = asEArgumentSlotKind::Defaulted;
			continue;
		}
		if (Function && Index < static_cast<int32>(Function->defaultArgs.GetLength())
			&& Function->defaultArgs[Index]
			&& Function->defaultArgs[Index]->GetLength() > 0)
		{
			asSNativeDefaultArgument Default;
			if (!asResolveNativeDefaultArgument(*Function, Index, Default))
			{
				asCallAssessment::Reject(Out, asECandidateRejection::UnsupportedDefault);
				return Out;
			}
			Out.FormalSlots[Index] = asEArgumentSlotKind::Defaulted;
			continue;
		}
		if (Request.Mode == asECallAssessmentMode::Incomplete)
		{
			Out.FormalSlots[Index] = asEArgumentSlotKind::UnknownFuture;
			continue;
		}
		asCallAssessment::Reject(Out, asECandidateRejection::MissingRequiredArgument);
		return Out;
	}

	Out.bViable = true;
	Out.Score = Score;
	return Out;
}

asSCandidateAssessment asCSema::AssessIndirectCandidate(
	asCFunctionType* Signature,
	const asSCallAssessmentRequest& Request) const
{
	asSCandidateAssessment Out;
	Out.IndirectSignature = Signature;
	if (!Signature)
	{
		asCallAssessment::Reject(Out, asECandidateRejection::InvalidCandidate);
		return Out;
	}
	const int32 ParameterCount = Signature->GetParameterTypes().Num();
	Out.FormalToSource.Init(INDEX_NONE, ParameterCount);
	Out.FormalSlots.Init(asEArgumentSlotKind::Unbound, ParameterCount);
	Out.AuthoredToFormal.Init(INDEX_NONE, Request.Arguments.Num());
	int32 NextPositional = 0;
	for (int32 SourceIndex = 0; SourceIndex < Request.Arguments.Num(); ++SourceIndex)
	{
		const asSCallArgumentFact& Fact = Request.Arguments[SourceIndex];
		if (!Fact.Name.IsEmpty())
		{
			asCallAssessment::Reject(Out, asECandidateRejection::UnknownNamedArgument);
			return Out;
		}
		if (Fact.bUnknownFuture)
		{
			if (NextPositional < ParameterCount
				&& Out.FormalSlots[NextPositional] == asEArgumentSlotKind::Unbound)
			{
				Out.FormalSlots[NextPositional] = asEArgumentSlotKind::UnknownFuture;
				Out.AuthoredToFormal[SourceIndex] = NextPositional;
				++NextPositional;
			}
			continue;
		}
		const int32 ParameterIndex = NextPositional++;
		if (!Out.FormalToSource.IsValidIndex(ParameterIndex))
		{
			asCallAssessment::Reject(Out, asECandidateRejection::TooManyArguments);
			return Out;
		}
		Out.FormalToSource[ParameterIndex] = SourceIndex;
		Out.FormalSlots[ParameterIndex] = asEArgumentSlotKind::Supplied;
		Out.AuthoredToFormal[SourceIndex] = ParameterIndex;
		const asCQualType Formal = Signature->GetParameterTypes()[ParameterIndex];
		const asCQualType Actual = asCallAssessment::ActualType(Fact);
		asCQualType Target = Formal;
		if (Signature->GetParameterPassingModes().IsValidIndex(ParameterIndex)
			&& Signature->GetParameterPassingModes()[ParameterIndex] == asEParameterPassingMode::In)
		{
			Target = asCallAssessment::ValueType(Formal);
		}
		if (!Actual.IsValid() || !asCallAssessment::SameType(Actual.GetType(), Target.GetType()))
		{
			asCallAssessment::Reject(Out, asECandidateRejection::IncompatibleArgument);
			return Out;
		}
	}
	for (int32 Index = 0; Index < ParameterCount; ++Index)
	{
		if (Out.FormalSlots[Index] != asEArgumentSlotKind::Unbound)
		{
			continue;
		}
		if (Request.Mode == asECallAssessmentMode::Incomplete)
		{
			Out.FormalSlots[Index] = asEArgumentSlotKind::UnknownFuture;
			continue;
		}
		asCallAssessment::Reject(Out, asECandidateRejection::MissingRequiredArgument);
		return Out;
	}
	Out.bViable = true;
	return Out;
}

asSCallAssessment asCSema::AssessCall(const asSCallAssessmentRequest& Request) const
{
	asSCallAssessment Result;
	for (asCDecl* Candidate : Request.ScriptCandidates)
	{
		Result.Candidates.Add(AssessScriptCandidate(dyn_cast<asCFunctionDecl>(Candidate), Request));
	}
	for (const asSExternalCallable& Candidate : Request.HostCandidates)
	{
		Result.Candidates.Add(AssessHostCandidate(Candidate, Request));
	}
	if (Request.IndirectSignature)
	{
		Result.Candidates.Add(AssessIndirectCandidate(Request.IndirectSignature, Request));
	}

	int32 BestScore = MAX_int32;
	bool bAmbiguous = false;
	for (int32 Index = 0; Index < Result.Candidates.Num(); ++Index)
	{
		const asSCandidateAssessment& Candidate = Result.Candidates[Index];
		if (!Candidate.bViable)
		{
			continue;
		}
		if (Candidate.Score < BestScore)
		{
			BestScore = Candidate.Score;
			Result.SelectedIndex = Index;
			bAmbiguous = false;
		}
		else if (Candidate.Score == BestScore && Result.SelectedIndex != INDEX_NONE)
		{
			const auto& Current = Result.Candidates[Result.SelectedIndex];
			const bool bCurrentConst = Current.ScriptFunction ? Current.ScriptFunction->IsConstMethod() : Current.HostCallable.bConstMethod;
			const bool bOtherConst = Candidate.ScriptFunction ? Candidate.ScriptFunction->IsConstMethod() : Candidate.HostCallable.bConstMethod;
			if (Request.bPreferNonConstOnTie && bCurrentConst != bOtherConst)
			{
				if (!bOtherConst)
				{
					Result.SelectedIndex = Index;
				}
			}
			else
			{
				bAmbiguous = true;
			}
		}
	}
	if (bAmbiguous)
	{
		Result.SelectedIndex = INDEX_NONE;
		Result.bAmbiguous = true;
	}
	return Result;
}

END_AS_NAMESPACE
