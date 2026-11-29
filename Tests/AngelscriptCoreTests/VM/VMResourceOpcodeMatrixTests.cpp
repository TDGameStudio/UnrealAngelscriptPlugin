#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_datatype.h"
#include "as_generic.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptfunction.h"

namespace AngelscriptCoreTests_VM_VMResourceOpcodeMatrixTests
{
namespace VMResourceOpcodeMatrixPrivate
{
	int32 GNativeCalls = 0;
	int32 GDtorCount = 0;

	struct FThisHost
	{
		int32 Value = 0;
	};

	void ResetTraces()
	{
		GNativeCalls = 0;
		GDtorCount = 0;
	}

	void GenericFortyTwo(asIScriptGeneric* Generic)
	{
		++GNativeCalls;
		Generic->SetReturnDWord(42);
	}

	void GenericThiscallAdd(asIScriptGeneric* Generic)
	{
		FThisHost* Self = static_cast<FThisHost*>(Generic->GetObject());
		const int32 Addend = static_cast<int32>(Generic->GetArgDWord(0));
		Self->Value += Addend;
		Generic->SetReturnDWord(static_cast<asDWORD>(Self->Value));
	}

	void GenericDestruct(asIScriptGeneric* Generic)
	{
		(void)Generic;
		++GDtorCount;
	}

	void BoundLineCallback(asCContext* Context)
	{
		(void)Context;
		++GNativeCalls;
	}

	asSByteCodeOperand Loc(int32 Offset)
	{
		return ByteLocal(Offset);
	}

	asSByteCodeOperand Imm32(int32 Value)
	{
		return ByteImm32(Value);
	}

	asSByteCodeOperand Imm16(int16 Value)
	{
		return ByteImm16(Value);
	}

	asEByteCodeImageStatus Set4(asCByteCodeImageBuilder& Builder, int32 Offset, int32 Value)
	{
		asSByteCodeOperand Ops[2] = {Loc(Offset), Imm32(Value)};
		return Builder.Emit(asBC_SetV4, MakeArrayView(Ops, 2));
	}

	asEByteCodeImageStatus Ret4(asCByteCodeImageBuilder& Builder, int32 Offset, int16 Pop = 0)
	{
		asSByteCodeOperand Copy = Loc(Offset);
		const asEByteCodeImageStatus Status = Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Copy, 1));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		asSByteCodeOperand Ret = Imm16(Pop);
		return Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1));
	}

	void EmitConstantReturn(asCByteCodeImageBuilder& Builder, asCScriptFunction* Function, int32 Value)
	{
		asUINT Slot = 0;
		Builder.AddFunctionRequirement(*Function, Slot);
		Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 4, ByteArgumentDwords(*Function));
		asSByteCodeOperand Acc = Loc(1);
		asSByteCodeOperand Imm = Imm32(Value);
		asSByteCodeOperand SetOps[2] = {Acc, Imm};
		Builder.Emit(asBC_SetV4, MakeArrayView(SetOps, 2));
		Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Acc, 1));
		asSByteCodeOperand Ret = Imm16(ByteArgumentDwords(*Function));
		Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1));
		Builder.EndFunction();
	}

	asCDataType ObjectRef(asCObjectType* Type)
	{
		asCDataType DataType = asCDataType::CreateType(Type, false);
		DataType.MakeReference(true);
		return DataType;
	}

	asSDefinitionParameter IntParam(const char* Name)
	{
		asSDefinitionParameter Param;
		Param.Name = Name;
		return Param;
	}
}



	TEST_CASE("AngelscriptCore.VM.VMResourceOpcodeMatrix.RetiredAndReservedReject", "[VM][VMResourceOpcodeMatrix]")
	{
		using namespace VMResourceOpcodeMatrixPrivate;
		{
			asCByteCodeImageBuilder Builder;
			asSStableKey Key;
			uint8 Bytes[32] = {};
			Bytes[0] = 0x93;
			asSStableKey::TryCreate(MakeArrayView(Bytes, 32), Key);
			CHECK((Builder.BeginFunction(Key, Key, 4, 0)) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Str = Imm16(0);
			CHECK((Builder.Emit(asBC_STR, MakeArrayView(&Str, 1))) == (asEByteCodeImageStatus::UnknownOpcode));
		}
		asSByteCodeOpcodeInfo Info;
		CHECK_FALSE(asByteCodeOpcodeIsExecutable(asBC_STR));
		CHECK_FALSE(asByteCodeOpcodeGetInfo(asBC_STR, Info));
		for (int32 Value = static_cast<int32>(asBC_MAXBYTECODE) + 1; Value <= 250; ++Value)
		{
			const asEBCInstr Opcode = static_cast<asEBCInstr>(Value);
			CHECK_FALSE(asByteCodeOpcodeIsExecutable(Opcode));
			CHECK_FALSE(asByteCodeOpcodeGetInfo(Opcode, Info));
		}
		CHECK_FALSE(asByteCodeOpcodeGetInfo(asBC_VarDecl, Info));
		CHECK_FALSE(asByteCodeOpcodeGetInfo(asBC_Block, Info));
		CHECK_FALSE(asByteCodeOpcodeGetInfo(asBC_ObjInfo, Info));
		CHECK_FALSE(asByteCodeOpcodeGetInfo(asBC_LINE, Info));
		CHECK_FALSE(asByteCodeOpcodeGetInfo(asBC_LABEL, Info));
	}

	TEST_CASE("AngelscriptCore.VM.VMResourceOpcodeMatrix.NestedCallAndReturn", "[VM][VMResourceOpcodeMatrix]")
	{
		using namespace VMResourceOpcodeMatrixPrivate;
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Inner = Fixture.DefineFunction(TEXT("Inner"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* Outer = Fixture.DefineFunction(TEXT("Outer"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT InnerSlot = 0;
		asUINT OuterSlot = 0;
		EmitConstantReturn(Builder, Inner, 41);
		CHECK((Builder.AddFunctionRequirement(*Inner, InnerSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Outer, OuterSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Outer->GetStableKey(), Outer->GetStableKey(), 4, ByteArgumentDwords(*Outer))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, InnerSlot);
		CHECK((Builder.Emit(asBC_CALL, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = Imm16(ByteArgumentDwords(*Outer));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Outer)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (41));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMResourceOpcodeMatrix.CallSysReturnsFortyTwo", "[VM][VMResourceOpcodeMatrix]")
	{
		using namespace VMResourceOpcodeMatrixPrivate;
		ResetTraces();
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Native = Fixture.DefineFunction(TEXT("Native"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Native->GetStableKey(), asFUNCTION(GenericFortyTwo), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT NativeSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddFunctionRequirement(*Native, NativeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 4, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, NativeSlot);
		CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = Imm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		CHECK((GNativeCalls) == (1));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMResourceOpcodeMatrix.CallBndScriptAndNative", "[VM][VMResourceOpcodeMatrix]")
	{
		using namespace VMResourceOpcodeMatrixPrivate;
		ResetTraces();
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Script = Fixture.DefineFunction(TEXT("Script"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* Native = Fixture.DefineFunction(TEXT("Native"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* RunScript = Fixture.DefineFunction(TEXT("RunScript"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* RunNative = Fixture.DefineFunction(TEXT("RunNative"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Native->GetStableKey(), asFUNCTION(GenericFortyTwo), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		{
			asCByteCodeImageBuilder Builder;
			asUINT ScriptSlot = 0;
			asUINT RunSlot = 0;
			EmitConstantReturn(Builder, Script, 41);
			CHECK((Builder.AddFunctionRequirement(*Script, ScriptSlot)) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.AddFunctionRequirement(*RunScript, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.BeginFunction(RunScript->GetStableKey(), RunScript->GetStableKey(), 4, ByteArgumentDwords(*RunScript))) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Bound = ByteSlot(asEByteCodeOperandKind::FunctionSlot, ScriptSlot);
			CHECK((Builder.Emit(asBC_CALLBND, MakeArrayView(&Bound, 1))) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Ret = Imm16(ByteArgumentDwords(*RunScript));
			CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
			TUniquePtr<asCByteCodeImage> Image;
			CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
			asCExecutableSnapshot* Snapshot = nullptr;
			CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
			asIScriptContext* Context = Engine.Ptr->CreateContext();
			CHECK((Context->Prepare(RunScript)) == (0));
			CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
			CHECK((static_cast<int32>(Context->GetReturnDWord())) == (41));
			Context->Release();
			Snapshot->Release();
		}
		{
			asCByteCodeImageBuilder Builder;
			asUINT NativeSlot = 0;
			asUINT RunSlot = 0;
			CHECK((Builder.AddFunctionRequirement(*Native, NativeSlot)) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.AddFunctionRequirement(*RunNative, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.BeginFunction(RunNative->GetStableKey(), RunNative->GetStableKey(), 4, ByteArgumentDwords(*RunNative))) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Bound = ByteSlot(asEByteCodeOperandKind::FunctionSlot, NativeSlot);
			CHECK((Builder.Emit(asBC_CALLBND, MakeArrayView(&Bound, 1))) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Ret = Imm16(ByteArgumentDwords(*RunNative));
			CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
			TUniquePtr<asCByteCodeImage> Image;
			CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
			asCExecutableSnapshot* Snapshot = nullptr;
			CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
			asIScriptContext* Context = Engine.Ptr->CreateContext();
			CHECK((Context->Prepare(RunNative)) == (0));
			CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
			CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
			Context->Release();
			Snapshot->Release();
		}
	}

	TEST_CASE("AngelscriptCore.VM.VMResourceOpcodeMatrix.FuncPtrCallPtrAndNull", "[VM][VMResourceOpcodeMatrix]")
	{
		using namespace VMResourceOpcodeMatrixPrivate;
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Target = Fixture.DefineFunction(TEXT("Target"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TargetSlot = 0;
		asUINT RunSlot = 0;
		EmitConstantReturn(Builder, Target, 42);
		CHECK((Builder.AddFunctionRequirement(*Target, TargetSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Func = ByteSlot(asEByteCodeOperandKind::FunctionSlot, TargetSlot);
		CHECK((Builder.Emit(asBC_FuncPtr, MakeArrayView(&Func, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Store = Loc(4);
		CHECK((Builder.Emit(asBC_CpyRtoV8, MakeArrayView(&Store, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Indirect[2] = {Store, Func};
		CHECK((Builder.Emit(asBC_CallPtr, MakeArrayView(Indirect, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = Imm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMResourceOpcodeMatrix.ListCopyTypeIdAndNullChecks", "[VM][VMResourceOpcodeMatrix]")
	{
		using namespace VMResourceOpcodeMatrixPrivate;
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCObjectType* Type = Fixture.DefineType(TEXT("Box"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT RunSlot = 0;
		asUINT TypeSlot = 0;
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 32, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocMem[2] = {Loc(8), Imm32(16)};
		CHECK((Builder.Emit(asBC_AllocMem, MakeArrayView(AllocMem, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand ListSize[3] = {Loc(8), Imm32(0), Imm32(1)};
		CHECK((Builder.Emit(asBC_SetListSize, MakeArrayView(ListSize, 3))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand ListTypeOps[3] = {Loc(8), Imm32(4), Imm32(1)};
		CHECK((Builder.Emit(asBC_SetListType, MakeArrayView(ListTypeOps, 3))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Element[2] = {Loc(8), Imm32(0)};
		CHECK((Builder.Emit(asBC_PshListElmnt, MakeArrayView(Element, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Set4(Builder, 4, 42)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Write = Loc(4);
		CHECK((Builder.Emit(asBC_WRTV4, MakeArrayView(&Write, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshListElmnt, MakeArrayView(Element, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Read = Loc(5);
		CHECK((Builder.Emit(asBC_RDR4, MakeArrayView(&Read, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Track = Loc(8);
		CHECK((Builder.Emit(asBC_TrackRef, MakeArrayView(&Track, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_UntrackRef, MakeArrayView(&Track, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_ValidateRef, MakeArrayView(&Track, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand NullLocal = Loc(12);
		CHECK((Builder.Emit(asBC_ClrVPtr, MakeArrayView(&NullLocal, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&NullLocal, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_ResolveObjectPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_FreeNullV8, MakeArrayView(&NullLocal, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand CmpNull = Loc(12);
		CHECK((Builder.Emit(asBC_CmpPtrNull, MakeArrayView(&CmpNull, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand TypeOp = ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot);
		CHECK((Builder.Emit(asBC_OBJTYPE, MakeArrayView(&TypeOp, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_TYPEID, MakeArrayView(&TypeOp, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Zero = Imm32(0);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Zero, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Ret4(Builder, 5, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMResourceOpcodeMatrix.ObjectAllocCopyFreeAndGetRef", "[VM][VMResourceOpcodeMatrix]")
	{
		using namespace VMResourceOpcodeMatrixPrivate;
		ResetTraces();
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Type = Fixture.DefineType(TEXT("Point"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
		asCObjectProperty* X = Fixture.DefineProperty(*Type, "x", Fixture.Set->Primitive(ttInt));
		asCScriptFunction* Dtor = Fixture.DefineFunction(TEXT("Destruct"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {}, Type);
		CHECK((Fixture.Set->AddBehaviour(*Type, asBEHAVE_DESTRUCT, *Dtor)) == (asEDefinitionResult::Succeeded));
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(GenericDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 32, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Src = Loc(2);
		asSByteCodeOperand Dst = Loc(4);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Src, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), Imm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand TypeOp = ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot);
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Src, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_FinConstruct, MakeArrayView(&TypeOp, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Dst, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Set4(Builder, 6, 17)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand LoadSrc[2] = {Src, Imm16(static_cast<int16>(X->byteOffset))};
		CHECK((Builder.Emit(asBC_LoadRObjR, MakeArrayView(LoadSrc, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Temp = Loc(6);
		CHECK((Builder.Emit(asBC_WRTV4, MakeArrayView(&Temp, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Src, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Dst, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Size = Imm16(static_cast<int16>(sizeof(int32)));
		CHECK((Builder.Emit(asBC_COPY, MakeArrayView(&Size, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand LoadDst[2] = {Dst, Imm16(static_cast<int16>(X->byteOffset))};
		CHECK((Builder.Emit(asBC_LoadRObjR, MakeArrayView(LoadDst, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_RDR4, MakeArrayView(&Temp, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand FreeSrc[2] = {Src, ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot)};
		CHECK((Builder.Emit(asBC_FREE, MakeArrayView(FreeSrc, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand FreeDst[2] = {Dst, ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot)};
		CHECK((Builder.Emit(asBC_DestructScript, MakeArrayView(FreeDst, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Ret4(Builder, 6, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (17));
		Context->Release();
		Snapshot->Release();
		{
			FDetachedDefinitionFixture ValueFixture;
			asCScriptFunction* ValueRun = ValueFixture.DefineFunction(TEXT("LoadV"), TEXT(""), asFUNC_SCRIPT, ValueFixture.Set->Primitive(ttInt), {});
			CHECK(ValueFixture.FinalizeAndFreeze());
			FNativeEngineOwner ValueEngine;
			CHECK((ValueEngine.Ptr->RegisterExternalDefinitions(ValueFixture.TakeSet())) == (asERegistrationResult::Succeeded));
			asCByteCodeImageBuilder ValueBuilder;
			asUINT ValueSlot = 0;
			CHECK((ValueBuilder.AddFunctionRequirement(*ValueRun, ValueSlot)) == (asEByteCodeImageStatus::Succeeded));
			CHECK((ValueBuilder.BeginFunction(ValueRun->GetStableKey(), ValueRun->GetStableKey(), 16, ByteArgumentDwords(*ValueRun))) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Set4(ValueBuilder, 2, 17)) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand LoadV[2] = {Loc(2), Imm16(0)};
			CHECK((ValueBuilder.Emit(asBC_LoadVObjR, MakeArrayView(LoadV, 2))) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Out = Loc(4);
			CHECK((ValueBuilder.Emit(asBC_RDR4, MakeArrayView(&Out, 1))) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Ret4(ValueBuilder, 4)) == (asEByteCodeImageStatus::Succeeded));
			CHECK((ValueBuilder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
			TUniquePtr<asCByteCodeImage> ValueImage;
			CHECK((ValueBuilder.Finish(ValueImage)) == (asEByteCodeImageStatus::Succeeded));
			asCExecutableSnapshot* ValueSnapshot = nullptr;
			CHECK((asLinkByteCodeImage(*ValueEngine.Ptr, *ValueImage, ValueSnapshot)) == (asEByteCodeLinkStatus::Succeeded));
			asIScriptContext* ValueContext = ValueEngine.Ptr->CreateContext();
			CHECK((ValueContext->Prepare(ValueRun)) == (0));
			CHECK((ValueContext->Execute()) == (asEXECUTION_FINISHED));
			CHECK((static_cast<int32>(ValueContext->GetReturnDWord())) == (17));
			ValueContext->Release();
			ValueSnapshot->Release();
		}
	}

	TEST_CASE("AngelscriptCore.VM.VMResourceOpcodeMatrix.GetObjGetRefChkAndAddSi", "[VM][VMResourceOpcodeMatrix]")
	{
		using namespace VMResourceOpcodeMatrixPrivate;
		FDetachedDefinitionFixture Fixture;
		asCGlobalProperty* Global = nullptr;
		{
			if (!Fixture.BindContext()) { CHECK(false); return; }
			AS_NAMESPACE_QUALIFIER asSDeclarationIdentityDescriptor Namespace;
			Namespace.StableScope = Fixture.Scope;
			Namespace.Kind = AS_NAMESPACE_QUALIFIER asEDeclarationIdentityKind::Namespace;
			Namespace.Name = TEXT("G");
			AS_NAMESPACE_QUALIFIER asSStableKey Owner;
			CHECK((Fixture.Context->GetIdentityRegistry().InternDeclaration(Namespace, Owner)) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
			AS_NAMESPACE_QUALIFIER asSDeclarationIdentityDescriptor Declaration;
			Declaration.StableScope = Fixture.Scope;
			Declaration.Kind = AS_NAMESPACE_QUALIFIER asEDeclarationIdentityKind::GlobalVariable;
			Declaration.Name = TEXT("Slot");
			Declaration.Owner = Owner;
			asSStableKey Key;
			CHECK((Fixture.Context->GetIdentityRegistry().InternDeclaration(Declaration, Key)) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
			AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor TypeUse;
			TypeUse.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Primitive;
			TypeUse.Primitive = AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32;
			TypeUse.Qualifiers = AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Const;
			asSStableKey TypeKey;
			CHECK((Fixture.Context->GetIdentityRegistry().InternTypeUse(TypeUse, TypeKey)) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
			CHECK((Fixture.Set->CreateGlobalProperty(Key, TypeKey, "Slot", "G", Fixture.Set->Primitive(ttInt, true), Global)) == (asEDefinitionResult::Succeeded));
		}
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		int32 Storage = 42;
		CHECK((Engine.Ptr->BindGlobalStorage(Global->GetStableKey(), &Storage)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT RunSlot = 0;
		asUINT GlobalSlot = 0;
		CHECK((Builder.AddFunctionRequirement(*Function, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeRequirement Requirement;
		Requirement.Role = asEByteCodeRequirementRole::Global;
		Requirement.Key = Global->GetStableKey();
		Requirement.Name = TEXT("Slot");
		CHECK((Builder.AddRequirement(Requirement, GlobalSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 32, ByteArgumentDwords(*Function))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand GlobalOp = ByteSlot(asEByteCodeOperandKind::GlobalSlot, GlobalSlot);
		CHECK((Builder.Emit(asBC_PGA, MakeArrayView(&GlobalOp, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Store = Loc(8);
		CHECK((Builder.Emit(asBC_CpyRtoV8, MakeArrayView(&Store, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshNull, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand GetObj[2] = {Imm16(0), Loc(8)};
		CHECK((Builder.Emit(asBC_GETOBJ, MakeArrayView(GetObj, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Read = Loc(4);
		CHECK((Builder.Emit(asBC_RDR4, MakeArrayView(&Read, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshNull, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand GetRef[2] = {Imm16(0), Loc(4)};
		CHECK((Builder.Emit(asBC_GETREF, MakeArrayView(GetRef, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_CHKREF, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Add = Imm16(0);
		CHECK((Builder.Emit(asBC_ADDSi, MakeArrayView(&Add, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand ReadRef = Loc(6);
		CHECK((Builder.Emit(asBC_RDR4, MakeArrayView(&ReadRef, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Sum[3] = {Loc(7), Loc(4), Loc(6)};
		CHECK((Builder.Emit(asBC_ADDi, MakeArrayView(Sum, 3))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Ret4(Builder, 7, ByteArgumentDwords(*Function))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Function)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (84));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMResourceOpcodeMatrix.NullChecksThrow", "[VM][VMResourceOpcodeMatrix]")
	{
		using namespace VMResourceOpcodeMatrixPrivate;
		auto ExpectNull = [&](const TCHAR* Name, auto EmitBody)
		{
			FDetachedDefinitionFixture Fixture;
			asCScriptFunction* Run = Fixture.DefineFunction(Name, TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
			CHECK(Fixture.FinalizeAndFreeze());
			FNativeEngineOwner Engine;
			CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
			asCByteCodeImageBuilder Builder;
			asUINT Slot = 0;
			CHECK((Builder.AddFunctionRequirement(*Run, Slot)) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
			CHECK((EmitBody(Builder)) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Ret = Imm16(ByteArgumentDwords(*Run));
			CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
			TUniquePtr<asCByteCodeImage> Image;
			CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
			asCExecutableSnapshot* Snapshot = nullptr;
			CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
			asIScriptContext* Context = Engine.Ptr->CreateContext();
			CHECK((Context->Prepare(Run)) == (0));
			CHECK((Context->Execute()) == (asEXECUTION_EXCEPTION));
			CHECK(FCStringAnsi::Strstr(Context->GetExceptionString(), "Null pointer") != nullptr);
			Context->Release();
			Snapshot->Release();
		};
		ExpectNull(TEXT("ChkNullV"), [](asCByteCodeImageBuilder& Builder)
		{
			asSByteCodeOperand Local = Loc(2);
			asEByteCodeImageStatus Status = Builder.Emit(asBC_ClrVPtr, MakeArrayView(&Local, 1));
			if (Status != asEByteCodeImageStatus::Succeeded) return Status;
			return Builder.Emit(asBC_ChkNullV, MakeArrayView(&Local, 1));
		});
		ExpectNull(TEXT("ChkNullS"), [](asCByteCodeImageBuilder& Builder)
		{
			asEByteCodeImageStatus Status = Builder.Emit(asBC_PshNull, TConstArrayView<asSByteCodeOperand>());
			if (Status != asEByteCodeImageStatus::Succeeded) return Status;
			asSByteCodeOperand Off = Imm16(0);
			return Builder.Emit(asBC_ChkNullS, MakeArrayView(&Off, 1));
		});
		ExpectNull(TEXT("ChkRefS"), [](asCByteCodeImageBuilder& Builder)
		{
			asEByteCodeImageStatus Status = Builder.Emit(asBC_PshNull, TConstArrayView<asSByteCodeOperand>());
			if (Status != asEByteCodeImageStatus::Succeeded) return Status;
			return Builder.Emit(asBC_ChkRefS, TConstArrayView<asSByteCodeOperand>());
		});
		ExpectNull(TEXT("CHKREF"), [](asCByteCodeImageBuilder& Builder)
		{
			asEByteCodeImageStatus Status = Builder.Emit(asBC_PshNull, TConstArrayView<asSByteCodeOperand>());
			if (Status != asEByteCodeImageStatus::Succeeded) return Status;
			return Builder.Emit(asBC_CHKREF, TConstArrayView<asSByteCodeOperand>());
		});
	}

	TEST_CASE("AngelscriptCore.VM.VMResourceOpcodeMatrix.ObserversMarkersSuspendAndThrow", "[VM][VMResourceOpcodeMatrix]")
	{
		using namespace VMResourceOpcodeMatrixPrivate;
		ResetTraces();
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* ThrowRun = Fixture.DefineFunction(TEXT("ThrowRun"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		{
			asCByteCodeImageBuilder Builder;
			asUINT Slot = 0;
			CHECK((Builder.AddFunctionRequirement(*Run, Slot)) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.Emit(asBC_JitEntry, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.Emit(asBC_SaveReturnValue, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.Emit(asBC_SUSPEND, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Set4(Builder, 1, 42)) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Ret4(Builder, 1, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
			TUniquePtr<asCByteCodeImage> Image;
			CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
			asCExecutableSnapshot* Snapshot = nullptr;
			CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
			asCContext* Context = static_cast<asCContext*>(Engine.Ptr->CreateContext());
			CHECK((Context->SetLineCallback(&BoundLineCallback)) == (0));
			CHECK((Context->Prepare(Run)) == (0));
			CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
			CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
			CHECK(GNativeCalls > 0);
			Context->Release();
			Snapshot->Release();
		}
		{
			asCByteCodeImageBuilder Builder;
			asUINT Slot = 0;
			CHECK((Builder.AddFunctionRequirement(*ThrowRun, Slot)) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.BeginFunction(ThrowRun->GetStableKey(), ThrowRun->GetStableKey(), 4, ByteArgumentDwords(*ThrowRun))) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Kind = Imm16(1);
			CHECK((Builder.Emit(asBC_ThrowException, MakeArrayView(&Kind, 1))) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Ret = Imm16(ByteArgumentDwords(*ThrowRun));
			CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
			TUniquePtr<asCByteCodeImage> Image;
			CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
			asCExecutableSnapshot* Snapshot = nullptr;
			CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
			asIScriptContext* Context = Engine.Ptr->CreateContext();
			CHECK((Context->Prepare(ThrowRun)) == (0));
			CHECK((Context->Execute()) == (asEXECUTION_EXCEPTION));
			REQUIRE((Context->GetExceptionString()) != nullptr);
			Context->Release();
			Snapshot->Release();
		}
	}

	TEST_CASE("AngelscriptCore.VM.VMResourceOpcodeMatrix.CastStoreLoadAndCallIntf", "[VM][VMResourceOpcodeMatrix]")
	{
		using namespace VMResourceOpcodeMatrixPrivate;
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Base = Fixture.DefineType(TEXT("Base"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		asCObjectType* Derived = Fixture.DefineType(TEXT("Derived"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		asCObjectType* Other = Fixture.DefineType(TEXT("Other"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		CHECK((Fixture.Set->SetBaseType(*Derived, *Base)) == (asEDefinitionResult::Succeeded));
		asCScriptFunction* DerivedValue = Fixture.DefineFunction(
			TEXT("Value"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {}, Derived);
		asCScriptFunction* RunCast = Fixture.DefineFunction(TEXT("RunCast"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* RunIntf = Fixture.DefineFunction(TEXT("RunIntf"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		DerivedValue->vfTableIdx = 0;
		Derived->virtualFunctionTable.PushLast(DerivedValue);
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT BaseSlot = 0;
		asUINT DerivedSlot = 0;
		asUINT OtherSlot = 0;
		asUINT DerivedValueSlot = 0;
		asUINT RunCastSlot = 0;
		asUINT RunIntfSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Base, BaseSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddTypeRequirement(*Derived, DerivedSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddTypeRequirement(*Other, OtherSlot)) == (asEByteCodeImageStatus::Succeeded));
		EmitConstantReturn(Builder, DerivedValue, 2);
		CHECK((Builder.AddFunctionRequirement(*DerivedValue, DerivedValueSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*RunCast, RunCastSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*RunIntf, RunIntfSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(RunCast->GetStableKey(), RunCast->GetStableKey(), 16, ByteArgumentDwords(*RunCast))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Obj = Loc(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, DerivedSlot), Imm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand CastBase = ByteSlot(asEByteCodeOperandKind::TypeSlot, BaseSlot);
		CHECK((Builder.Emit(asBC_Cast, MakeArrayView(&CastBase, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Casted = Loc(4);
		CHECK((Builder.Emit(asBC_STOREOBJ, MakeArrayView(&Casted, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_LOADOBJ, MakeArrayView(&Casted, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_STOREOBJ, MakeArrayView(&Casted, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Casted, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_TNZ, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ok = Loc(6);
		CHECK((Builder.Emit(asBC_CpyRtoV4, MakeArrayView(&Ok, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand CastOther = ByteSlot(asEByteCodeOperandKind::TypeSlot, OtherSlot);
		CHECK((Builder.Emit(asBC_Cast, MakeArrayView(&CastOther, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_STOREOBJ, MakeArrayView(&Casted, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Casted, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_TZ, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Failed = Loc(7);
		CHECK((Builder.Emit(asBC_CpyRtoV4, MakeArrayView(&Failed, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AndOps[3] = {Loc(8), Ok, Failed};
		CHECK((Builder.Emit(asBC_BAND, MakeArrayView(AndOps, 3))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Ret4(Builder, 8, ByteArgumentDwords(*RunCast))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(RunIntf->GetStableKey(), RunIntf->GetStableKey(), 16, ByteArgumentDwords(*RunIntf))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand CallIntf = ByteSlot(asEByteCodeOperandKind::FunctionSlot, DerivedValueSlot);
		CHECK((Builder.Emit(asBC_CALLINTF, MakeArrayView(&CallIntf, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Temp = Loc(4);
		CHECK((Builder.Emit(asBC_CpyRtoV4, MakeArrayView(&Temp, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand FreeOps[2] = {Obj, ByteSlot(asEByteCodeOperandKind::TypeSlot, DerivedSlot)};
		CHECK((Builder.Emit(asBC_FREE, MakeArrayView(FreeOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Ret4(Builder, 4, ByteArgumentDwords(*RunIntf))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(RunCast)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (1));
		CHECK((Context->Prepare(RunIntf)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (2));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMResourceOpcodeMatrix.Thiscall1AddsSevenToReceiver", "[VM][VMResourceOpcodeMatrix]")
	{
		using namespace VMResourceOpcodeMatrixPrivate;
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Type = Fixture.DefineType(TEXT("ThisHost"), TEXT(""), asOBJ_VALUE | asOBJ_APP_CLASS);
		CHECK((Fixture.Set->SetNativeLayout(*Type, sizeof(FThisHost), alignof(FThisHost))) == (asEDefinitionResult::Succeeded));
		asSDefinitionParameter Addend = IntParam("addend");
		Addend.Type = Fixture.Set->Primitive(ttInt);
		asCScriptFunction* Method = Fixture.DefineFunction(
			TEXT("Add"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(&Addend, 1), Type);
		asSDefinitionParameter Receiver;
		Receiver.Name = "receiver";
		Receiver.Type = ObjectRef(Type);
		Receiver.Flags = asTM_INOUTREF;
		asCScriptFunction* Run = Fixture.DefineFunction(
			TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), MakeArrayView(&Receiver, 1));
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Method->GetStableKey(), asFUNCTION(GenericThiscallAdd), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT MethodSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Method, MethodSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Seven = Imm32(7);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Seven, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Self = Loc(0);
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Self, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, MethodSlot);
		CHECK((Builder.Emit(asBC_Thiscall1, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = Imm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		FThisHost Host;
		Host.Value = 5;
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->SetArgAddress(0, &Host)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((Host.Value) == (12));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (12));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMResourceOpcodeMatrix.GetObjRefReplacesStackWithHandleThenReadsSeventeen", "[VM][VMResourceOpcodeMatrix]")
	{
		using namespace VMResourceOpcodeMatrixPrivate;
		ResetTraces();
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Type = Fixture.DefineType(TEXT("Point"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
		asCObjectProperty* X = Fixture.DefineProperty(*Type, "x", Fixture.Set->Primitive(ttInt));
		asCScriptFunction* Dtor = Fixture.DefineFunction(TEXT("Destruct"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {}, Type);
		CHECK((Fixture.Set->AddBehaviour(*Type, asBEHAVE_DESTRUCT, *Dtor)) == (asEDefinitionResult::Succeeded));
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(GenericDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 32, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Handle = Loc(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Handle, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), Imm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Set4(Builder, 6, 17)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Load[2] = {Handle, Imm16(static_cast<int16>(X->byteOffset))};
		CHECK((Builder.Emit(asBC_LoadRObjR, MakeArrayView(Load, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Temp = Loc(6);
		CHECK((Builder.Emit(asBC_WRTV4, MakeArrayView(&Temp, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshNull, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand GetObjRef[2] = {Imm16(0), Handle};
		CHECK((Builder.Emit(asBC_GETOBJREF, MakeArrayView(GetObjRef, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Field = Imm16(static_cast<int16>(X->byteOffset));
		CHECK((Builder.Emit(asBC_ADDSi, MakeArrayView(&Field, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Out = Loc(8);
		CHECK((Builder.Emit(asBC_RDR4, MakeArrayView(&Out, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand FreeOps[2] = {Handle, ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot)};
		CHECK((Builder.Emit(asBC_FREE, MakeArrayView(FreeOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Ret4(Builder, 8, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (17));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMResourceOpcodeMatrix.LoadThisRReadsReceiverFieldSeventeenAndNullThrows", "[VM][VMResourceOpcodeMatrix]")
	{
		using namespace VMResourceOpcodeMatrixPrivate;
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Type = Fixture.DefineType(TEXT("ThisHost"), TEXT(""), asOBJ_VALUE | asOBJ_APP_CLASS);
		CHECK((Fixture.Set->SetNativeLayout(*Type, sizeof(FThisHost), alignof(FThisHost))) == (asEDefinitionResult::Succeeded));
		asCScriptFunction* Read = Fixture.DefineFunction(
			TEXT("Read"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {}, Type);
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT ReadSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Read, ReadSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Read->GetStableKey(), Read->GetStableKey(), 8, static_cast<asUINT>(AS_PTR_SIZE))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand LoadThis[2] = {Imm16(static_cast<int16>(offsetof(FThisHost, Value))), Imm32(0)};
		CHECK((Builder.Emit(asBC_LoadThisR, MakeArrayView(LoadThis, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Out = Loc(2);
		CHECK((Builder.Emit(asBC_RDR4, MakeArrayView(&Out, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Ret4(Builder, 2, AS_PTR_SIZE)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		FThisHost Host;
		Host.Value = 17;
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Read)) == (0));
		CHECK((Context->SetObject(&Host)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (17));
		CHECK((Context->Prepare(Read)) == (0));
		CHECK((Context->SetObject(nullptr)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_EXCEPTION));
		Context->Release();
		Snapshot->Release();
	}
}
