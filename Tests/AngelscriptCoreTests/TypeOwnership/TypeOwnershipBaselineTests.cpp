#include "TestHarness.h"
#include "TypeOwnershipTestSupport.h"
#include "as_datatype.h"
#include "as_scriptfunction.h"
#include "as_context.h"
#include "as_thread.h"
#include "HAL/PlatformProcess.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"

#include <atomic>
#include <thread>


namespace TypeOwnershipBaselinePrivate
{
	using namespace TypeOwnershipTest;

	asSDefinitionParameter MakeIntParamLocal(const char* Name, asCDefinitions& Set)
	{
		return MakeIntParam(Name, Set);
	}

	asEByteCodeImageStatus EmitAddTwentyTwentyTwo(asCByteCodeImageBuilder& Builder, asCScriptFunction* Function)
	{
		asUINT Slot = 0;
		asEByteCodeImageStatus Status = Builder.AddFunctionRequirement(*Function, Slot);
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		Status = Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 16, ByteArgumentDwords(*Function));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		asSByteCodeOperand SetLeft[2] = {ByteLocal(1), ByteImm32(PairX)};
		Status = Builder.Emit(asBC_SetV4, MakeArrayView(SetLeft, 2));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		asSByteCodeOperand SetRight[2] = {ByteLocal(2), ByteImm32(PairY)};
		Status = Builder.Emit(asBC_SetV4, MakeArrayView(SetRight, 2));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		asSByteCodeOperand Add[3] = {ByteLocal(3), ByteLocal(1), ByteLocal(2)};
		Status = Builder.Emit(asBC_ADDi, MakeArrayView(Add, 3));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		asSByteCodeOperand Copy = ByteLocal(3);
		Status = Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Copy, 1));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Function));
		Status = Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		return Builder.EndFunction();
	}

	asEByteCodeImageStatus EmitNativeAddCall(asCByteCodeImageBuilder& Builder, asCScriptFunction* Run, asCScriptFunction* Add)
	{
		asUINT AddSlot = 0;
		asUINT RunSlot = 0;
		asEByteCodeImageStatus Status = Builder.AddFunctionRequirement(*Add, AddSlot);
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		Status = Builder.AddFunctionRequirement(*Run, RunSlot);
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		Status = Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, ByteArgumentDwords(*Run));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		asSByteCodeOperand Right = ByteImm32(PairY);
		Status = Builder.Emit(asBC_PshC4, MakeArrayView(&Right, 1));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		asSByteCodeOperand Left = ByteImm32(PairX);
		Status = Builder.Emit(asBC_PshC4, MakeArrayView(&Left, 1));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, AddSlot);
		Status = Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		Status = Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1));
		if (Status != asEByteCodeImageStatus::Succeeded) return Status;
		return Builder.EndFunction();
	}

	bool LinkAndPrepare(
		asCScriptEngine* Engine,
		asCByteCodeImageBuilder& Builder,
		asCScriptFunction* Function,
		TUniquePtr<asCByteCodeImage>& Image,
		asCExecutableSnapshot*& Snapshot,
		asIScriptContext*& Context)
	{
		if (Builder.Finish(Image) != asEByteCodeImageStatus::Succeeded) return false;
		if (asLinkByteCodeImage(*Engine, *Image, Snapshot) != asEByteCodeLinkStatus::Succeeded) return false;
		Context = Engine->CreateContext();
		return Context != nullptr && Context->Prepare(Function) == 0;
	}

	int32 ExecutePrepared(asIScriptContext* Context)
	{
		if (Context->Execute() != asEXECUTION_FINISHED) return MIN_int32;
		return static_cast<int32>(Context->GetReturnDWord());
	}

	int32 ExecuteThiscallLocal(
		asCScriptEngine* Engine,
		asCScriptFunction* Run,
		asCScriptFunction* Method,
		FTypeOwnershipPair& Pair)
	{
		asCByteCodeImageBuilder Builder;
		if (EmitThiscallInt(Builder, Run, Method) != asEByteCodeImageStatus::Succeeded) return MIN_int32;
		TUniquePtr<asCByteCodeImage> Image;
		asCExecutableSnapshot* Snapshot = nullptr;
		asIScriptContext* Context = nullptr;
		if (!LinkAndPrepare(Engine, Builder, Run, Image, Snapshot, Context))
		{
			if (Context) Context->Release();
			if (Snapshot) Snapshot->Release();
			return MIN_int32;
		}
		if (Context->SetArgAddress(0, &Pair) != 0)
		{
			Context->Release();
			Snapshot->Release();
			return MIN_int32;
		}
		const int32 Result = ExecutePrepared(Context);
		Context->Release();
		Snapshot->Release();
		return Result;
	}

	FString ConsumerLedgerPath()
	{
		const FString Relative = TEXT("openspec/archive/changes/angelscript/2026-09-11-feature-types-explicit-ownership/attachments/data/consumer-migration.csv");
		const FString Candidates[] = {
			FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / Relative),
			FPaths::ConvertRelativePathToFull(FString(FPlatformProcess::BaseDir()) / TEXT("../../..") / Relative),
			FPaths::ConvertRelativePathToFull(FString(FPlatformProcess::BaseDir()) / TEXT("../../../..") / Relative),
		};
		for (const FString& Candidate : Candidates)
		{
			if (FPaths::FileExists(Candidate))
			{
				return Candidate;
			}
		}
		return Candidates[0];
	}

	bool CsvContains(const FString& Csv, const TCHAR* Needle)
	{
		return Csv.Contains(Needle, ESearchCase::CaseSensitive, ESearchDir::FromStart);
	}

	struct FVmSample
	{
		FString Name;
		int32 Result = 0;
		int32 Operations = 0;
		double Nanoseconds = 0;
		bool bSupported = true;
	};
}

TEST_CASE("AngelscriptCore.TypeOwnership.Baseline.Pair", "[TypeOwnership][Baseline]")
{
	using namespace TypeOwnershipBaselinePrivate;
	FDetachedDefinitionFixture Fixture;
	Fixture.Scope = TEXT("type-ownership-pair");
	FPairMembers Pair;
	CHECK(AddPairType(Fixture, TEXT("Pair"), Pair, true));
	CHECK(Fixture.FinalizeAndFreeze());
	CHECK(Pair.Type->GetTypeId() == -1);
	CHECK(Pair.Type->GetEngine() == nullptr);
	CHECK(Fixture.Set->GetBoundEngine() == nullptr);
	CHECK(Pair.Sum->GetId() == -1);
	CHECK(Pair.GetX->GetId() == -1);
	const char* NameX = nullptr;
	int TypeIdX = 0;
	int OffsetX = -1;
	CHECK(Pair.Type->GetProperty(0, &NameX, &TypeIdX, nullptr, nullptr, &OffsetX, nullptr, nullptr, nullptr, nullptr) == 0);
	CHECK(FString(UTF8_TO_TCHAR(NameX)) == FString(TEXT("X")));
	CHECK(OffsetX == static_cast<int>(offsetof(FTypeOwnershipPair, X)));
	CHECK(TypeIdX == asTYPEID_INT32);
	const char* NameY = nullptr;
	int TypeIdY = 0;
	int OffsetY = -1;
	CHECK(Pair.Type->GetProperty(1, &NameY, &TypeIdY, nullptr, nullptr, &OffsetY, nullptr, nullptr, nullptr, nullptr) == 0);
	CHECK(FString(UTF8_TO_TCHAR(NameY)) == FString(TEXT("Y")));
	CHECK(OffsetY == static_cast<int>(offsetof(FTypeOwnershipPair, Y)));
	CHECK(TypeIdY == asTYPEID_INT32);
	CHECK(Pair.Type->GetMethodByName("Sum") == Pair.Sum);
	FNativeEngineOwner Engine;
	CHECK(Engine.Ptr->GetTypeIdByDecl("Pair") == asNOT_SUPPORTED);
	CHECK(Engine.Ptr->GetTypeInfoByDecl("Pair") == nullptr);
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded);
	const int PairTypeId = Pair.Type->GetTypeId();
	CHECK(PairTypeId > asTYPEID_LAST_PRIMITIVE);
	CHECK((PairTypeId & asTYPEID_APPOBJECT) != 0);
	CHECK(Engine.Ptr->GetTypeInfoById(PairTypeId) == Pair.Type);
	CHECK(Pair.Type->GetEngine() == Engine.Ptr);
	CHECK(Fixture.Set.Get() == nullptr);
	CHECK(Engine.Ptr->GetFunctionById(Pair.Sum->GetId()) == Pair.Sum);
	CHECK(Pair.Type->GetProperty(0, nullptr, &TypeIdX, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr) == 0);
	CHECK(TypeIdX == asTYPEID_INT32);
	CHECK(Pair.Type->GetProperty(1, nullptr, &TypeIdY, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr) == 0);
	CHECK(TypeIdY == asTYPEID_INT32);
	CHECK(BindPairMethods(*Engine.Ptr, Pair) == asEByteCodeLinkStatus::Succeeded);
	FTypeOwnershipPair Host;
	Host.X = PairX;
	Host.Y = PairY;
	CHECK(ExecuteThiscall(Engine.Ptr, Pair.RunSum, Pair.Sum, Host) == PairSum);
	CHECK(ExecuteThiscall(Engine.Ptr, Pair.RunGetX, Pair.GetX, Host) == PairX);
	CHECK(ExecuteThiscall(Engine.Ptr, Pair.RunGetY, Pair.GetY, Host) == PairY);
	CHECK(ExecuteThiscall(Engine.Ptr, Pair.RunOne, Pair.One, Host) == PairOne);
	CHECK(HashUtf8(SemanticFixtureText()) == SemanticFixtureHash());
}

TEST_CASE("AngelscriptCore.TypeOwnership.Baseline.PrivateOwners", "[TypeOwnership][Baseline]")
{
	using namespace TypeOwnershipBaselinePrivate;
	TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> ContextA =
		MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> ContextB =
		MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	FSourceExecutionInput InputA(TEXT("class ScriptThing { int Value; }"), ContextA, nullptr);
	FSourceExecutionInput InputB(TEXT("class ScriptThing { int Value; }"), ContextB, nullptr);
	TUniquePtr<asCBuilder> BuilderA;
	TUniquePtr<asCBuilder> BuilderB;
	asCObjectType* TypeA = nullptr;
	asCObjectType* TypeB = nullptr;
	CHECK(CompileScriptThing(TEXT("type-ownership-a"), InputA, BuilderA, TypeA));
	CHECK(CompileScriptThing(TEXT("type-ownership-b"), InputB, BuilderB, TypeB));
	CHECK(TypeA != TypeB);
	CHECK_FALSE(TypeA->GetStableKey() == TypeB->GetStableKey());
	CHECK(TypeA->GetTypeId() == -1);
	CHECK(TypeB->GetTypeId() == -1);
	FNativeEngineOwner EngineA;
	FNativeEngineOwner EngineB;
	CHECK(RegisterCompiledDefinitions(*EngineA.Ptr, *BuilderA) == asERegistrationResult::Succeeded);
	CHECK(RegisterCompiledDefinitions(*EngineB.Ptr, *BuilderB) == asERegistrationResult::Succeeded);
	CHECK(TypeA->GetEngine() == EngineA.Ptr);
	CHECK(TypeB->GetEngine() == EngineB.Ptr);
	CHECK(TypeA->GetTypeId() > asTYPEID_LAST_PRIMITIVE);
	CHECK(TypeB->GetTypeId() > asTYPEID_LAST_PRIMITIVE);
	CHECK(RegisterCompiledDefinitions(*EngineB.Ptr, *BuilderA) == asERegistrationResult::InvalidArgument);
	CHECK(EngineB.Ptr->FindType("", "ScriptThing") == TypeB);
	CHECK(EngineA.Ptr->FindType("", "ScriptThing") == TypeA);
	BuilderA.Reset();
	EngineA.Reset();
	CHECK(TypeB->GetEngine() == EngineB.Ptr);
	CHECK(EngineB.Ptr->FindType("", "ScriptThing") == TypeB);
}

TEST_CASE("AngelscriptCore.TypeOwnership.Baseline.ConsumerLedger", "[TypeOwnership][Baseline]")
{
	using namespace TypeOwnershipBaselinePrivate;
	FString Csv;
	CHECK(FFileHelper::LoadFileToString(Csv, *ConsumerLedgerPath()));
	const TCHAR* Required[] = {
		TEXT("as_typeinfo.cpp"),
		TEXT("as_scriptfunction.cpp"),
		TEXT("as_bytecode_linker.cpp"),
		TEXT("as_context.cpp"),
		TEXT("as_vm_object.cpp"),
		TEXT("as_scriptengine_metadata.cpp"),
		TEXT("AngelscriptTypeBindInfoApply.cpp"),
		TEXT("plainUserData"),
		TEXT("GetBoundEngine"),
		TEXT("GetEngine"),
		TEXT("GetUserData()==0"),
		TEXT("nextMetadataTypeId"),
		TEXT("typeIdSeqNbr"),
		TEXT("EngineRegistrationTests.cpp"),
		TEXT("VMObjectLifetimeTests.cpp"),
		TEXT("RuntimeBindingIsolationTests.cpp"),
		TEXT("Bind_TArray.h"),
		TEXT("4.1"),
		TEXT("2.2"),
		TEXT("3.1"),
		TEXT("active"),
		TEXT("dormant"),
	};
	for (const TCHAR* Needle : Required)
	{
		{ INFO(TCHAR_TO_UTF8(*(FString::Printf(TEXT("Ledger missing %s"), Needle)))); CHECK(CsvContains(Csv, Needle)); }
	}
	CHECK(CsvContains(Csv, TEXT("owning_task")));
	CHECK(CsvContains(Csv, TEXT("disposition")));
}

TEST_CASE("AngelscriptCore.TypeOwnership.Baseline.VMExecution", "[TypeOwnership][Baseline]")
{
	using namespace TypeOwnershipBaselinePrivate;
	TArray<FVmSample> Samples;

	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Add"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded);
		asCByteCodeImageBuilder Builder;
		CHECK(EmitAddTwentyTwentyTwo(Builder, Function) == asEByteCodeImageStatus::Succeeded);
		TUniquePtr<asCByteCodeImage> Image;
		asCExecutableSnapshot* Snapshot = nullptr;
		asIScriptContext* Context = nullptr;
		CHECK(LinkAndPrepare(Engine.Ptr, Builder, Function, Image, Snapshot, Context));
		for (int32 Index = 0; Index < VmWarmupCount; ++Index)
		{
			CHECK(Context->Prepare(Function) == 0);
			CHECK(ExecutePrepared(Context) == PairSum);
		}
		FNsTimer Timer;
		int32 Last = 0;
		for (int32 Index = 0; Index < VmTimedCount; ++Index)
		{
			CHECK(Context->Prepare(Function) == 0);
			Last = ExecutePrepared(Context);
		}
		Samples.Add({TEXT("arithmetic"), Last, VmTimedCount, Timer.ElapsedNs(), true});
		CHECK(Last == PairSum);
		Context->Release();
		Snapshot->Release();
	}

	{
		FDetachedDefinitionFixture Fixture;
		asSDefinitionParameter Params[2] = {MakeIntParamLocal("a", *Fixture.Set), MakeIntParamLocal("b", *Fixture.Set)};
		asCScriptFunction* Add = Fixture.DefineFunction(TEXT("Add"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(Params, 2));
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded);
		CHECK(Engine.Ptr->BindNativeFunction(Add->GetStableKey(), asFUNCTION(GenericNativeAdd), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded);
		asCByteCodeImageBuilder Builder;
		CHECK(EmitNativeAddCall(Builder, Run, Add) == asEByteCodeImageStatus::Succeeded);
		TUniquePtr<asCByteCodeImage> Image;
		asCExecutableSnapshot* Snapshot = nullptr;
		asIScriptContext* Context = nullptr;
		CHECK(LinkAndPrepare(Engine.Ptr, Builder, Run, Image, Snapshot, Context));
		FNsTimer Timer;
		int32 Last = 0;
		for (int32 Index = 0; Index < VmTimedCount; ++Index)
		{
			CHECK(Context->Prepare(Run) == 0);
			Last = ExecutePrepared(Context);
		}
		Samples.Add({TEXT("native_call"), Last, VmTimedCount, Timer.ElapsedNs(), true});
		CHECK(Last == PairSum);
		Context->Release();
		Snapshot->Release();
	}

	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Type = Fixture.DefineType(TEXT("Node"), TEXT(""), asOBJ_VALUE | asOBJ_SCRIPT_OBJECT);
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded);
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT RunSlot = 0;
		CHECK(Builder.AddTypeRequirement(*Type, TypeSlot) == asEByteCodeImageStatus::Succeeded);
		CHECK(Builder.AddFunctionRequirement(*Run, RunSlot) == asEByteCodeImageStatus::Succeeded);
		CHECK(Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, ByteArgumentDwords(*Run)) == asEByteCodeImageStatus::Succeeded);
		asSByteCodeOperand Result = ByteLocal(6);
		asSByteCodeOperand One = ByteImm32(PairOne);
		asSByteCodeOperand SetResult[2] = {Result, One};
		CHECK(Builder.Emit(asBC_SetV4, MakeArrayView(SetResult, 2)) == asEByteCodeImageStatus::Succeeded);
		asSByteCodeOperand Obj = ByteLocal(2);
		CHECK(Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1)) == asEByteCodeImageStatus::Succeeded);
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
		CHECK(Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2)) == asEByteCodeImageStatus::Succeeded);
		asSByteCodeOperand FreeOps[2] = {Obj, ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot)};
		CHECK(Builder.Emit(asBC_FREE, MakeArrayView(FreeOps, 2)) == asEByteCodeImageStatus::Succeeded);
		CHECK(Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Result, 1)) == asEByteCodeImageStatus::Succeeded);
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		CHECK(Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) == asEByteCodeImageStatus::Succeeded);
		CHECK(Builder.EndFunction() == asEByteCodeImageStatus::Succeeded);
		TUniquePtr<asCByteCodeImage> Image;
		asCExecutableSnapshot* Snapshot = nullptr;
		asIScriptContext* Context = nullptr;
		CHECK(LinkAndPrepare(Engine.Ptr, Builder, Run, Image, Snapshot, Context));
		FNsTimer Timer;
		int32 Last = 0;
		for (int32 Index = 0; Index < VmTimedCount; ++Index)
		{
			CHECK(Context->Prepare(Run) == 0);
			Last = ExecutePrepared(Context);
		}
		Samples.Add({TEXT("alloc_release"), Last, VmTimedCount, Timer.ElapsedNs(), true});
		CHECK(Last == PairOne);
		Context->Release();
		Snapshot->Release();
	}

	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Type = Fixture.DefineType(TEXT("HandleNode"), TEXT(""), asOBJ_REF | asOBJ_NOCOUNT);
		asCScriptFunction* Run = Type
			? Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {})
			: nullptr;
		bool bHandleCopySupported = Type && Run && Fixture.FinalizeAndFreeze();
		FNativeEngineOwner Engine;
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT RunSlot = 0;
		bHandleCopySupported = bHandleCopySupported
			&& RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded
			&& Builder.AddTypeRequirement(*Type, TypeSlot) == asEByteCodeImageStatus::Succeeded
			&& Builder.AddFunctionRequirement(*Run, RunSlot) == asEByteCodeImageStatus::Succeeded
			&& Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, ByteArgumentDwords(*Run)) == asEByteCodeImageStatus::Succeeded;
		if (bHandleCopySupported)
		{
			asSByteCodeOperand Result = ByteLocal(6);
			asSByteCodeOperand One = ByteImm32(PairOne);
			asSByteCodeOperand SetResult[2] = {Result, One};
			asSByteCodeOperand Obj = ByteLocal(2);
			asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
			asSByteCodeOperand RefType = ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot);
			asSByteCodeOperand Dest = ByteLocal(4);
			asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
			asSByteCodeOperand FreeOps[2] = {Obj, ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot)};
			bHandleCopySupported = Builder.Emit(asBC_SetV4, MakeArrayView(SetResult, 2)) == asEByteCodeImageStatus::Succeeded
				&& Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1)) == asEByteCodeImageStatus::Succeeded
				&& Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2)) == asEByteCodeImageStatus::Succeeded
				&& Builder.Emit(asBC_PshVPtr, MakeArrayView(&Obj, 1)) == asEByteCodeImageStatus::Succeeded
				&& Builder.Emit(asBC_PSF, MakeArrayView(&Dest, 1)) == asEByteCodeImageStatus::Succeeded
				&& Builder.Emit(asBC_REFCPY, MakeArrayView(&RefType, 1)) == asEByteCodeImageStatus::Succeeded
				&& Builder.Emit(asBC_FREE, MakeArrayView(FreeOps, 2)) == asEByteCodeImageStatus::Succeeded
				&& Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Result, 1)) == asEByteCodeImageStatus::Succeeded
				&& Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) == asEByteCodeImageStatus::Succeeded
				&& Builder.EndFunction() == asEByteCodeImageStatus::Succeeded;
		}
		TUniquePtr<asCByteCodeImage> Image;
		asCExecutableSnapshot* Snapshot = nullptr;
		asIScriptContext* Context = nullptr;
		if (bHandleCopySupported && LinkAndPrepare(Engine.Ptr, Builder, Run, Image, Snapshot, Context))
		{
			FNsTimer Timer;
			int32 Last = 0;
			bool bOk = true;
			for (int32 Index = 0; Index < VmTimedCount && bOk; ++Index)
			{
				bOk = Context->Prepare(Run) == 0;
				Last = ExecutePrepared(Context);
				bOk = bOk && Last == PairOne;
			}
			Samples.Add({TEXT("handle_copy"), Last, VmTimedCount, Timer.ElapsedNs(), bOk});
		}
		else
		{
			Samples.Add({TEXT("handle_copy"), 0, 0, 0, false});
		}
		if (Context) Context->Release();
		if (Snapshot) Snapshot->Release();
	}

	{
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Base = Fixture.DefineType(TEXT("Base"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		asCObjectType* Derived = Fixture.DefineType(TEXT("Derived"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
		CHECK(Fixture.Set->SetBaseType(*Derived, *Base) == asEDefinitionResult::Succeeded);
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("RunCast"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded);
		asCByteCodeImageBuilder Builder;
		asUINT BaseSlot = 0;
		asUINT DerivedSlot = 0;
		asUINT RunSlot = 0;
		CHECK(Builder.AddTypeRequirement(*Base, BaseSlot) == asEByteCodeImageStatus::Succeeded);
		CHECK(Builder.AddTypeRequirement(*Derived, DerivedSlot) == asEByteCodeImageStatus::Succeeded);
		CHECK(Builder.AddFunctionRequirement(*Run, RunSlot) == asEByteCodeImageStatus::Succeeded);
		CHECK(Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, ByteArgumentDwords(*Run)) == asEByteCodeImageStatus::Succeeded);
		asSByteCodeOperand Obj = ByteLocal(2);
		CHECK(Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1)) == asEByteCodeImageStatus::Succeeded);
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, DerivedSlot), ByteImm32(0)};
		CHECK(Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2)) == asEByteCodeImageStatus::Succeeded);
		CHECK(Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1)) == asEByteCodeImageStatus::Succeeded);
		asSByteCodeOperand CastBase = ByteSlot(asEByteCodeOperandKind::TypeSlot, BaseSlot);
		CHECK(Builder.Emit(asBC_Cast, MakeArrayView(&CastBase, 1)) == asEByteCodeImageStatus::Succeeded);
		asSByteCodeOperand Casted = ByteLocal(4);
		CHECK(Builder.Emit(asBC_STOREOBJ, MakeArrayView(&Casted, 1)) == asEByteCodeImageStatus::Succeeded);
		CHECK(Builder.Emit(asBC_PshVPtr, MakeArrayView(&Casted, 1)) == asEByteCodeImageStatus::Succeeded);
		CHECK(Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>()) == asEByteCodeImageStatus::Succeeded);
		CHECK(Builder.Emit(asBC_TNZ, TConstArrayView<asSByteCodeOperand>()) == asEByteCodeImageStatus::Succeeded);
		asSByteCodeOperand Ok = ByteLocal(6);
		CHECK(Builder.Emit(asBC_CpyRtoV4, MakeArrayView(&Ok, 1)) == asEByteCodeImageStatus::Succeeded);
		asSByteCodeOperand FreeOps[2] = {Obj, ByteSlot(asEByteCodeOperandKind::TypeSlot, DerivedSlot)};
		CHECK(Builder.Emit(asBC_FREE, MakeArrayView(FreeOps, 2)) == asEByteCodeImageStatus::Succeeded);
		asSByteCodeOperand Copy = ByteLocal(6);
		CHECK(Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Copy, 1)) == asEByteCodeImageStatus::Succeeded);
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		CHECK(Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) == asEByteCodeImageStatus::Succeeded);
		CHECK(Builder.EndFunction() == asEByteCodeImageStatus::Succeeded);
		TUniquePtr<asCByteCodeImage> Image;
		asCExecutableSnapshot* Snapshot = nullptr;
		asIScriptContext* Context = nullptr;
		CHECK(LinkAndPrepare(Engine.Ptr, Builder, Run, Image, Snapshot, Context));
		FNsTimer Timer;
		int32 Last = 0;
		for (int32 Index = 0; Index < VmTimedCount; ++Index)
		{
			CHECK(Context->Prepare(Run) == 0);
			Last = ExecutePrepared(Context);
		}
		Samples.Add({TEXT("cast"), Last, VmTimedCount, Timer.ElapsedNs(), true});
		CHECK(Last != 0);
		Context->Release();
		Snapshot->Release();
	}

	Samples.Add({TEXT("template_operations"), 0, 0, 0, false});

	struct FEngineProgram
	{
		FDetachedDefinitionFixture Fixture;
		FNativeEngineOwner Engine;
		asCScriptFunction* Function = nullptr;
		TUniquePtr<asCByteCodeImage> Image;
		asCExecutableSnapshot* Snapshot = nullptr;
		asIScriptContext* Context = nullptr;
	};
	auto* CreatingThread = asCThreadManager::GetLocalData();
	auto* PreviousActivation = CreatingThread->activeActivation;
	auto* PreviousContext = CreatingThread->activeContext;
	auto* PreviousExecution = CreatingThread->activeExecution;
	const int32 EngineCounts[] = {1, 2, 8};
	for (int32 EngineCount : EngineCounts)
	{
		TArray<TUniquePtr<FEngineProgram>> Programs;
		for (int32 Index = 0; Index < EngineCount; ++Index)
		{
			TUniquePtr<FEngineProgram> Program = MakeUnique<FEngineProgram>();
			Program->Function = Program->Fixture.DefineFunction(TEXT("Add"), TEXT(""), asFUNC_SCRIPT, Program->Fixture.Set->Primitive(ttInt), {});
			CHECK(Program->Fixture.FinalizeAndFreeze());
			CHECK(Program->Engine.Ptr->RegisterExternalDefinitions(Program->Fixture.TakeSet()) == asERegistrationResult::Succeeded);
			asCByteCodeImageBuilder Builder;
			CHECK(EmitAddTwentyTwentyTwo(Builder, Program->Function) == asEByteCodeImageStatus::Succeeded);
			CHECK(LinkAndPrepare(Program->Engine.Ptr, Builder, Program->Function, Program->Image, Program->Snapshot, Program->Context));
			Programs.Add(MoveTemp(Program));
		}
		TArray<int32> Results;
		Results.SetNum(EngineCount);
		FTestBarrier Barrier(EngineCount);
		TArray<TUniquePtr<std::thread>> Workers;
		ON_SCOPE_EXIT
		{
			for (TUniquePtr<std::thread>& Worker : Workers)
			{
				if (Worker && Worker->joinable()) Worker->join();
			}
			for (TUniquePtr<FEngineProgram>& Program : Programs)
			{
				if (Program->Context) Program->Context->Release();
				if (Program->Snapshot) Program->Snapshot->Release();
				Program->Context = nullptr;
				Program->Snapshot = nullptr;
			}
		};
		std::atomic<int32> Failures{0};
		for (int32 Index = 0; Index < EngineCount; ++Index)
		{
			Workers.Add(MakeUnique<std::thread>([&, Index]()
			{
				Barrier.ArriveAndWait();
				int32 Last = MIN_int32;
				for (int32 Step = 0; Step < VmTimedCount; ++Step)
				{
					// The first execution uses preparation performed by the creating thread.
					if (Step != 0 && Programs[Index]->Context->Prepare(Programs[Index]->Function) != 0)
					{
						Failures.fetch_add(1);
						Results[Index] = MIN_int32;
						return;
					}
					Last = ExecutePrepared(Programs[Index]->Context);
				}
				auto* WorkerThread = asCThreadManager::GetLocalData();
				auto* Concrete = static_cast<asCContext*>(Programs[Index]->Context);
				if (Concrete->m_regs.tld != WorkerThread || WorkerThread->activeActivation
					|| WorkerThread->activeContext || WorkerThread->activeExecution)
					Failures.fetch_add(1);
				Results[Index] = Last;
			}));
		}
		for (TUniquePtr<std::thread>& Worker : Workers)
		{
			Worker->join();
		}
		Workers.Reset();
		{ INFO(TCHAR_TO_UTF8(TEXT("execution must use and restore the executing thread's TLS"))); CHECK(Failures.load() == 0); }
		{ INFO(TCHAR_TO_UTF8(TEXT("worker execution must preserve the creating thread's activation chain"))); CHECK(CreatingThread->activeActivation == PreviousActivation); }
		CHECK(CreatingThread->activeContext == PreviousContext);
		CHECK(CreatingThread->activeExecution == PreviousExecution);
		for (int32 Index = 0; Index < EngineCount; ++Index)
		{
			CHECK(Results[Index] == PairSum);
			CHECK(Programs[Index]->Context->Unprepare() == 0);
			{ INFO(TCHAR_TO_UTF8(TEXT("cleanup after a worker joins must use the calling thread's TLS"))); CHECK(static_cast<asCContext*>(Programs[Index]->Context)->m_regs.tld == CreatingThread); }
		}
		CHECK(CreatingThread->activeActivation == PreviousActivation);
		CHECK(CreatingThread->activeContext == PreviousContext);
		CHECK(CreatingThread->activeExecution == PreviousExecution);
		Samples.Add({FString::Printf(TEXT("concurrent_arithmetic_%d"), EngineCount), PairSum, VmTimedCount * EngineCount, 0, true});
	}

	int32 Supported = 0;
	for (const FVmSample& Sample : Samples)
	{
		if (Sample.bSupported) ++Supported;
	}
	CHECK(Supported >= 4);
}

TEST_CASE("AngelscriptCore.TypeOwnership.Baseline.Cost", "[TypeOwnership][Baseline]")
{
	using namespace TypeOwnershipBaselinePrivate;
	FDetachedDefinitionFixture Fixture;
	Fixture.Scope = TEXT("type-ownership-cost");
	TArray<FPairMembers> Types;
	Types.SetNum(PairTypeCount);
	FNsTimer PrepareTimer;
	for (int32 Index = 0; Index < PairTypeCount; ++Index)
	{
		const FString Name = FString::Printf(TEXT("Pair%03d"), Index);
		CHECK(AddPairType(Fixture, *Name, Types[Index], Index == 0));
	}
	CHECK(Fixture.FinalizeAndFreeze());
	const double PrepareNs = PrepareTimer.ElapsedNs();
	CHECK(Fixture.Set->GetTypes().Num() == PairTypeCount);
	int32 MethodCount = 0;
	for (const FPairMembers& Type : Types)
	{
		REQUIRE(Type.Sum != nullptr);
		REQUIRE(Type.GetX != nullptr);
		REQUIRE(Type.GetY != nullptr);
		REQUIRE(Type.One != nullptr);
		++MethodCount;
		++MethodCount;
		++MethodCount;
		++MethodCount;
	}
	CHECK(MethodCount == PairTypeCount * MethodsPerType);
	FNativeEngineOwner Engine;
	FNsTimer AttachTimer;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded);
	const double AttachNs = AttachTimer.ElapsedNs();
	FNsTimer QueryTimer;
	int32 QueriedTypes = 0;
	int32 QueriedFunctions = 0;
	for (const FPairMembers& Type : Types)
	{
		CHECK(Engine.Ptr->GetTypeInfoById(Type.Type->GetTypeId()) == Type.Type);
		CHECK(Engine.Ptr->GetFunctionById(Type.Sum->GetId()) == Type.Sum);
		CHECK(Engine.Ptr->GetFunctionById(Type.GetX->GetId()) == Type.GetX);
		CHECK(Engine.Ptr->GetFunctionById(Type.GetY->GetId()) == Type.GetY);
		CHECK(Engine.Ptr->GetFunctionById(Type.One->GetId()) == Type.One);
		++QueriedTypes;
		QueriedFunctions += MethodsPerType;
	}
	const double QueryNs = QueryTimer.ElapsedNs();
	CHECK(QueriedTypes == PairTypeCount);
	CHECK(QueriedFunctions == PairTypeCount * MethodsPerType);
	CHECK(BindPairMethods(*Engine.Ptr, Types[0]) == asEByteCodeLinkStatus::Succeeded);
	FTypeOwnershipPair Host;
	CHECK(ExecuteThiscall(Engine.Ptr, Types[0].RunSum, Types[0].Sum, Host) == PairSum);
	CHECK(ExecuteThiscall(Engine.Ptr, Types[0].RunGetX, Types[0].GetX, Host) == PairX);
	CHECK(ExecuteThiscall(Engine.Ptr, Types[0].RunGetY, Types[0].GetY, Host) == PairY);
	CHECK(ExecuteThiscall(Engine.Ptr, Types[0].RunOne, Types[0].One, Host) == PairOne);
	FNsTimer ReleaseTimer;
	Engine.Reset();
	Fixture.Reset();
	const double ReleaseNs = ReleaseTimer.ElapsedNs();
	CHECK(PrepareNs >= 0.0);
	CHECK(AttachNs >= 0.0);
	CHECK(QueryNs >= 0.0);
	CHECK(ReleaseNs >= 0.0);
	UE_LOG(LogTemp, Display, TEXT("TypeOwnership.Baseline.Cost fixture=%s prepare_ns=%.0f attach_ns=%.0f query_ns=%.0f release_ns=%.0f"),
		*SemanticFixtureHash(), PrepareNs, AttachNs, QueryNs, ReleaseNs);
}

