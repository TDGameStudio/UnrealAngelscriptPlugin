#include "as_bytecode_emitter_internal.h"
#include "as_native_default_argument.h"
#include "as_bytecode_opcode.h"
#include "as_objecttype.h"
#include "as_typeinfo.h"
#include "as_property.h"
#include "frontend/AST/as_type.h"
#include "HAL/UnrealMemory.h"

BEGIN_AS_NAMESPACE

namespace
{
	bool EmitThreeLocal(asSByteCodeEmitFrame& Frame, asEBCInstr Opcode, int32 Dest, int32 Left, int32 Right)
	{
		asSByteCodeOperand Ops[3];
		Ops[0].Kind = asEByteCodeOperandKind::Local;
		Ops[0].Immediate = Dest;
		Ops[1].Kind = asEByteCodeOperandKind::Local;
		Ops[1].Immediate = Left;
		Ops[2].Kind = asEByteCodeOperandKind::Local;
		Ops[2].Immediate = Right;
		return Frame.Builder->Emit(Opcode, MakeArrayView(Ops, 3)) == asEByteCodeImageStatus::Succeeded;
	}

	bool EmitTwoLocal(asSByteCodeEmitFrame& Frame, asEBCInstr Opcode, int32 Dest, int32 Src)
	{
		asSByteCodeOperand Ops[2];
		Ops[0].Kind = asEByteCodeOperandKind::Local;
		Ops[0].Immediate = Dest;
		Ops[1].Kind = asEByteCodeOperandKind::Local;
		Ops[1].Immediate = Src;
		return Frame.Builder->Emit(Opcode, MakeArrayView(Ops, 2)) == asEByteCodeImageStatus::Succeeded;
	}

	asEPrimitiveType PrimitiveOf(asCType* Type)
	{
		if (const asCBuiltinType* Builtin = dyn_cast<asCBuiltinType>(Type))
		{
			return Builtin->GetPrimitive();
		}
		return asEPrimitiveType::Invalid;
	}

    asEPrimitiveType ReferenceScalarPrimitive(asSByteCodeEmitFrame& Frame,asCType* Type)
    {
        if(const auto* Builtin=dyn_cast<asCBuiltinType>(Type)) return Builtin->GetPrimitive();
        const auto* Nominal=dyn_cast<asCNominalType>(Type); if(!Nominal) return asEPrimitiveType::Invalid;
        asCTypeInfo* Info=Frame.TypeInfos.FindRef(Nominal->GetDeclarationIdentity());
        if(!Info&&Frame.Session&&Frame.Session->GetFrozenDefinitions())
            Info=Frame.Session->GetFrozenDefinitions()->FindType(Nominal->GetDeclarationIdentity());
        return CastToEnumType(Info)?asEPrimitiveType::Int32:asEPrimitiveType::Invalid;
    }

	asEPrimitiveType PrimitiveOf(asCExpr* Expr)
	{
		const asEPrimitiveType Primitive = Expr ? PrimitiveOf(Expr->GetExpressionType()) : asEPrimitiveType::Invalid;
		return Primitive == asEPrimitiveType::Invalid ? asEPrimitiveType::Int32 : Primitive;
	}

	asUINT DwordWidth(asEPrimitiveType Primitive)
	{
		switch (Primitive)
		{
		case asEPrimitiveType::Int64:
		case asEPrimitiveType::UInt64:
		case asEPrimitiveType::Float64:
			return 2;
		case asEPrimitiveType::Void:
			return 0;
		default:
			return 1;
		}
	}

	asEBCInstr CopyVtoV(asEPrimitiveType Primitive)
	{
		return DwordWidth(Primitive) == 2 ? asBC_CpyVtoV8 : asBC_CpyVtoV4;
	}

	asEBCInstr CopyVtoR(asEPrimitiveType Primitive)
	{
		return DwordWidth(Primitive) == 2 ? asBC_CpyVtoR8 : asBC_CpyVtoR4;
	}

	asEBCInstr ConversionOpcode(asEPrimitiveType From, asEPrimitiveType To)
	{
		if (From == To)
		{
			return asBC_MAXBYTECODE;
		}
		if (To == asEPrimitiveType::Int32 || To == asEPrimitiveType::UInt32)
		{
			// Extension follows the source signedness. The destination interprets
			// the same widened bit pattern as either int or uint.
			if (From == asEPrimitiveType::Int8) return asBC_sbTOi;
			if (From == asEPrimitiveType::Int16) return asBC_swTOi;
			if (From == asEPrimitiveType::UInt8) return asBC_ubTOi;
			if (From == asEPrimitiveType::UInt16) return asBC_uwTOi;
		}
		if (From == asEPrimitiveType::Int32 || From == asEPrimitiveType::UInt32)
		{
			if (To == asEPrimitiveType::Int8 || To == asEPrimitiveType::UInt8) return asBC_iTOb;
			if (To == asEPrimitiveType::Int16 || To == asEPrimitiveType::UInt16) return asBC_iTOw;
		}
		if (From == asEPrimitiveType::Int32 && To == asEPrimitiveType::Int64) return asBC_iTOi64;
		if (From == asEPrimitiveType::UInt32 && To == asEPrimitiveType::Int64) return asBC_uTOi64;
		if (From == asEPrimitiveType::UInt32 && To == asEPrimitiveType::UInt64) return asBC_uTOi64;
		if (From == asEPrimitiveType::Int32 && To == asEPrimitiveType::UInt64) return asBC_uTOi64;
		if ((From == asEPrimitiveType::Int64 || From == asEPrimitiveType::UInt64)
			&& (To == asEPrimitiveType::Int32 || To == asEPrimitiveType::UInt32))
			return asBC_i64TOi;
		if (From == asEPrimitiveType::Int32 && To == asEPrimitiveType::Float64) return asBC_iTOd;
		if (From == asEPrimitiveType::Int32 && To == asEPrimitiveType::Float32) return asBC_iTOf;
		if (From == asEPrimitiveType::Int64 && To == asEPrimitiveType::Float64) return asBC_i64TOd;
		if (From == asEPrimitiveType::UInt64 && To == asEPrimitiveType::Float64) return asBC_u64TOd;
		if (From == asEPrimitiveType::Float64 && To == asEPrimitiveType::Int32) return asBC_dTOi;
		if (From == asEPrimitiveType::Float64 && To == asEPrimitiveType::Int64) return asBC_dTOi64;
		if (From == asEPrimitiveType::Float64 && To == asEPrimitiveType::Float32) return asBC_dTOf;
		if (From == asEPrimitiveType::Float32 && To == asEPrimitiveType::Float64) return asBC_fTOd;
		if (From == asEPrimitiveType::Float32 && To == asEPrimitiveType::Int32) return asBC_fTOi;
		if (From == asEPrimitiveType::UInt32 && To == asEPrimitiveType::Float64) return asBC_uTOd;
		if ((From == asEPrimitiveType::Int8 || From == asEPrimitiveType::Int16) && To == asEPrimitiveType::Float64)
		{
			return asBC_iTOd;
		}
		if ((From == asEPrimitiveType::Int8 || From == asEPrimitiveType::Int16) && To == asEPrimitiveType::Int64)
		{
			return asBC_iTOi64;
		}
		if (From == asEPrimitiveType::Bool && To == asEPrimitiveType::Int32)
		{
			return asBC_MAXBYTECODE;
		}
		return asBC_MAXBYTECODE;
	}

	bool EmitNumericConversion(asSByteCodeEmitFrame& Frame, int32 Source, asEPrimitiveType From, asEPrimitiveType To, int32& OutLocal)
	{
		if (From == asEPrimitiveType::Invalid) From = asEPrimitiveType::Int32;
		if (To == asEPrimitiveType::Invalid) To = asEPrimitiveType::Int32;
		// Same-width signedness changes preserve the integer bit pattern.
		const bool bSameWidthInteger = ((From == asEPrimitiveType::Int32 || From == asEPrimitiveType::UInt32)
			&& (To == asEPrimitiveType::Int32 || To == asEPrimitiveType::UInt32))
			|| ((From == asEPrimitiveType::Int64 || From == asEPrimitiveType::UInt64)
				&& (To == asEPrimitiveType::Int64 || To == asEPrimitiveType::UInt64));
		if (From == To || bSameWidthInteger || (From == asEPrimitiveType::Bool && To == asEPrimitiveType::Int32))
		{
			OutLocal = Source;
			return true;
		}
		asEPrimitiveType StepFrom = From;
		if ((From == asEPrimitiveType::Int8 || From == asEPrimitiveType::Int16)
			&& (To == asEPrimitiveType::Float64 || To == asEPrimitiveType::Int64))
		{
			int32 Widened = 0;
			if (!EmitNumericConversion(Frame, Source, From, asEPrimitiveType::Int32, Widened)) return false;
			Source = Widened;
			StepFrom = asEPrimitiveType::Int32;
		}
		if ((From == asEPrimitiveType::UInt8 || From == asEPrimitiveType::UInt16)
			&& (To == asEPrimitiveType::Float64 || To == asEPrimitiveType::Int64 || To == asEPrimitiveType::UInt64))
		{
			int32 Widened = 0;
			if (!EmitNumericConversion(Frame, Source, From, asEPrimitiveType::UInt32, Widened)) return false;
			Source = Widened;
			StepFrom = asEPrimitiveType::UInt32;
		}
		const asEBCInstr Opcode = ConversionOpcode(StepFrom, To);
		if (Opcode == asBC_MAXBYTECODE)
		{
			OutLocal = Source;
			return StepFrom == To;
		}
		OutLocal = static_cast<int32>(Frame.AllocLocal(FMath::Max(DwordWidth(To), DwordWidth(StepFrom))));
		return EmitTwoLocal(Frame, Opcode, OutLocal, Source);
	}

	asEBCInstr ArithOpcode(asEBinaryOperator Operator, asEPrimitiveType Primitive)
	{
		const bool bDouble = Primitive == asEPrimitiveType::Float64;
		const bool bFloat = Primitive == asEPrimitiveType::Float32;
		const bool b64 = Primitive == asEPrimitiveType::Int64 || Primitive == asEPrimitiveType::UInt64;
		const bool bUnsigned64 = Primitive == asEPrimitiveType::UInt64;
		const bool bUnsigned32 = Primitive == asEPrimitiveType::UInt32 || Primitive == asEPrimitiveType::UInt8
			|| Primitive == asEPrimitiveType::UInt16;
		switch (Operator)
		{
		case asEBinaryOperator::Add:
			return bDouble ? asBC_ADDd : (bFloat ? asBC_ADDf : (b64 ? asBC_ADDi64 : asBC_ADDi));
		case asEBinaryOperator::Subtract:
			return bDouble ? asBC_SUBd : (bFloat ? asBC_SUBf : (b64 ? asBC_SUBi64 : asBC_SUBi));
		case asEBinaryOperator::Multiply:
			return bDouble ? asBC_MULd : (bFloat ? asBC_MULf : (b64 ? asBC_MULi64 : asBC_MULi));
		case asEBinaryOperator::Divide:
			if (bDouble) return asBC_DIVd;
			if (bFloat) return asBC_DIVf;
			if (bUnsigned64) return asBC_DIVu64;
			if (bUnsigned32) return asBC_DIVu;
			return b64 ? asBC_DIVi64 : asBC_DIVi;
		case asEBinaryOperator::Modulo:
			if (bDouble) return asBC_MODd;
			if (bFloat) return asBC_MODf;
			if (bUnsigned64) return asBC_MODu64;
			if (bUnsigned32) return asBC_MODu;
			return b64 ? asBC_MODi64 : asBC_MODi;
		case asEBinaryOperator::Power:
			return bDouble ? asBC_POWd : (bFloat ? asBC_POWf : (b64 ? asBC_POWi64 : asBC_POWi));
		case asEBinaryOperator::BitwiseOr:
			return b64 ? asBC_BOR64 : asBC_BOR;
		case asEBinaryOperator::BitwiseAnd:
			return b64 ? asBC_BAND64 : asBC_BAND;
		case asEBinaryOperator::BitwiseXor:
			return b64 ? asBC_BXOR64 : asBC_BXOR;
		case asEBinaryOperator::ShiftLeft:
			return b64 ? asBC_BSLL64 : asBC_BSLL;
		case asEBinaryOperator::ShiftRight:
			return b64 ? asBC_BSRL64 : asBC_BSRL;
		case asEBinaryOperator::ShiftRightArithmetic:
			return b64 ? asBC_BSRA64 : asBC_BSRA;
		default:
			return asBC_ADDi;
		}
	}

	asEBCInstr CompareOpcode(asEPrimitiveType Primitive)
	{
		if (Primitive == asEPrimitiveType::Float64) return asBC_CMPd;
		if (Primitive == asEPrimitiveType::Float32) return asBC_CMPf;
		if (Primitive == asEPrimitiveType::UInt64) return asBC_CMPu64;
		if (Primitive == asEPrimitiveType::Int64) return asBC_CMPi64;
		if (Primitive == asEPrimitiveType::UInt32 || Primitive == asEPrimitiveType::UInt8
			|| Primitive == asEPrimitiveType::UInt16)
		{
			return asBC_CMPu;
		}
		return asBC_CMPi;
	}

	asEBCInstr NegOpcode(asEPrimitiveType Primitive)
	{
		if (Primitive == asEPrimitiveType::Float64) return asBC_NEGd;
		if (Primitive == asEPrimitiveType::Float32) return asBC_NEGf;
		if (Primitive == asEPrimitiveType::Int64) return asBC_NEGi64;
		return asBC_NEGi;
	}

	int32 ParameterLocal(asCScriptFunction& Function, const FString& Name)
	{
		for (asUINT Index = 0; Index < Function.parameterNames.GetLength(); ++Index)
		{
			if (FString(UTF8_TO_TCHAR(Function.parameterNames[Index].AddressOf())) == Name)
			{
				int32 Offset = 0;
				if (Function.parameterOffsets.GetLength() > Index)
				{
					Offset = Function.parameterOffsets[Index];
				}
				else
				{
					if (Function.objectType)
					{
						Offset += AS_PTR_SIZE;
					}
					if (Function.DoesReturnOnStack())
					{
						Offset += AS_PTR_SIZE;
					}
					for (asUINT Prior = 0; Prior < Index; ++Prior)
					{
						Offset += Function.parameterTypes[Prior].GetSizeOnStackDWords();
					}
				}
				return -Offset;
			}
		}
		return MAX_int32;
	}

	int16 PropertyOffset(asCObjectType* Type, const FString& Name)
	{
		if (!Type) return -1;
		auto FindNamed = [&Name](asCObjectProperty* Property) -> bool
		{
			return Property && FString(UTF8_TO_TCHAR(Property->name.AddressOf())) == Name;
		};
		for (asUINT Index = 0; Index < Type->localProperties.GetLength(); ++Index)
		{
			if (FindNamed(Type->localProperties[Index]))
			{
				return static_cast<int16>(Type->localProperties[Index]->byteOffset);
			}
		}
		for (asUINT Index = 0; Index < Type->properties.GetLength(); ++Index)
		{
			if (FindNamed(Type->properties[Index]))
			{
				return static_cast<int16>(Type->properties[Index]->byteOffset);
			}
		}
		return -1;
	}

	asUINT MemberLoadDwords(asSByteCodeEmitFrame& Frame, asCExpr* Expr)
	{
		if (!Expr) return 1;
		const asCQualType Qual = Expr->GetExpressionQualType();
		asCType* Type = Qual.IsValid() ? Qual.GetType() : Expr->GetExpressionType();
		if (Qual.IsHandle() || Qual.IsReference() || asEmitCallableDecl(Frame, Type))
		{
			return AS_PTR_SIZE;
		}
		if (const asCBuiltinType* Builtin = dyn_cast<asCBuiltinType>(Type))
		{
			return DwordWidth(Builtin->GetPrimitive());
		}
		if (ReferenceScalarPrimitive(Frame, Type) == asEPrimitiveType::Int32) return 1;
		if (const asCNominalType* Nominal = dyn_cast<asCNominalType>(Type))
		{
			if (Frame.Session)
			{
				if (const asCNamedDecl* Decl = Frame.Session->FindNominalDeclaration(Nominal->GetDeclarationIdentity()))
				{
					const FString Name = Decl->GetName();
					if (Name.Equals(TEXT("FName"), ESearchCase::IgnoreCase)
						|| Name.Equals(TEXT("Name"), ESearchCase::IgnoreCase))
					{
						return 2;
					}
				}
			}
		}
		if (asCObjectType* Object = asEmitFindObjectType(Frame, Type))
		{
			if ((Object->flags & (asOBJ_REF | asOBJ_CALLABLE_TYPE)) != 0)
			{
				return AS_PTR_SIZE;
			}
			if (Object->size == 8)
			{
				return 2;
			}
			if (Object->size > 0)
			{
				return static_cast<asUINT>((Object->size + 3) / 4);
			}
		}
		return AS_PTR_SIZE;
	}

	asCObjectType* ObjectTypeOf(asSByteCodeEmitFrame& Frame, asCExpr* Expr)
	{
		if (!Expr) return nullptr;
		if (asCObjectType* Type = asEmitFindObjectType(Frame, Expr->GetExpressionType())) return Type;
		if (auto* DeclRef = dyn_cast<asCDeclRefExpr>(Expr))
		{
			if (auto* Var = dyn_cast<asCVarDecl>(DeclRef->GetDecl()))
			{
				return asEmitFindObjectType(Frame, Var->GetResolvedType());
			}
		}
		if (auto* This = dyn_cast<asCThisExpr>(Expr))
		{
			(void)This;
			return Frame.Function ? Frame.Function->objectType : nullptr;
		}
		return nullptr;
	}

}

bool asEmitMemberAddress(asSByteCodeEmitFrame& Frame, asCMemberExpr* Member, bool AllowNarrowStorage)
{
	const auto* Property = Member->GetExternalProperty();
	// A narrow native field cannot escape as a pointer to a wider public enum.
	if (!AllowNarrowStorage && Property && Property->nativeStorageByteSize
		&& Property->nativeStorageByteSize != Property->type.GetSizeInMemoryBytes()) return false;
	int32 Base = 0;
	if (!asEmitExpr(Frame, Member->GetBase(), Base)) return false;
	asCObjectType* Type = ObjectTypeOf(Frame, Member->GetBase());
	asCNamedDecl* Field = Member->GetMember();
	if (!Type || (!Field && !Member->GetExternalProperty())) return false;
	const int16 Offset = PropertyOffset(Type, Field ? Field->GetName() : Member->GetExternalName());
	if (Offset < 0) return false;
	asSByteCodeOperand Ops[2];
	Ops[0].Kind = asEByteCodeOperandKind::Local;
	Ops[0].Immediate = Base;
	Ops[1].Kind = asEByteCodeOperandKind::ImmediateS16;
	Ops[1].Immediate = Offset;
	return Frame.Builder->Emit(asBC_LoadRObjR, MakeArrayView(Ops, 2)) == asEByteCodeImageStatus::Succeeded;
}

namespace
{
	bool CompoundOperator(asEBinaryOperator Operator, asEBinaryOperator& Arithmetic)
	{
		switch (Operator)
		{
		case asEBinaryOperator::AddAssign: Arithmetic = asEBinaryOperator::Add; return true;
		case asEBinaryOperator::SubtractAssign: Arithmetic = asEBinaryOperator::Subtract; return true;
		case asEBinaryOperator::MultiplyAssign: Arithmetic = asEBinaryOperator::Multiply; return true;
		case asEBinaryOperator::DivideAssign: Arithmetic = asEBinaryOperator::Divide; return true;
		case asEBinaryOperator::ModuloAssign: Arithmetic = asEBinaryOperator::Modulo; return true;
		case asEBinaryOperator::PowerAssign: Arithmetic = asEBinaryOperator::Power; return true;
		case asEBinaryOperator::BitwiseAndAssign: Arithmetic = asEBinaryOperator::BitwiseAnd; return true;
		case asEBinaryOperator::BitwiseOrAssign: Arithmetic = asEBinaryOperator::BitwiseOr; return true;
		case asEBinaryOperator::BitwiseXorAssign: Arithmetic = asEBinaryOperator::BitwiseXor; return true;
		case asEBinaryOperator::ShiftLeftAssign: Arithmetic = asEBinaryOperator::ShiftLeft; return true;
		case asEBinaryOperator::ShiftRightAssign: Arithmetic = asEBinaryOperator::ShiftRight; return true;
		case asEBinaryOperator::ShiftRightArithmeticAssign: Arithmetic = asEBinaryOperator::ShiftRightArithmetic; return true;
		default: return false;
		}
	}

	bool EmitLocalOperand(asSByteCodeEmitFrame& Frame, asEBCInstr Opcode, int32 Local)
	{
		asSByteCodeOperand Operand;
		Operand.Kind = asEByteCodeOperandKind::Local;
		Operand.Immediate = Local;
		return Frame.Builder->Emit(Opcode, MakeArrayView(&Operand, 1)) == asEByteCodeImageStatus::Succeeded;
	}

	bool EmitStringLiteral(asSByteCodeEmitFrame& Frame, asCObjectType& Type, const FString& Value, int32& OutLocal)
	{
		asUINT Slot = 0;
		if (Frame.Builder->AddStringLiteral(Type, Value, Slot) != asEByteCodeImageStatus::Succeeded) return false;
		asSByteCodeOperand String; String.Kind = asEByteCodeOperandKind::GlobalSlot; String.Slot = Slot;
		if (Frame.Builder->Emit(asBC_PGA, MakeArrayView(&String, 1)) != asEByteCodeImageStatus::Succeeded
			|| Frame.Builder->Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>()) != asEByteCodeImageStatus::Succeeded) return false;
		OutLocal = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
		Frame.PointerValueLocals.Add(OutLocal);
		return EmitLocalOperand(Frame, asBC_CpyRtoV8, OutLocal);
	}

	bool EmitGlobalAddress(asSByteCodeEmitFrame& Frame, const asCGlobalProperty& Global)
	{
		asUINT Slot = 0;
		if (Frame.Builder->AddGlobalRequirement(Global, Slot) != asEByteCodeImageStatus::Succeeded) return false;
		asSByteCodeOperand Address; Address.Kind = asEByteCodeOperandKind::GlobalSlot; Address.Slot = Slot;
		return Frame.Builder->Emit(asBC_LDG, MakeArrayView(&Address, 1)) == asEByteCodeImageStatus::Succeeded;
	}

	bool EmitGlobalRead(asSByteCodeEmitFrame& Frame, const asCGlobalProperty& Global, int32& OutLocal)
	{
		if (!EmitGlobalAddress(Frame, Global)) return false;
		const asCTypeInfo* Type = Global.type.GetTypeInfo();
		if (Type && (Type->flags & asOBJ_VALUE) && !(Type->flags & asOBJ_SCRIPT_OBJECT) && !Global.type.IsObjectHandle())
		{
			// Native value globals are borrowed lvalues. Only actual copies own a
			// destructor; reading a constant must not retire the host's storage.
			OutLocal = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE)); Frame.PointerValueLocals.Add(OutLocal);
			return EmitLocalOperand(Frame, asBC_CpyRtoV8, OutLocal);
		}
		const int32 Bytes = Global.type.GetSizeOfVariableBytes();
		if (Bytes != 1 && Bytes != 2 && Bytes != 4 && Bytes != 8) return false;
		OutLocal = static_cast<int32>(Frame.AllocLocal((Bytes + 3) / 4));
		if (Type && (Type->flags & asOBJ_REF)) Frame.PointerValueLocals.Add(OutLocal);
		return EmitLocalOperand(Frame, Bytes == 1 ? asBC_RDR1 : Bytes == 2 ? asBC_RDR2 : Bytes == 8 ? asBC_RDR8 : asBC_RDR4, OutLocal);
	}

	bool EmitNumericLValueAddress(asSByteCodeEmitFrame& Frame, asCExpr* Expr)
	{
		while (auto* Paren = dyn_cast<asCParenExpr>(Expr)) Expr = Paren->GetSubExpr();
		if ((isa<asCCallExpr>(Expr) || isa<asCArraySubscriptExpr>(Expr))
			&& Expr->GetExpressionQualType().IsReference())
		{
			int32 Address = 0;
			if (!asEmitCall(Frame, Expr, Address) || !Frame.PointerValueLocals.Contains(Address)) return false;
			return EmitLocalOperand(Frame, asBC_PshVPtr, Address)
				&& Frame.Builder->Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>()) == asEByteCodeImageStatus::Succeeded;
		}
		if (auto* Unary = dyn_cast<asCUnaryOperator>(Expr); Unary
			&& (Unary->GetOperator() == asEUnaryOperator::PreIncrement || Unary->GetOperator() == asEUnaryOperator::PreDecrement))
		{
			int32 Value = 0, Address = 0;
			if (!asEmitNumericUpdate(Frame, Unary, Value, &Address)) return false;
			return EmitLocalOperand(Frame, asBC_PshVPtr, Address)
				&& Frame.Builder->Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>()) == asEByteCodeImageStatus::Succeeded;
		}
		if (auto* Member = dyn_cast<asCMemberExpr>(Expr)) return asEmitMemberAddress(Frame, Member);
		auto* Reference = dyn_cast<asCDeclRefExpr>(Expr);
		if (Reference && Reference->GetExternalGlobal()) return EmitGlobalAddress(Frame, *Reference->GetExternalGlobal());
		auto* Variable = Reference ? dyn_cast<asCVarDecl>(Reference->GetDecl()) : nullptr;
		if (!Variable) return false;
		if (asCGlobalProperty* Global = Frame.Globals.FindRef(Variable->GetStableIdentity()))
		{
			asUINT GlobalSlot = 0;
			if (Frame.Builder->AddGlobalRequirement(*Global, GlobalSlot) != asEByteCodeImageStatus::Succeeded) return false;
			asSByteCodeOperand Operand;
			Operand.Kind = asEByteCodeOperandKind::GlobalSlot;
			Operand.Slot = GlobalSlot;
			return Frame.Builder->Emit(asBC_LDG, MakeArrayView(&Operand, 1)) == asEByteCodeImageStatus::Succeeded;
		}
		int32 Slot = MAX_int32;
		if (const int32* Existing = Frame.Locals.Find(Variable)) Slot = *Existing;
		else if (Frame.Function && Variable->GetKind() == asEDeclKind::ParmVar)
		{
			Slot = ParameterLocal(*Frame.Function, Variable->GetName());
			if (Slot != MAX_int32) Frame.Locals.Add(Variable, Slot);
		}
		if (Slot == MAX_int32) return false;
		if (Variable->GetResolvedQualType().IsReference() || Frame.PointerValueLocals.Contains(Slot))
		{
			return EmitLocalOperand(Frame, asBC_PshVPtr, Slot)
				&& Frame.Builder->Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>()) == asEByteCodeImageStatus::Succeeded;
		}
		return EmitLocalOperand(Frame, asBC_LDV, Slot);
	}

	asUINT NumericStorageBytes(asEPrimitiveType Primitive)
	{
		if (Primitive == asEPrimitiveType::Bool || Primitive == asEPrimitiveType::Int8 || Primitive == asEPrimitiveType::UInt8) return 1;
		if (Primitive == asEPrimitiveType::Int16 || Primitive == asEPrimitiveType::UInt16) return 2;
		return DwordWidth(Primitive) * 4;
	}

	asUINT MemberStorageBytes(asSByteCodeEmitFrame& Frame, asCExpr* Expr)
	{
		if (const auto* Member = dyn_cast<asCMemberExpr>(Expr))
		{
			if (const auto* Property = Member->GetExternalProperty(); Property && Property->type.IsEnumType()
				&& !Property->type.IsReference() && !Property->type.IsObjectHandle())
				return Property->nativeStorageByteSize ? Property->nativeStorageByteSize : Property->type.GetSizeInMemoryBytes();
		}
		const asCQualType Qual = Expr->GetExpressionQualType();
		if (!Qual.IsHandle() && !Qual.IsReference())
			if (const auto* Builtin = dyn_cast<asCBuiltinType>(Expr->GetExpressionType()))
				return NumericStorageBytes(Builtin->GetPrimitive());
		return MemberLoadDwords(Frame, Expr) * 4;
	}

	bool EmitNumericCompound(asSByteCodeEmitFrame& Frame, asCBinaryOperator* Binary, asEBinaryOperator Arithmetic, int32& OutLocal)
	{
		// Assignment evaluates its right operand first. Snapshot a local result
		// before the receiver can mutate it, then evaluate the target exactly once.
		int32 RightValue = 0;
		if (!asEmitExpr(Frame, Binary->GetRight(), RightValue)) return false;
		const asEPrimitiveType Primitive = PrimitiveOf(Binary);
		int32 Right = static_cast<int32>(Frame.AllocLocal(DwordWidth(Primitive)));
		if (!EmitTwoLocal(Frame, CopyVtoV(Primitive), Right, RightValue)) return false;
		if (!EmitNumericLValueAddress(Frame, Binary->GetLeft())) return false;
		const asUINT Bytes = NumericStorageBytes(Primitive);
		const asEBCInstr Read = Bytes == 1 ? asBC_RDR1 : Bytes == 2 ? asBC_RDR2 : Bytes == 8 ? asBC_RDR8 : asBC_RDR4;
		const asEBCInstr Write = Bytes == 1 ? asBC_WRTV1 : Bytes == 2 ? asBC_WRTV2 : Bytes == 8 ? asBC_WRTV8 : asBC_WRTV4;
		int32 Left = static_cast<int32>(Frame.AllocLocal(DwordWidth(Primitive)));
		if (!EmitLocalOperand(Frame, Read, Left)) return false;
		const asEPrimitiveType Calculation = Bytes < 4 ? asEPrimitiveType::Int32 : Primitive;
		if (Bytes < 4)
		{
			if (!EmitNumericConversion(Frame, Left, Primitive, Calculation, Left)
				|| !EmitNumericConversion(Frame, Right, Primitive, Calculation, Right)) return false;
		}
		const int32 Value = static_cast<int32>(Frame.AllocLocal(DwordWidth(Calculation)));
		if (!EmitThreeLocal(Frame, ArithOpcode(Arithmetic, Calculation), Value, Left, Right)) return false;
		if (!EmitNumericConversion(Frame, Value, Calculation, Primitive, OutLocal)) return false;
		return EmitLocalOperand(Frame, Write, OutLocal);
	}

	bool EmitJump(asSByteCodeEmitFrame& Frame, asEBCInstr Opcode, asUINT Label)
	{
		asSByteCodeOperand Operand;
		Operand.Kind = asEByteCodeOperandKind::Label;
		Operand.Label = Label;
		return Frame.Builder->Emit(Opcode, MakeArrayView(&Operand, 1)) == asEByteCodeImageStatus::Succeeded;
	}

	bool EmitCpyToR4(asSByteCodeEmitFrame& Frame, int32 Local)
	{
		asSByteCodeOperand Operand;
		Operand.Kind = asEByteCodeOperandKind::Local;
		Operand.Immediate = Local;
		return Frame.Builder->Emit(asBC_CpyVtoR4, MakeArrayView(&Operand, 1)) == asEByteCodeImageStatus::Succeeded;
	}
}


bool asEmitOwnedHandleParameters(asSByteCodeEmitFrame& Frame, const asCFunctionDecl* Declaration)
{
	if (!Declaration || !Frame.Function) return true;
	for (auto* Parameter : Declaration->GetParameters())
	{
		if (!Parameter || !Parameter->GetResolvedQualType().IsHandle() || Parameter->GetResolvedQualType().IsReference()) continue;
		auto* Type = asEmitFindObjectType(Frame, Parameter->GetResolvedType());
		if (!Type || !(Type->flags & asOBJ_REF) || (Type->flags & asOBJ_NOCOUNT)) continue;
		const int32 Incoming = ParameterLocal(*Frame.Function, Parameter->GetName());
		if (Incoming == MAX_int32) return false;
		const int32 Local = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
		if (!asEmitInitHandle(Frame, Local, Type)) return false;
		Frame.Locals.Add(Parameter, Local);
		asSByteCodeOperand Destination; Destination.Kind = asEByteCodeOperandKind::Local; Destination.Immediate = Local;
		if (Frame.Builder->Emit(asBC_LDV, MakeArrayView(&Destination, 1)) != asEByteCodeImageStatus::Succeeded
			|| !asEmitReferenceCopy(Frame, Type, Incoming)) return false;
	}
	return true;
}

bool asEmitReferenceCopy(asSByteCodeEmitFrame& Frame, asCObjectType* Type, int32 Source)
 {
  asUINT TypeSlot = 0;
  if (!Type || !(Type->flags & asOBJ_REF) || Frame.Builder->AddTypeRequirement(*Type, TypeSlot) != asEByteCodeImageStatus::Succeeded
   || !EmitLocalOperand(Frame, asBC_PshVPtr, Source)
   || Frame.Builder->Emit(asBC_PshRPtr, {}) != asEByteCodeImageStatus::Succeeded) return false;
  asSByteCodeOperand Operand; Operand.Kind = asEByteCodeOperandKind::TypeSlot; Operand.Slot = TypeSlot;
  return Frame.Builder->Emit(asBC_REFCPY, MakeArrayView(&Operand, 1)) == asEByteCodeImageStatus::Succeeded
   && Frame.Builder->Emit(asBC_PopPtr, {}) == asEByteCodeImageStatus::Succeeded;
 }

bool asEmitGlobalInitializer(asSByteCodeEmitFrame& Frame, const asCGlobalProperty& Global, asCExpr* Expr)
{
 if (!Expr || !asEmitNoteSource(Frame, Expr)) return false;
 if (!Global.type.IsPrimitive())
 {
  asCObjectType* Type = CastToObjectType(Global.type.GetTypeInfo());
  if (!Type) return false;
  if (Type->flags & asOBJ_REF)
  {
   int32 Value = 0;
   return asEmitExpr(Frame, Expr, Value) && EmitGlobalAddress(Frame, Global) && asEmitReferenceCopy(Frame, Type, Value);
  }
  if (!(Type->flags & asOBJ_VALUE) || Global.type.IsObjectHandle() || !EmitGlobalAddress(Frame, Global)) return false;
  const int32 Destination = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
  if (!EmitLocalOperand(Frame, asBC_CpyRtoV8, Destination)) return false;
  asCExpr* Initializer = Expr;
  while (auto* Paren = dyn_cast<asCParenExpr>(Initializer)) Initializer = Paren->GetSubExpr();
  auto* Construct = dyn_cast<asCConstructExpr>(Initializer);
  if (Construct && asEmitFindObjectType(Frame, Construct->GetExpressionType()) == Type)
  {
   asCScriptFunction* Constructor = Construct->GetExternalConstructor();
   if (!Constructor && !Construct->GetExternalConstructorIdentity().IsZero())
   {
    Constructor = Frame.Functions.FindRef(Construct->GetExternalConstructorIdentity());
    if (!Constructor || Constructor->objectType != Type || Constructor->GetDeclarationKind() != asEFunctionIdentityKind::Constructor) return false;
   }
   if (Constructor)
   {
    if (!asEmitConstructorCall(Frame, *Constructor, Construct->GetArguments(), Destination)) return false;
   }
   else if (Construct->GetArguments().IsEmpty())
   {
    if (!asEmitCallDefaultConstructor(Frame, Type, Destination)) return false;
   }
   else
   {
    int32 Value = 0;
    if (Construct->GetArguments().Num() != 1 || !asEmitExpr(Frame, Construct->GetArguments()[0], Value)
     || !asEmitNativeValueCopy(Frame, Type, Destination, Value, true)) return false;
   }
  }
  else
  {
   int32 Value = 0;
   if (!asEmitExpr(Frame, Expr, Value) || !asEmitNativeValueCopy(Frame, Type, Destination, Value, true)) return false;
  }
  // Commit POD copies as well as constructors before temporary cleanup can fail.
  asUINT TypeSlot = 0;
  if (Frame.Builder->AddTypeRequirement(*Type, TypeSlot) != asEByteCodeImageStatus::Succeeded
   || !EmitLocalOperand(Frame, asBC_PshVPtr, Destination)) return false;
  asSByteCodeOperand Operand; Operand.Kind = asEByteCodeOperandKind::TypeSlot; Operand.Slot = TypeSlot;
  return Frame.Builder->Emit(asBC_FinConstruct, MakeArrayView(&Operand, 1)) == asEByteCodeImageStatus::Succeeded;
 }
 int32 Value = 0;
 if (!asEmitExpr(Frame, Expr, Value) || !EmitGlobalAddress(Frame, Global)) return false;
 const int32 Bytes = Global.type.GetSizeOfVariableBytes();
 if (Bytes != 1 && Bytes != 2 && Bytes != 4 && Bytes != 8) return false;
 return EmitLocalOperand(Frame, Bytes == 1 ? asBC_WRTV1 : Bytes == 2 ? asBC_WRTV2 : Bytes == 8 ? asBC_WRTV8 : asBC_WRTV4, Value);
}

bool asEmitNumericUpdate(asSByteCodeEmitFrame& Frame, asCUnaryOperator* Unary, int32& OutLocal, int32* OutAddress)
{
	if (!Unary || !Frame.Builder) return false;
	const asEUnaryOperator Operator = Unary->GetOperator();
	const bool bPrefix = Operator == asEUnaryOperator::PreIncrement || Operator == asEUnaryOperator::PreDecrement;
	const bool bIncrement = Operator == asEUnaryOperator::PreIncrement || Operator == asEUnaryOperator::PostIncrement;
	if (!bPrefix && Operator != asEUnaryOperator::PostIncrement && Operator != asEUnaryOperator::PostDecrement) return false;
	const asEPrimitiveType Primitive = PrimitiveOf(Unary);
	const asUINT Bytes = NumericStorageBytes(Primitive);
	if (!EmitNumericLValueAddress(Frame, Unary->GetOperand())) return false;
	// Capture the same address for a prefix expression consumed as an lvalue.
	// Neither the receiver nor the index is evaluated again.
	if (OutAddress)
	{
		*OutAddress = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
		if (!EmitLocalOperand(Frame, asBC_CpyRtoV8, *OutAddress)) return false;
	}
	const asEBCInstr Read = Bytes == 1 ? asBC_RDR1 : Bytes == 2 ? asBC_RDR2 : Bytes == 8 ? asBC_RDR8 : asBC_RDR4;
	const asEBCInstr Write = Bytes == 1 ? asBC_WRTV1 : Bytes == 2 ? asBC_WRTV2 : Bytes == 8 ? asBC_WRTV8 : asBC_WRTV4;
	const int32 Original = static_cast<int32>(Frame.AllocLocal(DwordWidth(Primitive)));
	if (!EmitLocalOperand(Frame, Read, Original)) return false;
	const asEPrimitiveType Calculation = Bytes < 4 ? asEPrimitiveType::Int32 : Primitive;
	int32 Left = Original;
	if (!EmitNumericConversion(Frame, Original, Primitive, Calculation, Left)) return false;
	int32 One = static_cast<int32>(Frame.AllocLocal());
	asSByteCodeOperand Literal[2];
	Literal[0].Kind = asEByteCodeOperandKind::Local; Literal[0].Immediate = One;
	Literal[1].Kind = asEByteCodeOperandKind::ImmediateS32; Literal[1].Immediate = 1;
	if (Frame.Builder->Emit(asBC_SetV4, MakeArrayView(Literal, 2)) != asEByteCodeImageStatus::Succeeded
		|| !EmitNumericConversion(Frame, One, asEPrimitiveType::Int32, Calculation, One)) return false;
	const int32 Computed = static_cast<int32>(Frame.AllocLocal(DwordWidth(Calculation)));
	if (!EmitThreeLocal(Frame, ArithOpcode(bIncrement ? asEBinaryOperator::Add : asEBinaryOperator::Subtract, Calculation), Computed, Left, One)) return false;
	int32 Updated = 0;
	if (!EmitNumericConversion(Frame, Computed, Calculation, Primitive, Updated) || !EmitLocalOperand(Frame, Write, Updated)) return false;
	OutLocal = bPrefix ? Updated : Original;
	return true;
}

bool asEmitMemberInitializers(asSByteCodeEmitFrame& Frame, const asCRecordDecl* Record)
{
	if (!Record || !Frame.Function || !Frame.Function->objectType) return false;
	for (asCDecl* Declaration : Record->GetDecls())
	{
		auto* Variable = dyn_cast<asCVarDecl>(Declaration);
		if (!Variable) continue;
		asCObjectProperty* Property = nullptr;
        asUINT PropertyIndex=0;
		for (asUINT Index = 0; Index < Frame.Function->objectType->localProperties.GetLength(); ++Index)
		{
			auto* Candidate = Frame.Function->objectType->localProperties[Index];
			if (Candidate && FString(UTF8_TO_TCHAR(Candidate->name.AddressOf())) == Variable->GetName()) { Property = Candidate; PropertyIndex=Index; break; }
		}
		if (!Property) return false;
		const int16 Offset = PropertyOffset(Frame.Function->objectType, Variable->GetName());
		if (Offset < 0) return false;
		auto Address = [&]()
		{
			asSByteCodeOperand Operands[2];
			Operands[0].Kind = asEByteCodeOperandKind::Local; Operands[0].Immediate = 0;
			Operands[1].Kind = asEByteCodeOperandKind::ImmediateS16; Operands[1].Immediate = Offset;
			return Frame.Builder->Emit(asBC_LoadRObjR, MakeArrayView(Operands, 2)) == asEByteCodeImageStatus::Succeeded;
		};
		asCObjectType* MemberType = CastToObjectType(Property->type.GetTypeInfo());
		const bool bOwnedScriptMember = MemberType && (MemberType->flags & asOBJ_SCRIPT_OBJECT)
			&& (MemberType->flags & asOBJ_REF) && !Property->type.IsObjectHandle() && !Property->type.IsReference();
		auto AssignOwnedMember = [&](int32 Instance)
		{
			asUINT TypeSlot = 0;
			if (Frame.Builder->AddTypeRequirement(*MemberType, TypeSlot) != asEByteCodeImageStatus::Succeeded
				|| !EmitLocalOperand(Frame, asBC_PshVPtr, Instance) || !Address()
				|| Frame.Builder->Emit(asBC_PshRPtr, TConstArrayView<asSByteCodeOperand>()) != asEByteCodeImageStatus::Succeeded) return false;
			asSByteCodeOperand Type;
			Type.Kind = asEByteCodeOperandKind::TypeSlot; Type.Slot = TypeSlot;
			// The field retains its completed value. The frame keeps the temporary
			// reference until normal or exceptional cleanup, using the existing
			// verified local lifetime protocol rather than an untracked allocation.
			return Frame.Builder->Emit(asBC_REFCPY, MakeArrayView(&Type, 1)) == asEByteCodeImageStatus::Succeeded
				&& Frame.Builder->Emit(asBC_PopPtr, TConstArrayView<asSByteCodeOperand>()) == asEByteCodeImageStatus::Succeeded;
		};
        const bool Initialized=[&]() -> bool
        {

		if (!Variable->GetInitializer() && bOwnedScriptMember)
		{
			if (MemberType->IsInterface()) return false;
			asUINT TypeSlot = 0;
			const int32 Instance = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
			if (Frame.Builder->AddTypeRequirement(*MemberType, TypeSlot) != asEByteCodeImageStatus::Succeeded
				|| !EmitLocalOperand(Frame, asBC_PSF, Instance)) return false;
			asSByteCodeOperand Allocation[2];
			Allocation[0].Kind = asEByteCodeOperandKind::TypeSlot; Allocation[0].Slot = TypeSlot;
			Allocation[1].Kind = asEByteCodeOperandKind::ImmediateS32; Allocation[1].Immediate = 0;
			if (Frame.Builder->Emit(asBC_ALLOC, MakeArrayView(Allocation, 2)) != asEByteCodeImageStatus::Succeeded
				|| !asEmitCallDefaultConstructor(Frame, MemberType, Instance)
				|| !asEmitNoteLiveObject(Frame, Instance, MemberType) || !AssignOwnedMember(Instance)) return false;
			return true;
		}
        if(!Variable->GetInitializer()&&MemberType&&(MemberType->flags&asOBJ_VALUE)
            &&!Property->type.IsReference()&&!Property->type.IsObjectHandle())
        {
            if(!Address()) return false;
            const int32 Destination=static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
            if(!EmitLocalOperand(Frame,asBC_CpyRtoV8,Destination)||!asEmitCallDefaultConstructor(Frame,MemberType,Destination)) return false;
            return true;
        }
		if (!Variable->GetInitializer()) return true;
		int32 Value = 0;
		if (!asEmitExpr(Frame, Variable->GetInitializer(), Value)) return false;
		if (bOwnedScriptMember)
		{
			if (!AssignOwnedMember(Value)) return false;
			return true;
		}
		if (MemberType && (MemberType->flags & asOBJ_VALUE)
			&& !Property->type.IsReference() && !Property->type.IsObjectHandle())
		{
			if (!Address()) return false;
			const int32 Destination = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
			if (!EmitLocalOperand(Frame, asBC_CpyRtoV8, Destination) || !asEmitNativeValueCopy(Frame, MemberType, Destination, Value)) return false;
			return true;
		}
        if (MemberType && MemberType->GetNativeReferenceStorage().Size)
        {
            if (!Address() || !asEmitNativeReferenceStorage(Frame, *MemberType, Value, asBC_NativeReferenceWrite)) return false;
            return true;
        }
        if (auto* Callable = CastToCallableType(Property->type.GetTypeInfo()); Callable && Callable->GetStorageKind() != asECallableStorage::Compact)
        {
            if (!Address() || !asEmitNativeCallableStorage(Frame, *Callable, Value, asBC_NativeCallableWrite)) return false;
            return true;
        }
		if (!Address() || Property->type.IsCallableType()) return false;
		const bool bPointer = Property->type.IsObjectHandle() || Property->type.IsReference()
			|| (Property->type.GetTypeInfo() && (Property->type.GetTypeInfo()->flags & asOBJ_REF));
		if (Property->type.IsObject() && !bPointer) return false;
		const asUINT Bytes = bPointer ? AS_PTR_SIZE * 4 : Property->type.GetSizeOfVariableBytes();
		if (Bytes != 1 && Bytes != 2 && Bytes != 4 && Bytes != 8) return false;
		const asEBCInstr Write = Bytes == 1 ? asBC_WRTV1 : Bytes == 2 ? asBC_WRTV2 : Bytes == 8 ? asBC_WRTV8 : asBC_WRTV4;
		if (!EmitLocalOperand(Frame, Write, Value)) return false;
            return true;
        }();
        if(!Initialized||!asEmitCommitValueMember(Frame,PropertyIndex)) return false;
	}
	return true;
}

namespace
{
	bool EmitCheckedReference(asSByteCodeEmitFrame& Frame, asCExpr* Operand, asCQualType Target, int32& OutLocal)
	{
		int32 Source = 0;
		if (!Operand || !asEmitExpr(Frame, Operand, Source)) return false;
		asCObjectType* From = asEmitFindObjectType(Frame, Operand->GetExpressionType());
		asCObjectType* To = asEmitFindObjectType(Frame, Target.GetType());
		if (!From || !To) return false;
		if (From == To) { OutLocal = Source; return true; }
		asUINT FromSlot = 0, ToSlot = 0;
		if (Frame.Builder->AddTypeRequirement(*From, FromSlot) != asEByteCodeImageStatus::Succeeded
			|| Frame.Builder->AddTypeRequirement(*To, ToSlot) != asEByteCodeImageStatus::Succeeded) return false;
		asSByteCodeOperand Operands[3]; Operands[0].Kind = asEByteCodeOperandKind::Local; Operands[0].Immediate = Source;
		Operands[1].Kind = asEByteCodeOperandKind::TypeSlot; Operands[1].Slot = FromSlot;
		Operands[2].Kind = asEByteCodeOperandKind::TypeSlot; Operands[2].Slot = ToSlot;
		if (Frame.Builder->Emit(asBC_RefCast, MakeArrayView(Operands, 3)) != asEByteCodeImageStatus::Succeeded) return false;
		OutLocal = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
		asSByteCodeOperand Result; Result.Kind = asEByteCodeOperandKind::Local; Result.Immediate = OutLocal;
		return Frame.Builder->Emit(asBC_STOREOBJ, MakeArrayView(&Result, 1)) == asEByteCodeImageStatus::Succeeded;
	}
}

bool asEmitReferenceAddress(asSByteCodeEmitFrame& Frame, asCExpr* Expr, int32& OutLocal)
{
	for (;;)
	{
		if (auto* Paren = dyn_cast<asCParenExpr>(Expr)) { Expr = Paren->GetSubExpr(); continue; }
		if (auto* Cast = dyn_cast<asCImplicitCastExpr>(Expr); Cast && Cast->GetExpressionQualType().IsReference()
			&& Cast->GetExpressionType() == Cast->GetOperand()->GetExpressionType()) { Expr = Cast->GetOperand(); continue; }
		break;
	}
	if (isa<asCThisExpr>(Expr)) return asEmitExpr(Frame, Expr, OutLocal);
	if (!EmitNumericLValueAddress(Frame, Expr)) return false;
	OutLocal = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
	return EmitLocalOperand(Frame, asBC_CpyRtoV8, OutLocal);
}

bool asEmitExpr(asSByteCodeEmitFrame& Frame, asCExpr* Expr, int32& OutLocal)
{
	if (!Frame.Builder || !Expr) return false;
	if (auto* Conditional = dyn_cast<asCConditionalOperator>(Expr))
	{
		int32 Condition = 0;
		if (!asEmitExpr(Frame, Conditional->GetCondition(), Condition)) return false;
		asCObjectType* ResultType = asEmitFindObjectType(Frame, Conditional->GetExpressionType());
		const bool bHandleResult = ResultType && (ResultType->flags & asOBJ_REF)
			&& Conditional->GetExpressionQualType().IsHandle();
		const bool bNativeValue = ResultType && (ResultType->flags & asOBJ_VALUE)
			&& !Conditional->GetExpressionQualType().IsHandle();
		const bool bOwnedResult = bNativeValue && Conditional->GetValueCategory() != asEValueCategory::LValue;
		const asEPrimitiveType ResultPrimitive = PrimitiveOf(Conditional);
		OutLocal = static_cast<int32>(Frame.AllocLocal(bNativeValue || bHandleResult ? AS_PTR_SIZE : DwordWidth(ResultPrimitive)));
		if (bNativeValue) Frame.PointerValueLocals.Add(OutLocal);
		// A branch may return a temporary owning handle. Retain its full pointer
		// before branch cleanup and release the selected result at lexical exit.
		if (bHandleResult && !asEmitInitHandle(Frame, OutLocal, ResultType)) return false;
		if (bOwnedResult)
		{
			asUINT TypeSlot = 0;
			if (Frame.Builder->AddTypeRequirement(*ResultType, TypeSlot) != asEByteCodeImageStatus::Succeeded
				|| !EmitLocalOperand(Frame, asBC_PSF, OutLocal)) return false;
			asSByteCodeOperand Allocation[2];
			Allocation[0].Kind = asEByteCodeOperandKind::TypeSlot; Allocation[0].Slot = TypeSlot;
			Allocation[1].Kind = asEByteCodeOperandKind::ImmediateS32; Allocation[1].Immediate = 0;
			if (Frame.Builder->Emit(asBC_ALLOC, MakeArrayView(Allocation, 2)) != asEByteCodeImageStatus::Succeeded) return false;
		}
		const asUINT FalseLabel = Frame.Builder->NewLabel();
		const asUINT EndLabel = Frame.Builder->NewLabel();
		const int32 BranchLiveStart = Frame.LiveObjects.Num();
		auto EmitBranch = [&](asCExpr* Branch) -> bool
		{
			int32 Value = 0;
			if (!asEmitExpr(Frame, Branch, Value)) return false;
			if (bHandleResult)
			{
				if (!EmitLocalOperand(Frame, asBC_LDV, OutLocal)
					|| !asEmitReferenceCopy(Frame, ResultType, Value)) return false;
			}
			else if (bNativeValue)
			{
				if (!Frame.PointerValueLocals.Contains(Value)) return false;
				if (bOwnedResult)
				{
					// Both paths construct the same result slot. Only their temporary
					// values are destroyed before the lifetime states merge.
					if (!asEmitNativeValueCopy(Frame, ResultType, OutLocal, Value, true)) return false;
					if (!asEmitNoteLiveObject(Frame, OutLocal, ResultType)) return false;
					Frame.LiveObjects.Pop();
				}
				else
				{
					// A borrowed result must outlive the selected branch. Reject an
					// unsupported reference into branch-owned storage instead of dangling.
					if (Frame.LiveObjects.Num() != BranchLiveStart)
					{ Frame.FailureDetail = TEXT("conditional-borrowed-temporary"); return false; }
					if (!EmitTwoLocal(Frame, AS_PTR_SIZE == 2 ? asBC_CpyVtoV8 : asBC_CpyVtoV4, OutLocal, Value)) return false;
				}
			}
			else if (!EmitTwoLocal(Frame, CopyVtoV(ResultPrimitive), OutLocal, Value)) return false;
			return asEmitDestroyFrom(Frame, BranchLiveStart);
		};
		if (!EmitCpyToR4(Frame, Condition) || !EmitJump(Frame, asBC_JZ, FalseLabel)
			|| !EmitBranch(Conditional->GetTrueExpr()) || !EmitJump(Frame, asBC_JMP, EndLabel)) return false;
		if (Frame.Builder->BindLabel(FalseLabel) != asEByteCodeImageStatus::Succeeded
			|| !EmitBranch(Conditional->GetFalseExpr())
			|| Frame.Builder->BindLabel(EndLabel) != asEByteCodeImageStatus::Succeeded) return false;
		if (bOwnedResult) Frame.LiveObjects.Add(TPair<int32, asCObjectType*>(OutLocal, ResultType));
		return true;
	}
	if (isa<asCCallExpr>(Expr) || isa<asCArraySubscriptExpr>(Expr))
	{
		if (!asEmitCall(Frame, Expr, OutLocal)) return false;
		if (Expr->GetExpressionQualType().IsReference())
			if (auto* Type = asEmitFindObjectType(Frame, Expr->GetExpressionType()); Type && (Type->flags & asOBJ_REF)
				&& (Expr->GetExpressionQualType().IsHandle() || Frame.NativeReferenceAddresses.Contains(Expr)))
			{
				if (!EmitLocalOperand(Frame, asBC_PshVPtr, OutLocal)
					|| Frame.Builder->Emit(asBC_PopRPtr, {}) != asEByteCodeImageStatus::Succeeded) return false;
				OutLocal = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
				if (Frame.NativeReferenceAddresses.Contains(Expr))
					return asEmitNativeReferenceStorage(Frame, *Type, OutLocal, asBC_NativeReferenceRead);
				return EmitLocalOperand(Frame, asBC_RDR8, OutLocal);
			}
		if (Expr->GetExpressionQualType().IsReference())
            if (const asEPrimitiveType Primitive=ReferenceScalarPrimitive(Frame,Expr->GetExpressionType());Primitive!=asEPrimitiveType::Invalid)
			{
				if (!EmitLocalOperand(Frame, asBC_PshVPtr, OutLocal)
					|| Frame.Builder->Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>()) != asEByteCodeImageStatus::Succeeded) return false;
				const asUINT Bytes = Primitive == asEPrimitiveType::Bool ? 1 : NumericStorageBytes(Primitive);
				const asEBCInstr Read = Bytes == 1 ? asBC_RDR1 : Bytes == 2 ? asBC_RDR2 : Bytes == 8 ? asBC_RDR8 : asBC_RDR4;
				OutLocal = static_cast<int32>(Frame.AllocLocal(DwordWidth(Primitive)));
				return EmitLocalOperand(Frame, Read, OutLocal);
			}
		return true;
	}
	if (auto* Construct = dyn_cast<asCConstructExpr>(Expr))
	{
		if (const asCCallableTypeDecl* Callable = asEmitCallableDecl(Frame, Construct->GetExpressionType()))
		{
			OutLocal = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
			asSByteCodeOperand Clear;
			Clear.Kind = asEByteCodeOperandKind::Local;
			Clear.Immediate = OutLocal;
			if (Frame.Builder->Emit(asBC_ClrVPtr, MakeArrayView(&Clear, 1)) != asEByteCodeImageStatus::Succeeded) return false;
			if (Construct->GetArguments().Num() == 0) return true;
			if (Construct->GetArguments().Num() != 1) return false;
			int32 Source = 0;
			if (!asEmitExpr(Frame, Construct->GetArguments()[0], Source)) return false;
			return EmitTwoLocal(Frame, asBC_ClonePtr, OutLocal, Source);
		}
		const asEPrimitiveType DestPrimitive = PrimitiveOf(Construct->GetExpressionType());
		if (DestPrimitive != asEPrimitiveType::Invalid && Construct->GetArguments().Num() == 1)
		{
			int32 Source = 0;
			if (!asEmitExpr(Frame, Construct->GetArguments()[0], Source)) return false;
			return EmitNumericConversion(Frame, Source, PrimitiveOf(Construct->GetArguments()[0]), DestPrimitive, OutLocal);
		}
		OutLocal = static_cast<int32>(Frame.AllocLocal(2));
		if (!asEmitConstructInto(Frame, Construct, OutLocal)) return false;
		if (asCObjectType* Type = asEmitFindObjectType(Frame, Construct->GetExpressionType()))
		{
			if (!asEmitNoteLiveObject(Frame, OutLocal, Type)) return false;
		}
		return true;
	}
	if (auto* ExplicitCast = dyn_cast<asCExplicitCastExpr>(Expr))
	{
		if (ExplicitCast->GetExpressionQualType().IsHandle() && ExplicitCast->GetOperand()->GetExpressionQualType().IsHandle())
			return EmitCheckedReference(Frame, ExplicitCast->GetOperand(), ExplicitCast->GetExpressionQualType(), OutLocal);
		int32 Source = 0;
		if (!asEmitExpr(Frame, ExplicitCast->GetOperand(), Source)) return false;
		return EmitNumericConversion(Frame, Source, PrimitiveOf(ExplicitCast->GetOperand()), PrimitiveOf(ExplicitCast), OutLocal);
	}
	if (auto* This = dyn_cast<asCThisExpr>(Expr))
	{
		(void)This;
		OutLocal = 0;
		return Frame.Function && Frame.Function->objectType;
	}
	if (auto* Member = dyn_cast<asCMemberExpr>(Expr))
	{
		if (asCNamedDecl* Field = Member->GetMember())
		{
			if (auto* EnumConstant = dyn_cast<asCEnumConstantDecl>(Field))
			{
				OutLocal = static_cast<int32>(Frame.AllocLocal());
				asSByteCodeOperand Ops[2];
				Ops[0].Kind = asEByteCodeOperandKind::Local;
				Ops[0].Immediate = static_cast<int64>(OutLocal);
				Ops[1].Kind = asEByteCodeOperandKind::ImmediateS32;
				Ops[1].Immediate = static_cast<int32>(EnumConstant->GetValue());
				return Frame.Builder->Emit(asBC_SetV4, MakeArrayView(Ops, 2)) == asEByteCodeImageStatus::Succeeded;
			}
		}
		if (!asEmitMemberAddress(Frame, Member, true)) return false;
		if (asCObjectType* Type = asEmitFindObjectType(Frame, Member->GetExpressionType()); Type && (Type->flags & asOBJ_VALUE)
			&& !Member->GetExpressionQualType().IsHandle())
		{
			OutLocal = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE)); Frame.PointerValueLocals.Add(OutLocal);
			return EmitLocalOperand(Frame, asBC_CpyRtoV8, OutLocal);
		}
        if (auto* Type = asEmitNativeReferenceType(Frame, Member->GetExpressionType()))
        {
            const int32 Address = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
            if (!EmitLocalOperand(Frame, asBC_CpyRtoV8, Address)) return false;
            Frame.NativeReferenceAddresses.Add(Member, Address);
            OutLocal = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
            return asEmitNativeReferenceStorage(Frame, *Type, OutLocal, asBC_NativeReferenceRead);
        }
        if (asCCallableType* Callable = asEmitNativeCallableType(Frame, Member->GetExpressionType()))
        {
            const int32 Address = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
            if (!EmitLocalOperand(Frame, asBC_CpyRtoV8, Address)) return false;
            Frame.CallableMemberAddresses.Add(Member, Address);
            OutLocal = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
            return asEmitNativeCallableStorage(Frame, *Callable, OutLocal, asBC_NativeCallableRead);
        }
		const asUINT Bytes = MemberStorageBytes(Frame, Member);
		if (Bytes != 1 && Bytes != 2 && Bytes != 4 && Bytes != 8) return false;
		OutLocal = static_cast<int32>(Frame.AllocLocal((Bytes + 3) / 4));
		asSByteCodeOperand Dest;
		Dest.Kind = asEByteCodeOperandKind::Local;
		Dest.Immediate = OutLocal;
		const asEBCInstr Read = Bytes == 1 ? asBC_RDR1 : Bytes == 2 ? asBC_RDR2 : Bytes == 8 ? asBC_RDR8 : asBC_RDR4;
		return Frame.Builder->Emit(Read, MakeArrayView(&Dest, 1)) == asEByteCodeImageStatus::Succeeded;
	}
	if (isa<asCNullPtrLiteral>(Expr))
	{
		OutLocal = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
		return EmitLocalOperand(Frame, asBC_ClrVPtr, OutLocal);
	}
	if (auto* Default = dyn_cast<asCDefaultArgumentExpr>(Expr))
	{
		if (!Default->GetNativeFunctionIdentity().IsZero())
		{
			asCScriptFunction* Function = Default->GetNativeFunction();
			if (!Function) Function = Frame.Functions.FindRef(Default->GetNativeFunctionIdentity());
			if (!Function || Function->GetStableKey() != Default->GetNativeFunctionIdentity())
			{ Frame.FailureDetail = TEXT("missing-native-default-function:") + Default->GetNativeFunctionIdentity().ToHexString(); return false; }
			asSNativeDefaultArgument Value;
			if (!asResolveNativeDefaultArgument(*Function, Default->GetNativeParameterIndex(), Value)) return false;
			const asCDataType& Type = Function->parameterTypes[Default->GetNativeParameterIndex()];
			if (Value.Kind == asENativeDefaultKind::NullHandle)
			{
				OutLocal = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
				return EmitLocalOperand(Frame, asBC_ClrVPtr, OutLocal);
			}
			if (Value.Kind == asENativeDefaultKind::Global) return EmitGlobalRead(Frame, *Value.Global, OutLocal);
			if (Value.Kind == asENativeDefaultKind::StringLiteral)
			{
				asCObjectType* String = CastToObjectType(Type.GetTypeInfo());
				return String && EmitStringLiteral(Frame, *String, Value.Text, OutLocal);
			}
			const int32 Width = Type.GetSizeOnStackDWords();
			if (Width != 1 && Width != 2) return false;
			OutLocal = static_cast<int32>(Frame.AllocLocal(Width));
			asSByteCodeOperand Ops[2]; Ops[0].Kind = asEByteCodeOperandKind::Local; Ops[0].Immediate = OutLocal;
			Ops[1].Kind = Width == 2 ? asEByteCodeOperandKind::ImmediateS64 : asEByteCodeOperandKind::ImmediateS32;
			Ops[1].Immediate = Width == 2 ? static_cast<int64>(Value.Bits) : static_cast<int32>(Value.Bits);
			return Frame.Builder->Emit(Width == 2 ? asBC_SetV8 : asBC_SetV4, MakeArrayView(Ops, 2)) == asEByteCodeImageStatus::Succeeded;
		}
		asCVarDecl* Parameter = Default->GetParameter();
		return Parameter && Parameter->GetInitializer() && asEmitExpr(Frame, Parameter->GetInitializer(), OutLocal);
	}
	if (auto* Paren = dyn_cast<asCParenExpr>(Expr))
	{
		return asEmitExpr(Frame, Paren->GetSubExpr(), OutLocal);
	}
	if (auto* Literal = dyn_cast<asCStringLiteral>(Expr))
	{
		asCObjectType* Type = asEmitFindObjectType(Frame, Literal->GetExpressionType());
		return Type && EmitStringLiteral(Frame, *Type, Literal->GetValue(), OutLocal);
	}

	if (auto* Literal = dyn_cast<asCIntegerLiteral>(Expr))
	{
		const asEPrimitiveType Primitive = PrimitiveOf(Literal);
		OutLocal = static_cast<int32>(Frame.AllocLocal(DwordWidth(Primitive)));
		asSByteCodeOperand Ops[2];
		Ops[0].Kind = asEByteCodeOperandKind::Local;
		Ops[0].Immediate = static_cast<int64>(OutLocal);
		if (DwordWidth(Primitive) == 2)
		{
			Ops[1].Kind = asEByteCodeOperandKind::ImmediateS64;
			Ops[1].Immediate = Primitive == asEPrimitiveType::UInt64
				? static_cast<int64>(Literal->GetUnsignedValue())
				: Literal->GetValue();
			return Frame.Builder->Emit(asBC_SetV8, MakeArrayView(Ops, 2)) == asEByteCodeImageStatus::Succeeded;
		}
		Ops[1].Kind = asEByteCodeOperandKind::ImmediateS32;
		Ops[1].Immediate = static_cast<int32>(Literal->GetValue());
		return Frame.Builder->Emit(asBC_SetV4, MakeArrayView(Ops, 2)) == asEByteCodeImageStatus::Succeeded;
	}
	if (auto* Boolean = dyn_cast<asCBooleanLiteral>(Expr))
	{
		OutLocal = Frame.AllocLocal();
		asSByteCodeOperand Ops[2];
		Ops[0].Kind = asEByteCodeOperandKind::Local;
		Ops[0].Immediate = static_cast<int64>(OutLocal);
		Ops[1].Kind = asEByteCodeOperandKind::ImmediateS32;
		Ops[1].Immediate = Boolean->GetValue() ? 1 : 0;
		return Frame.Builder->Emit(asBC_SetV4, MakeArrayView(Ops, 2)) == asEByteCodeImageStatus::Succeeded;
	}
	if (auto* Floating = dyn_cast<asCFloatingLiteral>(Expr))
	{
		const asEPrimitiveType Primitive = PrimitiveOf(Floating);
		OutLocal = static_cast<int32>(Frame.AllocLocal(DwordWidth(Primitive)));
		asSByteCodeOperand Ops[2];
		Ops[0].Kind = asEByteCodeOperandKind::Local;
		Ops[0].Immediate = static_cast<int64>(OutLocal);
		if (Primitive == asEPrimitiveType::Float32)
		{
			const float Value = static_cast<float>(Floating->GetValue());
			int32 Bits = 0;
			FMemory::Memcpy(&Bits, &Value, sizeof(Bits));
			Ops[1].Kind = asEByteCodeOperandKind::ImmediateS32;
			Ops[1].Immediate = Bits;
			return Frame.Builder->Emit(asBC_SetV4, MakeArrayView(Ops, 2)) == asEByteCodeImageStatus::Succeeded;
		}
		Ops[1].Kind = asEByteCodeOperandKind::ImmediateS64;
		double Value = Floating->GetValue();
		int64 Bits = 0;
		FMemory::Memcpy(&Bits, &Value, sizeof(Bits));
		Ops[1].Immediate = Bits;
		return Frame.Builder->Emit(asBC_SetV8, MakeArrayView(Ops, 2)) == asEByteCodeImageStatus::Succeeded;
	}
	if (auto* DeclRef = dyn_cast<asCDeclRefExpr>(Expr))
	{
		if (const auto* Enum = DeclRef->GetExternalEnum())
		{
			int Value = 0;
			if (!Enum->GetEnumValueByIndex(DeclRef->GetExternalEnumIndex(), &Value)) return false;
			OutLocal = static_cast<int32>(Frame.AllocLocal());
			asSByteCodeOperand Ops[2]; Ops[0].Kind = asEByteCodeOperandKind::Local; Ops[0].Immediate = OutLocal;
			Ops[1].Kind = asEByteCodeOperandKind::ImmediateS32; Ops[1].Immediate = Value;
			return Frame.Builder->Emit(asBC_SetV4, MakeArrayView(Ops, 2)) == asEByteCodeImageStatus::Succeeded;
		}
		if (const auto* Global = DeclRef->GetExternalGlobal()) return EmitGlobalRead(Frame, *Global, OutLocal);
		asCDecl* Decl = DeclRef->GetDecl();
		int32 Slot = MAX_int32;
		if (const int32* Existing = Frame.Locals.Find(Decl))
		{
			Slot = *Existing;
		}
		else if (auto* Var = dyn_cast<asCVarDecl>(Decl))
		{
			if (Frame.Function && Var->GetKind() == asEDeclKind::ParmVar)
			{
				Slot = ParameterLocal(*Frame.Function, Var->GetName());
				if (Slot == MAX_int32) return false;
				Frame.Locals.Add(Decl, Slot);
			}
			else if (asCGlobalProperty* Global = Frame.Globals.FindRef(Var->GetStableIdentity()))
				return EmitGlobalRead(Frame, *Global, OutLocal);
		}
		else if (auto* EnumConstant = dyn_cast<asCEnumConstantDecl>(Decl))
		{
			OutLocal = static_cast<int32>(Frame.AllocLocal());
			asSByteCodeOperand Ops[2];
			Ops[0].Kind = asEByteCodeOperandKind::Local;
			Ops[0].Immediate = static_cast<int64>(OutLocal);
			Ops[1].Kind = asEByteCodeOperandKind::ImmediateS32;
			Ops[1].Immediate = static_cast<int32>(EnumConstant->GetValue());
			return Frame.Builder->Emit(asBC_SetV4, MakeArrayView(Ops, 2)) == asEByteCodeImageStatus::Succeeded;
		}
		if (Slot == MAX_int32) return false;
		auto* Var = dyn_cast<asCVarDecl>(Decl);
		if (Var && (Var->GetKind() == asEDeclKind::ParmVar || Var->GetResolvedQualType().IsReference()))
		{
			asCObjectType* Type = asEmitFindObjectType(Frame, Var->GetResolvedType());
			if (Type && (Type->flags & asOBJ_VALUE) && !Var->GetResolvedQualType().IsHandle())
			{
				OutLocal = Slot;
				Frame.PointerValueLocals.Add(Slot);
				return true;
			}
		}
		if (Var && Var->GetResolvedQualType().IsReference())
		{
			asSByteCodeOperand Pointer;
			Pointer.Kind = asEByteCodeOperandKind::Local;
			Pointer.Immediate = Slot;
			if (Frame.Builder->Emit(asBC_PshVPtr, MakeArrayView(&Pointer, 1)) != asEByteCodeImageStatus::Succeeded
				|| Frame.Builder->Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>()) != asEByteCodeImageStatus::Succeeded)
			{
				return false;
			}
			const asEPrimitiveType Primitive = PrimitiveOf(Var->GetResolvedType());
			// Script object references address a pointer cell; native value references above address their payload.
			const bool bObjectReference = asEmitFindObjectType(Frame, Var->GetResolvedType()) != nullptr;
			const asUINT Bytes = (bObjectReference || Var->GetResolvedQualType().IsHandle() || asEmitCallableDecl(Frame, Var->GetResolvedType())) ? AS_PTR_SIZE * 4 : NumericStorageBytes(Primitive == asEPrimitiveType::Invalid ? asEPrimitiveType::Int32 : Primitive);
			const asUINT Width = Bytes == 8 ? 2 : 1;
			OutLocal = static_cast<int32>(Frame.AllocLocal(Width));
			asSByteCodeOperand Dest;
			Dest.Kind = asEByteCodeOperandKind::Local;
			Dest.Immediate = OutLocal;
			return Frame.Builder->Emit(Bytes == 1 ? asBC_RDR1 : Bytes == 2 ? asBC_RDR2 : Bytes == 8 ? asBC_RDR8 : asBC_RDR4, MakeArrayView(&Dest, 1)) == asEByteCodeImageStatus::Succeeded;
		}
		OutLocal = Slot;
		return true;
	}
	if (auto* Cast = dyn_cast<asCImplicitCastExpr>(Expr))
	{
		if (Cast->GetConversionKind() == asEImplicitConversionKind::CheckedReference)
			return EmitCheckedReference(Frame, Cast->GetOperand(), Cast->GetExpressionQualType(), OutLocal);
		int32 Source = 0;
		if (!asEmitExpr(Frame, Cast->GetOperand(), Source)) return false;
		if (Cast->GetConversionKind() == asEImplicitConversionKind::Numeric)
		{
			return EmitNumericConversion(Frame, Source, PrimitiveOf(Cast->GetOperand()), PrimitiveOf(Cast), OutLocal);
		}
		OutLocal = Source;
		return true;
	}
	if (auto* Unary = dyn_cast<asCUnaryOperator>(Expr))
	{
		if (Unary->GetOperator() >= asEUnaryOperator::PreIncrement) return asEmitNumericUpdate(Frame, Unary, OutLocal);
		int32 Operand = 0;
		if (!asEmitExpr(Frame, Unary->GetOperand(), Operand)) return false;
		const asEPrimitiveType Primitive = PrimitiveOf(Unary);
		OutLocal = static_cast<int32>(Frame.AllocLocal(DwordWidth(Primitive)));
		if (!EmitTwoLocal(Frame, CopyVtoV(Primitive), OutLocal, Operand)) return false;
		asSByteCodeOperand Neg;
		Neg.Kind = asEByteCodeOperandKind::Local;
		Neg.Immediate = static_cast<int64>(OutLocal);
		if (Unary->GetOperator() == asEUnaryOperator::LogicalNot)
		{
			return Primitive == asEPrimitiveType::Bool
				&& Frame.Builder->Emit(asBC_NOT, MakeArrayView(&Neg, 1)) == asEByteCodeImageStatus::Succeeded;
		}
		if (Unary->GetOperator() == asEUnaryOperator::Minus)
		{
			return Frame.Builder->Emit(NegOpcode(Primitive), MakeArrayView(&Neg, 1)) == asEByteCodeImageStatus::Succeeded;
		}
		if (Unary->GetOperator() == asEUnaryOperator::BitwiseNot)
		{
			const asEBCInstr Not = DwordWidth(Primitive) == 2 ? asBC_BNOT64 : asBC_BNOT;
			return Frame.Builder->Emit(Not, MakeArrayView(&Neg, 1)) == asEByteCodeImageStatus::Succeeded;
		}
		return false;
	}
	if (auto* Binary = dyn_cast<asCBinaryOperator>(Expr))
	{
		asEBinaryOperator Arithmetic;
		if (CompoundOperator(Binary->GetOperator(), Arithmetic))
			return EmitNumericCompound(Frame, Binary, Arithmetic, OutLocal);
		if (Binary->GetOperator() == asEBinaryOperator::Assign)
		{
			int32 Right = 0;
			if (!asEmitExpr(Frame, Binary->GetRight(), Right)) return false;
			if (asCObjectType* Type = asEmitFindObjectType(Frame, Binary->GetLeft()->GetExpressionType()); Type && (Type->flags & asOBJ_VALUE)
				&& !Binary->GetLeft()->GetExpressionQualType().IsHandle())
			{
				int32 Destination = 0;
				if (!asEmitExpr(Frame, Binary->GetLeft(), Destination) || !asEmitNativeValueCopy(Frame, Type, Destination, Right)) return false;
				OutLocal = Destination; return true;
			}
			asCExpr* Target = Binary->GetLeft();
			while (auto* Paren = dyn_cast<asCParenExpr>(Target)) Target = Paren->GetSubExpr();
			const auto* UnaryTarget = dyn_cast<asCUnaryOperator>(Target);
			const bool bReferenceCall = (isa<asCCallExpr>(Target) || isa<asCArraySubscriptExpr>(Target))
				&& Target->GetExpressionQualType().IsReference();
			const bool bPrefixTarget = UnaryTarget && (UnaryTarget->GetOperator() == asEUnaryOperator::PreIncrement || UnaryTarget->GetOperator() == asEUnaryOperator::PreDecrement);
			asCObjectType* ReferenceCallType = bReferenceCall ? asEmitNativeReferenceType(Frame, Target->GetExpressionType()) : nullptr;
			if (bReferenceCall && !ReferenceCallType && Target->GetExpressionQualType().IsHandle())
				if (auto* Type = asEmitFindObjectType(Frame, Target->GetExpressionType()); Type && (Type->flags & asOBJ_REF))
					ReferenceCallType = Type;
			if (auto* Type = ReferenceCallType)
				{
					// Preserve the value before the receiver/index call can change its source.
					const int32 Value = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
					if (Type->flags & asOBJ_NOCOUNT)
					{
						if (!EmitTwoLocal(Frame, asBC_CpyVtoV8, Value, Right)) return false;
					}
					else if (!asEmitInitHandle(Frame, Value, Type) || !EmitLocalOperand(Frame, asBC_LDV, Value)
						|| !asEmitReferenceCopy(Frame, Type, Right)) return false;
					int32 Address = 0;
					if (!asEmitCall(Frame, Target, Address)
						|| !EmitLocalOperand(Frame, asBC_PshVPtr, Address)
						|| Frame.Builder->Emit(asBC_PopRPtr, {}) != asEByteCodeImageStatus::Succeeded) return false;
					OutLocal = Value;
					return Frame.NativeReferenceAddresses.Contains(Target)
						? asEmitNativeReferenceStorage(Frame, *Type, Value, asBC_NativeReferenceWrite)
						: asEmitReferenceCopy(Frame, Type, Value);
				}
			if ((bReferenceCall || bPrefixTarget) && isa<asCBuiltinType>(Target->GetExpressionType()))
			{
				// Preserve the right operand before the target call can modify its source.
				const asEPrimitiveType Primitive = PrimitiveOf(Target);
				const int32 Value = static_cast<int32>(Frame.AllocLocal(DwordWidth(Primitive)));
				if (!EmitTwoLocal(Frame, CopyVtoV(Primitive), Value, Right) || !EmitNumericLValueAddress(Frame, Target)) return false;
				const asUINT Bytes = NumericStorageBytes(Primitive);
				const asEBCInstr Write = Bytes == 1 ? asBC_WRTV1 : Bytes == 2 ? asBC_WRTV2 : Bytes == 8 ? asBC_WRTV8 : asBC_WRTV4;
				if (!EmitLocalOperand(Frame, Write, Value)) return false;
				OutLocal = Value; return true;
			}
			if (auto* Member = dyn_cast<asCMemberExpr>(Target))
			{
				if (!asEmitMemberAddress(Frame, Member, true)) return false;
                if (auto* Type = asEmitNativeReferenceType(Frame, Member->GetExpressionType()))
                {
                    OutLocal = Right;
                    return asEmitNativeReferenceStorage(Frame, *Type, Right, asBC_NativeReferenceWrite);
                }
				if (asCObjectType* Type = asEmitFindObjectType(Frame, Member->GetExpressionType()); Type && (Type->flags & asOBJ_REF)
					&& (Member->GetExpressionQualType().IsHandle() || (Type->flags & asOBJ_IMPLICIT_HANDLE)))
				{
					OutLocal = Right; return asEmitReferenceCopy(Frame, Type, Right);
				}
                if (asCCallableType* Callable = asEmitNativeCallableType(Frame, Member->GetExpressionType()))
                {
                    OutLocal = Right;
                    return asEmitNativeCallableStorage(Frame, *Callable, Right, asBC_NativeCallableWrite);
                }
				asSByteCodeOperand Source;
				Source.Kind = asEByteCodeOperandKind::Local;
				Source.Immediate = Right;
				const asUINT Bytes = MemberStorageBytes(Frame, Member);
				if (Bytes != 1 && Bytes != 2 && Bytes != 4 && Bytes != 8) return false;
				const asEBCInstr Write = Bytes == 1 ? asBC_WRTV1 : Bytes == 2 ? asBC_WRTV2 : Bytes == 8 ? asBC_WRTV8 : asBC_WRTV4;
				if (Frame.Builder->Emit(Write, MakeArrayView(&Source, 1)) != asEByteCodeImageStatus::Succeeded)
				{
					return false;
				}
				OutLocal = Right;
				return true;
			}
			auto* DestRef = dyn_cast<asCDeclRefExpr>(Target);
			if (!DestRef) return false;
			auto* DestVar = dyn_cast<asCVarDecl>(DestRef->GetDecl());
			if (DestVar && DestVar->GetResolvedQualType().IsReference())
			{
				int32 Slot = MAX_int32;
				if (const int32* Existing = Frame.Locals.Find(DestVar))
				{
					Slot = *Existing;
				}
				else if (Frame.Function)
				{
					Slot = ParameterLocal(*Frame.Function, DestVar->GetName());
					if (Slot != MAX_int32) Frame.Locals.Add(DestVar, Slot);
				}
				if (Slot == MAX_int32) return false;
				asSByteCodeOperand Pointer;
				Pointer.Kind = asEByteCodeOperandKind::Local;
				Pointer.Immediate = Slot;
				if (Frame.Builder->Emit(asBC_PshVPtr, MakeArrayView(&Pointer, 1)) != asEByteCodeImageStatus::Succeeded
					|| Frame.Builder->Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>()) != asEByteCodeImageStatus::Succeeded)
				{
					return false;
				}
				if (asCObjectType* Type = asEmitFindObjectType(Frame, DestVar->GetResolvedType());
					Type && (Type->flags & asOBJ_REF) && DestVar->GetResolvedQualType().IsHandle())
				{
					OutLocal = Right; return asEmitReferenceCopy(Frame, Type, Right);
				}
				asSByteCodeOperand Source;
				Source.Kind = asEByteCodeOperandKind::Local;
				Source.Immediate = Right;
				const asEPrimitiveType Primitive = PrimitiveOf(DestVar->GetResolvedType());
				const asUINT Bytes = NumericStorageBytes(Primitive == asEPrimitiveType::Invalid ? asEPrimitiveType::Int32 : Primitive);
				const asEBCInstr Write = Bytes == 1 ? asBC_WRTV1 : Bytes == 2 ? asBC_WRTV2 : Bytes == 8 ? asBC_WRTV8 : asBC_WRTV4;
				if (Frame.Builder->Emit(Write, MakeArrayView(&Source, 1)) != asEByteCodeImageStatus::Succeeded)
				{
					return false;
				}
				OutLocal = Right;
				return true;
			}
			if (const asCGlobalProperty* Global = DestRef->GetExternalGlobal() ? DestRef->GetExternalGlobal()
				: DestVar ? Frame.Globals.FindRef(DestVar->GetStableIdentity()) : nullptr)
			{
				asUINT GlobalSlot = 0;
				if (Frame.Builder->AddGlobalRequirement(*Global, GlobalSlot) != asEByteCodeImageStatus::Succeeded) return false;
				if (asCObjectType* Type = CastToObjectType(Global->type.GetTypeInfo()); Type && (Type->flags & asOBJ_REF))
				{
					if (!EmitGlobalAddress(Frame, *Global) || !asEmitReferenceCopy(Frame, Type, Right)) return false;
					OutLocal = Right; return true;
				}
				const int32 Bytes = Global->type.GetSizeOfVariableBytes();
				if (Bytes != 1 && Bytes != 2 && Bytes != 4 && Bytes != 8) return false;
				asSByteCodeOperand Address;
				Address.Kind = asEByteCodeOperandKind::GlobalSlot;
				Address.Slot = GlobalSlot;
				if (Frame.Builder->Emit(asBC_LDG, MakeArrayView(&Address, 1)) != asEByteCodeImageStatus::Succeeded) return false;
				const asEBCInstr Write = Bytes == 1 ? asBC_WRTV1 : Bytes == 2 ? asBC_WRTV2 : Bytes == 8 ? asBC_WRTV8 : asBC_WRTV4;
				if (!EmitLocalOperand(Frame, Write, Right)) return false;
				OutLocal = Right;
				return true;
			}

			int32 Dest = 0;
			if (!asEmitExpr(Frame, DestRef, Dest)) return false;
			OutLocal = Dest;
			if (asEmitCallableDecl(Frame, Binary->GetExpressionType(), Binary->GetRight()))
			{
				return EmitTwoLocal(Frame, asBC_ClonePtr, Dest, Right);
			}
			if (auto* Type = asEmitFindObjectType(Frame, DestRef->GetExpressionType());
				Type && (Type->flags & asOBJ_REF) && DestRef->GetExpressionQualType().IsHandle())
			{
				if (!EmitLocalOperand(Frame, asBC_LDV, Dest) || !asEmitReferenceCopy(Frame, Type, Right)) return false;
				return true;
			}
			return EmitTwoLocal(Frame, CopyVtoV(PrimitiveOf(Binary)), Dest, Right);
		}
		if (Binary->GetOperator() == asEBinaryOperator::LogicalAnd || Binary->GetOperator() == asEBinaryOperator::LogicalOr)
		{
			int32 Left = 0;
			if (!asEmitExpr(Frame, Binary->GetLeft(), Left)) return false;
			OutLocal = static_cast<int32>(Frame.AllocLocal());
			if (!EmitTwoLocal(Frame, asBC_CpyVtoV4, OutLocal, Left) || !EmitCpyToR4(Frame, Left)) return false;
			const asUINT SkipLabel = Frame.Builder->NewLabel();
			const asEBCInstr Skip = Binary->GetOperator() == asEBinaryOperator::LogicalAnd ? asBC_JZ : asBC_JNZ;
			if (!EmitJump(Frame, Skip, SkipLabel)) return false;
			const int32 RightLiveStart = Frame.LiveObjects.Num();
			int32 Right = 0;
			if (!asEmitExpr(Frame, Binary->GetRight(), Right)) return false;
			if (!EmitTwoLocal(Frame, asBC_CpyVtoV4, OutLocal, Right)
				|| !asEmitDestroyFrom(Frame, RightLiveStart)) return false;
			return Frame.Builder->BindLabel(SkipLabel) == asEByteCodeImageStatus::Succeeded;
		}
		int32 Left = 0;
		int32 Right = 0;
		if (!asEmitExpr(Frame, Binary->GetLeft(), Left) || !asEmitExpr(Frame, Binary->GetRight(), Right)) return false;
		bool bCompare = false;
		switch (Binary->GetOperator())
		{
		case asEBinaryOperator::Equal:
		case asEBinaryOperator::NotEqual:
		case asEBinaryOperator::Less:
		case asEBinaryOperator::LessEqual:
		case asEBinaryOperator::Greater:
		case asEBinaryOperator::GreaterEqual:
			bCompare = true; break;
		case asEBinaryOperator::Add:
		case asEBinaryOperator::Subtract:
		case asEBinaryOperator::Multiply:
		case asEBinaryOperator::Divide:
		case asEBinaryOperator::Modulo:
		case asEBinaryOperator::Power:
		case asEBinaryOperator::BitwiseOr:
		case asEBinaryOperator::BitwiseAnd:
		case asEBinaryOperator::BitwiseXor:
		case asEBinaryOperator::ShiftLeft:
		case asEBinaryOperator::ShiftRight:
		case asEBinaryOperator::ShiftRightArithmetic:
			break;
		default: return false;
		}
		if (bCompare)
		{
			asSByteCodeOperand Cmp[2];
			Cmp[0].Kind = asEByteCodeOperandKind::Local;
			Cmp[0].Immediate = static_cast<int64>(Left);
			Cmp[1].Kind = asEByteCodeOperandKind::Local;
			Cmp[1].Immediate = static_cast<int64>(Right);
			const bool bReferenceIdentity = Binary->GetLeft()->GetExpressionQualType().IsHandle()
				|| Binary->GetRight()->GetExpressionQualType().IsHandle()
				|| isa<asCNullPtrLiteral>(Binary->GetLeft()) || isa<asCNullPtrLiteral>(Binary->GetRight());
			const asEBCInstr Compare = bReferenceIdentity ? asBC_CmpPtr : CompareOpcode(PrimitiveOf(Binary->GetLeft()));
			if (Frame.Builder->Emit(Compare, MakeArrayView(Cmp, 2)) != asEByteCodeImageStatus::Succeeded) return false;
			asEBCInstr Test = asBC_TZ;
			switch (Binary->GetOperator())
			{
			case asEBinaryOperator::Equal: Test = asBC_TZ; break;
			case asEBinaryOperator::NotEqual: Test = asBC_TNZ; break;
			case asEBinaryOperator::Less: Test = asBC_TS; break;
			case asEBinaryOperator::LessEqual: Test = asBC_TNP; break;
			case asEBinaryOperator::Greater: Test = asBC_TP; break;
			case asEBinaryOperator::GreaterEqual: Test = asBC_TNS; break;
			default: break;
			}
			if (Frame.Builder->Emit(Test, TConstArrayView<asSByteCodeOperand>()) != asEByteCodeImageStatus::Succeeded) return false;
			OutLocal = Frame.AllocLocal();
			asSByteCodeOperand Copy;
			Copy.Kind = asEByteCodeOperandKind::Local;
			Copy.Immediate = static_cast<int64>(OutLocal);
			return Frame.Builder->Emit(asBC_CpyRtoV4, MakeArrayView(&Copy, 1)) == asEByteCodeImageStatus::Succeeded;
		}
		const asEPrimitiveType ResultPrimitive = PrimitiveOf(Binary);
		OutLocal = static_cast<int32>(Frame.AllocLocal(DwordWidth(ResultPrimitive)));
		return EmitThreeLocal(Frame, ArithOpcode(Binary->GetOperator(), ResultPrimitive), OutLocal, Left, Right);
	}
	return false;
}

END_AS_NAMESPACE
