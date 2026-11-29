#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_bytecode_verifier.h"
#include "as_datatype.h"
#include "as_generic.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptfunction.h"
#include "frontend/Sema/as_type_identity.h"

namespace AngelscriptCoreTests_VM_VMIntegrationTests
{
namespace
{
	int32 GMixedGcDtorCount = 0;
	int32 GMixedTargetDtorCount = 0;

	struct alignas(8) FMixedNativeRecord
	{
		uint8 Tag;
		int32 Value;
		double Weight;
	};

	void GenericMixedGcDestruct(asIScriptGeneric* Generic)
	{
		(void)Generic;
		++GMixedGcDtorCount;
	}

	void GenericMixedTargetDestruct(asIScriptGeneric* Generic)
	{
		(void)Generic;
		++GMixedTargetDtorCount;
	}

	void GenericMixedSuspend(asIScriptGeneric* Generic)
	{
		(void)Generic;
		if (asIScriptContext* Context = asGetActiveContext())
		{
			Context->Suspend();
		}
	}

	asCDataType MakeMixedObjectRef(asCObjectType* Type)
	{
		asCDataType DataType = asCDataType::CreateType(Type, false);
		DataType.MakeReference(true);
		return DataType;
	}

	asSDefinitionParameter MakeMixedRefParam(const char* Name, const asCDataType& Type)
	{
		asSDefinitionParameter Parameter;
		Parameter.Name = Name;
		Parameter.Type = Type;
		Parameter.Flags = asTM_INOUTREF;
		return Parameter;
	}

	asEByteCodeImageStatus EmitMixedConstantReturn(asCByteCodeImageBuilder& Builder, asCScriptFunction* Function, int32 Value)
	{
		asUINT Slot = 0;
		asEByteCodeImageStatus Status = Builder.AddFunctionRequirement(*Function, Slot);
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		Status = Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 4, ByteArgumentDwords(*Function));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		asSByteCodeOperand Push = ByteImm32(Value);
		Status = Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Function));
		Status = Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		return Builder.EndFunction();
	}

	asEByteCodeImageStatus EmitMixedAllocHandleReturn(asCByteCodeImageBuilder& Builder, asCScriptFunction* Function, asUINT TypeSlot)
	{
		asUINT Slot = 0;
		asEByteCodeImageStatus Status = Builder.AddFunctionRequirement(*Function, Slot);
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		Status = Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 16, ByteArgumentDwords(*Function));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		asSByteCodeOperand Obj = ByteLocal(2);
		Status = Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
		Status = Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		Status = Builder.Emit(asBC_PshVPtr, MakeArrayView(&Obj, 1));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		Status = Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>());
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Function));
		Status = Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		return Builder.EndFunction();
	}

	struct FIntegrationThiscallHost
	{
		int32 Value = 0;
	};

	void GenericIntegrationThiscall(asIScriptGeneric* Generic)
	{
		FIntegrationThiscallHost* Self = static_cast<FIntegrationThiscallHost*>(Generic->GetObject());
		const int32 Addend = static_cast<int32>(Generic->GetArgDWord(0));
		Self->Value += Addend;
		Generic->SetReturnDWord(static_cast<asDWORD>(Self->Value));
	}

	asSByteCodeOperand ByteLabel(asUINT Index)
	{
		asSByteCodeOperand Operand;
		Operand.Kind = asEByteCodeOperandKind::Label;
		Operand.Label = Index;
		Operand.Immediate = static_cast<int64>(Index);
		return Operand;
	}

	asEByteCodeImageStatus EmitSetLocal(asCByteCodeImageBuilder& Builder, int32 Local, int32 Value)
	{
		asSByteCodeOperand Ops[2] = {ByteLocal(Local), ByteImm32(Value)};
		return Builder.Emit(asBC_SetV4, MakeArrayView(Ops, 2));
	}

	asEByteCodeImageStatus EmitTernary(asCByteCodeImageBuilder& Builder, asEBCInstr Opcode, int32 Dest, int32 Left, int32 Right)
	{
		asSByteCodeOperand Ops[3] = {ByteLocal(Dest), ByteLocal(Left), ByteLocal(Right)};
		return Builder.Emit(Opcode, MakeArrayView(Ops, 3));
	}

	asCGlobalProperty* DefineIntegrationGlobal(FDetachedDefinitionFixture& Fixture, const TCHAR* Name)
	{
		Fixture.Scope = TEXT("vm-integration-global");
		if (!Fixture.BindContext()) return nullptr;
		AS_NAMESPACE_QUALIFIER asSDeclarationIdentityDescriptor Namespace;
		Namespace.StableScope = Fixture.Scope;
		Namespace.Kind = AS_NAMESPACE_QUALIFIER asEDeclarationIdentityKind::Namespace;
		Namespace.Name = TEXT("G");
		AS_NAMESPACE_QUALIFIER asSStableKey Owner;
		if (Fixture.Context->GetIdentityRegistry().InternDeclaration(Namespace, Owner)
			!= AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded)
		{
			return nullptr;
		}
		AS_NAMESPACE_QUALIFIER asSDeclarationIdentityDescriptor Declaration;
		Declaration.StableScope = Fixture.Scope;
		Declaration.Kind = AS_NAMESPACE_QUALIFIER asEDeclarationIdentityKind::GlobalVariable;
		Declaration.Name = Name;
		Declaration.Owner = Owner;
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		if (Fixture.Context->GetIdentityRegistry().InternDeclaration(Declaration, Key)
			!= AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded)
		{
			return nullptr;
		}
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor TypeUse;
		TypeUse.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Primitive;
		TypeUse.Primitive = AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32;
		TypeUse.Qualifiers = AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Const;
		AS_NAMESPACE_QUALIFIER asSStableKey TypeKey;
		if (Fixture.Context->GetIdentityRegistry().InternTypeUse(TypeUse, TypeKey)
			!= AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded)
		{
			return nullptr;
		}
		asCGlobalProperty* Global = nullptr;
		if (Fixture.Set->CreateGlobalProperty(
			Key, TypeKey, TCHAR_TO_UTF8(Name), "G", Fixture.Set->Primitive(ttInt, true), Global)
			!= asEDefinitionResult::Succeeded)
		{
			return nullptr;
		}
		return Global;
	}

	asEByteCodeImageStatus AddGlobalRequirement(asCByteCodeImageBuilder& Builder, asCGlobalProperty& Global, asUINT& OutSlot)
	{
		asSByteCodeRequirement Requirement;
		Requirement.Role = asEByteCodeRequirementRole::Global;
		Requirement.Key = Global.GetStableKey();
		Requirement.Name = UTF8_TO_TCHAR(Global.name.AddressOf());
		return Builder.AddRequirement(Requirement, OutSlot);
	}

	asEByteCodeImageStatus EmitReturnLocal(asCByteCodeImageBuilder& Builder, int32 Local)
	{
		asSByteCodeOperand Copy = ByteLocal(Local);
		asEByteCodeImageStatus Status = Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Copy, 1));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		asSByteCodeOperand Ret = ByteImm16(0);
		return Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1));
	}

	asEByteCodeImageStatus EmitMixedThrow(asCByteCodeImageBuilder& Builder, asCScriptFunction* Function)
	{
		asUINT Slot = 0;
		asEByteCodeImageStatus Status = Builder.AddFunctionRequirement(*Function, Slot);
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		Status = Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 4, ByteArgumentDwords(*Function));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		asSByteCodeOperand Kind = ByteImm16(1);
		Status = Builder.Emit(asBC_ThrowException, MakeArrayView(&Kind, 1));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Function));
		Status = Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		return Builder.EndFunction();
	}
}



	TEST_CASE("AngelscriptCore.VM.VMIntegration.MixedImageStillReturnsFortyTwo", "[VM][VMIntegration]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT Slot = 0;
		Builder.AddFunctionRequirement(*Function, Slot);
		Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 4, ByteArgumentDwords(*Function));
		asSByteCodeOperand Push = ByteImm32(42);
		Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Function));
		Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1));
		Builder.EndFunction();
		TUniquePtr<asCByteCodeImage> Image;
		Builder.Finish(Image);
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Function)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMIntegration.MixedNativeDispatchDelegateSuspendCycleAndException", "[VM][VMIntegration]")
	{
		GMixedGcDtorCount = 0;
		GMixedTargetDtorCount = 0;

		FDetachedDefinitionFixture Fixture;
		asCObjectType* NativeType = Fixture.DefineType(TEXT("NativeRecord"), TEXT(""), asOBJ_VALUE | asOBJ_APP_CLASS);
		REQUIRE((NativeType) != nullptr);
		CHECK((Fixture.Set->SetNativeLayout(*NativeType, sizeof(FMixedNativeRecord), alignof(FMixedNativeRecord))) == (asEDefinitionResult::Succeeded));
		asCObjectProperty* NativeValue = nullptr;
		asSNativePropertyAddress ValueAddress;
		ValueAddress.Mode = asENativeAddressMode::Direct;
		ValueAddress.Offset = static_cast<int>(offsetof(FMixedNativeRecord, Value));
		CHECK((Fixture.Set->DefineNativeProperty(*NativeType, "Value", Fixture.Set->Primitive(ttInt), ValueAddress, NativeValue)) == (asEDefinitionResult::Succeeded));

		asCObjectType* Base = Fixture.DefineType(TEXT("Base"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		asCObjectType* Derived = Fixture.DefineType(TEXT("Derived"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		CHECK((Fixture.Set->SetBaseType(*Derived, *Base)) == (asEDefinitionResult::Succeeded));
		asCScriptFunction* BaseValue = Fixture.DefineFunction(TEXT("Value"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {}, Base);
		asCScriptFunction* DerivedValue = Fixture.DefineFunction(TEXT("Value"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {}, Derived);
		BaseValue->vfTableIdx = 0;
		DerivedValue->vfTableIdx = 0;
		Base->virtualFunctionTable.PushLast(BaseValue);
		Derived->virtualFunctionTable.PushLast(DerivedValue);

		asCObjectType* GcType = Fixture.DefineType(TEXT("GcNode"), TEXT(""), asOBJ_REF | asOBJ_GC | asOBJ_SCRIPT_OBJECT);
		asCObjectProperty* Next = nullptr;
		CHECK((Fixture.Set->AddProperty(*GcType, "Next", asCDataType::CreateObjectHandle(GcType, false), Next)) == (asEDefinitionResult::Succeeded));
		asCScriptFunction* GcDtor = Fixture.DefineFunction(TEXT("Destruct"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {}, GcType);
		CHECK((Fixture.Set->AddBehaviour(*GcType, asBEHAVE_DESTRUCT, *GcDtor)) == (asEDefinitionResult::Succeeded));

		asCObjectType* Target = Fixture.DefineType(TEXT("Target"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		asCScriptFunction* TargetDtor = Fixture.DefineFunction(TEXT("Destruct"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {}, Target);
		CHECK((Fixture.Set->AddBehaviour(*Target, asBEHAVE_DESTRUCT, *TargetDtor)) == (asEDefinitionResult::Succeeded));
		asCScriptFunction* TargetValue = Fixture.DefineFunction(TEXT("Value"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {}, Target);

		asCScriptFunction* Yield = Fixture.DefineFunction(TEXT("Yield"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {});
		asSDefinitionParameter Record = MakeMixedRefParam("record", MakeMixedObjectRef(NativeType));
		asCScriptFunction* NativeWrite = Fixture.DefineFunction(
			TEXT("NativeWrite"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), MakeArrayView(&Record, 1));
		asCScriptFunction* DispatchRun = Fixture.DefineFunction(TEXT("DispatchRun"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* CycleRun = Fixture.DefineFunction(TEXT("CycleRun"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* SuspendRun = Fixture.DefineFunction(TEXT("SuspendRun"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* AllocTargetFn = Fixture.DefineFunction(
			TEXT("AllocTarget"), TEXT(""), asFUNC_SCRIPT, MakeMixedObjectRef(Target), {});
		asCScriptFunction* ThrowFn = Fixture.DefineFunction(TEXT("Throw"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());

		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		Engine.Ptr->SetEngineProperty(asEP_AUTO_GARBAGE_COLLECT, 0);
		CHECK((Engine.Ptr->BindNativeFunction(GcDtor->GetStableKey(), asFUNCTION(GenericMixedGcDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(TargetDtor->GetStableKey(), asFUNCTION(GenericMixedTargetDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Yield->GetStableKey(), asFUNCTION(GenericMixedSuspend), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));

		asCByteCodeImageBuilder Builder;
		asUINT NativeTypeSlot = 0;
		asUINT DerivedTypeSlot = 0;
		asUINT GcTypeSlot = 0;
		asUINT TargetTypeSlot = 0;
		asUINT BaseValueSlot = 0;
		asUINT YieldSlot = 0;
		asUINT NativeWriteSlot = 0;
		asUINT DispatchSlot = 0;
		asUINT CycleSlot = 0;
		asUINT SuspendSlot = 0;
		CHECK((Builder.AddTypeRequirement(*NativeType, NativeTypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddTypeRequirement(*Base, DerivedTypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddTypeRequirement(*Derived, DerivedTypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddTypeRequirement(*GcType, GcTypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddTypeRequirement(*Target, TargetTypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitMixedConstantReturn(Builder, BaseValue, 1)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitMixedConstantReturn(Builder, DerivedValue, 2)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitMixedConstantReturn(Builder, TargetValue, 42)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitMixedAllocHandleReturn(Builder, AllocTargetFn, TargetTypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitMixedThrow(Builder, ThrowFn)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*BaseValue, BaseValueSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Yield, YieldSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*NativeWrite, NativeWriteSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*DispatchRun, DispatchSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*CycleRun, CycleSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*SuspendRun, SuspendSlot)) == (asEByteCodeImageStatus::Succeeded));

		CHECK((Builder.BeginFunction(NativeWrite->GetStableKey(), NativeWrite->GetStableKey(), 8, ByteArgumentDwords(*NativeWrite))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Acc = ByteLocal(1);
		asSByteCodeOperand Seven = ByteImm32(7);
		asSByteCodeOperand SetSeven[2] = {Acc, Seven};
		CHECK((Builder.Emit(asBC_SetV4, MakeArrayView(SetSeven, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Self = ByteLocal(0);
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Self, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand ValueOff = ByteImm16(static_cast<int16>(NativeValue->byteOffset));
		CHECK((Builder.Emit(asBC_ADDSi, MakeArrayView(&ValueOff, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_WRTV4, MakeArrayView(&Acc, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Self, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_ADDSi, MakeArrayView(&ValueOff, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_RDR4, MakeArrayView(&Acc, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Acc, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*NativeWrite));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));

		CHECK((Builder.BeginFunction(DispatchRun->GetStableKey(), DispatchRun->GetStableKey(), 16, ByteArgumentDwords(*DispatchRun))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand DerivedLocal = ByteLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&DerivedLocal, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocDerived[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, DerivedTypeSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocDerived, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&DerivedLocal, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand CallIntf = ByteSlot(asEByteCodeOperandKind::FunctionSlot, BaseValueSlot);
		CHECK((Builder.Emit(asBC_CALLINTF, MakeArrayView(&CallIntf, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand DispatchTemp = ByteLocal(4);
		CHECK((Builder.Emit(asBC_CpyRtoV4, MakeArrayView(&DispatchTemp, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand FreeDerived[2] = {DerivedLocal, ByteSlot(asEByteCodeOperandKind::TypeSlot, DerivedTypeSlot)};
		CHECK((Builder.Emit(asBC_FREE, MakeArrayView(FreeDerived, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&DispatchTemp, 1))) == (asEByteCodeImageStatus::Succeeded));
		Ret = ByteImm16(ByteArgumentDwords(*DispatchRun));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));

		CHECK((Builder.BeginFunction(CycleRun->GetStableKey(), CycleRun->GetStableKey(), 16, ByteArgumentDwords(*CycleRun))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Cycle = ByteLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Cycle, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocCycle[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, GcTypeSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocCycle, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Cycle, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Cycle, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand NextOff = ByteImm16(static_cast<int16>(Next->byteOffset));
		CHECK((Builder.Emit(asBC_ADDSi, MakeArrayView(&NextOff, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand RefType = ByteSlot(asEByteCodeOperandKind::TypeSlot, GcTypeSlot);
		CHECK((Builder.Emit(asBC_REFCPY, MakeArrayView(&RefType, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand FreeCycle[2] = {Cycle, ByteSlot(asEByteCodeOperandKind::TypeSlot, GcTypeSlot)};
		CHECK((Builder.Emit(asBC_FREE, MakeArrayView(FreeCycle, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Zero = ByteImm32(0);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Zero, 1))) == (asEByteCodeImageStatus::Succeeded));
		Ret = ByteImm16(ByteArgumentDwords(*CycleRun));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		const int32 CycleEnd = static_cast<int32>(Builder.EndFunction());
		CHECK((CycleEnd) == (0));

		CHECK((Builder.BeginFunction(SuspendRun->GetStableKey(), SuspendRun->GetStableKey(), 8, ByteArgumentDwords(*SuspendRun))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand SuspendAcc = ByteLocal(1);
		asSByteCodeOperand One = ByteImm32(1);
		asSByteCodeOperand SetOne[2] = {SuspendAcc, One};
		CHECK((Builder.Emit(asBC_SetV4, MakeArrayView(SetOne, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand YieldCall = ByteSlot(asEByteCodeOperandKind::FunctionSlot, YieldSlot);
		CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&YieldCall, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_SUSPEND, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Three = ByteImm32(3);
		asSByteCodeOperand SetThree[2] = {SuspendAcc, Three};
		CHECK((Builder.Emit(asBC_SetV4, MakeArrayView(SetThree, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&SuspendAcc, 1))) == (asEByteCodeImageStatus::Succeeded));
		Ret = ByteImm16(ByteArgumentDwords(*SuspendRun));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));

		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));

		FMixedNativeRecord RecordValue;
		FMemory::Memset(&RecordValue, 0xAA, sizeof(RecordValue));
		RecordValue.Tag = 3;
		RecordValue.Value = 1;
		RecordValue.Weight = 1.5;
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(NativeWrite)) == (0));
		CHECK((Context->SetArgAddress(0, &RecordValue)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (7));
		CHECK((RecordValue.Value) == (7));
		CHECK((RecordValue.Tag) == (static_cast<uint8>(3)));
		CHECK(RecordValue.Weight == 1.5);

		CHECK((Context->Prepare(DispatchRun)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (2));

		CHECK((Context->Prepare(CycleRun)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((GMixedGcDtorCount) == (0));
		Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE);
		CHECK((GMixedGcDtorCount) == (1));

		CHECK((Context->Prepare(SuspendRun)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_SUSPENDED));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (3));

		CHECK((Context->Prepare(AllocTargetFn)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		void* Receiver = Context->GetReturnAddress();
		REQUIRE((Receiver) != nullptr);
		asIScriptFunction* Delegate = Engine.Ptr->CreateDelegate(TargetValue, Receiver);
		REQUIRE((Delegate) != nullptr);
		CHECK(Delegate->GetDelegateObject() == Receiver);
		asILockableSharedBool* Weak = Engine.Ptr->GetWeakRefFlagOfScriptObject(Receiver, Target);
		REQUIRE((Weak) != nullptr);
		CHECK_FALSE((Weak->Get()));
		CHECK((GMixedTargetDtorCount) == (0));
		CHECK((Context->Unprepare()) == (0));
		Engine.Ptr->ReleaseScriptObject(Receiver, Target);
		CHECK((GMixedTargetDtorCount) == (0));
		Delegate->Release();
		Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE);
		CHECK((GMixedTargetDtorCount) == (1));
		CHECK(Weak->Get());
		Weak->Release();

		CHECK((Context->Prepare(ThrowFn)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_EXCEPTION));
		REQUIRE((Context->GetExceptionString()) != nullptr);
		CHECK((Context->Prepare(ThrowFn)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_EXCEPTION));

		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMIntegration.RejectsRetiredReservedAndPseudoOpcodes", "[VM][VMIntegration]")
	{
		auto VerifyUnknown = [](asEBCInstr Opcode)
		{
			asCByteCodeImageBuilder Builder;
			const asSStableKey Function = []()
			{
				uint8 Bytes[32] = {};
				Bytes[0] = 7;
				asSStableKey Key;
				asSStableKey::TryCreate(MakeArrayView(Bytes, 32), Key);
				return Key;
			}();
			Builder.BeginFunction(Function, Function, 4, 0);
			asSByteCodeOperand Push = ByteImm32(1);
			Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1));
			asSByteCodeOperand Ret = ByteImm16(0);
			Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1));
			Builder.EndFunction();
			TUniquePtr<asCByteCodeImage> Image;
			CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
			Image->Functions[0].Instructions[0].Opcode = Opcode;
			CHECK((asCByteCodeVerifier::Verify(*Image)) == (asEByteCodeVerifyStatus::UnknownOpcode));
		};
		VerifyUnknown(asBC_STR);
		for (int32 Value = static_cast<int32>(asBC_MAXBYTECODE) + 1; Value <= 250; ++Value)
		{
			VerifyUnknown(static_cast<asEBCInstr>(Value));
		}
		VerifyUnknown(asBC_VarDecl);
		VerifyUnknown(asBC_Block);
		VerifyUnknown(asBC_ObjInfo);
		VerifyUnknown(asBC_LINE);
		VerifyUnknown(asBC_LABEL);
	}

	TEST_CASE("AngelscriptCore.VM.VMIntegration.IntegerWidthShiftCompareAndJumpFamilies", "[VM][VMIntegration]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT Slot = 0;
		CHECK((Builder.AddFunctionRequirement(*Function, Slot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 32, ByteArgumentDwords(*Function))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 1, 21)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 2, 1)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitTernary(Builder, asBC_BSLL, 3, 1, 2)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 4, 48)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 5, 6)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitTernary(Builder, asBC_SUBi, 6, 4, 5)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitTernary(Builder, asBC_BAND, 7, 3, 6)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 8, 2)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitTernary(Builder, asBC_DIVi, 9, 3, 8)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitTernary(Builder, asBC_MODi, 10, 3, 8)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Neg = ByteLocal(10);
		CHECK((Builder.Emit(asBC_NEGi, MakeArrayView(&Neg, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Inc = ByteLocal(7);
		CHECK((Builder.Emit(asBC_IncVi, MakeArrayView(&Inc, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Cmp[2] = {ByteLocal(7), ByteLocal(3)};
		CHECK((Builder.Emit(asBC_CMPi, MakeArrayView(Cmp, 2))) == (asEByteCodeImageStatus::Succeeded));
		const asUINT Skip = Builder.NewLabel();
		const asUINT Done = Builder.NewLabel();
		asSByteCodeOperand Js = ByteLabel(Skip);
		CHECK((Builder.Emit(asBC_JS, MakeArrayView(&Js, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand ToDone = ByteLabel(Done);
		CHECK((Builder.Emit(asBC_JMP, MakeArrayView(&ToDone, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BindLabel(Skip)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 3, 0)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BindLabel(Done)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Zero = ByteLocal(10);
		CHECK((Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Zero, 1))) == (asEByteCodeImageStatus::Succeeded));
		const asUINT AfterLow = Builder.NewLabel();
		asSByteCodeOperand JLow = ByteLabel(AfterLow);
		CHECK((Builder.Emit(asBC_JLowNZ, MakeArrayView(&JLow, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BindLabel(AfterLow)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitReturnLocal(Builder, 3)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Function)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMIntegration.FloatDoubleConversionAndPowerFamilies", "[VM][VMIntegration]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		float Left = 1.5f;
		float Right = 2.0f;
		int32 LeftBits = 0;
		int32 RightBits = 0;
		FMemory::Memcpy(&LeftBits, &Left, sizeof(LeftBits));
		FMemory::Memcpy(&RightBits, &Right, sizeof(RightBits));
		asCByteCodeImageBuilder Builder;
		asUINT Slot = 0;
		CHECK((Builder.AddFunctionRequirement(*Function, Slot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 32, ByteArgumentDwords(*Function))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 1, LeftBits)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 2, RightBits)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitTernary(Builder, asBC_ADDf, 3, 1, 2)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Conv[2] = {ByteLocal(4), ByteLocal(3)};
		CHECK((Builder.Emit(asBC_fTOi, MakeArrayView(Conv, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 5, 2)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 6, 3)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitTernary(Builder, asBC_POWi, 7, 5, 6)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Sum[3] = {ByteLocal(8), ByteLocal(4), ByteLocal(7)};
		CHECK((Builder.Emit(asBC_ADDi, MakeArrayView(Sum, 3))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Set8[2] = {ByteLocal(10), ByteImm64(5)};
		CHECK((Builder.Emit(asBC_SetV8, MakeArrayView(Set8, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Narrow[2] = {ByteLocal(11), ByteLocal(10)};
		CHECK((Builder.Emit(asBC_i64TOi, MakeArrayView(Narrow, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Final[3] = {ByteLocal(12), ByteLocal(8), ByteLocal(11)};
		CHECK((Builder.Emit(asBC_ADDi, MakeArrayView(Final, 3))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitReturnLocal(Builder, 12)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Function)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (16));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMIntegration.CopyScriptNullThrowsThenListInitReturnsFortyTwo", "[VM][VMIntegration]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* CopyFn = Fixture.DefineFunction(TEXT("CopyNull"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* ListFn = Fixture.DefineFunction(TEXT("ListRun"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* ConstructFn = Fixture.DefineFunction(TEXT("ConstructRun"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCObjectType* Type = Fixture.DefineType(TEXT("CopyHost"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT CopySlot = 0;
		asUINT ListSlot = 0;
		asUINT ConstructSlot = 0;
		asUINT TypeSlot = 0;
		CHECK((Builder.AddFunctionRequirement(*CopyFn, CopySlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*ListFn, ListSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*ConstructFn, ConstructSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(CopyFn->GetStableKey(), CopyFn->GetStableKey(), 8, ByteArgumentDwords(*CopyFn))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshNull, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshNull, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand TypeOp = ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot);
		CHECK((Builder.Emit(asBC_CopyScript, MakeArrayView(&TypeOp, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*CopyFn));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(ListFn->GetStableKey(), ListFn->GetStableKey(), 32, ByteArgumentDwords(*ListFn))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocMem[2] = {ByteLocal(8), ByteImm32(16)};
		CHECK((Builder.Emit(asBC_AllocMem, MakeArrayView(AllocMem, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand ListSize[3] = {ByteLocal(8), ByteImm32(0), ByteImm32(1)};
		CHECK((Builder.Emit(asBC_SetListSize, MakeArrayView(ListSize, 3))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand ListTypeOps[3] = {ByteLocal(8), ByteImm32(4), ByteImm32(1)};
		CHECK((Builder.Emit(asBC_SetListType, MakeArrayView(ListTypeOps, 3))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Element[2] = {ByteLocal(8), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_PshListElmnt, MakeArrayView(Element, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 4, 42)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Write = ByteLocal(4);
		CHECK((Builder.Emit(asBC_WRTV4, MakeArrayView(&Write, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshListElmnt, MakeArrayView(Element, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Read = ByteLocal(5);
		CHECK((Builder.Emit(asBC_RDR4, MakeArrayView(&Read, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Track = ByteLocal(8);
		CHECK((Builder.Emit(asBC_TrackRef, MakeArrayView(&Track, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_UntrackRef, MakeArrayView(&Track, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_ValidateRef, MakeArrayView(&Track, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand NullLocal = ByteLocal(12);
		CHECK((Builder.Emit(asBC_ClrVPtr, MakeArrayView(&NullLocal, 1))) == (asEByteCodeImageStatus::Succeeded));
		// ResolveObjectPtr reads the address of a valid UObject pointer cell.
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&NullLocal, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_ResolveObjectPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_FreeNullV8, MakeArrayView(&NullLocal, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand CmpNull = ByteLocal(12);
		CHECK((Builder.Emit(asBC_CmpPtrNull, MakeArrayView(&CmpNull, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitReturnLocal(Builder, 5)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(ConstructFn->GetStableKey(), ConstructFn->GetStableKey(), 16, ByteArgumentDwords(*ConstructFn))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Obj = ByteLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_FinConstruct, MakeArrayView(&TypeOp, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand FreeOps[2] = {Obj, ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot)};
		CHECK((Builder.Emit(asBC_FREE, MakeArrayView(FreeOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 4, 1)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitReturnLocal(Builder, 4)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(CopyFn)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_EXCEPTION));
		CHECK((Context->Prepare(ListFn)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		CHECK((Context->Prepare(ConstructFn)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (1));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMIntegration.Thiscall1AddsSevenToReceiver", "[VM][VMIntegration]")
	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Type = Fixture.DefineType(TEXT("ThisHost"), TEXT(""), asOBJ_VALUE | asOBJ_APP_CLASS);
		CHECK((Fixture.Set->SetNativeLayout(*Type, sizeof(FIntegrationThiscallHost), alignof(FIntegrationThiscallHost))) == (asEDefinitionResult::Succeeded));
		asSDefinitionParameter Addend;
		Addend.Name = "addend";
		Addend.Type = Fixture.Set->Primitive(ttInt);
		asCScriptFunction* Method = Fixture.DefineFunction(
			TEXT("Add"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(&Addend, 1), Type);
		asCDataType ReceiverType = asCDataType::CreateType(Type, false);
		ReceiverType.MakeReference(true);
		asSDefinitionParameter Receiver;
		Receiver.Name = "receiver";
		Receiver.Type = ReceiverType;
		Receiver.Flags = asTM_INOUTREF;
		asCScriptFunction* Run = Fixture.DefineFunction(
			TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), MakeArrayView(&Receiver, 1));
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Method->GetStableKey(), asFUNCTION(GenericIntegrationThiscall), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT MethodSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Method, MethodSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Seven = ByteImm32(7);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Seven, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Self = ByteLocal(0);
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Self, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, MethodSlot);
		CHECK((Builder.Emit(asBC_Thiscall1, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		FIntegrationThiscallHost Host;
		Host.Value = 5;
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->SetArgAddress(0, &Host)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((Host.Value) == (12));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMIntegration.MemoryWidthIncAndSwapFamilies", "[VM][VMIntegration]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT Slot = 0;
		CHECK((Builder.AddFunctionRequirement(*Function, Slot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 16, ByteArgumentDwords(*Function))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Set1[2] = {ByteLocal(1), ByteImm32(7)};
		CHECK((Builder.Emit(asBC_SetV1, MakeArrayView(Set1, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ld = ByteLocal(1);
		CHECK((Builder.Emit(asBC_LDV, MakeArrayView(&Ld, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_INCi8, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Set2[2] = {ByteLocal(2), ByteImm32(1)};
		CHECK((Builder.Emit(asBC_SetV2, MakeArrayView(Set2, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Copy[2] = {ByteLocal(3), ByteLocal(1)};
		CHECK((Builder.Emit(asBC_CpyVtoV4, MakeArrayView(Copy, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand ToR1 = ByteLocal(3);
		CHECK((Builder.Emit(asBC_CpyVtoR1, MakeArrayView(&ToR1, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_ClrHi, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand FromR = ByteLocal(4);
		CHECK((Builder.Emit(asBC_CpyRtoV4, MakeArrayView(&FromR, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Add[3] = {ByteLocal(5), ByteLocal(4), ByteLocal(2)};
		CHECK((Builder.Emit(asBC_ADDi, MakeArrayView(Add, 3))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Psh = ByteLocal(5);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Psh, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_SwapPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitReturnLocal(Builder, 5)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Function)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (9));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMIntegration.GlobalStoragePgaPshG4Roundtrip", "[VM][VMIntegration]")
	{
		FDetachedDefinitionFixture Fixture;
		asCGlobalProperty* Global = DefineIntegrationGlobal(Fixture, TEXT("Counter"));
		REQUIRE((Global) != nullptr);
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		int32 Storage = 7;
		CHECK((Engine.Ptr->BindGlobalStorage(Global->GetStableKey(), &Storage)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT RunSlot = 0;
		asUINT GlobalSlot = 0;
		CHECK((Builder.AddFunctionRequirement(*Function, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((AddGlobalRequirement(Builder, *Global, GlobalSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 16, ByteArgumentDwords(*Function))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand GlobalOp = ByteSlot(asEByteCodeOperandKind::GlobalSlot, GlobalSlot);
		asSByteCodeOperand CopyIn[2] = {ByteLocal(1), GlobalOp};
		CHECK((Builder.Emit(asBC_CpyGtoV4, MakeArrayView(CopyIn, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 2, 35)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand CopyOut[2] = {ByteLocal(2), GlobalOp};
		CHECK((Builder.Emit(asBC_CpyVtoG4, MakeArrayView(CopyOut, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand SetG[2] = {GlobalOp, ByteImm32(42)};
		CHECK((Builder.Emit(asBC_SetG4, MakeArrayView(SetG, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Load[2] = {ByteLocal(3), GlobalOp};
		CHECK((Builder.Emit(asBC_LdGRdR4, MakeArrayView(Load, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshG4, MakeArrayView(&GlobalOp, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Zero = ByteImm32(0);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Zero, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PGA, MakeArrayView(&GlobalOp, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_LDG, MakeArrayView(&GlobalOp, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitReturnLocal(Builder, 3)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Function)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		CHECK((Storage) == (42));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMIntegration.GetObjMovesHandleThenGetRefReadsFortyTwo", "[VM][VMIntegration]")
	{
		FDetachedDefinitionFixture Fixture;
		asCGlobalProperty* Global = DefineIntegrationGlobal(Fixture, TEXT("Slot"));
		REQUIRE((Global) != nullptr);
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
		CHECK((AddGlobalRequirement(Builder, *Global, GlobalSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 32, ByteArgumentDwords(*Function))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand GlobalOp = ByteSlot(asEByteCodeOperandKind::GlobalSlot, GlobalSlot);
		CHECK((Builder.Emit(asBC_PGA, MakeArrayView(&GlobalOp, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Store = ByteLocal(8);
		CHECK((Builder.Emit(asBC_CpyRtoV8, MakeArrayView(&Store, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshNull, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand GetObj[2] = {ByteImm16(0), ByteLocal(8)};
		CHECK((Builder.Emit(asBC_GETOBJ, MakeArrayView(GetObj, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Read = ByteLocal(4);
		CHECK((Builder.Emit(asBC_RDR4, MakeArrayView(&Read, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 5, 0)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshNull, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand GetRef[2] = {ByteImm16(0), ByteLocal(4)};
		CHECK((Builder.Emit(asBC_GETREF, MakeArrayView(GetRef, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand ReadRef = ByteLocal(6);
		CHECK((Builder.Emit(asBC_RDR4, MakeArrayView(&ReadRef, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Sum[3] = {ByteLocal(7), ByteLocal(4), ByteLocal(6)};
		CHECK((Builder.Emit(asBC_ADDi, MakeArrayView(Sum, 3))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitReturnLocal(Builder, 7)) == (asEByteCodeImageStatus::Succeeded));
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

	TEST_CASE("AngelscriptCore.VM.VMIntegration.JmppIndexOneSkipsNextStore", "[VM][VMIntegration]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT Slot = 0;
		CHECK((Builder.AddFunctionRequirement(*Function, Slot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 16, ByteArgumentDwords(*Function))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 2, 42)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 1, 1)) == (asEByteCodeImageStatus::Succeeded));
		const asUINT StoreZero = Builder.NewLabel();
		const asUINT Done = Builder.NewLabel();
		asSByteCodeOperand Jmpp[2] = {ByteLocal(1), ByteImm32(1)};
		CHECK((Builder.Emit(asBC_JMPP, MakeArrayView(Jmpp, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand ToStore;
		ToStore.Kind = asEByteCodeOperandKind::Label; ToStore.Label = StoreZero; ToStore.Immediate = StoreZero;
		asSByteCodeOperand ToDone;
		ToDone.Kind = asEByteCodeOperandKind::Label; ToDone.Label = Done; ToDone.Immediate = Done;
		CHECK((Builder.Emit(asBC_JMP, MakeArrayView(&ToStore, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_JMP, MakeArrayView(&ToDone, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BindLabel(StoreZero)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 2, 0)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BindLabel(Done)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitReturnLocal(Builder, 2)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Function)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMIntegration.RemainingWidthShiftFloatJumpAliases", "[VM][VMIntegration]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT Slot = 0;
		CHECK((Builder.AddFunctionRequirement(*Function, Slot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 48, ByteArgumentDwords(*Function))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 1, 40)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AddIi[3] = {ByteLocal(2), ByteLocal(1), ByteImm32(2)};
		CHECK((Builder.Emit(asBC_ADDIi, MakeArrayView(AddIi, 3))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Bnot = ByteLocal(3);
		CHECK((EmitSetLocal(Builder, 3, 1)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_BNOT, MakeArrayView(&Bnot, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_BNOT, MakeArrayView(&Bnot, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand NotOp = ByteLocal(3);
		CHECK((Builder.Emit(asBC_NOT, MakeArrayView(&NotOp, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitTernary(Builder, asBC_BOR, 4, 3, 3)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitTernary(Builder, asBC_BXOR, 5, 4, 3)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 6, 1)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitTernary(Builder, asBC_BSRL, 7, 2, 6)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitTernary(Builder, asBC_BSRA, 8, 2, 6)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 9, 84)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 10, 2)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitTernary(Builder, asBC_DIVu, 11, 9, 10)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitTernary(Builder, asBC_MODu, 12, 9, 10)) == (asEByteCodeImageStatus::Succeeded));
		float Two = 2.0f;
		int32 TwoBits = 0;
		FMemory::Memcpy(&TwoBits, &Two, sizeof(TwoBits));
		CHECK((EmitSetLocal(Builder, 13, TwoBits)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand NegF = ByteLocal(13);
		CHECK((Builder.Emit(asBC_NEGf, MakeArrayView(&NegF, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_NEGf, MakeArrayView(&NegF, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Set8[2] = {ByteLocal(16), ByteImm64(3)};
		CHECK((Builder.Emit(asBC_SetV8, MakeArrayView(Set8, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand NegD = ByteLocal(16);
		CHECK((Builder.Emit(asBC_NEGd, MakeArrayView(&NegD, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_NEGd, MakeArrayView(&NegD, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Cmp[2] = {ByteLocal(2), ByteLocal(12)};
		CHECK((Builder.Emit(asBC_CMPi, MakeArrayView(Cmp, 2))) == (asEByteCodeImageStatus::Succeeded));
		const asUINT SkipZero = Builder.NewLabel();
		const asUINT Done = Builder.NewLabel();
		asSByteCodeOperand Jp = ByteLabel(SkipZero);
		CHECK((Builder.Emit(asBC_JP, MakeArrayView(&Jp, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 2, 0)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BindLabel(SkipZero)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Jns = ByteLabel(Done);
		CHECK((Builder.Emit(asBC_JNS, MakeArrayView(&Jns, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitSetLocal(Builder, 2, 0)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BindLabel(Done)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Jnp = ByteLabel(SkipZero);
		CHECK((Builder.Emit(asBC_JNP, MakeArrayView(&Jnp, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((EmitReturnLocal(Builder, 2)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Function)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		Context->Release();
		Snapshot->Release();
	}
}
