#include "TestHarness.h"

#include "NativeVMTestSupport.h"
#include "FunctionCallers.h"
#include "as_datatype.h"
#include "Misc/ScopeExit.h"

namespace AngelscriptCoreTests_VM_VMErasedMemberOffsetTests
{
struct FPrimary { uint64 Guard = 0x1122334455667788; uint64 Padding = 0; };
struct FSecondary
{
	int32 Value = 7;
	int32 Calls = 0;
	int32 Add(int32 Amount) { ++Calls; Value += Amount; return Value; }
};
struct FDerived : FPrimary, FSecondary { uint64 Tail = 0x7766554433221100; };
struct FVirtualPrimary { virtual ~FVirtualPrimary() = default; uint64 Guard = 0x1122334455667788; };
struct FVirtualSecondary
{
	virtual ~FVirtualSecondary() = default;
	virtual void Set(int32 NewValue) { ++Calls; Value = NewValue; }
	virtual bool HasValue() const { ++Queries; return Value != 0; }
	int32 Value = 7;
	int32 Calls = 0;
	mutable int32 Queries = 0;
};
struct FVirtualDerived : FVirtualPrimary, FVirtualSecondary { uint64 Tail = 0x7766554433221100; };
struct FExplicitReceiver { uint64 Guard = 0x1122334455667788; FSecondary Receiver; uint64 Tail = 0x7766554433221100; };

thread_local asFunctionCaller NativeCaller;
thread_local void* ExpectedReceiver = nullptr;
thread_local void* ObservedReceiver = nullptr;

void CheckedMemberCaller(asMETHOD_t Method, void** Arguments, void* ReturnValue)
{
	ObservedReceiver = Arguments[0];
	// Stop a wrong receiver before a virtual call can dereference the wrong vtable.
	if (ObservedReceiver != ExpectedReceiver)
	{
		asGetActiveContext()->SetException("native member receiver was adjusted twice");
		return;
	}
	NativeCaller.MethodCaller(Method, Arguments, ReturnValue);
}

template <typename Object, typename Member>
bool Invoke(Object& Value, void* Expected, Member Pointer, eTokenType ReturnToken, bool HasArgument, int32& Result, int32 ExplicitOffset = 0)
{
	const auto Auto = ASAutoCaller::MakeFunctionCaller(Pointer);
	NativeCaller = asFunctionCaller(reinterpret_cast<asFunctionCaller::MethodCallerPtr>(Auto.MethodPtr));
	ExpectedReceiver = Expected;
	ObservedReceiver = nullptr;
	ON_SCOPE_EXIT { ExpectedReceiver = nullptr; ObservedReceiver = nullptr; NativeCaller = nullptr; };

	FDetachedDefinitionFixture Fixture;
	auto* Type = Fixture.DefineType(TEXT("ErasedReceiver"), TEXT(""), asOBJ_VALUE | asOBJ_APP_CLASS);
	if (Fixture.Set->SetNativeLayout(*Type, sizeof(Object), alignof(Object)) != asEDefinitionResult::Succeeded)
	{
		CHECK(false);
		return false;
	}
	asSDefinitionParameter Addend;
	Addend.Name = "amount";
	Addend.Type = Fixture.Set->Primitive(ttInt);
	const TConstArrayView<asSDefinitionParameter> Arguments = HasArgument ? MakeArrayView(&Addend, 1) : TConstArrayView<asSDefinitionParameter>{};
	auto* Method = Fixture.DefineFunction(TEXT("Call"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ReturnToken), Arguments, Type);
	asSDefinitionParameter Receiver;
	Receiver.Name = "receiver";
	Receiver.Type = asCDataType::CreateType(Type, false);
	Receiver.Type.MakeReference(true);
	Receiver.Flags = asTM_INOUTREF;
	auto* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ReturnToken), MakeArrayView(&Receiver, 1));
	if (Method == nullptr || Run == nullptr || !Fixture.FinalizeAndFreeze())
	{
		CHECK(Method != nullptr);
		CHECK(Run != nullptr);
		return false;
	}

	FNativeEngineOwner Engine;
	if (RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set)) != asERegistrationResult::Succeeded)
	{
		CHECK(false);
		return false;
	}
	const auto Function = asSMethodPtr<sizeof(Member)>::Convert(Pointer);
	if (Engine.Ptr->BindNativeFunction(Method->GetStableKey(), Function, asCALL_THISCALL, asFunctionCaller(&CheckedMemberCaller), nullptr, ExplicitOffset) != asEByteCodeLinkStatus::Succeeded)
	{
		CHECK(false);
		return false;
	}

	asCByteCodeImageBuilder Builder;
	asUINT TypeSlot = 0, MethodSlot = 0, RunSlot = 0;
	if (Builder.AddTypeRequirement(*Type, TypeSlot) != asEByteCodeImageStatus::Succeeded
		|| Builder.AddFunctionRequirement(*Method, MethodSlot) != asEByteCodeImageStatus::Succeeded
		|| Builder.AddFunctionRequirement(*Run, RunSlot) != asEByteCodeImageStatus::Succeeded
		|| Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, ByteArgumentDwords(*Run)) != asEByteCodeImageStatus::Succeeded)
	{
		CHECK(false);
		return false;
	}
	if (HasArgument)
	{
		const auto Five = ByteImm32(5);
		if (Builder.Emit(asBC_PshC4, MakeArrayView(&Five, 1)) != asEByteCodeImageStatus::Succeeded)
		{
			CHECK(false);
			return false;
		}
	}
	const auto Self = ByteLocal(0);
	const auto Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, MethodSlot);
	const auto Ret = ByteImm16(ByteArgumentDwords(*Run));
	if (Builder.Emit(asBC_PshVPtr, MakeArrayView(&Self, 1)) != asEByteCodeImageStatus::Succeeded
		|| Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1)) != asEByteCodeImageStatus::Succeeded
		|| Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) != asEByteCodeImageStatus::Succeeded
		|| Builder.EndFunction() != asEByteCodeImageStatus::Succeeded)
	{
		CHECK(false);
		return false;
	}
	TUniquePtr<asCByteCodeImage> Image;
	if (Builder.Finish(Image) != asEByteCodeImageStatus::Succeeded)
	{
		CHECK(false);
		return false;
	}
	asCExecutableSnapshot* Snapshot = nullptr;
	if (asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot) != asEByteCodeLinkStatus::Succeeded)
	{
		CHECK(false);
		return false;
	}
	auto* Context = Engine.Ptr->CreateContext();
	ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
	if (Context->Prepare(Run) != 0 || Context->SetArgAddress(0, &Value) != 0)
	{
		CHECK(false);
		return false;
	}
	const int Status = Context->Execute();
	const bool Passed = (Status == static_cast<int>(asEXECUTION_FINISHED));
	CHECK(Status == static_cast<int>(asEXECUTION_FINISHED));
	CHECK(ObservedReceiver == Expected);
	if (!Passed)
	{
		INFO(Context->GetExceptionString());
		return false;
	}
	Result = ReturnToken == ttVoid ? 0 : static_cast<int32>(Context->GetReturnDWord());
	return true;
}

TEST_CASE("AngelscriptCore.VM.VMErasedMemberOffsets.SecondaryBaseNonVirtualMemberAdjustsExactlyOnce", "[VM][VMErasedMemberOffsets]")
{
	FDerived Value;
	int32 Result = 0;
	CHECK(static_cast<void*>(static_cast<FSecondary*>(&Value)) != static_cast<void*>(&Value));
	const auto Pointer = static_cast<int32(FDerived::*)(int32)>(&FSecondary::Add);
	CHECK(Invoke(Value, &Value, Pointer, ttInt, true, Result));
	CHECK(Result == 12);
	CHECK(Value.Value == 12);
	CHECK(Value.Calls == 1);
	CHECK(Value.Guard == 0x1122334455667788);
	CHECK(Value.Tail == 0x7766554433221100);
}

TEST_CASE("AngelscriptCore.VM.VMErasedMemberOffsets.SecondaryBaseVirtualVoidMemberReceivesOriginalObject", "[VM][VMErasedMemberOffsets]")
{
	FVirtualDerived Value;
	int32 Result = 0;
	CHECK(static_cast<void*>(static_cast<FVirtualSecondary*>(&Value)) != static_cast<void*>(&Value));
	const auto Pointer = static_cast<void(FVirtualDerived::*)(int32)>(&FVirtualSecondary::Set);
	CHECK(Invoke(Value, &Value, Pointer, ttVoid, true, Result));
	CHECK(Value.Value == 5);
	CHECK(Value.Calls == 1);
	CHECK(Value.Guard == 0x1122334455667788);
	CHECK(Value.Tail == 0x7766554433221100);
}

TEST_CASE("AngelscriptCore.VM.VMErasedMemberOffsets.SecondaryBaseConstVirtualMemberReturnsBool", "[VM][VMErasedMemberOffsets]")
{
	FVirtualDerived Value;
	int32 Result = 0;
	const auto Pointer = static_cast<bool(FVirtualDerived::*)() const>(&FVirtualSecondary::HasValue);
	CHECK(Invoke(Value, &Value, Pointer, ttBool, false, Result));
	CHECK(Result == 1);
	CHECK(Value.Value == 7);
	CHECK(Value.Queries == 1);
	CHECK(Value.Guard == 0x1122334455667788);
	CHECK(Value.Tail == 0x7766554433221100);
}

TEST_CASE("AngelscriptCore.VM.VMErasedMemberOffsets.ExplicitReceiverOffsetRemainsEffective", "[VM][VMErasedMemberOffsets]")
{
	FExplicitReceiver Value;
	int32 Result = 0;
	const int32 Offset = static_cast<int32>(reinterpret_cast<UPTRINT>(&Value.Receiver) - reinterpret_cast<UPTRINT>(&Value));
	CHECK(Offset > 0);
	CHECK(Invoke(Value, &Value.Receiver, &FSecondary::Add, ttInt, true, Result, Offset));
	CHECK(Result == 12);
	CHECK(Value.Receiver.Value == 12);
	CHECK(Value.Receiver.Calls == 1);
	CHECK(Value.Guard == 0x1122334455667788);
	CHECK(Value.Tail == 0x7766554433221100);
}
}
