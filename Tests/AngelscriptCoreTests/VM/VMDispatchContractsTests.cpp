#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_datatype.h"
#include "as_generic.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"
#include "frontend/Sema/as_type_identity.h"

namespace AngelscriptCoreTests_VM_VMDispatchContractsTests
{
namespace
{
	int32 GContractNativeCalls = 0;
	int32 GContractDtorCount = 0;

	void ResetContract()
	{
		GContractNativeCalls = 0;
		GContractDtorCount = 0;
	}

	void GenericContractFortyTwo(asIScriptGeneric* Generic)
	{
		++GContractNativeCalls;
		Generic->SetReturnDWord(42);
	}

	void GenericContractDestruct(asIScriptGeneric* Generic)
	{
		(void)Generic;
		++GContractDtorCount;
	}

	asCDataType MakeContractObjectRef(asCObjectType* Type)
	{
		asCDataType DataType = asCDataType::CreateType(Type, false);
		DataType.MakeReference(true);
		return DataType;
	}

	asCObjectType* DefineContractInterface(FDetachedDefinitionFixture& Fixture, const TCHAR* Name)
	{
		if (!Fixture.BindContext()) return nullptr;
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor;
		Descriptor.StableScope = Fixture.Scope;
		Descriptor.Name = Name;
		Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Interface;
		asSStableKey Key;
		if (Fixture.Context->GetIdentityRegistry().InternNominalType(Descriptor, Key)
			!= AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded)
		{
			return nullptr;
		}
		asCObjectType* Type = nullptr;
		const auto Utf8Name = StringCast<ANSICHAR>(Name);
		if (Fixture.Set->CreateObjectType(Key, Utf8Name.Get(), "", asOBJ_REF | asOBJ_SCRIPT_OBJECT, Type)
			!= asEDefinitionResult::Succeeded)
		{
			return nullptr;
		}
		if (Fixture.Set->SetInterfaceDeclaration(*Type) != asEDefinitionResult::Succeeded)
		{
			return nullptr;
		}
		return Type;
	}

	void EmitContractReturn(asCByteCodeImageBuilder& Builder, asCScriptFunction* Function, int32 Value)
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
}



	TEST_CASE("AngelscriptCore.VM.VMDispatchContracts.InterfaceFactoryRequiresOwnerAndLeavesCountUnchanged", "[VM][VMDispatchContracts]")
	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* ClassType = Fixture.DefineType(TEXT("Plain"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		asCObjectType* InterfaceType = DefineContractInterface(Fixture, TEXT("IValue"));
		REQUIRE((InterfaceType) != nullptr);
		const int32 Before = Fixture.Set->GetFunctions().Num();
		asCScriptFunction* Invalid = Fixture.DefineFunction(
			TEXT("Value"), TEXT(""), asFUNC_INTERFACE, Fixture.Set->Primitive(ttInt), {}, ClassType);
		CHECK((Invalid) == nullptr);
		CHECK((Fixture.Set->GetFunctions().Num()) == (Before));
		asCScriptFunction* Valid = Fixture.DefineFunction(
			TEXT("Value"), TEXT(""), asFUNC_INTERFACE, Fixture.Set->Primitive(ttInt), {}, InterfaceType);
		REQUIRE((Valid) != nullptr);
		CHECK((static_cast<int32>(Valid->funcType)) == (static_cast<int32>(asFUNC_INTERFACE)));
		CHECK(Valid->objectType == InterfaceType);
		CHECK((Valid->scriptData) == nullptr);
		CHECK(Fixture.FinalizeAndFreeze());
	}

	TEST_CASE("AngelscriptCore.VM.VMDispatchContracts.InterfaceCallSelectsDerivedWhileBaseCallStaysOne", "[VM][VMDispatchContracts]")
	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* InterfaceType = DefineContractInterface(Fixture, TEXT("IValue"));
		REQUIRE((InterfaceType) != nullptr);
		asCObjectType* Derived = Fixture.DefineType(TEXT("Derived"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		CHECK((Fixture.Set->AddInterface(*Derived, *InterfaceType)) == (asEDefinitionResult::Succeeded));
		asCScriptFunction* InterfaceValue = Fixture.DefineFunction(
			TEXT("Value"), TEXT(""), asFUNC_INTERFACE, Fixture.Set->Primitive(ttInt), {}, InterfaceType);
		asCScriptFunction* DerivedValue = Fixture.DefineFunction(
			TEXT("Value"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {}, Derived);
		asCScriptFunction* RunIntf = Fixture.DefineFunction(TEXT("RunIntf"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* RunBase = Fixture.DefineFunction(TEXT("RunBase"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		REQUIRE((InterfaceValue) != nullptr);
		InterfaceValue->vfTableIdx = 0;
		DerivedValue->vfTableIdx = 0;
		InterfaceType->virtualFunctionTable.PushLast(InterfaceValue);
		Derived->virtualFunctionTable.PushLast(DerivedValue);
		Derived->interfaceVFTOffsets.PushLast(0);
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT DerivedSlot = 0;
		asUINT InterfaceValueSlot = 0;
		asUINT DerivedValueSlot = 0;
		asUINT RunIntfSlot = 0;
		asUINT RunBaseSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Derived, DerivedSlot)) == (asEByteCodeImageStatus::Succeeded));
		EmitContractReturn(Builder, DerivedValue, 2);
		CHECK((Builder.AddFunctionRequirement(*InterfaceValue, InterfaceValueSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*DerivedValue, DerivedValueSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*RunIntf, RunIntfSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*RunBase, RunBaseSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(RunIntf->GetStableKey(), RunIntf->GetStableKey(), 16, ByteArgumentDwords(*RunIntf))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Obj = ByteLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, DerivedSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand CallIntf = ByteSlot(asEByteCodeOperandKind::FunctionSlot, InterfaceValueSlot);
		CHECK((Builder.Emit(asBC_CALLINTF, MakeArrayView(&CallIntf, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Temp = ByteLocal(4);
		CHECK((Builder.Emit(asBC_CpyRtoV4, MakeArrayView(&Temp, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand FreeOps[2] = {Obj, ByteSlot(asEByteCodeOperandKind::TypeSlot, DerivedSlot)};
		CHECK((Builder.Emit(asBC_FREE, MakeArrayView(FreeOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Temp, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*RunIntf));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(RunBase->GetStableKey(), RunBase->GetStableKey(), 16, ByteArgumentDwords(*RunBase))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand CallBase = ByteSlot(asEByteCodeOperandKind::FunctionSlot, DerivedValueSlot);
		CHECK((Builder.Emit(asBC_CALL, MakeArrayView(&CallBase, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_CpyRtoV4, MakeArrayView(&Temp, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_FREE, MakeArrayView(FreeOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Temp, 1))) == (asEByteCodeImageStatus::Succeeded));
		Ret = ByteImm16(ByteArgumentDwords(*RunBase));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(RunIntf)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (2));
		CHECK((Context->Prepare(RunBase)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (2));
		CHECK((static_cast<int32>(InterfaceValue->funcType)) == (static_cast<int32>(asFUNC_INTERFACE)));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMDispatchContracts.FuncdefSignatureAcceptsMatchAndRejectsReturnMismatch", "[VM][VMDispatchContracts]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Signature = Fixture.DefineFunction(
			TEXT("Callback"), TEXT(""), asFUNC_CALLABLE_SIGNATURE, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* Match = Fixture.DefineFunction(
			TEXT("Match"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* Mismatch = Fixture.DefineFunction(
			TEXT("Mismatch"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttFloat64), {});
		REQUIRE((Signature) != nullptr);
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor TypeDescriptor;
		TypeDescriptor.StableScope = Fixture.Scope;
		TypeDescriptor.Name = TEXT("CallbackType");
		TypeDescriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::CallableType;
		asSStableKey TypeKey;
		CHECK((Fixture.Context->GetIdentityRegistry().InternNominalType(TypeDescriptor, TypeKey)) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		asCCallableType* CallableType = nullptr;
		CHECK((Fixture.Set->CreateCallableType(TypeKey, "CallbackType", "", *Signature, CallableType)) == (asEDefinitionResult::Succeeded));
		REQUIRE((CallableType) != nullptr);
		CHECK(Fixture.FinalizeAndFreeze());
		CHECK((static_cast<int32>(Signature->funcType)) == (static_cast<int32>(asFUNC_CALLABLE_SIGNATURE)));
		CHECK(Match->IsSignatureExceptNameEqual(Signature));
		CHECK_FALSE((Mismatch->IsSignatureExceptNameEqual(Signature)));
		CHECK((Signature->scriptData) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMDispatchContracts.CallBndUnboundAndWrongSignatureRejectBeforeExecute", "[VM][VMDispatchContracts]")
	{
		ResetContract();
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Native = Fixture.DefineFunction(
			TEXT("NativeFortyTwo"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), {});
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
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Failed)) == (asEByteCodeLinkStatus::MissingBinding));
		CHECK((Failed) == nullptr);
		CHECK((GContractNativeCalls) == (0));
		FDetachedDefinitionFixture IntReturn;
		IntReturn.Scope = TEXT("vm-dispatch-sig");
		asCScriptFunction* Left = IntReturn.DefineFunction(TEXT("Read"), TEXT(""), asFUNC_SCRIPT, IntReturn.Set->Primitive(ttInt), {});
		CHECK(IntReturn.FinalizeAndFreeze());
		asCByteCodeImageBuilder SigBuilder;
		asUINT LeftSlot = 0;
		asUINT SigRunSlot = 0;
		asCScriptFunction* SigRun = Left;
		CHECK((SigBuilder.AddFunctionRequirement(*Left, LeftSlot)) == (asEByteCodeImageStatus::Succeeded));
		EmitContractReturn(SigBuilder, Left, 1);
		TUniquePtr<asCByteCodeImage> IntImage;
		CHECK((SigBuilder.Finish(IntImage)) == (asEByteCodeImageStatus::Succeeded));
		FDetachedDefinitionFixture DoubleReturn;
		DoubleReturn.Scope = TEXT("vm-dispatch-sig");
		asCScriptFunction* Right = DoubleReturn.DefineFunction(TEXT("Read"), TEXT(""), asFUNC_SCRIPT, DoubleReturn.Set->Primitive(ttFloat64), {});
		CHECK(DoubleReturn.FinalizeAndFreeze());
		FNativeEngineOwner Dest;
		CHECK((Dest.Ptr->RegisterExternalDefinitions(DoubleReturn.TakeSet())) == (asERegistrationResult::Succeeded));
		asCExecutableSnapshot* Mismatch = nullptr;
		CHECK((asLinkByteCodeImage(*Dest.Ptr, *IntImage, Mismatch)) == (asEByteCodeLinkStatus::SchemaMismatch));
		CHECK((Mismatch) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMDispatchContracts.CallBndScriptAndNativeIndependentOracles", "[VM][VMDispatchContracts]")
	{
		ResetContract();
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Script = Fixture.DefineFunction(TEXT("ScriptFortyOne"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* Native = Fixture.DefineFunction(TEXT("NativeFortyTwo"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* RunScript = Fixture.DefineFunction(TEXT("RunScript"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* RunNative = Fixture.DefineFunction(TEXT("RunNative"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Native->GetStableKey(), asFUNCTION(GenericContractFortyTwo), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		{
			asCByteCodeImageBuilder Builder;
			asUINT ScriptSlot = 0;
			asUINT RunSlot = 0;
			EmitContractReturn(Builder, Script, 41);
			CHECK((Builder.AddFunctionRequirement(*Script, ScriptSlot)) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.AddFunctionRequirement(*RunScript, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.BeginFunction(RunScript->GetStableKey(), RunScript->GetStableKey(), 4, ByteArgumentDwords(*RunScript))) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Bound = ByteSlot(asEByteCodeOperandKind::FunctionSlot, ScriptSlot);
			CHECK((Builder.Emit(asBC_CALLBND, MakeArrayView(&Bound, 1))) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*RunScript));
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
			asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*RunNative));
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
			CHECK((GContractNativeCalls) == (1));
			Context->Release();
			Snapshot->Release();
		}
	}

	TEST_CASE("AngelscriptCore.VM.VMDispatchContracts.TwoDelegatesReleaseEachReceiverOnce", "[VM][VMDispatchContracts]")
	{
		ResetContract();
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Type = Fixture.DefineType(TEXT("Target"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		asCScriptFunction* Dtor = Fixture.DefineFunction(
			TEXT("Destruct"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {}, Type);
		CHECK((Fixture.Set->AddBehaviour(*Type, asBEHAVE_DESTRUCT, *Dtor)) == (asEDefinitionResult::Succeeded));
		asCScriptFunction* Value = Fixture.DefineFunction(TEXT("Value"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {}, Type);
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, MakeContractObjectRef(Type), {});
		asSDefinitionParameter Fn;
		Fn.Name = "fn";
		Fn.Type = Fixture.Set->Primitive(ttInt64);
		asCScriptFunction* Invoke = Fixture.DefineFunction(
			TEXT("Invoke"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), MakeArrayView(&Fn, 1));
		asCScriptFunction* Shape = Fixture.DefineFunction(TEXT("DelegateShape"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(GenericContractDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT RunSlot = 0;
		asUINT InvokeSlot = 0;
		asUINT ShapeSlot = 0;
		CHECK((Builder.AddFunctionRequirement(*Shape, ShapeSlot)) == (asEByteCodeImageStatus::Succeeded));
		EmitContractReturn(Builder, Value, 42);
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
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		void* Second = Context->GetReturnAddress();
		asIScriptFunction* SecondDelegate = Engine.Ptr->CreateDelegate(Value, Second);
		CHECK(First != Second);
		CHECK(FirstDelegate->GetDelegateObject() == First);
		CHECK(SecondDelegate->GetDelegateObject() == Second);
		CHECK((Context->Prepare(Invoke)) == (0));
		CHECK((Context->SetArgAddress(0, FirstDelegate)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		Engine.Ptr->ReleaseScriptObject(First, Type);
		FirstDelegate->Release();
		CHECK(SecondDelegate->GetDelegateObject() == Second);
		CHECK((Context->Prepare(Invoke)) == (0));
		CHECK((Context->SetArgAddress(0, SecondDelegate)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		Engine.Ptr->ReleaseScriptObject(Second, Type);
		SecondDelegate->Release();
		Context->Release();
		Snapshot->Release();
	}
}
