#pragma once
#include "as_bytecode_image_builder.h"
#include "as_objecttype.h"
#include "as_typeinfo.h"
#include "as_definitions.h"
#include "as_scriptfunction.h"
#include "frontend/AST/as_decl.h"
#include "frontend/AST/as_expr.h"
#include "frontend/AST/as_stmt.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_type.h"
#include "frontend/Compile/as_compilation_session.h"

#include "Containers/Map.h"

BEGIN_AS_NAMESPACE
class asCCompilationSession;
struct asSByteCodeEmitFrame
{
	asCByteCodeImageBuilder* Builder = nullptr;
	const asCCompilationSession* Session = nullptr;
	asCScriptFunction* Function = nullptr;
	FString FailureDetail;
	bool bConstructor = false;
    int32 ValueConstructorCursor = 0;
	asUINT NextLocal = 4;
	asUINT MaxFrameDWords = 64;
	asUINT ParameterDwords = 0;
	TMap<asCDecl*, int32> Locals;
    struct FSourceLocal
    {
        const asCVarDecl* Declaration = nullptr;
        int32 Offset = 0;
        asUINT Begin = 0;
        asUINT End = asUINT(-1);
    };
    TArray<FSourceLocal> SourceLocals;
    void EndLocalScope(int32 First)
    {
        for (int32 Index = First; Index < SourceLocals.Num(); ++Index)
            if (SourceLocals[Index].End == asUINT(-1)) SourceLocals[Index].End = Builder->GetInstructionCount();
    }
	TMap<const asCMemberExpr*, int32> CallableMemberAddresses;
	TMap<const asCExpr*, int32> NativeReferenceAddresses;
	TSet<int32> PointerValueLocals;
	TSet<int32> OwnedHandleLocals;
	TMap<int32, asUINT> ConstructionSites;
	TMap<asSStableKey, asCScriptFunction*> Functions;
	TMap<asSStableKey, asCObjectType*> Types;
	TMap<asSStableKey, asCTypeInfo*> TypeInfos;
	TMap<asSStableKey, asCGlobalProperty*> Globals;
	TArray<TPair<int32, asCObjectType*>> LiveObjects;
	TArray<int32> ConstructedSlots;
	TArray<asUINT> BreakLabels;
	TArray<asUINT> ContinueLabels;
	TArray<int32> BreakLiveStarts;
	TArray<int32> ContinueLiveStarts;
	asUINT AllocLocal(asUINT Count = 1)
	{
		// VM slots address the high offset of storage below the frame pointer.
		const asUINT Result = NextLocal + Count - 1;
		NextLocal += Count;
		return Result;
	}
};
bool asEmitBeginValueConstruction(asSByteCodeEmitFrame& Frame);
bool asEmitCommitValueMember(asSByteCodeEmitFrame& Frame,asUINT PropertyIndex);
bool asEmitInitializeValueTag(asSByteCodeEmitFrame& Frame,asCObjectType& Type,int32 Local);
bool asEmitExpr(asSByteCodeEmitFrame& Frame, asCExpr* Expr, int32& OutLocal);
bool asEmitReferenceCopy(asSByteCodeEmitFrame& Frame, asCObjectType* Type, int32 Source);
bool asEmitOwnedHandleParameters(asSByteCodeEmitFrame& Frame, const asCFunctionDecl* Declaration);
bool asEmitGlobalInitializer(asSByteCodeEmitFrame& Frame, const asCGlobalProperty& Global, asCExpr* Expr);
bool asEmitNumericUpdate(asSByteCodeEmitFrame& Frame, asCUnaryOperator* Unary, int32& OutLocal, int32* OutAddress = nullptr);
bool asEmitStmt(asSByteCodeEmitFrame& Frame, asCStmt* Stmt);
bool asEmitReferenceAddress(asSByteCodeEmitFrame& Frame, asCExpr* Expr, int32& OutLocal);
bool asEmitReturn(asSByteCodeEmitFrame& Frame, asCReturnStmt* Stmt);
bool asEmitCall(asSByteCodeEmitFrame& Frame, asCExpr* Expression, int32& OutLocal);
bool asEmitConstructorCall(asSByteCodeEmitFrame& Frame, asCScriptFunction& Constructor, TConstArrayView<asCExpr*> Arguments, int32 Destination);
bool asEmitMemberInitializers(asSByteCodeEmitFrame& Frame, const asCRecordDecl* Record);
bool asEmitMemberAddress(asSByteCodeEmitFrame& Frame, asCMemberExpr* Member, bool AllowNarrowStorage = false);
bool asEmitConstructInto(asSByteCodeEmitFrame& Frame, asCConstructExpr* Construct, int32 DestLocal);
bool asEmitDestroyLive(asSByteCodeEmitFrame& Frame);
bool asEmitFinishConstructor(asSByteCodeEmitFrame& Frame);
bool asEmitDestroyFrom(asSByteCodeEmitFrame& Frame, int32 FirstLive, bool bPopLive = true, bool bRecordCleanup = true);
bool asEmitNoteLiveObject(asSByteCodeEmitFrame& Frame, int32 Local, asCObjectType* Type);
bool asEmitInitHandle(asSByteCodeEmitFrame& Frame, int32 Local, asCObjectType* Type, bool bLexical = true);
bool asEmitCallDefaultConstructor(asSByteCodeEmitFrame& Frame, asCObjectType* Type, int32 DestLocal);
bool asEmitNativeValueCopy(asSByteCodeEmitFrame& Frame, asCObjectType* Type, int32 Destination, int32 Source, bool bConstruct = false);
bool asEmitNoteSource(asSByteCodeEmitFrame& Frame, const asCStmt* Stmt);
asCObjectType* asEmitFindObjectType(asSByteCodeEmitFrame& Frame, asCType* Type);
inline asCObjectType* asEmitNativeReferenceType(asSByteCodeEmitFrame& Frame, asCType* Type)
{
    auto* Object = asEmitFindObjectType(Frame, Type);
    return Object && Object->GetNativeReferenceStorage().Size ? Object : nullptr;
}
inline bool asEmitNativeReferenceStorage(asSByteCodeEmitFrame& Frame, asCObjectType& Type, int32 Local, asEBCInstr Opcode)
{
    asUINT Slot = 0;
    if (Frame.Builder->AddTypeRequirement(Type, Slot) != asEByteCodeImageStatus::Succeeded) return false;
    asSByteCodeOperand Operands[2];
    Operands[0].Kind = asEByteCodeOperandKind::Local; Operands[0].Immediate = Local;
    Operands[1].Kind = asEByteCodeOperandKind::TypeSlot; Operands[1].Slot = Slot;
    return Frame.Builder->Emit(Opcode, MakeArrayView(Operands, 2)) == asEByteCodeImageStatus::Succeeded;
}
inline asCCallableType* asEmitNativeCallableType(asSByteCodeEmitFrame& Frame, asCType* Type)
{
    const auto* Nominal = dyn_cast<asCNominalType>(Type);
    if (!Nominal) return nullptr;
    asCTypeInfo* Info = Frame.TypeInfos.FindRef(Nominal->GetDeclarationIdentity());
    if (!Info && Frame.Session && Frame.Session->GetFrozenDefinitions())
        Info = Frame.Session->GetFrozenDefinitions()->FindType(Nominal->GetDeclarationIdentity());
    asCCallableType* Callable = CastToCallableType(Info);
    return Callable && Callable->GetStorageKind() != asECallableStorage::Compact ? Callable : nullptr;
}
inline bool asEmitNativeCallableStorage(asSByteCodeEmitFrame& Frame, asCCallableType& Type, int32 Local, asEBCInstr Opcode)
{
    asUINT Slot = 0;
    if (Frame.Builder->AddTypeRequirement(Type, Slot) != asEByteCodeImageStatus::Succeeded) return false;
    asSByteCodeOperand Ops[2]; Ops[0].Kind = asEByteCodeOperandKind::Local; Ops[0].Immediate = Local;
    Ops[1].Kind = asEByteCodeOperandKind::TypeSlot; Ops[1].Slot = Slot;
    return Frame.Builder->Emit(Opcode, MakeArrayView(Ops, 2)) == asEByteCodeImageStatus::Succeeded;
}

inline const asCCallableTypeDecl* asEmitCallableDecl(asSByteCodeEmitFrame& Frame, asCType* Type)
{
	if (!Type || !Frame.Session) return nullptr;
	const asCNominalType* Nominal = dyn_cast<asCNominalType>(Type);
	return Nominal
		? dyn_cast<asCCallableTypeDecl>(Frame.Session->FindNominalDeclaration(Nominal->GetDeclarationIdentity()))
		: nullptr;
}
inline const asCCallableTypeDecl* asEmitCallableDecl(asSByteCodeEmitFrame& Frame, asCType* Type, asCExpr* Expr)
{
	if (const asCCallableTypeDecl* Decl = asEmitCallableDecl(Frame, Type)) return Decl;
	return Expr ? asEmitCallableDecl(Frame, Expr->GetExpressionType()) : nullptr;
}
END_AS_NAMESPACE
