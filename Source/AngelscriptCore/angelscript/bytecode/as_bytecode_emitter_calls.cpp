#include "as_bytecode_emitter_internal.h"
#include "as_bytecode_opcode.h"
#include "as_datatype.h"
#include "as_definitions.h"
#include "as_typeinfo.h"
#include "frontend/AST/as_type.h"
#include "frontend/Compile/as_compilation_session.h"

BEGIN_AS_NAMESPACE

namespace
{
	bool EmitLocal(asSByteCodeEmitFrame& Frame, asEBCInstr Opcode, int32 Local)
	{
		asSByteCodeOperand Operand;
		Operand.Kind = asEByteCodeOperandKind::Local;
		Operand.Immediate = Local;
		return Frame.Builder->Emit(Opcode, MakeArrayView(&Operand, 1)) == asEByteCodeImageStatus::Succeeded;
	}

	int32 ParameterSlot(asCScriptFunction& Function, const FString& Name);

	bool EmitWriteCallableField(asSByteCodeEmitFrame& Frame, asCExpr* Base, int32 HandlerLocal)
	{
		asCExpr* Unwrapped = Base;
		while (auto* Paren = dyn_cast<asCParenExpr>(Unwrapped))
		{
			Unwrapped = Paren->GetSubExpr();
		}
		auto* Field = dyn_cast<asCMemberExpr>(Unwrapped);
        if (!Field)
        {
            auto* Ref = dyn_cast<asCDeclRefExpr>(Unwrapped);
            auto* Var = Ref ? dyn_cast<asCVarDecl>(Ref->GetDecl()) : nullptr;
            if (Var && Var->GetKind() == asEDeclKind::ParmVar && Var->GetResolvedQualType().IsReference())
            {
                int32 Slot = MAX_int32;
                if (const int32* Found = Frame.Locals.Find(Var)) Slot = *Found;
                else if (Frame.Function) Slot = ParameterSlot(*Frame.Function, Var->GetName());
                if (Slot == MAX_int32 || !EmitLocal(Frame, asBC_PshVPtr, Slot)
                    || Frame.Builder->Emit(asBC_PopRPtr, {}) != asEByteCodeImageStatus::Succeeded) return false;
                return EmitLocal(Frame, asBC_WRTV8, HandlerLocal);
            }
            return true;
        }
        if (asCCallableType* Callable = asEmitNativeCallableType(Frame, Field->GetExpressionType()))
        {
            if (const int32* Address = Frame.CallableMemberAddresses.Find(Field))
            {
                if (!EmitLocal(Frame, asBC_PshVPtr, *Address)
                    || Frame.Builder->Emit(asBC_PopRPtr, {}) != asEByteCodeImageStatus::Succeeded) return false;
            }
            else if (!asEmitMemberAddress(Frame, Field)) return false;
            return asEmitNativeCallableStorage(Frame, *Callable, HandlerLocal, asBC_NativeCallableWrite);
        }
		if (!asEmitMemberAddress(Frame, Field)) return false;
		return EmitLocal(Frame, asBC_WRTV8, HandlerLocal);
	}

	asETypeModifiers ParameterFlags(const asCScriptFunction& Target, int32 Index)
	{
		if (Index < 0 || Index >= static_cast<int32>(Target.inOutFlags.GetLength()))
		{
			return asTM_NONE;
		}
		return Target.inOutFlags[Index];
	}

	bool ParameterIsReference(const asCScriptFunction& Target, int32 Index)
	{
		if (Index < 0 || Index >= static_cast<int32>(Target.parameterTypes.GetLength()))
		{
			return false;
		}
		return Target.parameterTypes[Index].IsReference() || ParameterFlags(Target, Index) != asTM_NONE;
	}

	bool ParameterPassesAsAddress(const asCScriptFunction& Target, int32 Index)
	{
		if (Index < 0 || Index >= static_cast<int32>(Target.parameterTypes.GetLength()))
		{
			return false;
		}
		const asCDataType& Type = Target.parameterTypes[Index];
		return Type.GetTypeInfo() != nullptr && !Type.IsEnumType() && !Type.IsObjectHandle() && !Type.IsCallableType();
	}

	asEBCInstr ValueArgumentPush(const asCDataType& Type)
	{
		// A handle is a pointer value, even though its storage width matches an integer.
		if (Type.IsObjectHandle() || Type.IsCallableType()) return asBC_PshVPtr;
		return Type.GetSizeOnStackDWords() >= 2 ? asBC_PshV8 : asBC_PshV4;
	}

	bool EmitActualTypeId(asSByteCodeEmitFrame& Frame, asCExpr* Argument)
	{
		const asCQualType Actual = Argument->GetExpressionQualType();
		if (const auto* Builtin = dyn_cast<asCBuiltinType>(Actual.GetType()))
		{
			int32 TypeId = 0;
			switch (Builtin->GetPrimitive())
			{
			case asEPrimitiveType::Bool: TypeId = asTYPEID_BOOL; break;
			case asEPrimitiveType::Int8: TypeId = asTYPEID_INT8; break;
			case asEPrimitiveType::Int16: TypeId = asTYPEID_INT16; break;
			case asEPrimitiveType::Int32: TypeId = asTYPEID_INT32; break;
			case asEPrimitiveType::Int64: TypeId = asTYPEID_INT64; break;
			case asEPrimitiveType::UInt8: TypeId = asTYPEID_UINT8; break;
			case asEPrimitiveType::UInt16: TypeId = asTYPEID_UINT16; break;
			case asEPrimitiveType::UInt32: TypeId = asTYPEID_UINT32; break;
			case asEPrimitiveType::UInt64: TypeId = asTYPEID_UINT64; break;
			case asEPrimitiveType::Float32: TypeId = asTYPEID_FLOAT32; break;
			case asEPrimitiveType::Float64: TypeId = asTYPEID_FLOAT64; break;
			default: return false;
			}
			asSByteCodeOperand Value; Value.Kind = asEByteCodeOperandKind::ImmediateS32; Value.Immediate = TypeId;
			return Frame.Builder->Emit(asBC_PshC4, MakeArrayView(&Value, 1)) == asEByteCodeImageStatus::Succeeded;
		}
		asSStableKey Key;
		if (const auto* Nominal = dyn_cast<asCNominalType>(Actual.GetType())) Key = Nominal->GetDeclarationIdentity();
		else if (const auto* Generic = dyn_cast<asCGenericType>(Actual.GetType())) Key = Generic->GetStableIdentity();
		asCTypeInfo* Type = Frame.TypeInfos.FindRef(Key); if (!Type) return false;
		asUINT Slot = 0;
		if (Frame.Builder->AddTypeRequirement(*Type, Slot) != asEByteCodeImageStatus::Succeeded) return false;
		asSByteCodeOperand Values[2]; Values[0].Kind = asEByteCodeOperandKind::TypeSlot; Values[0].Slot = Slot;
		Values[1].Kind = asEByteCodeOperandKind::ImmediateS32;
		Values[1].Immediate = Actual.IsHandle() ? asTYPEID_OBJHANDLE | (Actual.IsConst() ? asTYPEID_HANDLETOCONST : 0) : 0;
		return Frame.Builder->Emit(asBC_TYPEID, MakeArrayView(Values, 2)) == asEByteCodeImageStatus::Succeeded;
	}

	bool ParameterNeedsAddress(const asCScriptFunction& Target, int32 Index)
	{
		return ParameterIsReference(Target, Index) || ParameterPassesAsAddress(Target, Index);
	}

	asCExpr* Unwrap(asCExpr* Expr)
	{
		while (auto* Paren = dyn_cast<asCParenExpr>(Expr))
		{
			Expr = Paren->GetSubExpr();
		}
		return Expr;
	}

	int32 ParameterSlot(asCScriptFunction& Function, const FString& Name)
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

	bool StoreRegisterPointer(asSByteCodeEmitFrame& Frame, int32& OutLocal)
	{
		OutLocal = static_cast<int32>(Frame.AllocLocal(2));
		asSByteCodeOperand Dest;
		Dest.Kind = asEByteCodeOperandKind::Local;
		Dest.Immediate = OutLocal;
		return Frame.Builder->Emit(asBC_CpyRtoV8, MakeArrayView(&Dest, 1)) == asEByteCodeImageStatus::Succeeded;
	}

	bool EmitRefArgument(asSByteCodeEmitFrame& Frame, asCExpr* Expr, int32& OutLocal, bool& bPointerValue)
	{
		Expr = Unwrap(Expr);
		bPointerValue = false;
		if (auto* Unary = dyn_cast<asCUnaryOperator>(Expr); Unary
			&& (Unary->GetOperator() == asEUnaryOperator::PreIncrement || Unary->GetOperator() == asEUnaryOperator::PreDecrement))
		{
			int32 Value = 0;
			if (!asEmitNumericUpdate(Frame, Unary, Value, &OutLocal)) return false;
			bPointerValue = true;
			return true;
		}
        if (auto* Member = dyn_cast<asCMemberExpr>(Expr))
        {
            if (asEmitNativeCallableType(Frame, Member->GetExpressionType())
                || asEmitNativeReferenceType(Frame, Member->GetExpressionType()))
                return asEmitExpr(Frame, Member, OutLocal);
			if (!asEmitMemberAddress(Frame, Member) || !StoreRegisterPointer(Frame, OutLocal))
			{
				return false;
			}
			bPointerValue = true;
			return true;
		}
		if (auto* DeclRef = dyn_cast<asCDeclRefExpr>(Expr))
		{
			const auto* GlobalVariable = dyn_cast<asCVarDecl>(DeclRef->GetDecl());
			if (const auto* Global = DeclRef->GetExternalGlobal() ? DeclRef->GetExternalGlobal()
				: GlobalVariable ? Frame.Globals.FindRef(GlobalVariable->GetStableIdentity()) : nullptr)
			{
				asUINT Slot = 0;
				if (Frame.Builder->AddGlobalRequirement(*Global, Slot) != asEByteCodeImageStatus::Succeeded) return false;
				asSByteCodeOperand Address; Address.Kind = asEByteCodeOperandKind::GlobalSlot; Address.Slot = Slot;
				if (Frame.Builder->Emit(asBC_LDG, MakeArrayView(&Address, 1)) != asEByteCodeImageStatus::Succeeded
					|| !StoreRegisterPointer(Frame, OutLocal)) return false;
				bPointerValue = true;
				return true;
			}
			if (auto* Var = dyn_cast<asCVarDecl>(DeclRef->GetDecl()))
			{
				if (Var->GetKind() == asEDeclKind::ParmVar && Var->GetResolvedQualType().IsReference())
				{
					int32 Slot = MAX_int32;
					if (const int32* Existing = Frame.Locals.Find(Var))
					{
						Slot = *Existing;
					}
					else if (Frame.Function)
					{
						Slot = ParameterSlot(*Frame.Function, Var->GetName());
						if (Slot != MAX_int32)
						{
							Frame.Locals.Add(Var, Slot);
						}
					}
					if (Slot == MAX_int32)
					{
						return false;
					}
					OutLocal = Slot;
					bPointerValue = true;
					return true;
				}
			}
		}
		if ((isa<asCCallExpr>(Expr) || isa<asCArraySubscriptExpr>(Expr))
			&& Expr->GetExpressionQualType().IsReference())
		{
			if (!asEmitCall(Frame, Expr, OutLocal)) return false;
			if (Frame.NativeReferenceAddresses.Contains(Expr))
			{
				auto* Type = asEmitNativeReferenceType(Frame, Expr->GetExpressionType());
				if (!Type || !EmitLocal(Frame, asBC_PshVPtr, OutLocal)
					|| Frame.Builder->Emit(asBC_PopRPtr, {}) != asEByteCodeImageStatus::Succeeded) return false;
				OutLocal = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
				return asEmitNativeReferenceStorage(Frame, *Type, OutLocal, asBC_NativeReferenceRead);
			}
			bPointerValue = true;
			return true;
		}
		if (!asEmitExpr(Frame, Expr, OutLocal))
		{
			return false;
		}
		// A handle local contains the object pointer. A reference/out argument
		// needs the address of that pointer cell, including when its value is null.
		bPointerValue = !Expr->GetExpressionQualType().IsHandle() && Frame.PointerValueLocals.Contains(OutLocal);
		return true;
	}

	asCExpr* UnwrapTyped(asCExpr* Expr)
	{
		for (;;)
		{
			Expr = Unwrap(Expr);
			if (auto* Cast = dyn_cast<asCImplicitCastExpr>(Expr))
			{
				Expr = Cast->GetOperand();
				continue;
			}
			return Expr;
		}
	}

	asCScriptFunction* FindCallPtrSignature(asSByteCodeEmitFrame& Frame, asCExpr* Callee)
	{
		if (!Frame.Session || !Callee)
		{
			return nullptr;
		}
		asCType* Type = Callee->GetExpressionType();
		if (!Type)
		{
			if (asCExpr* Inner = UnwrapTyped(Callee))
			{
				Type = Inner->GetExpressionType();
			}
		}
		if (!Type)
		{
			return nullptr;
		}
		const asCDefinitions* Set = Frame.Session->GetFrozenDefinitions();
		if (const asCNominalType* Nominal = dyn_cast<asCNominalType>(Type))
		{
			if (const asCCallableTypeDecl* Decl = dyn_cast<asCCallableTypeDecl>(
				Frame.Session->FindNominalDeclaration(Nominal->GetDeclarationIdentity())))
			{
				if (Set)
				{
					if (asCTypeInfo* Info = Set->FindType(Decl->GetStableIdentity()))
					{
						if (asCCallableType* Callable = CastToCallableType(Info))
						{
							return static_cast<asCScriptFunction*>(Callable->GetCallableSignature());
						}
					}
				}
				if (asCFunctionType* Signature = Decl->GetResolvedSignature())
				{
					if (Set)
					{
						if (asCScriptFunction* Function = Set->FindFunction(Signature->GetStableIdentity()))
						{
							return Function;
						}
					}
					return Frame.Functions.FindRef(Signature->GetStableIdentity());
				}
			}
			if (Set)
			{
				if (asCTypeInfo* Info = Set->FindType(Nominal->GetDeclarationIdentity()))
				{
					if (asCCallableType* Callable = CastToCallableType(Info))
					{
						return static_cast<asCScriptFunction*>(Callable->GetCallableSignature());
					}
				}
			}
		}
		if (const asCFunctionType* FunctionType = dyn_cast<asCFunctionType>(Type))
		{
			if (Set)
			{
				if (asCScriptFunction* Function = Set->FindFunction(FunctionType->GetStableIdentity()))
				{
					return Function;
				}
			}
			return Frame.Functions.FindRef(FunctionType->GetStableIdentity());
		}
		return nullptr;
	}
}

bool asEmitConstructorCall(asSByteCodeEmitFrame& Frame, asCScriptFunction& Constructor, TConstArrayView<asCExpr*> Arguments, int32 Destination)
{
 if (Constructor.GetDeclarationKind() != asEFunctionIdentityKind::Constructor || Constructor.GetParamCount() != static_cast<asUINT>(Arguments.Num())) return false;
 TArray<int32> Locals; TArray<uint8> Pointers; TArray<int32> OwnedArguments;
 Locals.SetNum(Arguments.Num()); Pointers.SetNumZeroed(Arguments.Num());
 for (int32 Index = Arguments.Num() - 1; Index >= 0; --Index)
 {
  bool Pointer = false;
  if (ParameterNeedsAddress(Constructor, Index)) { if (!EmitRefArgument(Frame, Arguments[Index], Locals[Index], Pointer)) return false; Pointers[Index] = Pointer; }
  else if (!asEmitExpr(Frame, Arguments[Index], Locals[Index])) return false;
  const auto& Parameter = Constructor.parameterTypes[Index];
  asCObjectType* Type = CastToObjectType(Parameter.GetTypeInfo());
  if (!ParameterIsReference(Constructor, Index) && Type && (Type->flags & asOBJ_VALUE)
   && !(Type->flags & asOBJ_SCRIPT_OBJECT) && !Parameter.IsObjectHandle())
  {
   if (!Pointers[Index]) return false;
   const int32 Copy = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
   asUINT TypeSlot = 0;
   if (!EmitLocal(Frame, asBC_PSF, Copy) || Frame.Builder->AddTypeRequirement(*Type, TypeSlot) != asEByteCodeImageStatus::Succeeded) return false;
   asSByteCodeOperand Allocation[2];
   Allocation[0].Kind = asEByteCodeOperandKind::TypeSlot; Allocation[0].Slot = TypeSlot;
   Allocation[1].Kind = asEByteCodeOperandKind::ImmediateS32; Allocation[1].Immediate = 0;
   if (Frame.Builder->Emit(asBC_ALLOC, MakeArrayView(Allocation, 2)) != asEByteCodeImageStatus::Succeeded
    || !asEmitNativeValueCopy(Frame, Type, Copy, Locals[Index], true) || !asEmitNoteLiveObject(Frame, Copy, Type)) return false;
   Frame.PointerValueLocals.Add(Copy); Locals[Index] = Copy; Pointers[Index] = 1; OwnedArguments.Add(Copy);
  }
 }
 for (int32 Index = Arguments.Num() - 1; Index >= 0; --Index)
 {
  const asEBCInstr Push = ParameterNeedsAddress(Constructor, Index) ? (Pointers[Index] ? asBC_PshVPtr : asBC_PSF)
   : ValueArgumentPush(Constructor.parameterTypes[Index]);
  if (!EmitLocal(Frame, Push, Locals[Index])) return false;
 }
 asUINT Slot = 0;
 if (!EmitLocal(Frame, asBC_PshVPtr, Destination) || Frame.Builder->AddFunctionRequirement(Constructor, Slot) != asEByteCodeImageStatus::Succeeded) return false;
 for (int32 Local : OwnedArguments)
 {
  if (!EmitLocal(Frame, asBC_ClrVPtr, Local)) return false;
  Frame.LiveObjects.RemoveAll([Local](const auto& Object) { return Object.Key == Local; });
 }
 asSByteCodeOperand Function; Function.Kind = asEByteCodeOperandKind::FunctionSlot; Function.Slot = Slot;
 return Frame.Builder->Emit(Constructor.funcType == asFUNC_SYSTEM ? asBC_CALLSYS : asBC_CALL, MakeArrayView(&Function, 1)) == asEByteCodeImageStatus::Succeeded;
}

bool asEmitCall(asSByteCodeEmitFrame& Frame, asCExpr* Expression, int32& OutLocal)
{
	if (!Frame.Builder || !Expression) return false;
	auto* Call = dyn_cast<asCCallExpr>(Expression);
	auto* Subscript = dyn_cast<asCArraySubscriptExpr>(Expression);
	if (!Call && !Subscript) return false;
	asCExpr* CalleeExpr = Call ? Call->GetCallee() : nullptr;
	asCScriptFunction* Target = nullptr;
	int32 ThisLocal = MAX_int32;
	bool bThisPointerValue = true;
	int32 IndirectLocal = MAX_int32;
	if (Subscript)
	{
		const auto* Operator = Subscript->GetOperatorFunction();
		Target = Operator ? Frame.Functions.FindRef(Operator->GetStableIdentity()) : nullptr;
		if (!Target || !Target->objectType) return false;
		if ((Target->objectType->flags & asOBJ_VALUE) != 0)
		{
			if (!EmitRefArgument(Frame, Subscript->GetBase(), ThisLocal, bThisPointerValue)) return false;
		}
		else if (!asEmitExpr(Frame, Subscript->GetBase(), ThisLocal)) return false;
	}
	else if (auto* Member = dyn_cast<asCMemberExpr>(CalleeExpr))
	{
		Target = Member->GetExternalFunction();
		if (!Target && !Member->GetExternalIdentity().IsZero())
		{
			Target = Frame.Functions.FindRef(Member->GetExternalIdentity());
			if (!Target)
			{
				Frame.FailureDetail = TEXT("missing-native-template-call:") + Member->GetExternalName() + TEXT(":") + Member->GetExternalIdentity().ToHexString();
				for (const auto& Pair : Frame.Functions)
					if (Pair.Value && UTF8_TO_TCHAR(Pair.Value->GetName()) == Member->GetExternalName())
						Frame.FailureDetail += TEXT(":candidate=") + Pair.Key.ToHexString();
				return false;
			}
		}
		if (asEmitCallableDecl(Frame, Member->GetBase() ? Member->GetBase()->GetExpressionType() : nullptr))
		{
			const FString& Operation = Call->GetCallableOperation();
			if (Operation == TEXT("IsBound"))
			{
				int32 HandlerLocal = 0;
				if (!asEmitExpr(Frame, Member->GetBase(), HandlerLocal)) return false;
				if (!EmitLocal(Frame, asBC_CallableIsBound, HandlerLocal)) return false;
				if (Frame.Builder->Emit(asBC_TNZ, TConstArrayView<asSByteCodeOperand>()) != asEByteCodeImageStatus::Succeeded)
					return false;
				OutLocal = static_cast<int32>(Frame.AllocLocal());
				return EmitLocal(Frame, asBC_CpyRtoV4, OutLocal);
			}
			if (Operation == TEXT("BindUFunction") || Operation == TEXT("AddDynamic"))
			{
				if (Call->GetArguments().Num() != 2) return false;
				int32 HandlerLocal = 0;
				if (!asEmitExpr(Frame, Member->GetBase(), HandlerLocal)) return false;
				asUINT PayloadDwords = 0;
				for (int32 Index = 1; Index >= 0; --Index)
				{
					int32 ArgLocal = 0;
					if (!asEmitExpr(Frame, Call->GetArguments()[Index], ArgLocal)) return false;
					if (Index == 1 && Frame.PointerValueLocals.Contains(ArgLocal))
					{
						// Dynamic binding captures the FName value in its existing inline payload.
						if (!EmitLocal(Frame, asBC_PshVPtr, ArgLocal)
							|| Frame.Builder->Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>()) != asEByteCodeImageStatus::Succeeded) return false;
						ArgLocal = static_cast<int32>(Frame.AllocLocal(2));
						if (!EmitLocal(Frame, asBC_RDR8, ArgLocal)) return false;
					}
					const int32 Width = (Index == 0) ? AS_PTR_SIZE : 2;
					const asEBCInstr Push = Width == 2 ? asBC_PshV8 : asBC_PshV4;
					if (!EmitLocal(Frame, Push, ArgLocal)) return false;
					PayloadDwords += static_cast<asUINT>(Width);
				}
				if (Frame.Builder->Emit(asBC_PshNull, TConstArrayView<asSByteCodeOperand>()) != asEByteCodeImageStatus::Succeeded)
					return false;
				if (Frame.Builder->Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>()) != asEByteCodeImageStatus::Succeeded)
					return false;
				asSByteCodeOperand Count;
				Count.Kind = asEByteCodeOperandKind::ImmediateS16;
				Count.Immediate = static_cast<int32>(PayloadDwords);
				if (Frame.Builder->Emit(asBC_BindPtr, MakeArrayView(&Count, 1)) != asEByteCodeImageStatus::Succeeded)
					return false;
				asSByteCodeOperand Dest;
				Dest.Kind = asEByteCodeOperandKind::Local;
				Dest.Immediate = HandlerLocal;
				const bool bAdd = Operation == TEXT("AddDynamic");
				const asEBCInstr Store = bAdd ? asBC_AddPtr : asBC_CpyRtoV8;
				if (Frame.Builder->Emit(Store, MakeArrayView(&Dest, 1)) != asEByteCodeImageStatus::Succeeded)
					return false;
				if (bAdd)
				{
					OutLocal = static_cast<int32>(Frame.AllocLocal(2));
					if (!EmitLocal(Frame, asBC_CpyRtoV8, OutLocal)) return false;
					return EmitWriteCallableField(Frame, Member->GetBase(), HandlerLocal);
				}
				OutLocal = 0;
				return EmitWriteCallableField(Frame, Member->GetBase(), HandlerLocal);
			}
			if (Operation == TEXT("Remove") || Operation == TEXT("Clear") || Operation == TEXT("RemoveAll"))
			{
				int32 HandlerLocal = 0;
				if (!asEmitExpr(Frame, Member->GetBase(), HandlerLocal)) return false;
				if (Operation == TEXT("Remove"))
				{
					if (Call->GetArguments().Num() != 1) return false;
					int32 HandleLocal = 0;
					if (!asEmitExpr(Frame, Call->GetArguments()[0], HandleLocal)) return false;
					asSByteCodeOperand HandleOp;
					HandleOp.Kind = asEByteCodeOperandKind::Local;
					HandleOp.Immediate = HandleLocal;
					if (Frame.Builder->Emit(asBC_CpyVtoR8, MakeArrayView(&HandleOp, 1)) != asEByteCodeImageStatus::Succeeded)
						return false;
					asSByteCodeOperand Dest;
					Dest.Kind = asEByteCodeOperandKind::Local;
					Dest.Immediate = HandlerLocal;
					if (Frame.Builder->Emit(asBC_RemovePtr, MakeArrayView(&Dest, 1)) != asEByteCodeImageStatus::Succeeded)
						return false;
				}
				else
				{
					asSByteCodeOperand Dest;
					Dest.Kind = asEByteCodeOperandKind::Local;
					Dest.Immediate = HandlerLocal;
					if (Frame.Builder->Emit(asBC_ClearPtr, MakeArrayView(&Dest, 1)) != asEByteCodeImageStatus::Succeeded)
						return false;
				}
				OutLocal = 0;
				return EmitWriteCallableField(Frame, Member->GetBase(), HandlerLocal);
			}
		}
		if (auto* FunctionDecl = dyn_cast<asCFunctionDecl>(Member->GetMember()))
		{
			if (asEmitCallableDecl(Frame, Member->GetBase() ? Member->GetBase()->GetExpressionType() : nullptr))
			{
				int32 HandlerLocal = 0;
				if (!asEmitExpr(Frame, Member->GetBase(), HandlerLocal)) return false;
				asCScriptFunction* Selected = Frame.Functions.FindRef(FunctionDecl->GetStableIdentity());
				if (!Selected) return false;
				asUINT Slot = 0;
				if (Frame.Builder->AddFunctionRequirement(*Selected, Slot) != asEByteCodeImageStatus::Succeeded) return false;
				asSByteCodeOperand FuncOp;
				FuncOp.Kind = asEByteCodeOperandKind::FunctionSlot;
				FuncOp.Slot = Slot;
				if (Frame.Builder->Emit(asBC_FuncPtr, MakeArrayView(&FuncOp, 1)) != asEByteCodeImageStatus::Succeeded) return false;
				if (Frame.Builder->Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>()) != asEByteCodeImageStatus::Succeeded) return false;
				const int32 FunctionLocal = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
				if (!EmitLocal(Frame, asBC_CpyRtoV8, FunctionLocal)) return false;
				const TConstArrayView<asCExpr*> Payloads = Call->GetArguments();
				asUINT PayloadDwords = 0;
				for (int32 Index = Payloads.Num() - 1; Index >= 0; --Index)
				{
					int32 PayloadLocal = 0;
					if (!asEmitExpr(Frame, Payloads[Index], PayloadLocal)) return false;
					int32 Width = 1;
					if (const asCQualType Type = Payloads[Index]->GetExpressionQualType(); Type.IsValid())
					{
						if (Type.IsReference() || Type.IsHandle() || asEmitCallableDecl(Frame, Type.GetType()))
						{
							Width = AS_PTR_SIZE;
						}
						else if (const auto* Builtin = dyn_cast<asCBuiltinType>(Type.GetType()))
						{
							const asEPrimitiveType Primitive = Builtin->GetPrimitive();
							Width = (Primitive == asEPrimitiveType::Float64
								|| Primitive == asEPrimitiveType::Int64
								|| Primitive == asEPrimitiveType::UInt64) ? 2 : 1;
						}
					}
					const asEBCInstr Push = Width == 2 ? asBC_PshV8 : asBC_PshV4;
					if (!EmitLocal(Frame, Push, PayloadLocal)) return false;
					PayloadDwords += static_cast<asUINT>(Width);
				}
				if (!EmitLocal(Frame, asBC_CpyVtoR8, FunctionLocal)) return false;
				if (PayloadDwords > 0)
				{
					asSByteCodeOperand Count;
					Count.Kind = asEByteCodeOperandKind::ImmediateS16;
					Count.Immediate = static_cast<int32>(PayloadDwords);
					if (Frame.Builder->Emit(asBC_BindPtr, MakeArrayView(&Count, 1)) != asEByteCodeImageStatus::Succeeded) return false;
				}
				asSByteCodeOperand Dest;
				Dest.Kind = asEByteCodeOperandKind::Local;
				Dest.Immediate = HandlerLocal;
				const bool bAdd = Call->GetCallableOperation() == TEXT("Add");
				const asEBCInstr Store = bAdd ? asBC_AddPtr : asBC_CpyRtoV8;
				if (Frame.Builder->Emit(Store, MakeArrayView(&Dest, 1)) != asEByteCodeImageStatus::Succeeded) return false;
				if (bAdd)
				{
					OutLocal = static_cast<int32>(Frame.AllocLocal(2));
					if (!EmitLocal(Frame, asBC_CpyRtoV8, OutLocal)) return false;
					return EmitWriteCallableField(Frame, Member->GetBase(), HandlerLocal);
				}
				OutLocal = 0;
				return EmitWriteCallableField(Frame, Member->GetBase(), HandlerLocal);
			}
			Target = Frame.Functions.FindRef(FunctionDecl->GetStableIdentity());
		}
		if (asEmitCallableDecl(Frame, Member->GetExpressionType())
			|| asEmitCallableDecl(Frame, CalleeExpr->GetExpressionType()))
		{
			// Callable field / value invoke uses CallPtr. Do not emit a this pointer.
		}
		else if (Target && Target->objectType && (Target->objectType->flags & asOBJ_VALUE) != 0)
		{
			if (!EmitRefArgument(Frame, Member->GetBase(), ThisLocal, bThisPointerValue)) { Frame.FailureDetail = TEXT("call-receiver-address:") + Member->GetExternalName(); return false; }
		}
		else if (!asEmitExpr(Frame, Member->GetBase(), ThisLocal))
		{
			return false;
		}
	}
	else if (auto* Ref = dyn_cast<asCDeclRefExpr>(CalleeExpr))
	{
		Target = Ref->GetExternalFunction();
		if (!Target && !Ref->GetExternalIdentity().IsZero()) Target = Frame.Functions.FindRef(Ref->GetExternalIdentity());
		if (!Target)
		{
			if (auto* FunctionDecl = dyn_cast<asCFunctionDecl>(Ref->GetDecl()))
			{
				Target = Frame.Functions.FindRef(FunctionDecl->GetStableIdentity());
			}
		}
	}
	if (!Target)
	{
		Target = FindCallPtrSignature(Frame, CalleeExpr);
		if (!Target || !asEmitExpr(Frame, CalleeExpr, IndirectLocal)) return false;
	}
	asUINT Slot = 0;
	if (Frame.Builder->AddFunctionRequirement(*Target, Slot) != asEByteCodeImageStatus::Succeeded) { Frame.FailureDetail = TEXT("call-requirement:") + FString(UTF8_TO_TCHAR(Target->GetName())); return false; }
    // A returned object handle owns one reference. Initialize its typed slot
    // before a possibly throwing call, including a skipped nullable invoke.
    auto* HandleResultType=Target->returnType.IsObjectHandle()&&!Target->returnType.IsReference()
        ?CastToObjectType(Target->returnType.GetTypeInfo()):nullptr;
    int32 HandleResultLocal=MAX_int32;
    if(HandleResultType)
    {
        HandleResultLocal=static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
        if(!asEmitInitHandle(Frame,HandleResultLocal,HandleResultType,false)) return false;
    }
	asUINT SkipUnbound = 0;
	if (Call && Call->GetCallableOperation() == TEXT("ExecuteIfBound") && IndirectLocal != MAX_int32)
	{
		if (!EmitLocal(Frame, asBC_CallableIsBound, IndirectLocal)) return false;
		SkipUnbound = Frame.Builder->NewLabel();
		asSByteCodeOperand JumpSkip;
		JumpSkip.Kind = asEByteCodeOperandKind::Label;
		JumpSkip.Label = SkipUnbound;
		if (Frame.Builder->Emit(asBC_JZ, MakeArrayView(&JumpSkip, 1)) != asEByteCodeImageStatus::Succeeded)
			return false;
	}
	const bool bReturnOnStack = Target->DoesReturnOnStack();
	asCObjectType* ReturnType = bReturnOnStack ? CastToObjectType(Target->returnType.GetTypeInfo()) : nullptr;
	int32 ReturnLocal = MAX_int32;
	if (bReturnOnStack)
	{
		if (!ReturnType || SkipUnbound != 0 || !(ReturnType->flags & asOBJ_VALUE)) return false;
		ReturnLocal = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
		asUINT TypeSlot = 0;
		if (!EmitLocal(Frame, asBC_PSF, ReturnLocal) || Frame.Builder->AddTypeRequirement(*ReturnType, TypeSlot) != asEByteCodeImageStatus::Succeeded) return false;
		asSByteCodeOperand Allocation[2];
		Allocation[0].Kind = asEByteCodeOperandKind::TypeSlot; Allocation[0].Slot = TypeSlot;
		Allocation[1].Kind = asEByteCodeOperandKind::ImmediateS32; Allocation[1].Immediate = 0;
		if (Frame.Builder->Emit(asBC_ALLOC, MakeArrayView(Allocation, 2)) != asEByteCodeImageStatus::Succeeded) return false;
		Frame.PointerValueLocals.Add(ReturnLocal);
	}
	const TConstArrayView<asCExpr*> Arguments = Call ? Call->GetArguments() : Subscript->GetArguments();
	TArray<int32> ArgLocals;
	TArray<uint8> ArgPointerValue;
	ArgLocals.SetNum(Arguments.Num());
	ArgPointerValue.SetNumZeroed(Arguments.Num());
	struct FNativeReferenceArgument
	{
		int32 Index;
		int32 Address;
		int32 ValuePointer;
		asCObjectType* Type;
	};
	TArray<FNativeReferenceArgument> NativeReferenceArguments;
    auto WriteCallableReferences = [&]() -> bool
    {
		for (const auto& Argument : NativeReferenceArguments)
		{
			// Read-only inputs can point into an array that the call reallocates.
			if (ParameterFlags(*Target, Argument.Index) == asTM_INREF) continue;
			const int32 Value = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
			if (!EmitLocal(Frame, asBC_PshVPtr, Argument.ValuePointer)
				|| Frame.Builder->Emit(asBC_PopRPtr, {}) != asEByteCodeImageStatus::Succeeded
				|| !EmitLocal(Frame, asBC_RDR8, Value)
				|| !EmitLocal(Frame, asBC_PshVPtr, Argument.Address)
				|| Frame.Builder->Emit(asBC_PopRPtr, {}) != asEByteCodeImageStatus::Succeeded
				|| !asEmitNativeReferenceStorage(Frame, *Argument.Type, Value, asBC_NativeReferenceWrite)) return false;
		}
        for (int32 Index = 0; Index < Arguments.Num(); ++Index)
        {
            if (!ParameterIsReference(*Target, Index)) continue;
            auto* Member = dyn_cast<asCMemberExpr>(Unwrap(Arguments[Index]));
            auto* Type = Member ? asEmitNativeCallableType(Frame, Member->GetExpressionType()) : nullptr;
            if (!Type) continue;
            const int32* Address = Frame.CallableMemberAddresses.Find(Member);
            if (!Address || !EmitLocal(Frame, asBC_PshVPtr, *Address)
                || Frame.Builder->Emit(asBC_PopRPtr, {}) != asEByteCodeImageStatus::Succeeded
                || !asEmitNativeCallableStorage(Frame, *Type, ArgLocals[Index], asBC_NativeCallableWrite)) return false;
        }
        return true;
    };
	TArray<int32> OwnedArguments;
	for (int32 Index = Arguments.Num() - 1; Index >= 0; --Index)
	{
		if (ParameterNeedsAddress(*Target, Index))
		{
			bool bPointerValue = false;
			if (!EmitRefArgument(Frame, Arguments[Index], ArgLocals[Index], bPointerValue)) { Frame.FailureDetail = TEXT("call-argument-address:") + FString(UTF8_TO_TCHAR(Target->GetName())); return false; }
			ArgPointerValue[Index] = bPointerValue ? 1 : 0;
		}
		else if (!asEmitExpr(Frame, Arguments[Index], ArgLocals[Index]))
		{
			return false;
		}
		if (!ParameterIsReference(*Target, Index) && Index < static_cast<int32>(Target->parameterTypes.GetLength()))
		{
			const auto& Parameter = Target->parameterTypes[Index];
            if (Parameter.IsCallableType())
            {
                const int32 Copy = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
                asSByteCodeOperand Operands[2];
                Operands[0].Kind = asEByteCodeOperandKind::Local; Operands[0].Immediate = Copy;
                Operands[1].Kind = asEByteCodeOperandKind::Local; Operands[1].Immediate = ArgLocals[Index];
                if (Frame.Builder->Emit(asBC_ClonePtr, MakeArrayView(Operands, 2)) != asEByteCodeImageStatus::Succeeded) return false;
                ArgLocals[Index] = Copy;
            }
			asCObjectType* Type = CastToObjectType(Parameter.GetTypeInfo());
			if (Type && (Type->flags & asOBJ_VALUE) && !(Type->flags & asOBJ_SCRIPT_OBJECT) && !Parameter.IsObjectHandle())
			{
				if (!ArgPointerValue[Index]) return false;
				const int32 Copy = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
				asUINT TypeSlot = 0;
				if (!EmitLocal(Frame, asBC_PSF, Copy) || Frame.Builder->AddTypeRequirement(*Type, TypeSlot) != asEByteCodeImageStatus::Succeeded) return false;
				asSByteCodeOperand Allocation[2];
				Allocation[0].Kind = asEByteCodeOperandKind::TypeSlot; Allocation[0].Slot = TypeSlot;
				Allocation[1].Kind = asEByteCodeOperandKind::ImmediateS32; Allocation[1].Immediate = 0;
				if (Frame.Builder->Emit(asBC_ALLOC, MakeArrayView(Allocation, 2)) != asEByteCodeImageStatus::Succeeded
					|| !asEmitNativeValueCopy(Frame, Type, Copy, ArgLocals[Index], true) || !asEmitNoteLiveObject(Frame, Copy, Type)) return false;
				Frame.PointerValueLocals.Add(Copy);
				ArgLocals[Index] = Copy; ArgPointerValue[Index] = 1;
				OwnedArguments.Add(Copy);
			}
		}
	}
	for (int32 Index = Arguments.Num() - 1; Index >= 0; --Index)
	{
		if (!ParameterIsReference(*Target, Index)) continue;
		asCExpr* Argument = Unwrap(Arguments[Index]);
		auto* Type = asEmitNativeReferenceType(Frame, Argument->GetExpressionType());
		const int32* Address = Frame.NativeReferenceAddresses.Find(Argument);
		if (!Type || !Address || ArgPointerValue[Index]) continue;
		const int32 Pointer = static_cast<int32>(Frame.AllocLocal(AS_PTR_SIZE));
		if (!EmitLocal(Frame, asBC_PSF, ArgLocals[Index])
			|| Frame.Builder->Emit(asBC_PopRPtr, {}) != asEByteCodeImageStatus::Succeeded
			|| !EmitLocal(Frame, asBC_CpyRtoV8, Pointer)) return false;
		// Distinct syntax can name the same native field or element at runtime.
		// Pass the same VM pointer cell for aliases so writes are visible in-call.
		for (const auto& Previous : NativeReferenceArguments)
		{
			if (Previous.Type != Type) continue;
			asSByteCodeOperand Compare[2];
			Compare[0].Kind = asEByteCodeOperandKind::Local; Compare[0].Immediate = *Address;
			Compare[1].Kind = asEByteCodeOperandKind::Local; Compare[1].Immediate = Previous.Address;
			const asUINT Different = Frame.Builder->NewLabel();
			asSByteCodeOperand Jump; Jump.Kind = asEByteCodeOperandKind::Label; Jump.Label = Different;
			asSByteCodeOperand Copy[2];
			Copy[0].Kind = asEByteCodeOperandKind::Local; Copy[0].Immediate = Pointer;
			Copy[1].Kind = asEByteCodeOperandKind::Local; Copy[1].Immediate = Previous.ValuePointer;
			if (Frame.Builder->Emit(asBC_CmpPtr, MakeArrayView(Compare, 2)) != asEByteCodeImageStatus::Succeeded
				|| Frame.Builder->Emit(asBC_JNZ, MakeArrayView(&Jump, 1)) != asEByteCodeImageStatus::Succeeded
				|| Frame.Builder->Emit(asBC_CpyVtoV8, MakeArrayView(Copy, 2)) != asEByteCodeImageStatus::Succeeded
				|| Frame.Builder->BindLabel(Different) != asEByteCodeImageStatus::Succeeded) return false;
		}
		NativeReferenceArguments.Add({Index, *Address, Pointer, Type});
        ArgLocals[Index] = Pointer; ArgPointerValue[Index] = 1;
    }
    // The result is constructed after argument temporaries and must be retired
    // before them at the full-expression boundary. Its empty slot is already
    // protected if argument evaluation or the call fails.
    if(HandleResultType) Frame.LiveObjects.Add({HandleResultLocal,HandleResultType});
    for (int32 Index = Arguments.Num() - 1; Index >= 0; --Index)
	{
		int32 Local = ArgLocals[Index];
		if (Target->parameterTypes[Index].GetTokenType() == ttQuestion && !EmitActualTypeId(Frame, Arguments[Index])) return false;
		if (ParameterNeedsAddress(*Target, Index))
		{
			if (ParameterIsReference(*Target, Index)
				&& ParameterFlags(*Target, Index) == asTM_INREF
				&& ArgPointerValue[Index] == 0)
			{
				asCDataType ValueType = Target->parameterTypes[Index]; ValueType.MakeReference(false);
				// Reference objects occupy a pointer cell even when their nominal type is not authored with @.
				const bool bReferenceObject = ValueType.GetTypeInfo() && (ValueType.GetTypeInfo()->flags & asOBJ_REF);
				const asUINT Width = (bReferenceObject || ValueType.IsCallableType()) ? AS_PTR_SIZE : FMath::Max(1, (ValueType.GetSizeInMemoryBytes() + 3) / 4);
				if (Width > 2) { Frame.FailureDetail = FString::Printf(TEXT("call-reference-width:%s:%u"), UTF8_TO_TCHAR(Target->GetName()), Width); return false; }
				const int32 Copy = static_cast<int32>(Frame.AllocLocal(Width));
				asSByteCodeOperand Ops[2];
				Ops[0].Kind = asEByteCodeOperandKind::Local;
				Ops[0].Immediate = Copy;
				Ops[1].Kind = asEByteCodeOperandKind::Local;
				Ops[1].Immediate = Local;
				if (Frame.Builder->Emit(Width == 2 ? asBC_CpyVtoV8 : asBC_CpyVtoV4, MakeArrayView(Ops, 2)) != asEByteCodeImageStatus::Succeeded)
				{
					return false;
				}
				Local = Copy;
			}
			const asEBCInstr Push = ArgPointerValue[Index] ? asBC_PshVPtr : asBC_PSF;
			if (!EmitLocal(Frame, Push, Local)) return false;
		}
		else
		{
			const asEBCInstr Push = Index < static_cast<int32>(Target->parameterTypes.GetLength())
				? ValueArgumentPush(Target->parameterTypes[Index]) : asBC_PshV4;
			if (!EmitLocal(Frame, Push, Local))
			{
				return false;
			}
		}
	}
	if (bReturnOnStack && !EmitLocal(Frame, asBC_PshVPtr, ReturnLocal)) return false;
	if (ThisLocal != MAX_int32 && !EmitLocal(Frame, bThisPointerValue ? asBC_PshVPtr : asBC_PSF, ThisLocal)) return false;
	if (ThisLocal != MAX_int32 && bThisPointerValue && Target->objectType && (Target->funcType == asFUNC_SCRIPT || Target->funcType == asFUNC_INTERFACE)
		&& (!asEmitNoteSource(Frame, Expression) || !EmitLocal(Frame, asBC_ChkNullV, ThisLocal))) return false;
	for (int32 Local : OwnedArguments)
	{
		if (!EmitLocal(Frame, asBC_ClrVPtr, Local)) return false;
		Frame.LiveObjects.RemoveAll([Local](const auto& Object) { return Object.Key == Local; });
	}
	if (IndirectLocal != MAX_int32)
	{
		asSByteCodeOperand Indirect[2];
		Indirect[0].Kind = asEByteCodeOperandKind::Local;
		Indirect[0].Immediate = IndirectLocal;
		Indirect[1].Kind = asEByteCodeOperandKind::FunctionSlot;
		Indirect[1].Slot = Slot;
		if (Frame.Builder->Emit(asBC_CallPtr, MakeArrayView(Indirect, 2)) != asEByteCodeImageStatus::Succeeded) return false;
	}
	else
	{
		asSByteCodeOperand CallOp;
		CallOp.Kind = asEByteCodeOperandKind::FunctionSlot;
		CallOp.Slot = Slot;
		const bool bIsInterfaceCall = Target->funcType == asFUNC_INTERFACE
			|| (Target->objectType != nullptr && Target->objectType->IsInterface());
		const asEBCInstr CallOpcode = Target->funcType == asFUNC_SYSTEM
			? asBC_CALLSYS
			: (bIsInterfaceCall ? asBC_CALLINTF : asBC_CALL);
		if (Frame.Builder->Emit(CallOpcode, MakeArrayView(&CallOp, 1)) != asEByteCodeImageStatus::Succeeded) { Frame.FailureDetail = TEXT("call-instruction:") + FString(UTF8_TO_TCHAR(Target->GetName())); return false; }
	}
	if (bReturnOnStack)
	{
		OutLocal = ReturnLocal;
        if (!WriteCallableReferences()) return false;
		return asEmitNoteLiveObject(Frame, ReturnLocal, ReturnType);
	}
	if (Target->returnType.GetTokenType() == ttVoid)
	{
        if (!WriteCallableReferences()) return false;
		OutLocal = 0;
		if (SkipUnbound != 0
			&& Frame.Builder->BindLabel(SkipUnbound) != asEByteCodeImageStatus::Succeeded)
		{
			return false;
		}
		return true;
	}
	const asUINT ReturnWidth = FMath::Max(1, Target->returnType.GetSizeOnStackDWords());
	OutLocal = HandleResultType?HandleResultLocal:static_cast<int32>(Frame.AllocLocal(ReturnWidth));
	const asEBCInstr Receive = Target->returnType.IsReference() ? asBC_CpyRtoV8
		: Target->returnType.IsObjectHandle() ? asBC_STOREOBJ
		: ReturnWidth >= 2 ? asBC_CpyRtoV8 : asBC_CpyRtoV4;
	if (!EmitLocal(Frame, Receive, OutLocal) || !WriteCallableReferences()) return false;
	// References already contain the receiver/argument address, including primitive elements.
	if (Target->returnType.IsReference())
	{
		Frame.PointerValueLocals.Add(OutLocal);
		if (Target->funcType == asFUNC_SYSTEM && asEmitNativeReferenceType(Frame, Expression->GetExpressionType()))
			Frame.NativeReferenceAddresses.Add(Expression, OutLocal);
	}
	if (SkipUnbound != 0
		&& Frame.Builder->BindLabel(SkipUnbound) != asEByteCodeImageStatus::Succeeded)
	{
		return false;
	}
	return true;
}

END_AS_NAMESPACE
