#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_datatype.h"
#include "as_generic.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"
#include "Misc/ScopeExit.h"

namespace AngelscriptCoreTests_VM_VMDispatchTests
{
namespace
{
	int32 GDispatchDtorCount = 0;

	void GenericFortyTwo(asIScriptGeneric* Generic)
	{
		Generic->SetReturnDWord(42);
	}

	void GenericDispatchDestruct(asIScriptGeneric* Generic)
	{
		(void)Generic;
		++GDispatchDtorCount;
	}

	void EmitConstantReturn(asCByteCodeImageBuilder& Builder, asCScriptFunction* Function, int32 Value)
	{
		asUINT Slot = 0;
		Builder.AddFunctionRequirement(*Function, Slot);
		Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 4, ByteArgumentDwords(*Function));
		asSByteCodeOperand Push = ByteImm32(Value);
		Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Function));
		Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1));
		Builder.EndFunction();
	}

	asCDataType MakeDispatchObjectRef(asCObjectType* Type)
	{
		asCDataType DataType = asCDataType::CreateType(Type, false);
		DataType.MakeReference(true);
		return DataType;
	}
}



	TEST_CASE("AngelscriptCore.VM.VMDispatch.MethodFunctionExecutesThroughSnapshot", "[VM][VMDispatch]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Value"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT Slot = 0;
		Builder.AddFunctionRequirement(*Function, Slot);
		Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 4, ByteArgumentDwords(*Function));
		asSByteCodeOperand Push = ByteImm32(2);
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
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (2));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMDispatch.DerivedDispatchThroughBaseChoosesTwo", "[VM][VMDispatch]")
	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Base = Fixture.DefineType(TEXT("Base"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		asCObjectType* Derived = Fixture.DefineType(TEXT("Derived"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		CHECK((Fixture.Set->SetBaseType(*Derived, *Base)) == (asEDefinitionResult::Succeeded));
		asCScriptFunction* BaseValue = Fixture.DefineFunction(TEXT("Value"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {}, Base);
		asCScriptFunction* DerivedValue = Fixture.DefineFunction(TEXT("Value"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {}, Derived);
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		BaseValue->vfTableIdx = 0;
		DerivedValue->vfTableIdx = 0;
		Base->virtualFunctionTable.PushLast(BaseValue);
		Derived->virtualFunctionTable.PushLast(DerivedValue);
		CHECK(Fixture.FinalizeAndFreeze());
		const asSStableKey BaseKey = BaseValue->GetStableKey();
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT BaseTypeSlot = 0;
		asUINT DerivedTypeSlot = 0;
		asUINT BaseValueSlot = 0;
		asUINT DerivedValueSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Base, BaseTypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddTypeRequirement(*Derived, DerivedTypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		EmitConstantReturn(Builder, BaseValue, 1);
		EmitConstantReturn(Builder, DerivedValue, 2);
		CHECK((Builder.AddFunctionRequirement(*BaseValue, BaseValueSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*DerivedValue, DerivedValueSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Obj = ByteLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, DerivedTypeSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, BaseValueSlot);
		CHECK((Builder.Emit(asBC_CALLINTF, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Temp = ByteLocal(4);
		CHECK((Builder.Emit(asBC_CpyRtoV4, MakeArrayView(&Temp, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand FreeOps[2] = {Obj, ByteSlot(asEByteCodeOperandKind::TypeSlot, DerivedTypeSlot)};
		CHECK((Builder.Emit(asBC_FREE, MakeArrayView(FreeOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Temp, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (2));
		CHECK(BaseValue->GetStableKey() == BaseKey);
		CHECK(Base->virtualFunctionTable[0] == BaseValue);
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMDispatch.ExplicitBaseCallRemainsOne", "[VM][VMDispatch]")
	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Base = Fixture.DefineType(TEXT("Base"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		asCObjectType* Derived = Fixture.DefineType(TEXT("Derived"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		CHECK((Fixture.Set->SetBaseType(*Derived, *Base)) == (asEDefinitionResult::Succeeded));
		asCScriptFunction* BaseValue = Fixture.DefineFunction(TEXT("Value"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {}, Base);
		asCScriptFunction* DerivedValue = Fixture.DefineFunction(TEXT("Value"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {}, Derived);
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		BaseValue->vfTableIdx = 0;
		DerivedValue->vfTableIdx = 0;
		Base->virtualFunctionTable.PushLast(BaseValue);
		Derived->virtualFunctionTable.PushLast(DerivedValue);
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT DerivedTypeSlot = 0;
		asUINT BaseValueSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Base, DerivedTypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddTypeRequirement(*Derived, DerivedTypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		EmitConstantReturn(Builder, BaseValue, 1);
		EmitConstantReturn(Builder, DerivedValue, 2);
		CHECK((Builder.AddFunctionRequirement(*BaseValue, BaseValueSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Obj = ByteLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, DerivedTypeSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, BaseValueSlot);
		CHECK((Builder.Emit(asBC_CALL, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Temp = ByteLocal(4);
		CHECK((Builder.Emit(asBC_CpyRtoV4, MakeArrayView(&Temp, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand FreeOps[2] = {Obj, ByteSlot(asEByteCodeOperandKind::TypeSlot, DerivedTypeSlot)};
		CHECK((Builder.Emit(asBC_FREE, MakeArrayView(FreeOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Temp, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (1));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMDispatch.FuncPtrCallPtrReturnsFortyTwo", "[VM][VMDispatch]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* FortyTwo = Fixture.DefineFunction(TEXT("FortyTwo"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT FortyTwoSlot = 0;
		asUINT RunSlot = 0;
		EmitConstantReturn(Builder, FortyTwo, 42);
		CHECK((Builder.AddFunctionRequirement(*FortyTwo, FortyTwoSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Func = ByteSlot(asEByteCodeOperandKind::FunctionSlot, FortyTwoSlot);
		CHECK((Builder.Emit(asBC_FuncPtr, MakeArrayView(&Func, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Local = ByteLocal(2);
		CHECK((Builder.Emit(asBC_CpyRtoV8, MakeArrayView(&Local, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Indirect[2] = {Local, Func};
		CHECK((Builder.Emit(asBC_CallPtr, MakeArrayView(Indirect, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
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

	TEST_CASE("AngelscriptCore.VM.VMDispatch.NullCallPtrThrows", "[VM][VMDispatch]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT RunSlot = 0;
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Local = ByteLocal(2);
		CHECK((Builder.Emit(asBC_ClrVPtr, MakeArrayView(&Local, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Indirect[2] = {Local, ByteSlot(asEByteCodeOperandKind::FunctionSlot, RunSlot)};
		CHECK((Builder.Emit(asBC_CallPtr, MakeArrayView(Indirect, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_EXCEPTION));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMDispatch.CastDerivedToBaseSucceedsUnrelatedFails", "[VM][VMDispatch]")
	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Base = Fixture.DefineType(TEXT("Base"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		asCObjectType* Derived = Fixture.DefineType(TEXT("Derived"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		asCObjectType* Other = Fixture.DefineType(TEXT("Other"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		CHECK((Fixture.Set->SetBaseType(*Derived, *Base)) == (asEDefinitionResult::Succeeded));
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT BaseSlot = 0;
		asUINT DerivedSlot = 0;
		asUINT OtherSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Base, BaseSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddTypeRequirement(*Derived, DerivedSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddTypeRequirement(*Other, OtherSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Obj = ByteLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, DerivedSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand CastBase = ByteSlot(asEByteCodeOperandKind::TypeSlot, BaseSlot);
		CHECK((Builder.Emit(asBC_Cast, MakeArrayView(&CastBase, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Casted = ByteLocal(4);
		CHECK((Builder.Emit(asBC_STOREOBJ, MakeArrayView(&Casted, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Casted, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_TNZ, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ok = ByteLocal(6);
		CHECK((Builder.Emit(asBC_CpyRtoV4, MakeArrayView(&Ok, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand CastOther = ByteSlot(asEByteCodeOperandKind::TypeSlot, OtherSlot);
		CHECK((Builder.Emit(asBC_Cast, MakeArrayView(&CastOther, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_STOREOBJ, MakeArrayView(&Casted, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Casted, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_TZ, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Failed = ByteLocal(7);
		CHECK((Builder.Emit(asBC_CpyRtoV4, MakeArrayView(&Failed, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AndOps[3] = {ByteLocal(8), Ok, Failed};
		CHECK((Builder.Emit(asBC_BAND, MakeArrayView(AndOps, 3))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&AndOps[0], 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (1));
		Context->Release();
		Snapshot->Release();
	}


    void CheckValueCastTargetRejected(bool NativeValue)
    {
        FDetachedDefinitionFixture Fixture;
        auto* Target=Fixture.DefineType(TEXT("InvalidCastTarget"),TEXT(""),
            asOBJ_VALUE|(NativeValue?asOBJ_APP_CLASS:asOBJ_SCRIPT_OBJECT));
        REQUIRE((Target) != nullptr);
        if(NativeValue)
        {
            CHECK((Fixture.Set->SetNativeLayout(*Target,sizeof(int32),alignof(int32))) == (asEDefinitionResult::Succeeded));
        }
        auto* Run=Fixture.DefineFunction(TEXT("InvalidCast"),TEXT(""),asFUNC_SCRIPT,Fixture.Set->Primitive(ttInt),{});
        CHECK(Fixture.FinalizeAndFreeze());
        FNativeEngineOwner Engine;
        CHECK((RegisterCompiledDefinitions(*Engine.Ptr,MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
        asCByteCodeImageBuilder Builder;
        asUINT TargetSlot=0,RunSlot=0;
        CHECK((Builder.AddTypeRequirement(*Target,TargetSlot)) == (asEByteCodeImageStatus::Succeeded));
        CHECK((Builder.AddFunctionRequirement(*Run,RunSlot)) == (asEByteCodeImageStatus::Succeeded));
        CHECK((Builder.BeginFunction(Run->GetStableKey(),Run->GetStableKey(),16,ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
        const auto Handle=ByteLocal(2);
        CHECK((Builder.Emit(asBC_ClrVPtr,MakeArrayView(&Handle,1))) == (asEByteCodeImageStatus::Succeeded));
        CHECK((Builder.Emit(asBC_PSF,MakeArrayView(&Handle,1))) == (asEByteCodeImageStatus::Succeeded));
        const auto Cast=ByteSlot(asEByteCodeOperandKind::TypeSlot,TargetSlot);
        CHECK((Builder.Emit(asBC_Cast,MakeArrayView(&Cast,1))) == (asEByteCodeImageStatus::Succeeded));
        const auto Casted=ByteLocal(4);
        CHECK((Builder.Emit(asBC_STOREOBJ,MakeArrayView(&Casted,1))) == (asEByteCodeImageStatus::Succeeded));
        const asSByteCodeOperand Result[2]={ByteLocal(6),ByteImm32(0)};
        CHECK((Builder.Emit(asBC_SetV4,MakeArrayView(Result,2))) == (asEByteCodeImageStatus::Succeeded));
        CHECK((Builder.Emit(asBC_CpyVtoR4,MakeArrayView(Result,1))) == (asEByteCodeImageStatus::Succeeded));
        const auto Ret=ByteImm16(ByteArgumentDwords(*Run));
        CHECK((Builder.Emit(asBC_RET,MakeArrayView(&Ret,1))) == (asEByteCodeImageStatus::Succeeded));
        CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
        TUniquePtr<asCByteCodeImage> Image;
        CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
        asCExecutableSnapshot* Snapshot=nullptr;
        ON_SCOPE_EXIT { if(Snapshot) Snapshot->Release(); };
        CHECK((asLinkByteCodeImage(*Engine.Ptr,*Image,Snapshot)) == (asEByteCodeLinkStatus::MissingDeclaration));
        CHECK((Snapshot) == nullptr);
    }
    TEST_CASE("AngelscriptCore.VM.VMDispatch.ScriptValuesCannotBeClassHandleCastTargets", "[VM][VMDispatch]") { CheckValueCastTargetRejected(false); }
    TEST_CASE("AngelscriptCore.VM.VMDispatch.NativeValuesCannotBeClassHandleCastTargets", "[VM][VMDispatch]") { CheckValueCastTargetRejected(true); }

	TEST_CASE("AngelscriptCore.VM.VMDispatch.BoundCallAndNativeCallReturnFortyTwo", "[VM][VMDispatch]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Script = Fixture.DefineFunction(TEXT("ScriptFortyTwo"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* Native = Fixture.DefineFunction(TEXT("NativeFortyTwo"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Native->GetStableKey(), asFUNCTION(GenericFortyTwo), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT ScriptSlot = 0;
		asUINT NativeSlot = 0;
		asUINT RunSlot = 0;
		EmitConstantReturn(Builder, Script, 42);
		CHECK((Builder.AddFunctionRequirement(*Script, ScriptSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Native, NativeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Bound = ByteSlot(asEByteCodeOperandKind::FunctionSlot, ScriptSlot);
		CHECK((Builder.Emit(asBC_CALLBND, MakeArrayView(&Bound, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand NativeCall = ByteSlot(asEByteCodeOperandKind::FunctionSlot, NativeSlot);
		CHECK((Builder.Emit(asBC_CALLBND, MakeArrayView(&NativeCall, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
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

	TEST_CASE("AngelscriptCore.VM.VMDispatch.NullCastLeavesNull", "[VM][VMDispatch]")
	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Base = Fixture.DefineType(TEXT("Base"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT BaseSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Base, BaseSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Handle = ByteLocal(2);
		CHECK((Builder.Emit(asBC_ClrVPtr, MakeArrayView(&Handle, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Handle, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand CastBase = ByteSlot(asEByteCodeOperandKind::TypeSlot, BaseSlot);
		CHECK((Builder.Emit(asBC_Cast, MakeArrayView(&CastBase, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Casted = ByteLocal(4);
		CHECK((Builder.Emit(asBC_STOREOBJ, MakeArrayView(&Casted, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Casted, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_TZ, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (1));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMDispatch.BoundCallUnboundNativeThrows", "[VM][VMDispatch]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Native = Fixture.DefineFunction(TEXT("MissingNative"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT NativeSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddFunctionRequirement(*Native, NativeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 4, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand NativeCall = ByteSlot(asEByteCodeOperandKind::FunctionSlot, NativeSlot);
		CHECK((Builder.Emit(asBC_CALLBND, MakeArrayView(&NativeCall, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::MissingBinding));
		CHECK((Snapshot) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMDispatch.DelegateCaptureReleasesReceiver", "[VM][VMDispatch]")
	{
		GDispatchDtorCount = 0;
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Type = Fixture.DefineType(TEXT("Target"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		asCScriptFunction* Dtor = Fixture.DefineFunction(
			TEXT("Destruct"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {}, Type);
		CHECK((Fixture.Set->AddBehaviour(*Type, asBEHAVE_DESTRUCT, *Dtor)) == (asEDefinitionResult::Succeeded));
		asCScriptFunction* Value = Fixture.DefineFunction(TEXT("Value"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {}, Type);
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, MakeDispatchObjectRef(Type), {});
		asSDefinitionParameter Fn;
		Fn.Name = "fn";
		Fn.Type = Fixture.Set->Primitive(ttInt64);
		asCScriptFunction* Invoke = Fixture.DefineFunction(
			TEXT("Invoke"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), MakeArrayView(&Fn, 1));
		asCScriptFunction* Shape = Fixture.DefineFunction(TEXT("DelegateShape"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(GenericDispatchDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT RunSlot = 0;
		asUINT InvokeSlot = 0;
		asUINT ShapeSlot = 0;
		CHECK((Builder.AddFunctionRequirement(*Shape, ShapeSlot)) == (asEByteCodeImageStatus::Succeeded));
		EmitConstantReturn(Builder, Value, 42);
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Invoke, InvokeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Obj = ByteLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Invoke->GetStableKey(), Invoke->GetStableKey(), 8, ByteArgumentDwords(*Invoke))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand FnLocal = ByteLocal(0);
		asSByteCodeOperand Indirect[2] = {FnLocal, ByteSlot(asEByteCodeOperandKind::FunctionSlot, ShapeSlot)};
		CHECK((Builder.Emit(asBC_CallPtr, MakeArrayView(Indirect, 2))) == (asEByteCodeImageStatus::Succeeded));
		Ret = ByteImm16(ByteArgumentDwords(*Invoke));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		void* First = Context->GetReturnAddress();
		REQUIRE((First) != nullptr);
		asIScriptFunction* FirstDelegate = Engine.Ptr->CreateDelegate(Value, First);
		REQUIRE((FirstDelegate) != nullptr);
		CHECK(FirstDelegate->GetDelegateObject() == First);
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		void* Second = Context->GetReturnAddress();
		REQUIRE((Second) != nullptr);
		CHECK(First != Second);
		asIScriptFunction* SecondDelegate = Engine.Ptr->CreateDelegate(Value, Second);
		REQUIRE((FirstDelegate) != nullptr);
		REQUIRE((SecondDelegate) != nullptr);
		CHECK(FirstDelegate->GetDelegateObject() == First);
		CHECK(SecondDelegate->GetDelegateObject() == Second);
		CHECK(FirstDelegate->GetDelegateFunction() == Value);
		CHECK((Context->Prepare(Invoke)) == (0));
		CHECK((Context->SetArgAddress(0, FirstDelegate)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		CHECK((GDispatchDtorCount) == (0));
		Engine.Ptr->ReleaseScriptObject(First, Type);
		CHECK((GDispatchDtorCount) == (0));
		FirstDelegate->Release();
		Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE);
		CHECK((GDispatchDtorCount) == (1));
		CHECK(SecondDelegate->GetDelegateObject() == Second);
		Engine.Ptr->ReleaseScriptObject(Second, Type);
		SecondDelegate->Release();
		Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE);
		CHECK((GDispatchDtorCount) == (2));
		Context->Release();
		Snapshot->Release();
	}
}
