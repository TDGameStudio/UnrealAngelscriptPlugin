#include "frontend/Sema/as_sema.h"
#include "frontend/AST/as_ast_cast.h"
#include "Containers/Set.h"
#include "as_scriptfunction.h"
#include "as_objecttype.h"

BEGIN_AS_NAMESPACE
namespace asConversionSema
	{
		bool SameType(const asCType* Left, const asCType* Right)
		{
			return Left && Right && (Left == Right || Left->GetStableIdentity() == Right->GetStableIdentity());
		}
		int32 DestinationRank(asCQualType Actual, asCQualType Target)
		{
			if (!Actual.IsValid() || Actual.IsHandle() != Target.IsHandle()) return INDEX_NONE;
			if (Actual.IsHandle() && Actual.IsConst() && !Target.IsConst()) return INDEX_NONE;
			if (Target.IsReference() && !Target.IsConst() && (!Actual.IsReference() || Actual.IsConst())) return INDEX_NONE;
			if (SameType(Actual.GetType(), Target.GetType())) return 0;
			if (Target.IsHandle() || Target.IsReference()) return INDEX_NONE;
			const auto* From = dyn_cast<asCBuiltinType>(Actual.GetType());
			const auto* To = dyn_cast<asCBuiltinType>(Target.GetType());
			if (!From || !To) return INDEX_NONE;
			using P = asEPrimitiveType;
			// Maintained AS object-to-primitive preference. Bool is not a numeric fallback.
			static constexpr P Rows[10][10] = {
				{P::Float64,P::Float32,P::Int64,P::UInt64,P::Int32,P::UInt32,P::Int16,P::UInt16,P::Int8,P::UInt8},
				{P::Float32,P::Float64,P::Int64,P::UInt64,P::Int32,P::UInt32,P::Int16,P::UInt16,P::Int8,P::UInt8},
				{P::Int64,P::UInt64,P::Int32,P::UInt32,P::Int16,P::UInt16,P::Int8,P::UInt8,P::Float64,P::Float32},
				{P::UInt64,P::Int64,P::UInt32,P::Int32,P::UInt16,P::Int16,P::UInt8,P::Int8,P::Float64,P::Float32},
				{P::Int32,P::UInt32,P::Int64,P::UInt64,P::Int16,P::UInt16,P::Int8,P::UInt8,P::Float64,P::Float32},
				{P::UInt32,P::Int32,P::UInt64,P::Int64,P::UInt16,P::Int16,P::UInt8,P::Int8,P::Float64,P::Float32},
				{P::Int16,P::UInt16,P::Int32,P::UInt32,P::Int64,P::UInt64,P::Int8,P::UInt8,P::Float64,P::Float32},
				{P::UInt16,P::Int16,P::UInt32,P::Int32,P::UInt64,P::Int64,P::UInt8,P::Int8,P::Float64,P::Float32},
				{P::Int8,P::UInt8,P::Int16,P::UInt16,P::Int32,P::UInt32,P::Int64,P::UInt64,P::Float64,P::Float32},
				{P::UInt8,P::Int8,P::UInt16,P::Int16,P::UInt32,P::Int32,P::UInt64,P::Int64,P::Float64,P::Float32}};
			for (const auto& Row : Rows)
				if (Row[0] == To->GetPrimitive())
					for (int32 Rank = 1; Rank < 10; ++Rank)
						if (Row[Rank] == From->GetPrimitive()) return Rank;
			return INDEX_NONE;
		}
	}

	asCFunctionDecl* asCSema::SelectUserConversion(asCExpr* Value, asCQualType Target, bool bExplicit, bool& bAmbiguous) const
	{
		bAmbiguous = false;
		if (!Value || Value->IsInvalid() || !Target.IsValid()) return nullptr;
		const asCQualType Source = Value->GetExpressionQualType();
		if (!Source.IsValid() || (Target.IsHandle() && Source.IsConst() && !Target.IsConst())) return nullptr;
		asCRecordDecl* Record = ResolveRecord(Source.GetType());
		if (!Record) return nullptr;
		const FString ExplicitName = Target.IsHandle() ? TEXT("opCast") : TEXT("opConv");
		const FString ImplicitName = Target.IsHandle() ? TEXT("opImplCast") : TEXT("opImplConv");
		struct FSearch { asCRecordDecl* Record; int32 Depth; };
		struct FCandidate { asCFunctionDecl* Function; int32 Depth; };
		TArray<FSearch> Pending{{Record, 0}};
		TSet<asCRecordDecl*> Visited;
		TArray<FCandidate> Candidates;
		for (int32 Index = 0; Index < Pending.Num(); ++Index)
		{
			const FSearch Current = Pending[Index];
			if (!Current.Record || Visited.Contains(Current.Record)) continue;
			Visited.Add(Current.Record);
			for (asCDecl* Member : Current.Record->GetDecls())
			{
				auto* Function = dyn_cast<asCFunctionDecl>(Member);
				if (!Function || Function->IsInvalid() || Function->GetFunctionKind() != asEFunctionKind::Conversion
					|| !Function->GetResolvedSignature() || !Function->GetParameters().IsEmpty()
					|| (Function->GetName() != ImplicitName && (!bExplicit || Function->GetName() != ExplicitName))) continue;
				bool Hidden = false;
				for (const FCandidate& Earlier : Candidates)
					if (Earlier.Depth < Current.Depth && Earlier.Function->GetName() == Function->GetName()
						&& Earlier.Function->IsConstMethod() == Function->IsConstMethod()
						&& Earlier.Function->GetResolvedSignature()->GetReturnType() == Function->GetResolvedSignature()->GetReturnType()) { Hidden = true; break; }
				if (!Hidden) Candidates.Add({Function, Current.Depth});
			}
			for (asCType* Base : Current.Record->GetResolvedBases()) Pending.Add({ResolveRecord(Base), Current.Depth + 1});
		}
		asCFunctionDecl* Best = nullptr;
		int32 BestScore = MAX_int32;
		for (const FCandidate& Candidate : Candidates)
		{
			asCFunctionDecl* Function = Candidate.Function;
			if ((Value->IsReadOnly() && !Function->IsConstMethod()) || !CanAccessMember(Function)) continue;
			const int32 Rank = asConversionSema::DestinationRank(Function->GetResolvedSignature()->GetReturnType(), Target);
			if (Rank == INDEX_NONE) continue;
			const int32 Score = Rank * 4 + (!Value->IsReadOnly() && Function->IsConstMethod() ? 2 : 0)
				+ (bExplicit && Function->GetName() == ImplicitName ? 1 : 0);
			if (Score < BestScore) { Best = Function; BestScore = Score; bAmbiguous = false; }
			else if (Score == BestScore && Best != Function) bAmbiguous = true;
		}
		return bAmbiguous ? nullptr : Best;
	}

	bool asCSema::SelectNativeImplicitConstructor(asCExpr* Value, asCQualType Target, bool& bAmbiguous,
		asSExternalCallable* Out) const
	{
		bAmbiguous = false;
		if (!Value || Value->IsInvalid() || !Target.IsValid() || Target.IsHandle() || !ExternalCallableLookup) return false;
		const asCType* Type = Target.GetType(); asSStableKey Owner;
		if (const auto* Generic = dyn_cast<asCGenericType>(Type)) { Owner = Generic->GetStableIdentity(); Type = Generic->GetTemplateType(); }
		const auto* Nominal = dyn_cast<asCNominalType>(Type); if (!Nominal) return false;
		if (Owner.IsZero()) Owner = Nominal->GetDeclarationIdentity();
		asSNominalTypeDescriptor Descriptor;
		auto& Registry = Context.GetTypeContext()->GetIdentityRegistry();
		if (Registry.ResolveNominalType(Nominal->GetDeclarationIdentity(), Descriptor) != asETypeIdentityStatus::Succeeded) return false;
		asSCallAssessmentRequest Request; Request.bAllowUserConversions = false; Request.Range = Value->GetSourceRange();
		// Native TSubclassOf has a covariant converting constructor. Its existing
		// UClass constructor validates the destination constraint; accept the
		// declared class conversion only for a statically proven subtype upcast.
		const auto* TargetGeneric = dyn_cast<asCGenericType>(Target.GetType());
		const auto* SourceGeneric = dyn_cast<asCGenericType>(Value->GetExpressionType());
		if (Descriptor.Name == TEXT("TSubclassOf") && TargetGeneric && SourceGeneric
			&& TargetGeneric->GetArguments().Num() == 1 && SourceGeneric->GetArguments().Num() == 1)
		{
			const auto* SourceTemplate = dyn_cast<asCNominalType>(SourceGeneric->GetTemplateType());
			if (SourceTemplate && SourceTemplate->GetDeclarationIdentity() == Nominal->GetDeclarationIdentity())
			{
				asCQualType Constraint = SourceGeneric->GetArguments()[0];
				if (asCType* Known = ResolveClassValueType(Value))
					asCQualType::TryCreateRaw(Known, static_cast<uint8>(Constraint.GetQualifiers()), Constraint);
				if (IsReferenceUpcast(Constraint, TargetGeneric->GetArguments()[0])) Request.bAllowUserConversions = true;
			}
		}
		for (const auto& Candidate : ExternalCallableLookup(Descriptor.Name + TEXT("::") + Descriptor.Name))
		{
			if (Candidate.OwnerKey != Owner || !Candidate.Signature || Candidate.Signature->GetParameterTypes().Num() != 1) continue;
			asSFunctionIdentityDescriptor Declaration;
			const bool bImplicit = Candidate.Function
				? Candidate.Function->GetDeclarationKind() == asEFunctionIdentityKind::Constructor
					&& Candidate.Function->traits.GetTrait(asTRAIT_IMPLICITCONSTRUCTOR)
				: Candidate.DeclarationKind == asEFunctionIdentityKind::Constructor
					&& Registry.ResolveFunction(Candidate.Key, Declaration) == asETypeIdentityStatus::Succeeded
					&& (static_cast<uint16>(Declaration.DefinitionModifiers)
						& static_cast<uint16>(asEFunctionDefinitionModifiers::ImplicitConstructor)) != 0;
			if (bImplicit) Request.HostCandidates.Add(Candidate);
		}
		if (Request.HostCandidates.IsEmpty()) return false;
		asSCallArgumentFact Argument; Argument.Value = Value; Request.Arguments.Add(Argument);
		const auto Assessment = AssessCall(Request); bAmbiguous = Assessment.bAmbiguous;
		// SelectedHost deliberately requires materialized metadata. A deferred
		// constructor is already selected by its authenticated signature/key.
		const auto* Selected = Assessment.Selected();
		if (!Selected || !Selected->HostCallable.Signature || bAmbiguous) return false;
		if (Out) *Out = Selected->HostCallable;
		return true;
	}

	bool asCSema::SelectNativeUserConversion(asCExpr* Value, asCQualType Target, bool bExplicit, bool& bAmbiguous,
		asSExternalCallable* Out) const
	{
		bAmbiguous = false;
		if (!Value || Value->IsInvalid() || !Target.IsValid() || !ExternalCallableLookup) return false;
		const auto Source = Value->GetExpressionQualType();
		if (!Source.IsValid() || Source.IsHandle()) return false;
		const asCType* SourceType = Source.GetType(); asSStableKey Owner;
		if (const auto* Generic = dyn_cast<asCGenericType>(SourceType))
		{ Owner = Generic->GetStableIdentity(); SourceType = Generic->GetTemplateType(); }
		const auto* Nominal = dyn_cast<asCNominalType>(SourceType); asSNominalTypeDescriptor Descriptor;
		if (!Nominal || Context.GetTypeContext()->GetIdentityRegistry().ResolveNominalType(
			Nominal->GetDeclarationIdentity(), Descriptor) != asETypeIdentityStatus::Succeeded) return false;
		if (Owner.IsZero()) Owner = Nominal->GetDeclarationIdentity();
		const FString Implicit = Target.IsHandle() ? TEXT("opImplCast") : TEXT("opImplConv");
		const FString Explicit = Target.IsHandle() ? TEXT("opCast") : TEXT("opConv");
		const asSExternalCallable* Best = nullptr; int32 BestScore = MAX_int32;
		for (const FString& Name : {Implicit, Explicit})
		{
			if (Name == Explicit && !bExplicit) continue;
			for (const auto& Candidate : ExternalCallableLookup(Descriptor.Name + TEXT("::") + Name))
			{
				if (Candidate.OwnerKey != Owner || !Candidate.Signature || Candidate.Signature->GetParameterTypes().Num() != 0
					|| (Value->IsReadOnly() && !Candidate.bConstMethod)) continue;
				const auto Return = Candidate.Signature->GetReturnType();
				int32 Rank = asConversionSema::DestinationRank(Return, Target);
				if (Rank == INDEX_NONE && IsReferenceUpcast(Return, Target)) Rank = 1;
				if (Rank == INDEX_NONE) continue;
				const int32 Score = Rank * 4 + (!Value->IsReadOnly() && Candidate.bConstMethod ? 2 : 0)
					+ (bExplicit && Name == Implicit ? 1 : 0);
				if (Score < BestScore) { Best = &Candidate; BestScore = Score; bAmbiguous = false; }
				else if (Score == BestScore && Best && Best->Key != Candidate.Key) bAmbiguous = true;
			}
		}
		if (!Best || bAmbiguous) return false;
		if (Out) *Out = *Best;
		return true;
	}

	asCExpr* asCSema::ConvertUserDefined(asCExpr* Value, asCQualType Target, bool bExplicit)
	{
		bool Ambiguous = false;
		asCFunctionDecl* Function = SelectUserConversion(Value, Target, bExplicit, Ambiguous);
		if (Ambiguous) ReportBodyError(Value->GetSourceRange(), TEXT("ambiguous-user-conversion"));
		if (!Function && !Ambiguous)
		{
			asSExternalCallable Conversion;
			if (SelectNativeUserConversion(Value, Target, bExplicit, Ambiguous, &Conversion))
			{
				asCExpr* Call = ActOnExternalCall(Conversion, {}, {}, Value->GetSourceRange(), Value, Value->GetSourceRange());
				if (!Call) return nullptr;
				return asConversionSema::SameType(Call->GetExpressionType(), Target.GetType()) ? Call : ConvertTo(Call, Target);
			}
			if (Ambiguous) { ReportBodyError(Value->GetSourceRange(), TEXT("ambiguous-user-conversion")); return nullptr; }
			asSExternalCallable Native;
			if (SelectNativeImplicitConstructor(Value, Target, Ambiguous, &Native))
			{
				asCQualType Formal = Native.Signature->GetParameterTypes()[0];
				if (Native.Signature->GetParameterPassingModes()[0] == asEParameterPassingMode::In)
					asCQualType::TryCreateRaw(Formal.GetType(), static_cast<uint8>(Formal.GetQualifiers()) & ~static_cast<uint8>(asETypeQualifiers::Reference), Formal);
				asCExpr* Argument = ConvertTo(Value, Formal); if (!Argument) return nullptr;
				TArray<asCExpr*> Arguments; Arguments.Add(Argument);
				// No authored type syntax exists for an implicit constructor conversion.
				auto* Construct = Context.Create<asCConstructExpr>(asSTypeSyntax{}, MoveTemp(Arguments), nullptr, Value->GetSourceRange());
				if (Native.Function ? !Construct->SetExternalConstructor(Native.Function, Native.Key)
					: !Construct->SetExternalConstructorIdentity(Native.Key)) return nullptr;
				if (!Construct->SetArgumentSourceOrdinals({0})) return nullptr;
				asCQualType Produced;
				asCQualType::TryCreateRaw(Target.GetType(), static_cast<uint8>(Target.GetQualifiers()) & ~static_cast<uint8>(asETypeQualifiers::Reference), Produced);
				Construct->SetExpressionQualType(Produced, asEValueCategory::PRValue); return Construct;
			}
			if (Ambiguous) ReportBodyError(Value->GetSourceRange(), TEXT("ambiguous-user-conversion"));
		}
		if (!Function || !CheckCallContext(*Function, Value->GetSourceRange())) return nullptr;
		const asCQualType Return = Function->GetResolvedSignature()->GetReturnType();
		auto* Conversion = Context.Create<asCUserConversionExpr>(Value, Function,
			bExplicit ? asEUserConversionMode::Explicit : asEUserConversionMode::Implicit, Value->GetSourceRange());
		Conversion->SetExpressionQualType(Return, Return.IsReference() ? asEValueCategory::LValue : asEValueCategory::PRValue);
		if (asConversionSema::SameType(Return.GetType(), Target.GetType())) return Conversion;
		// A builtin numeric step is a separate typed node, never a fabricated return.
		auto* Numeric = Context.Create<asCImplicitCastExpr>(Conversion, asEImplicitConversionKind::Numeric, Value->GetSourceRange());
		Numeric->SetExpressionSemantics(Target.GetType(), asEValueCategory::PRValue);
		return Numeric;
	}
END_AS_NAMESPACE
