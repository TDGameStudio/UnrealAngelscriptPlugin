#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_datatype.h"
#include "as_generic.h"
#include "as_property.h"

namespace AngelscriptCoreTests_VM_VMNativeCallsTests
{
namespace
{
	int32 GNativeAddCalls = 0;
	int32 GNativeLastA = 0;
	int32 GNativeLastB = 0;

	void ResetNativeAddTrace()
	{
		GNativeAddCalls = 0;
		GNativeLastA = 0;
		GNativeLastB = 0;
	}

	void GenericAdd(asIScriptGeneric* Generic)
	{
		const int32 A = static_cast<int32>(Generic->GetArgDWord(0));
		const int32 B = static_cast<int32>(Generic->GetArgDWord(1));
		++GNativeAddCalls;
		GNativeLastA = A;
		GNativeLastB = B;
		Generic->SetReturnDWord(static_cast<asDWORD>(A + B));
	}

	int NativeAdd(int A, int B)
	{
		++GNativeAddCalls;
		GNativeLastA = A;
		GNativeLastB = B;
		return A + B;
	}

	void CallNativeAdd(asFUNCTION_t Method, void** Parameters, void* ReturnValue)
	{
		using FNativeAdd = int (*)(int, int);
		*static_cast<int*>(ReturnValue) = reinterpret_cast<FNativeAdd>(Method)(
			*static_cast<int*>(Parameters[0]),
			*static_cast<int*>(Parameters[1]));
	}

	struct alignas(8) FVmCallNativeRecord
	{
		uint8 Tag;
		int32 Value;
		double Weight;
	};

	struct FVmCallNativeInner
	{
		int32 Value;
	};

	struct FVmCallNativeOuterIndirect
	{
		FVmCallNativeInner* Inner;
	};

	struct FVmCallNativeReceiver
	{
		int32 Value;
		uint8 Pad[4];
		int32 Sentinel;
	};

	void GenericAddToValue(asIScriptGeneric* Generic)
	{
		FVmCallNativeReceiver* Self = static_cast<FVmCallNativeReceiver*>(Generic->GetObject());
		const int32 Addend = static_cast<int32>(Generic->GetArgDWord(0));
		++GNativeAddCalls;
		Generic->SetReturnDWord(static_cast<asDWORD>(Self->Value + Addend));
	}

	void GenericThrow(asIScriptGeneric* Generic)
	{
		(void)Generic;
		asIScriptContext* Context = asGetActiveContext();
		Context->SetException("native failed");
	}

	void GenericAddInt64(asIScriptGeneric* Generic)
	{
		const int64 A = static_cast<int64>(Generic->GetArgQWord(0));
		const int64 B = static_cast<int64>(Generic->GetArgQWord(1));
		Generic->SetReturnQWord(static_cast<asQWORD>(A + B));
	}

	void GenericAndBool(asIScriptGeneric* Generic)
	{
		const bool A = Generic->GetArgByte(0) != 0;
		const bool B = Generic->GetArgByte(1) != 0;
		Generic->SetReturnByte(static_cast<asBYTE>(A && B));
	}

	void GenericFillOut(asIScriptGeneric* Generic)
	{
		int32* Out = static_cast<int32*>(Generic->GetArgAddress(0));
		*Out = 41;
	}

	asCDataType MakeObjectRef(asCObjectType* Type)
	{
		asCDataType DataType = asCDataType::CreateType(Type, false);
		DataType.MakeReference(true);
		return DataType;
	}

	asSDefinitionParameter MakeRefParam(const char* Name, const asCDataType& Type)
	{
		asSDefinitionParameter Parameter;
		Parameter.Name = Name;
		Parameter.Type = Type;
		Parameter.Flags = asTM_INOUTREF;
		return Parameter;
	}

	asSDefinitionParameter MakeIntParam(const char* Name)
	{
		asSDefinitionParameter Parameter;
		Parameter.Name = Name;
		Parameter.Type = asCDataType::CreatePrimitive(ttInt, false);
		return Parameter;
	}
}



	asCScriptFunction* DefineIntAdd(FDetachedDefinitionFixture& Fixture)
	{
		asSDefinitionParameter Params[2] = {MakeIntParam("a"), MakeIntParam("b")};
		Params[0].Type = Fixture.Set->Primitive(ttInt);
		Params[1].Type = Fixture.Set->Primitive(ttInt);
		return Fixture.DefineFunction(
			TEXT("Add"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(Params, 2));
	}

	asCScriptFunction* DefineIntRun(FDetachedDefinitionFixture& Fixture)
	{
		return Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
	}

	void EmitCallNativeAdd(asCByteCodeImageBuilder& Builder, asCScriptFunction* Run, asCScriptFunction* Add, int32 Left, int32 Right)
	{
		asUINT AddSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddFunctionRequirement(*Add, AddSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand RightOp = ByteImm32(Right);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&RightOp, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand LeftOp = ByteImm32(Left);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&LeftOp, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, AddSlot);
		CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
	}


	TEST_CASE("AngelscriptCore.VM.VMNativeCalls.BindNativeFunctionRequiresRegisteredDeclaration", "[VM][VMNativeCalls]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Add"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		int Sentinel = 99;
		CHECK((Engine.Ptr->BindNativeFunction(Function->GetStableKey(), &Sentinel)) == (asEByteCodeLinkStatus::MissingDeclaration));
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Function->GetStableKey(), &Sentinel)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK((Sentinel) == (99));
	}

	TEST_CASE("AngelscriptCore.VM.VMNativeCalls.GenericAddTwentyAndTwentyTwoReturnsFortyTwo", "[VM][VMNativeCalls]")
	{
		ResetNativeAddTrace();
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Add = DefineIntAdd(Fixture);
		asCScriptFunction* Run = DefineIntRun(Fixture);
		REQUIRE((Add) != nullptr);
		REQUIRE((Run) != nullptr);
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Add->GetStableKey(), asFUNCTION(GenericAdd), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		EmitCallNativeAdd(Builder, Run, Add, 20, 22);
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		REQUIRE((Context) != nullptr);
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		Context->Release();
		Snapshot->Release();
		CHECK((GNativeAddCalls) == (1));
		CHECK((GNativeLastA) == (20));
		CHECK((GNativeLastB) == (22));
	}

	TEST_CASE("AngelscriptCore.VM.VMNativeCalls.TypedCallerAddTwentyAndTwentyTwoReturnsFortyTwo", "[VM][VMNativeCalls]")
	{
		ResetNativeAddTrace();
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Add = DefineIntAdd(Fixture);
		asCScriptFunction* Run = DefineIntRun(Fixture);
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asFunctionCaller Caller(&CallNativeAdd);
		CHECK((Engine.Ptr->BindNativeFunction(Add->GetStableKey(), asFUNCTION(NativeAdd), asCALL_CDECL, Caller)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		EmitCallNativeAdd(Builder, Run, Add, 20, 22);
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		REQUIRE((Context) != nullptr);
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		Context->Release();
		Snapshot->Release();
		CHECK((GNativeAddCalls) == (1));
		CHECK((GNativeLastA) == (20));
		CHECK((GNativeLastB) == (22));
	}

	TEST_CASE("AngelscriptCore.VM.VMNativeCalls.MethodReceiverValueSevenPlusFiveReturnsTwelveWithSentinels", "[VM][VMNativeCalls]")
	{
		ResetNativeAddTrace();
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Type = Fixture.DefineType(TEXT("NativeReceiver"), TEXT(""), asOBJ_VALUE | asOBJ_APP_CLASS);
		REQUIRE((Type) != nullptr);
		CHECK((Fixture.Set->SetNativeLayout(*Type, sizeof(FVmCallNativeReceiver), alignof(FVmCallNativeReceiver))) == (asEDefinitionResult::Succeeded));
		asSDefinitionParameter Addend = MakeIntParam("addend");
		Addend.Type = Fixture.Set->Primitive(ttInt);
		asCScriptFunction* Method = Fixture.DefineFunction(
			TEXT("Add"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(&Addend, 1), Type);
		asSDefinitionParameter Receiver = MakeRefParam("receiver", MakeObjectRef(Type));
		asCScriptFunction* Run = Fixture.DefineFunction(
			TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), MakeArrayView(&Receiver, 1));
		REQUIRE((Method) != nullptr);
		REQUIRE((Run) != nullptr);
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Method->GetStableKey(), asFUNCTION(GenericAddToValue), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT MethodSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Method, MethodSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Five = ByteImm32(5);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Five, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Self = ByteLocal(0);
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Self, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, MethodSlot);
		CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		FVmCallNativeReceiver ReceiverValue;
		FMemory::Memset(&ReceiverValue, 0xAA, sizeof(ReceiverValue));
		ReceiverValue.Value = 7;
		ReceiverValue.Sentinel = 0x44556677;
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->SetArgAddress(0, &ReceiverValue)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (12));
		CHECK((GNativeAddCalls) == (1));
		CHECK((ReceiverValue.Value) == (7));
		CHECK((ReceiverValue.Sentinel) == (0x44556677));
		CHECK((ReceiverValue.Pad[0]) == (static_cast<uint8>(0xAA)));
		CHECK((ReceiverValue.Pad[3]) == (static_cast<uint8>(0xAA)));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMNativeCalls.BytecodeWritesNativeRecordValueAndPreservesPadding", "[VM][VMNativeCalls]")
	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Type = Fixture.DefineType(TEXT("NativeRecord"), TEXT(""), asOBJ_VALUE | asOBJ_APP_CLASS);
		CHECK((Fixture.Set->SetNativeLayout(*Type, sizeof(FVmCallNativeRecord), alignof(FVmCallNativeRecord))) == (asEDefinitionResult::Succeeded));
		asCObjectProperty* Tag = nullptr;
		asCObjectProperty* Value = nullptr;
		asCObjectProperty* Weight = nullptr;
		asSNativePropertyAddress TagAddress;
		TagAddress.Mode = asENativeAddressMode::Direct;
		TagAddress.Offset = static_cast<int>(offsetof(FVmCallNativeRecord, Tag));
		asSNativePropertyAddress ValueAddress;
		ValueAddress.Mode = asENativeAddressMode::Direct;
		ValueAddress.Offset = static_cast<int>(offsetof(FVmCallNativeRecord, Value));
		asSNativePropertyAddress WeightAddress;
		WeightAddress.Mode = asENativeAddressMode::Direct;
		WeightAddress.Offset = static_cast<int>(offsetof(FVmCallNativeRecord, Weight));
		CHECK((Fixture.Set->DefineNativeProperty(*Type, "Tag", Fixture.Set->Primitive(ttUInt8), TagAddress, Tag)) == (asEDefinitionResult::Succeeded));
		CHECK((Fixture.Set->DefineNativeProperty(*Type, "Value", Fixture.Set->Primitive(ttInt), ValueAddress, Value)) == (asEDefinitionResult::Succeeded));
		CHECK((Fixture.Set->DefineNativeProperty(*Type, "Weight", Fixture.Set->Primitive(ttFloat64), WeightAddress, Weight)) == (asEDefinitionResult::Succeeded));
		asSDefinitionParameter Record = MakeRefParam("record", MakeObjectRef(Type));
		asCScriptFunction* Run = Fixture.DefineFunction(
			TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), MakeArrayView(&Record, 1));
		CHECK(Fixture.FinalizeAndFreeze());
		CHECK((Value->byteOffset) == (static_cast<int>(offsetof(FVmCallNativeRecord, Value))));
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT RunSlot = 0;
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand FortyTwo = ByteLocal(1);
		asSByteCodeOperand Immediate = ByteImm32(42);
		asSByteCodeOperand SetOps[2] = {FortyTwo, Immediate};
		CHECK((Builder.Emit(asBC_SetV4, MakeArrayView(SetOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Self = ByteLocal(0);
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Self, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Offset = ByteImm16(static_cast<int16>(Value->byteOffset));
		CHECK((Builder.Emit(asBC_ADDSi, MakeArrayView(&Offset, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_WRTV4, MakeArrayView(&FortyTwo, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Self, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_ADDSi, MakeArrayView(&Offset, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_RDR4, MakeArrayView(&FortyTwo, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&FortyTwo, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		FVmCallNativeRecord RecordValue;
		FMemory::Memset(&RecordValue, 0xAA, sizeof(RecordValue));
		RecordValue.Tag = 7;
		RecordValue.Value = 1;
		RecordValue.Weight = 1.5;
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->SetArgAddress(0, &RecordValue)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		CHECK((RecordValue.Tag) == (static_cast<uint8>(7)));
		CHECK((RecordValue.Value) == (42));
		CHECK(RecordValue.Weight == 1.5);
		uint8* Bytes = reinterpret_cast<uint8*>(&RecordValue);
		for (int32 Index = 1; Index < static_cast<int32>(offsetof(FVmCallNativeRecord, Value)); ++Index)
		{
			CHECK((Bytes[Index]) == (static_cast<uint8>(0xAA)));
		}
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMNativeCalls.NullIndirectCompositeThrowsBeforeWrite", "[VM][VMNativeCalls]")
	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* InnerType = Fixture.DefineType(TEXT("Inner"), TEXT(""), asOBJ_VALUE | asOBJ_APP_CLASS);
		asCObjectType* OuterType = Fixture.DefineType(TEXT("OuterIndirect"), TEXT(""), asOBJ_VALUE | asOBJ_APP_CLASS);
		CHECK((Fixture.Set->SetNativeLayout(*InnerType, sizeof(FVmCallNativeInner), alignof(FVmCallNativeInner))) == (asEDefinitionResult::Succeeded));
		CHECK((Fixture.Set->SetNativeLayout(*OuterType, sizeof(FVmCallNativeOuterIndirect), alignof(FVmCallNativeOuterIndirect))) == (asEDefinitionResult::Succeeded));
		asCObjectProperty* InnerValue = nullptr;
		asSNativePropertyAddress InnerAddress;
		InnerAddress.Mode = asENativeAddressMode::Direct;
		InnerAddress.Offset = static_cast<int>(offsetof(FVmCallNativeInner, Value));
		CHECK((Fixture.Set->DefineNativeProperty(*InnerType, "Value", Fixture.Set->Primitive(ttInt), InnerAddress, InnerValue)) == (asEDefinitionResult::Succeeded));
		asCObjectProperty* OuterValue = nullptr;
		asSNativePropertyAddress OuterAddress;
		OuterAddress.Mode = asENativeAddressMode::CompositeIndirect;
		OuterAddress.Offset = static_cast<int>(offsetof(FVmCallNativeOuterIndirect, Inner));
		OuterAddress.MemberOffset = static_cast<int>(offsetof(FVmCallNativeInner, Value));
		OuterAddress.CompositeStorageType = InnerType;
		CHECK((Fixture.Set->DefineNativeProperty(*OuterType, "Value", Fixture.Set->Primitive(ttInt), OuterAddress, OuterValue)) == (asEDefinitionResult::Succeeded));
		asSDefinitionParameter Outer = MakeRefParam("outer", MakeObjectRef(OuterType));
		asCScriptFunction* Run = Fixture.DefineFunction(
			TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), MakeArrayView(&Outer, 1));
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT RunSlot = 0;
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Self = ByteLocal(0);
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Self, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Composite = ByteImm16(static_cast<int16>(OuterValue->compositeOffset));
		CHECK((Builder.Emit(asBC_ADDSi, MakeArrayView(&Composite, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_RDSPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Member = ByteImm16(static_cast<int16>(OuterValue->byteOffset));
		CHECK((Builder.Emit(asBC_ADDSi, MakeArrayView(&Member, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		FVmCallNativeOuterIndirect OuterValueStorage;
		OuterValueStorage.Inner = nullptr;
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->SetArgAddress(0, &OuterValueStorage)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_EXCEPTION));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMNativeCalls.UnsupportedThiscallOnFreeFunctionFailsBeforeCallback", "[VM][VMNativeCalls]")
	{
		ResetNativeAddTrace();
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Add = DefineIntAdd(Fixture);
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Add->GetStableKey(), asFUNCTION(NativeAdd), asCALL_THISCALL)) == (asEByteCodeLinkStatus::InvalidArgument));
		CHECK((GNativeAddCalls) == (0));
	}

	TEST_CASE("AngelscriptCore.VM.VMNativeCalls.UnboundSystemCallRejectsAtLink", "[VM][VMNativeCalls]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Add = DefineIntAdd(Fixture);
		asCScriptFunction* Run = DefineIntRun(Fixture);
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		EmitCallNativeAdd(Builder, Run, Add, 20, 22);
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::MissingBinding));
		CHECK((Snapshot) == nullptr);
	}

	TEST_CASE("AngelscriptCore.VM.VMNativeCalls.GenericInt64BoolAndOutParameter", "[VM][VMNativeCalls]")
	{
		FDetachedDefinitionFixture Fixture;
		asSDefinitionParameter Int64Params[2];
		Int64Params[0].Name = "a";
		Int64Params[0].Type = Fixture.Set->Primitive(ttInt64);
		Int64Params[1].Name = "b";
		Int64Params[1].Type = Fixture.Set->Primitive(ttInt64);
		asCScriptFunction* Add64 = Fixture.DefineFunction(
			TEXT("Add64"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt64), MakeArrayView(Int64Params, 2));
		asSDefinitionParameter BoolParams[2];
		BoolParams[0].Name = "a";
		BoolParams[0].Type = Fixture.Set->Primitive(ttBool);
		BoolParams[1].Name = "b";
		BoolParams[1].Type = Fixture.Set->Primitive(ttBool);
		asCScriptFunction* AndBool = Fixture.DefineFunction(
			TEXT("AndBool"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttBool), MakeArrayView(BoolParams, 2));
		asCDataType OutInt = Fixture.Set->Primitive(ttInt);
		OutInt.MakeReference(true);
		asSDefinitionParameter OutParam = MakeRefParam("outValue", OutInt);
		OutParam.Flags = asTM_OUTREF;
		asCScriptFunction* Fill = Fixture.DefineFunction(
			TEXT("Fill"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), MakeArrayView(&OutParam, 1));
		asCScriptFunction* RunAdd = Fixture.DefineFunction(TEXT("RunAdd"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt64), {});
		asCScriptFunction* RunAnd = Fixture.DefineFunction(TEXT("RunAnd"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttBool), {});
		asCScriptFunction* RunFill = Fixture.DefineFunction(TEXT("RunFill"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Add64->GetStableKey(), asFUNCTION(GenericAddInt64), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(AndBool->GetStableKey(), asFUNCTION(GenericAndBool), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Fill->GetStableKey(), asFUNCTION(GenericFillOut), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));

		{
			asCByteCodeImageBuilder Builder;
			asUINT AddSlot = 0;
			asUINT RunSlot = 0;
			CHECK((Builder.AddFunctionRequirement(*Add64, AddSlot)) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.AddFunctionRequirement(*RunAdd, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.BeginFunction(RunAdd->GetStableKey(), RunAdd->GetStableKey(), 8, ByteArgumentDwords(*RunAdd))) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Right = ByteImm64(22);
			CHECK((Builder.Emit(asBC_PshC8, MakeArrayView(&Right, 1))) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Left = ByteImm64(20);
			CHECK((Builder.Emit(asBC_PshC8, MakeArrayView(&Left, 1))) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, AddSlot);
			CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*RunAdd));
			CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
			TUniquePtr<asCByteCodeImage> Image;
			CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
			asCExecutableSnapshot* Snapshot = nullptr;
			CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
			asIScriptContext* Context = Engine.Ptr->CreateContext();
			CHECK((Context->Prepare(RunAdd)) == (0));
			CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
			CHECK(Context->GetReturnQWord() == 42);
			Context->Release();
			Snapshot->Release();
		}

		{
			asCByteCodeImageBuilder Builder;
			asUINT AndSlot = 0;
			asUINT RunSlot = 0;
			CHECK((Builder.AddFunctionRequirement(*AndBool, AndSlot)) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.AddFunctionRequirement(*RunAnd, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.BeginFunction(RunAnd->GetStableKey(), RunAnd->GetStableKey(), 8, ByteArgumentDwords(*RunAnd))) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Right = ByteImm32(1);
			CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Right, 1))) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Left = ByteImm32(1);
			CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Left, 1))) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, AndSlot);
			CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*RunAnd));
			CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
			TUniquePtr<asCByteCodeImage> Image;
			CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
			asCExecutableSnapshot* Snapshot = nullptr;
			CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
			asIScriptContext* Context = Engine.Ptr->CreateContext();
			CHECK((Context->Prepare(RunAnd)) == (0));
			CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
			CHECK((static_cast<int32>(Context->GetReturnByte())) == (1));
			Context->Release();
			Snapshot->Release();
		}

		{
			asCByteCodeImageBuilder Builder;
			asUINT FillSlot = 0;
			asUINT RunSlot = 0;
			CHECK((Builder.AddFunctionRequirement(*Fill, FillSlot)) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.AddFunctionRequirement(*RunFill, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.BeginFunction(RunFill->GetStableKey(), RunFill->GetStableKey(), 8, ByteArgumentDwords(*RunFill))) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Local = ByteLocal(1);
			asSByteCodeOperand Zero = ByteImm32(0);
			asSByteCodeOperand SetOps[2] = {Local, Zero};
			CHECK((Builder.Emit(asBC_SetV4, MakeArrayView(SetOps, 2))) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Local, 1))) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, FillSlot);
			CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Local, 1))) == (asEByteCodeImageStatus::Succeeded));
			asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*RunFill));
			CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
			CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
			TUniquePtr<asCByteCodeImage> Image;
			CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
			asCExecutableSnapshot* Snapshot = nullptr;
			CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
			asIScriptContext* Context = Engine.Ptr->CreateContext();
			CHECK((Context->Prepare(RunFill)) == (0));
			CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
			CHECK((static_cast<int32>(Context->GetReturnDWord())) == (41));
			Context->Release();
			Snapshot->Release();
		}
	}

	TEST_CASE("AngelscriptCore.VM.VMNativeCalls.NativeSetExceptionReportsVmException", "[VM][VMNativeCalls]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Fail = Fixture.DefineFunction(
			TEXT("Fail"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {});
		asCScriptFunction* Run = DefineIntRun(Fixture);
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Fail->GetStableKey(), asFUNCTION(GenericThrow), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT FailSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddFunctionRequirement(*Fail, FailSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 4, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, FailSlot);
		CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Push = ByteImm32(1);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1))) == (asEByteCodeImageStatus::Succeeded));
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
		CHECK(FCStringAnsi::Strstr(Context->GetExceptionString(), "native failed") != nullptr);
		Context->Release();
		Snapshot->Release();
	}
}
