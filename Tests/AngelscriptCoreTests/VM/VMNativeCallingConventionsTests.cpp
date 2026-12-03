#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_datatype.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"

namespace VMNativeCallingConventionsTests_Private
{
	struct FNativePodVec2
	{
		int32 X = 0;
		int32 Y = 0;
	};

	struct FNativeCounterObj
	{
		int32 Base = 0;
		int32 Scale = 1;

		int32 ComputeThisCall(int32 Delta, int32 Extra)
		{
			Base += Delta;
			return Base * Scale + Extra;
		}
	};

	static int32 ObjFirstAdd(FNativeCounterObj* Self, int32 A, int32 B)
	{
		Self->Base += A;
		return Self->Base * Self->Scale + B;
	}

	static int32 ObjLastAdd(int32 A, int32 B, FNativeCounterObj* Self)
	{
		Self->Base += B;
		return Self->Base * Self->Scale + A;
	}

	static void CallObjFirstAdd(asFUNCTION_t Fn, void** Params, void* Ret)
	{
		using FSignature = int32 (*)(FNativeCounterObj*, int32, int32);
		*static_cast<int32*>(Ret) = reinterpret_cast<FSignature>(Fn)(
			static_cast<FNativeCounterObj*>(Params[0]),
			*static_cast<int32*>(Params[1]),
			*static_cast<int32*>(Params[2]));
	}

	static void CallObjLastAdd(asFUNCTION_t Fn, void** Params, void* Ret)
	{
		using FSignature = int32 (*)(int32, int32, FNativeCounterObj*);
		*static_cast<int32*>(Ret) = reinterpret_cast<FSignature>(Fn)(
			*static_cast<int32*>(Params[0]),
			*static_cast<int32*>(Params[1]),
			static_cast<FNativeCounterObj*>(Params[2]));
	}

	static void CallThisCallCompute(asMETHOD_t Method, void** Params, void* Ret)
	{
		FNativeCounterObj* Self = static_cast<FNativeCounterObj*>(Params[0]);
		using FMemberPtr = int32 (FNativeCounterObj::*)(int32, int32);
		FMemberPtr MemberFn = nullptr;
		FMemory::Memcpy(&MemberFn, &Method, sizeof(FMemberPtr));
		*static_cast<int32*>(Ret) = (Self->*MemberFn)(
			*static_cast<int32*>(Params[1]),
			*static_cast<int32*>(Params[2]));
	}

	static FNativePodVec2 CdeclMakeVec2(int32 X, int32 Y)
	{
		FNativePodVec2 Result;
		Result.X = X * 2;
		Result.Y = Y * 3;
		return Result;
	}

	static void CallCdeclMakeVec2(asFUNCTION_t Fn, void** Params, void* Ret)
	{
		using FSignature = FNativePodVec2 (*)(int32, int32);
		*static_cast<FNativePodVec2*>(Ret) = reinterpret_cast<FSignature>(Fn)(
			*static_cast<int32*>(Params[0]),
			*static_cast<int32*>(Params[1]));
	}

	static int32 CdeclSumVec2Ref(const FNativePodVec2& V, int32 Bias)
	{
		return V.X + V.Y + Bias;
	}

	static void CallCdeclSumVec2Ref(asFUNCTION_t Fn, void** Params, void* Ret)
	{
		using FSignature = int32 (*)(const FNativePodVec2&, int32);
		*static_cast<int32*>(Ret) = reinterpret_cast<FSignature>(Fn)(
			*static_cast<const FNativePodVec2*>(Params[0]),
			*static_cast<int32*>(Params[1]));
	}
}

namespace AngelscriptCoreTests_VM_VMNativeCallingConventionsTests
{
	using namespace VMNativeCallingConventionsTests_Private;

	TEST_CASE("AngelscriptCore.VM.NativeCallConv.ObjFirstObjLastAndThisCall", "[VM][NativeCallConv]")
	{
		FDetachedDefinitionFixture Fixture;
		Fixture.Scope = TEXT("vm-native-callconv");

		asCObjectType* CounterType = Fixture.DefineType(
			TEXT("FNativeCounterObj"),
			TEXT(""),
			asOBJ_VALUE | asOBJ_POD | asOBJ_APP_CLASS);
		REQUIRE(CounterType != nullptr);
		REQUIRE(Fixture.Set->SetNativeLayout(*CounterType, sizeof(FNativeCounterObj), alignof(FNativeCounterObj)) == asEDefinitionResult::Succeeded);

		asSDefinitionParameter Params2[2];
		Params2[0].Name = "A";
		Params2[0].Type = Fixture.Set->Primitive(ttInt);
		Params2[1].Name = "B";
		Params2[1].Type = Fixture.Set->Primitive(ttInt);

		asCScriptFunction* FnObjFirst = Fixture.DefineFunction(
			TEXT("ObjFirstAdd"),
			TEXT(""),
			asFUNC_SYSTEM,
			Fixture.Set->Primitive(ttInt),
			MakeArrayView(Params2, 2),
			CounterType);
		asCScriptFunction* FnObjLast = Fixture.DefineFunction(
			TEXT("ObjLastAdd"),
			TEXT(""),
			asFUNC_SYSTEM,
			Fixture.Set->Primitive(ttInt),
			MakeArrayView(Params2, 2),
			CounterType);
		asCScriptFunction* FnThisCall = Fixture.DefineFunction(
			TEXT("ComputeThisCall"),
			TEXT(""),
			asFUNC_SYSTEM,
			Fixture.Set->Primitive(ttInt),
			MakeArrayView(Params2, 2),
			CounterType);
		REQUIRE(FnObjFirst != nullptr);
		REQUIRE(FnObjLast != nullptr);
		REQUIRE(FnThisCall != nullptr);
		REQUIRE(Fixture.FinalizeAndFreeze());

		FNativeEngineOwner Engine;
		REQUIRE(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded);

		// Non-generic conventions require an explicit asFunctionCaller thunk
		CHECK(Engine.Ptr->BindNativeFunction(FnObjFirst->GetStableKey(), asFUNCTION(ObjFirstAdd), asCALL_CDECL_OBJFIRST) == asEByteCodeLinkStatus::InvalidArgument);

		REQUIRE(Engine.Ptr->BindNativeFunction(FnObjFirst->GetStableKey(), asFUNCTION(ObjFirstAdd), asCALL_CDECL_OBJFIRST, asFunctionCaller(&CallObjFirstAdd)) == asEByteCodeLinkStatus::Succeeded);
		REQUIRE(Engine.Ptr->BindNativeFunction(FnObjLast->GetStableKey(), asFUNCTION(ObjLastAdd), asCALL_CDECL_OBJLAST, asFunctionCaller(&CallObjLastAdd)) == asEByteCodeLinkStatus::Succeeded);
		REQUIRE(Engine.Ptr->BindNativeFunction(FnThisCall->GetStableKey(), asMETHOD(FNativeCounterObj, ComputeThisCall), asCALL_THISCALL, asFunctionCaller(&CallThisCallCompute)) == asEByteCodeLinkStatus::Succeeded);

		FNativeCounterObj Instance;
		Instance.Base = 10;
		Instance.Scale = 2;

		asIScriptContext* Context = Engine.Ptr->CreateContext();
		REQUIRE(Context != nullptr);

		// ObjFirst: Base = 10 + 3 = 13 -> 13 * 2 + 5 = 31
		REQUIRE(Context->Prepare(FnObjFirst) == asSUCCESS);
		Context->SetObject(&Instance);
		Context->SetArgDWord(0, 3);
		Context->SetArgDWord(1, 5);
		CHECK(Context->Execute() == asEXECUTION_FINISHED);
		CHECK(static_cast<int32>(Context->GetReturnDWord()) == 31);
		CHECK(Instance.Base == 13);

		// ObjLast: Base = 13 + 7 = 20 -> 20 * 2 + 4 = 44
		REQUIRE(Context->Prepare(FnObjLast) == asSUCCESS);
		Context->SetObject(&Instance);
		Context->SetArgDWord(0, 4);
		Context->SetArgDWord(1, 7);
		CHECK(Context->Execute() == asEXECUTION_FINISHED);
		CHECK(static_cast<int32>(Context->GetReturnDWord()) == 44);
		CHECK(Instance.Base == 20);

		// ThisCall: Base = 20 + 5 = 25 -> 25 * 2 + 9 = 59
		REQUIRE(Context->Prepare(FnThisCall) == asSUCCESS);
		Context->SetObject(&Instance);
		Context->SetArgDWord(0, 5);
		Context->SetArgDWord(1, 9);
		CHECK(Context->Execute() == asEXECUTION_FINISHED);
		CHECK(static_cast<int32>(Context->GetReturnDWord()) == 59);
		CHECK(Instance.Base == 25);

		Context->Release();
	}

	TEST_CASE("AngelscriptCore.VM.NativeCallConv.CdeclStructReturnAndConstRefArg", "[VM][NativeCallConv]")
	{
		FDetachedDefinitionFixture Fixture;
		Fixture.Scope = TEXT("vm-native-cdecl-pod");

		asCObjectType* Vec2Type = Fixture.DefineType(
			TEXT("FNativePodVec2"),
			TEXT(""),
			asOBJ_VALUE | asOBJ_POD | asOBJ_APP_CLASS | asOBJ_APP_CLASS_ALLINTS);
		REQUIRE(Vec2Type != nullptr);
		REQUIRE(Fixture.Set->SetNativeLayout(*Vec2Type, sizeof(FNativePodVec2), alignof(FNativePodVec2)) == asEDefinitionResult::Succeeded);

		asSDefinitionParameter MakeParams[2];
		MakeParams[0].Name = "X";
		MakeParams[0].Type = Fixture.Set->Primitive(ttInt);
		MakeParams[1].Name = "Y";
		MakeParams[1].Type = Fixture.Set->Primitive(ttInt);

		asCScriptFunction* FnMake = Fixture.DefineFunction(
			TEXT("MakeVec2"),
			TEXT(""),
			asFUNC_SYSTEM,
			asCDataType::CreateType(Vec2Type, false),
			MakeArrayView(MakeParams, 2));

		asSDefinitionParameter SumParams[2];
		SumParams[0].Name = "V";
		SumParams[0].Type = asCDataType::CreateType(Vec2Type, true);
		SumParams[0].Type.MakeReference(true);
		SumParams[0].Flags = asTM_INREF;
		SumParams[1].Name = "Bias";
		SumParams[1].Type = Fixture.Set->Primitive(ttInt);

		asCScriptFunction* FnSum = Fixture.DefineFunction(
			TEXT("SumVec2"),
			TEXT(""),
			asFUNC_SYSTEM,
			Fixture.Set->Primitive(ttInt),
			MakeArrayView(SumParams, 2));

		REQUIRE(FnMake != nullptr);
		REQUIRE(FnSum != nullptr);
		REQUIRE(Fixture.FinalizeAndFreeze());

		FNativeEngineOwner Engine;
		REQUIRE(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded);
		REQUIRE(Engine.Ptr->BindNativeFunction(FnMake->GetStableKey(), asFUNCTION(CdeclMakeVec2), asCALL_CDECL, asFunctionCaller(&CallCdeclMakeVec2)) == asEByteCodeLinkStatus::Succeeded);
		REQUIRE(Engine.Ptr->BindNativeFunction(FnSum->GetStableKey(), asFUNCTION(CdeclSumVec2Ref), asCALL_CDECL, asFunctionCaller(&CallCdeclSumVec2Ref)) == asEByteCodeLinkStatus::Succeeded);

		asIScriptContext* Context = Engine.Ptr->CreateContext();
		REQUIRE(Context != nullptr);

		// MakeVec2(4, 5) -> {8, 15}
		REQUIRE(Context->Prepare(FnMake) == asSUCCESS);
		Context->SetArgDWord(0, 4);
		Context->SetArgDWord(1, 5);
		CHECK(Context->Execute() == asEXECUTION_FINISHED);
		FNativePodVec2* Returned = static_cast<FNativePodVec2*>(Context->GetReturnObject());
		REQUIRE(Returned != nullptr);
		CHECK(Returned->X == 8);
		CHECK(Returned->Y == 15);

		// SumVec2({8, 15}, 7) -> 30
		FNativePodVec2 LocalVec = *Returned;
		REQUIRE(Context->Prepare(FnSum) == asSUCCESS);
		Context->SetArgObject(0, &LocalVec);
		Context->SetArgDWord(1, 7);
		CHECK(Context->Execute() == asEXECUTION_FINISHED);
		CHECK(static_cast<int32>(Context->GetReturnDWord()) == 30);

		Context->Release();
	}
}
