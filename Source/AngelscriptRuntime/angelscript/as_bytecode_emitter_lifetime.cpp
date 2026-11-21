#include "as_bytecode_emitter_internal.h"
#include "as_property.h"
#include "frontend/Compile/as_compilation_session.h"
#include "frontend/Basic/as_diagnostics.h"
#include "frontend/Basic/as_source_manager.h"
#include "frontend/AST/as_type.h"

BEGIN_AS_NAMESPACE

namespace
{
	bool EmitLocalOp(asSByteCodeEmitFrame& Frame, asEBCInstr Opcode, int32 Local)
	{
		asSByteCodeOperand Operand;
		Operand.Kind = asEByteCodeOperandKind::Local;
		Operand.Immediate = Local;
		return Frame.Builder->Emit(Opcode, MakeArrayView(&Operand, 1)) == asEByteCodeImageStatus::Succeeded;
	}

	asCScriptFunction* FindDefaultConstructor(asCObjectType* Type)
	{
		if (!Type) return nullptr;
		for (asUINT Index = 0; Index < Type->metadataBehaviours.GetLength(); ++Index)
		{
			const asCObjectType::asSMetadataBehaviour& Behaviour = Type->metadataBehaviours[Index];
			if (Behaviour.kind == asBEHAVE_CONSTRUCT && Behaviour.function && Behaviour.function->GetParamCount() == 0)
			{
				return Behaviour.function;
			}
		}
		return nullptr;
	}
}

asCObjectType* asEmitFindObjectType(asSByteCodeEmitFrame& Frame, asCType* Type)
{
	if (const auto* Nominal = dyn_cast<asCNominalType>(Type))
	{
		return Frame.Types.FindRef(Nominal->GetDeclarationIdentity());
	}
	if (const auto* Generic = dyn_cast<asCGenericType>(Type))
	{
		if (asCObjectType* Instantiated = Frame.Types.FindRef(Generic->GetStableIdentity()))
		{
			return Instantiated;
		}
		return asEmitFindObjectType(Frame, Generic->GetTemplateType());
	}
	return nullptr;
}

bool asEmitDestroyFrom(asSByteCodeEmitFrame& Frame, int32 FirstLive, bool bPopLive, bool bRecordCleanup)
{
	if (!Frame.Builder || FirstLive < 0) return false;
	if (FirstLive > Frame.LiveObjects.Num()) return true;
	for (int32 Index = Frame.LiveObjects.Num() - 1; Index >= FirstLive; --Index)
	{
		const int32 Local = Frame.LiveObjects[Index].Key;
		asCObjectType* Type = Frame.LiveObjects[Index].Value;
		if (!Type) return false;
		asUINT TypeSlot = 0;
		if (Frame.Builder->AddTypeRequirement(*Type, TypeSlot) != asEByteCodeImageStatus::Succeeded) return false;
		asSByteCodeOperand FreeOps[2];
		FreeOps[0].Kind = asEByteCodeOperandKind::Local;
		FreeOps[0].Immediate = Local;
		FreeOps[1].Kind = asEByteCodeOperandKind::TypeSlot;
		FreeOps[1].Slot = TypeSlot;
		if (Frame.Builder->Emit(asBC_FREE, MakeArrayView(FreeOps, 2)) != asEByteCodeImageStatus::Succeeded) return false;
		if (bRecordCleanup)
		{
			asSByteCodeCleanupAction Uninit;
			Uninit.Kind = Frame.OwnedHandleLocals.Contains(Local) ? asEByteCodeCleanupKind::ReleaseHandle : asEByteCodeCleanupKind::DestroyObject;
			Uninit.Path = asEByteCodeCleanupPath::Normal;
			Uninit.FrameOffset = Local;
			Uninit.TypeSlot = TypeSlot;
			Uninit.InstructionIndex = Frame.Builder->GetInstructionCount();
			if (Uninit.InstructionIndex > 0) --Uninit.InstructionIndex;
			if (Frame.Builder->AddCleanupAction(Uninit) != asEByteCodeImageStatus::Succeeded) return false;
		}
	}
	if (bPopLive)
	{
		Frame.LiveObjects.SetNum(FirstLive);
	}
	return true;
}

bool asEmitNoteLiveObject(asSByteCodeEmitFrame& Frame, int32 Local, asCObjectType* Type)
{
	if (!Frame.Builder || !Type) return false;
	asUINT TypeSlot = 0;
	if (Frame.Builder->AddTypeRequirement(*Type, TypeSlot) != asEByteCodeImageStatus::Succeeded) return false;
	Frame.LiveObjects.Add(TPair<int32, asCObjectType*>(Local, Type));
	Frame.ConstructedSlots.AddUnique(Local);
	asSByteCodeCleanupAction Init;
	Init.Kind = Frame.OwnedHandleLocals.Contains(Local) ? asEByteCodeCleanupKind::ReleaseHandle : asEByteCodeCleanupKind::DestroyObject;
	Init.Path = asEByteCodeCleanupPath::Exception;
	Init.FrameOffset = Local;
	Init.TypeSlot = TypeSlot;
	if (const asUINT* Site = Frame.ConstructionSites.Find(Local)) Init.InstructionIndex = *Site;
	else
	{
		Init.InstructionIndex = Frame.Builder->GetInstructionCount();
		if (Init.InstructionIndex > 0) --Init.InstructionIndex;
	}
	return Frame.Builder->AddCleanupAction(Init) == asEByteCodeImageStatus::Succeeded;
}

bool asEmitInitHandle(asSByteCodeEmitFrame& Frame, int32 Local, asCObjectType* Type, bool bLexical)
{
	if (!Type || !(Type->flags & asOBJ_REF) || !EmitLocalOp(Frame, asBC_ClrVPtr, Local)) return false;
	Frame.PointerValueLocals.Add(Local);
	Frame.OwnedHandleLocals.Add(Local);
	Frame.ConstructionSites.Add(Local, Frame.Builder->GetInstructionCount() - 1);
	if (!asEmitNoteLiveObject(Frame, Local, Type)) return false;
	// A pending return owns an exception-protected slot outside lexical cleanup.
	if (!bLexical) Frame.LiveObjects.Pop();
	return true;
}

bool asEmitNoteSource(asSByteCodeEmitFrame& Frame, const asCStmt* Stmt)
{
	if (!Frame.Builder || !Stmt) return false;
	asSByteCodeSourceRecord Record;
	Record.InstructionIndex = Frame.Builder->GetInstructionCount();
	if (Record.InstructionIndex > 0) --Record.InstructionIndex;
	Record.Line = 1;
	Record.Column = 1;
	if (Frame.Session)
	{
		const asCSourceManager& Sources = Frame.Session->GetDiagnosticsEngine().GetSources();
		asSSourceLineColumn LineColumn;
		if (Sources.TryGetLineColumn(Stmt->GetSourceRange().Begin, LineColumn))
		{
			Record.Line = static_cast<int32>(LineColumn.Line);
			Record.Column = static_cast<int32>(LineColumn.Column);
		}
		FStringView FileKey;
		if (Sources.TryGetLogicalSourceKey(Stmt->GetSourceRange().Begin.FileID, FileKey))
		{
			asUINT StringSlot = 0;
			if (Frame.Builder->AddString(FString(FileKey), StringSlot) != asEByteCodeImageStatus::Succeeded) return false;
			Record.FileStringSlot = StringSlot;
		}
	}
	return Frame.Builder->AddSourceRecord(Record) == asEByteCodeImageStatus::Succeeded;
}


namespace
{
    bool EmitValueConstructionCursor(asSByteCodeEmitFrame& Frame,asUINT Count)
    {
        if(!Frame.ValueConstructorCursor) return true;
        asSByteCodeOperand Operands[2];
        Operands[0].Kind=asEByteCodeOperandKind::Local; Operands[0].Immediate=Frame.ValueConstructorCursor;
        Operands[1].Kind=asEByteCodeOperandKind::ImmediateS32; Operands[1].Immediate=Count;
        return Frame.Builder->Emit(asBC_SetV4,MakeArrayView(Operands))==asEByteCodeImageStatus::Succeeded;
    }
}
bool asEmitBeginValueConstruction(asSByteCodeEmitFrame& Frame)
{
    auto* Type=Frame.Function?Frame.Function->objectType:nullptr;
    if(!Type||(Type->flags&(asOBJ_VALUE|asOBJ_SCRIPT_OBJECT))!=(asOBJ_VALUE|asOBJ_SCRIPT_OBJECT)) return true;
    Frame.ValueConstructorCursor=static_cast<int32>(Frame.AllocLocal());
    // Zero means complete/inactive. One means active with no completed fields.
    asSByteCodeCleanupAction Marker;
    Marker.Kind=asEByteCodeCleanupKind::ValueConstructorMembers;
    Marker.Path=asEByteCodeCleanupPath::Exception;
    Marker.FrameOffset=Frame.ValueConstructorCursor;
    Marker.InstructionIndex=Frame.Builder->GetInstructionCount();
    return Frame.Builder->AddTypeRequirement(*Type,Marker.TypeSlot)==asEByteCodeImageStatus::Succeeded
        &&EmitValueConstructionCursor(Frame,1)
        &&Frame.Builder->AddCleanupAction(Marker)==asEByteCodeImageStatus::Succeeded;
}
bool asEmitCommitValueMember(asSByteCodeEmitFrame& Frame,asUINT PropertyIndex)
{
    return EmitValueConstructionCursor(Frame,PropertyIndex+2);
}
bool asEmitInitializeValueTag(asSByteCodeEmitFrame& Frame,asCObjectType& Type,int32 Local)
{
    if(!Type.GetDefinitions()||!Type.GetDefinitions()->HasValueTypeTag(Type)) return true;
    for(asUINT Index=0;Index<Type.metadataMethods.GetLength();++Index)
    {
        auto* Function=Type.metadataMethods[Index];
        if(!Function||Function->name!="$InitValueTypeTag") continue;
        asUINT Slot=0;
        if(!EmitLocalOp(Frame,asBC_PshVPtr,Local)||Frame.Builder->AddFunctionRequirement(*Function,Slot)!=asEByteCodeImageStatus::Succeeded) return false;
        asSByteCodeOperand Op; Op.Kind=asEByteCodeOperandKind::FunctionSlot; Op.Slot=Slot;
        return Frame.Builder->Emit(asBC_CALLSYS,MakeArrayView(&Op,1))==asEByteCodeImageStatus::Succeeded;
    }
    return false;
}

bool asEmitCallDefaultConstructor(asSByteCodeEmitFrame& Frame, asCObjectType* Type, int32 DestLocal)
{
	if (!Frame.Builder || !Type) return false;
	asCScriptFunction* Constructor = FindDefaultConstructor(Type);

	if (!Constructor)
	{
		for (asUINT Index = 0; Index < Type->metadataBehaviours.GetLength(); ++Index)
			if (Type->metadataBehaviours[Index].kind == asBEHAVE_CONSTRUCT) return false;
		return true;
	}
	asUINT CtorSlot = 0;
	if (Frame.Builder->AddFunctionRequirement(*Constructor, CtorSlot) != asEByteCodeImageStatus::Succeeded) return false;
	asSByteCodeOperand ThisOp;
	ThisOp.Kind = asEByteCodeOperandKind::Local;
	ThisOp.Immediate = DestLocal;
	if (Frame.Builder->Emit(asBC_PshVPtr, MakeArrayView(&ThisOp, 1)) != asEByteCodeImageStatus::Succeeded) return false;
	asSByteCodeOperand CallOp;
	CallOp.Kind = asEByteCodeOperandKind::FunctionSlot;
	CallOp.Slot = CtorSlot;
	return Frame.Builder->Emit(Constructor->funcType == asFUNC_SYSTEM ? asBC_CALLSYS : asBC_CALL, MakeArrayView(&CallOp, 1)) == asEByteCodeImageStatus::Succeeded;
}

bool asEmitNativeValueCopy(asSByteCodeEmitFrame& Frame, asCObjectType* Type, int32 Destination, int32 Source, bool bConstruct)
{
	if (!Type || !(Type->flags & asOBJ_VALUE)) return false;
	asCScriptFunction* Operation = nullptr;
	if (bConstruct)
	{
		for (asUINT Index = 0; Index < Type->metadataBehaviours.GetLength(); ++Index)
		{
			const auto& Behaviour = Type->metadataBehaviours[Index];
			if (Behaviour.kind == asBEHAVE_CONSTRUCT && Behaviour.function && Behaviour.function->GetParamCount() == 1
				&& Behaviour.function->parameterTypes[0].GetTypeInfo() == Type) { Operation = Behaviour.function; break; }
		}
	}
	else
	{
		for (asUINT Index = 0; Index < Type->metadataMethods.GetLength(); ++Index)
		{
			asCScriptFunction* Method = Type->metadataMethods[Index];
			if (Method && Method->name == "opAssign" && Method->GetParamCount() == 1
				&& Method->parameterTypes[0].GetTypeInfo() == Type) { Operation = Method; break; }
		}
	}
	if (!EmitLocalOp(Frame, asBC_PshVPtr, Source) || !EmitLocalOp(Frame, asBC_PshVPtr, Destination)) return false;
	if (!Operation)
	{
		if (!(Type->flags & asOBJ_POD) || Type->size > 32767) return false;
		asSByteCodeOperand Size; Size.Kind = asEByteCodeOperandKind::ImmediateS16; Size.Immediate = Type->size;
		const asUINT CopyInstruction = Frame.Builder->GetInstructionCount();
		if (Frame.Builder->Emit(asBC_COPY, MakeArrayView(&Size, 1)) != asEByteCodeImageStatus::Succeeded) return false;
		if (bConstruct) Frame.ConstructionSites.Add(Destination, CopyInstruction);
		return Frame.Builder->Emit(asBC_PopPtr, TConstArrayView<asSByteCodeOperand>()) == asEByteCodeImageStatus::Succeeded;
	}
	asUINT Slot = 0;
	if (Frame.Builder->AddFunctionRequirement(*Operation, Slot) != asEByteCodeImageStatus::Succeeded) return false;
	asSByteCodeOperand Function; Function.Kind = asEByteCodeOperandKind::FunctionSlot; Function.Slot = Slot;
	const asUINT CopyInstruction = Frame.Builder->GetInstructionCount();
	if (Frame.Builder->Emit(Operation->funcType == asFUNC_SYSTEM ? asBC_CALLSYS : asBC_CALL, MakeArrayView(&Function, 1)) != asEByteCodeImageStatus::Succeeded) return false;
	if (bConstruct) Frame.ConstructionSites.Add(Destination, CopyInstruction);
	return true;
}

bool asEmitFinishConstructor(asSByteCodeEmitFrame& Frame)
{
	if (!Frame.bConstructor) return true;
    if(!EmitValueConstructionCursor(Frame,0)) return false;
	if (!Frame.Function || !Frame.Function->objectType || !EmitLocalOp(Frame, asBC_PshVPtr, 0)) return false;
	asUINT TypeSlot = 0;
	if (Frame.Builder->AddTypeRequirement(*Frame.Function->objectType, TypeSlot) != asEByteCodeImageStatus::Succeeded) return false;
	asSByteCodeOperand Type;
	Type.Kind = asEByteCodeOperandKind::TypeSlot; Type.Slot = TypeSlot;
	return Frame.Builder->Emit(asBC_FinConstruct, MakeArrayView(&Type, 1)) == asEByteCodeImageStatus::Succeeded;
}

bool asEmitDestroyLive(asSByteCodeEmitFrame& Frame)
{
	return asEmitDestroyFrom(Frame, 0);
}

bool asEmitConstructInto(asSByteCodeEmitFrame& Frame, asCConstructExpr* Construct, int32 DestLocal)
{
	if (!Frame.Builder || !Construct) return false;
	asCObjectType* Type = asEmitFindObjectType(Frame, Construct->GetExpressionType());
	if (!Type) return false;
	if (Type->flags & asOBJ_VALUE)
	{
		asUINT Slot = 0;
		if (Frame.Builder->AddTypeRequirement(*Type, Slot) != asEByteCodeImageStatus::Succeeded || !EmitLocalOp(Frame, asBC_PSF, DestLocal)) return false;
		asSByteCodeOperand Allocation[2];
		Allocation[0].Kind = asEByteCodeOperandKind::TypeSlot; Allocation[0].Slot = Slot;
		Allocation[1].Kind = asEByteCodeOperandKind::ImmediateS32; Allocation[1].Immediate = 0;
		if (Frame.Builder->Emit(asBC_ALLOC, MakeArrayView(Allocation, 2)) != asEByteCodeImageStatus::Succeeded) return false;
		Frame.PointerValueLocals.Add(DestLocal);
        asCScriptFunction* Constructor=Construct->GetExternalConstructor();
        if(!Constructor&&!Construct->GetExternalConstructorIdentity().IsZero())
        {
            Constructor=Frame.Functions.FindRef(Construct->GetExternalConstructorIdentity());
            if(!Constructor||Constructor->objectType!=Type||Constructor->GetDeclarationKind()!=asEFunctionIdentityKind::Constructor)return false;
        }
        if(!Constructor&&Construct->GetConstructor()) Constructor=Frame.Functions.FindRef(Construct->GetConstructor()->GetStableIdentity());
        if (Constructor)
		{
			if (!asEmitConstructorCall(Frame, *Constructor, Construct->GetArguments(), DestLocal)) return false;
			Frame.ConstructionSites.Add(DestLocal, Frame.Builder->GetInstructionCount() - 1);
		}
		else if (Construct->GetArguments().IsEmpty())
		{
			if (!asEmitCallDefaultConstructor(Frame, Type, DestLocal)) return false;
			Frame.ConstructionSites.Add(DestLocal, Frame.Builder->GetInstructionCount() - 1);
		}
		else
		{
			if (Construct->GetArguments().Num() != 1) return false;
			int32 Source = 0;
			if (!asEmitExpr(Frame, Construct->GetArguments()[0], Source) || !asEmitNativeValueCopy(Frame, Type, DestLocal, Source, true)) return false;
		}
		return true;
	}
	asUINT TypeSlot = 0;
	if (Frame.Builder->AddTypeRequirement(*Type, TypeSlot) != asEByteCodeImageStatus::Succeeded) return false;
	if (!EmitLocalOp(Frame, asBC_PSF, DestLocal)) return false;
	asSByteCodeOperand AllocOps[2];
	AllocOps[0].Kind = asEByteCodeOperandKind::TypeSlot;
	AllocOps[0].Slot = TypeSlot;
	AllocOps[1].Kind = asEByteCodeOperandKind::ImmediateS32;
	AllocOps[1].Immediate = 0;
	if (Frame.Builder->Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2)) != asEByteCodeImageStatus::Succeeded) return false;
	if (asCFunctionDecl* ConstructorDecl = Construct->GetConstructor())
	{
		asCScriptFunction* Constructor = Frame.Functions.FindRef(ConstructorDecl->GetStableIdentity());
		if (!Constructor) return false;
		asUINT CtorSlot = 0;
		if (Frame.Builder->AddFunctionRequirement(*Constructor, CtorSlot) != asEByteCodeImageStatus::Succeeded) return false;
		const TConstArrayView<asCExpr*> Arguments = Construct->GetArguments();
		TArray<int32> ArgLocals;
		ArgLocals.SetNum(Arguments.Num());
		for (int32 Index = Arguments.Num() - 1; Index >= 0; --Index)
		{
			if (!asEmitExpr(Frame, Arguments[Index], ArgLocals[Index])) return false;
		}
		for (int32 Index = Arguments.Num() - 1; Index >= 0; --Index)
		{
			if (!EmitLocalOp(Frame, asBC_PshV4, ArgLocals[Index])) return false;
		}
		if (!EmitLocalOp(Frame, asBC_PshVPtr, DestLocal)) return false;
		asSByteCodeOperand CallOp;
		CallOp.Kind = asEByteCodeOperandKind::FunctionSlot;
		CallOp.Slot = CtorSlot;
		if (Frame.Builder->Emit(asBC_CALL, MakeArrayView(&CallOp, 1)) != asEByteCodeImageStatus::Succeeded) return false;
	}
	else if (Construct->GetArguments().Num() == 1)
	{
		int32 Source = 0;
		if (!asEmitExpr(Frame, Construct->GetArguments()[0], Source)) return false;
		if (!EmitLocalOp(Frame, asBC_PshVPtr, Source)) return false;
		if (!EmitLocalOp(Frame, asBC_PshVPtr, DestLocal)) return false;
		asSByteCodeOperand Copy;
		Copy.Kind = asEByteCodeOperandKind::ImmediateS16;
		Copy.Immediate = static_cast<int16>(Type->size);
		if (Frame.Builder->Emit(asBC_COPY, MakeArrayView(&Copy, 1)) != asEByteCodeImageStatus::Succeeded) return false;
	}
	return true;
}

END_AS_NAMESPACE
