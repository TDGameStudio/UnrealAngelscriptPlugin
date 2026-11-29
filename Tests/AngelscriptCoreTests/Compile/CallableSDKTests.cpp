#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "SourceExecution/NativeSourceExecutionTestSupport.h"
#include "VM/NativeVMTestSupport.h"
#include "frontend/Compile/as_definition_consumer.h"
#include "Misc/ScopeExit.h"

namespace CallableSDKTests
{
	int32 ReceiverDestructions = 0;
	void GenericFortyTwo(asIScriptGeneric* Call) { Call->SetReturnDWord(42); }
	void DestructReceiver(asIScriptGeneric*) { ++ReceiverDestructions; }

	bool EmitReturn(asCByteCodeImageBuilder& Builder, asCScriptFunction& Function, int32 Value)
	{
		asUINT Slot = 0;
		const auto Local = ByteLocal(1), Ret = ByteImm16(ByteArgumentDwords(Function));
		const asSByteCodeOperand Set[2] = {Local, ByteImm32(Value)};
		return Builder.AddFunctionRequirement(Function, Slot) == asEByteCodeImageStatus::Succeeded
			&& Builder.BeginFunction(Function.GetStableKey(), Function.GetStableKey(), 4, ByteArgumentDwords(Function)) == asEByteCodeImageStatus::Succeeded
			&& Builder.Emit(asBC_SetV4, MakeArrayView(Set, 2)) == asEByteCodeImageStatus::Succeeded
			&& Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Local, 1)) == asEByteCodeImageStatus::Succeeded
			&& Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) == asEByteCodeImageStatus::Succeeded
			&& Builder.EndFunction() == asEByteCodeImageStatus::Succeeded;
	}

	bool BuildIndirect(asCScriptFunction& Target, asCScriptFunction& Run, TUniquePtr<asCByteCodeImage>& Out)
	{
		asCByteCodeImageBuilder Builder;
		if (Target.funcType == asFUNC_SCRIPT && !EmitReturn(Builder, Target, 42)) return false;
		asUINT TargetSlot = 0, RunSlot = 0;
		if (Builder.AddFunctionRequirement(Target, TargetSlot) != asEByteCodeImageStatus::Succeeded
			|| Builder.AddFunctionRequirement(Run, RunSlot) != asEByteCodeImageStatus::Succeeded
			|| Builder.BeginFunction(Run.GetStableKey(), Run.GetStableKey(), 8, 0) != asEByteCodeImageStatus::Succeeded) return false;
		const auto TargetOperand = ByteSlot(asEByteCodeOperandKind::FunctionSlot, TargetSlot);
		const auto Local = ByteLocal(2), Ret = ByteImm16(0);
		const asSByteCodeOperand Indirect[2] = {Local, TargetOperand};
		return Builder.Emit(asBC_FuncPtr, MakeArrayView(&TargetOperand, 1)) == asEByteCodeImageStatus::Succeeded
			&& Builder.Emit(asBC_PopRPtr, {}) == asEByteCodeImageStatus::Succeeded
			&& Builder.Emit(asBC_CpyRtoV8, MakeArrayView(&Local, 1)) == asEByteCodeImageStatus::Succeeded
			&& Builder.Emit(asBC_CallPtr, MakeArrayView(Indirect, 2)) == asEByteCodeImageStatus::Succeeded
			&& Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) == asEByteCodeImageStatus::Succeeded
			&& Builder.EndFunction() == asEByteCodeImageStatus::Succeeded
			&& Builder.Finish(Out) == asEByteCodeImageStatus::Succeeded;
	}

	// These dependent checks run as RED assertions before API removal.
	template<class T> constexpr bool HasRegisterFuncdef = requires(T& Value) { Value.RegisterFuncdef("void Callback()"); };
	template<class T> constexpr bool HasFuncdefEnumeration = requires(T& Value) { Value.GetFuncdefCount(); Value.GetFuncdefByIndex(0); };
	template<class T> constexpr bool HasOldSignatureQuery = requires(T& Value) { Value.GetFuncdefSignature(); };
	template<class T> constexpr bool HasOldChildQueries = requires(T& Value) { Value.GetChildFuncdefCount(); Value.GetChildFuncdef(0); };
	template<class T> constexpr bool HasOldDataTypeQuery = requires(T& Value) { Value.IsFuncdef(); };
	template<class T, class Callable> constexpr bool HasOldFactory = requires(T& Image, asSStableKey Key, asCScriptFunction& Signature, Callable*& Out)
	{ Image.CreateFuncdefType(Key, "Callback", "", Signature, Out); };
	template<class T, class Callable> constexpr bool HasOldChildFactory = requires(T& Image, asCObjectType& Parent, Callable& Child)
	{ Image.AddChildFuncdef(Parent, Child); };

	static_assert(!HasRegisterFuncdef<asIScriptEngine> && !HasRegisterFuncdef<asCScriptEngine>);
	static_assert(!HasFuncdefEnumeration<asIScriptEngine> && !HasFuncdefEnumeration<asCScriptEngine>);
	static_assert(!HasOldSignatureQuery<asITypeInfo> && !HasOldSignatureQuery<asCTypeInfo>);
	static_assert(!HasOldChildQueries<asITypeInfo> && !HasOldChildQueries<asCTypeInfo>);
	static_assert(!HasOldDataTypeQuery<asCDataType>);
	static_assert(!HasOldFactory<asCDefinitions, asCCallableType> && !HasOldChildFactory<asCDefinitions, asCCallableType>);

}

TEST_CASE("AngelscriptCore.Compile.CallableSDK.StringDeclarationRegistrationAndEngineEnumerationAreAbsent", "[Compile][CallableSDK]")
{
	CHECK_FALSE(CallableSDKTests::HasRegisterFuncdef<asIScriptEngine>);
	CHECK_FALSE(CallableSDKTests::HasRegisterFuncdef<asCScriptEngine>);
	CHECK_FALSE(CallableSDKTests::HasFuncdefEnumeration<asIScriptEngine>);
	CHECK_FALSE(CallableSDKTests::HasFuncdefEnumeration<asCScriptEngine>);
}

TEST_CASE("AngelscriptCore.Compile.CallableSDK.OldTypeSignatureAndChildQueriesAreAbsent", "[Compile][CallableSDK]")
{
	CHECK_FALSE(CallableSDKTests::HasOldSignatureQuery<asITypeInfo>);
	CHECK_FALSE(CallableSDKTests::HasOldSignatureQuery<asCTypeInfo>);
	CHECK_FALSE(CallableSDKTests::HasOldChildQueries<asITypeInfo>);
	CHECK_FALSE(CallableSDKTests::HasOldChildQueries<asCTypeInfo>);
	CHECK_FALSE(CallableSDKTests::HasOldDataTypeQuery<asCDataType>);
}

TEST_CASE("AngelscriptCore.Compile.CallableSDK.OldNominalFactoryAndChildFactoryAreAbsent", "[Compile][CallableSDK]")
{
	CHECK_FALSE((CallableSDKTests::HasOldFactory<asCDefinitions, asCCallableType>));
	CHECK_FALSE((CallableSDKTests::HasOldChildFactory<asCDefinitions, asCCallableType>));
}

TEST_CASE("AngelscriptCore.Compile.CallableSDK.NominalDelegateAndEventShareOnlyTheirStructuralSignature", "[Compile][CallableSDK]")
{
	AngelscriptNativeEngineTest::FFrontendSessionRun Run({{TEXT("CallableTypes.as"),
		TEXT("DECLARE_DELEGATE_OneParam(Callback, int); DECLARE_MULTICAST_DELEGATE_OneParam(Changed, int);")}});
	CHECK(Run.ResolveDeclarations());
	CHECK(Run.Session->AnalyzeBodies(1));
	CHECK(Run.Session->VerifyAST());
	const auto Result = asCDefinitionConsumer().Consume(*Run.Session);
	CHECK(Result.Succeeded());
	REQUIRE((Result.Definitions->GetTypes().Num()) == (2));
	auto* Left = static_cast<asCCallableType*>(Result.Definitions->GetTypes()[0]);
	auto* Right = static_cast<asCCallableType*>(Result.Definitions->GetTypes()[1]);
	REQUIRE((Left) != nullptr); REQUIRE((Right) != nullptr);
	CHECK(Left->GetStableKey() != Right->GetStableKey());
	CHECK(Left->GetCallableSignature() == Right->GetCallableSignature());
	auto* Signature = static_cast<asCScriptFunction*>(Left->GetCallableSignature());
	CHECK(Signature->IsMetadataCallableSignature());
	CHECK(Signature->GetStableKey() != Left->GetStableKey());
	CHECK((Result.Definitions->FinalizeLayouts()) == (asEDefinitionResult::Succeeded));
	CHECK((Result.Definitions->Freeze()) == (asEDefinitionResult::Succeeded));
	CHECK(Result.Definitions->ValidateFrozenDefinitions());
}

TEST_CASE("AngelscriptCore.Compile.CallableSDK.NamedScriptAndGenericNativeCallbacksExecuteFortyTwoIndirectly", "[Compile][CallableSDK]")
{
	for (const asEFuncType Kind : {asFUNC_SCRIPT, asFUNC_SYSTEM})
	{
		FDetachedDefinitionFixture Fixture;
		auto* Callback = Fixture.DefineFunction(TEXT("FortyTwo"), TEXT(""), Kind, Fixture.Set->Primitive(ttInt), {});
		auto* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		REQUIRE((Callback) != nullptr); REQUIRE((Run) != nullptr);
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		if (Kind == asFUNC_SYSTEM)
			CHECK((Engine.Ptr->BindNativeFunction(Callback->GetStableKey(), asFUNCTION(CallableSDKTests::GenericFortyTwo), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK(CallableSDKTests::BuildIndirect(*Callback, *Run, Image));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		ON_SCOPE_EXIT { Snapshot->Release(); };
		auto* Context = Engine.Ptr->CreateContext();
		ON_SCOPE_EXIT { Context->Release(); };
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((Context->GetReturnDWord()) == (42u));
	}
}

TEST_CASE("AngelscriptCore.Compile.CallableSDK.ReturnTypeMismatchCannotReplaceTheInstalledCallable", "[Compile][CallableSDK]")
{
	FDetachedDefinitionFixture Fixture;
	auto* Callback = Fixture.DefineFunction(TEXT("FortyTwo"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
	auto* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
	CHECK(Fixture.FinalizeAndFreeze());
	FNativeEngineOwner Engine;
	CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
	TUniquePtr<asCByteCodeImage> Image;
	CHECK(CallableSDKTests::BuildIndirect(*Callback, *Run, Image));
	asCExecutableSnapshot* Installed = nullptr;
	CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Installed)) == (asEByteCodeLinkStatus::Succeeded));
	ON_SCOPE_EXIT { Installed->Release(); };
	asSStableKey WrongReturn;
	CHECK((Fixture.Context->InternPrimitiveTypeUse(asEPrimitiveType::Float64, WrongReturn)) == (asETypeIdentityStatus::Succeeded));
	bool Changed = false;
	for (auto& Requirement : Image->Requirements)
		if (Requirement.Key == Callback->GetStableKey())
		{
			Requirement.ReturnTypeUse = WrongReturn;
			asEncodeByteCodeRequirementContract(Requirement, Requirement.ContractWitness);
			Changed = true;
		}
	CHECK(Changed);
	asCExecutableSnapshot* Rejected = nullptr;
	CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Rejected)) == (asEByteCodeLinkStatus::SchemaMismatch));
	CHECK((Rejected) == nullptr);
	auto* Context = Engine.Ptr->CreateContext();
	ON_SCOPE_EXIT { Context->Release(); };
	CHECK((Context->Prepare(Run)) == (0));
	CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
	CHECK((Context->GetReturnDWord()) == (42u));
}

TEST_CASE("AngelscriptCore.Compile.CallableSDK.CallableSignatureLeaseSurvivesProducerRelease", "[Compile][CallableSDK]")
{
	TUniquePtr<asCDefinitions> Kept;
	asCCallableType* Retained = nullptr;
	asSStableKey TypeKey, SignatureKey;
	{
		AngelscriptNativeEngineTest::FFrontendSessionRun Run({{TEXT("Retained.as"), TEXT("DECLARE_DELEGATE_RetVal_OneParam(int, Callback, int);")}});
		CHECK(Run.ResolveDeclarations());
		CHECK(Run.Session->AnalyzeBodies(1));
		CHECK(Run.Session->VerifyAST());
		auto Result = asCDefinitionConsumer().Consume(*Run.Session);
		CHECK(Result.Succeeded());
		CHECK((Result.Definitions->FinalizeLayouts()) == (asEDefinitionResult::Succeeded));
		CHECK((Result.Definitions->Freeze()) == (asEDefinitionResult::Succeeded));
		Retained = static_cast<asCCallableType*>(Result.Definitions->GetTypes()[0]);
		REQUIRE((Retained) != nullptr);
		TypeKey = Retained->GetStableKey();
		SignatureKey = static_cast<asCScriptFunction*>(Retained->GetCallableSignature())->GetStableKey();
		Kept = MoveTemp(Result.Definitions);
	}
	REQUIRE((Kept.Get()) != nullptr);
	CHECK(Retained->GetStableKey() == TypeKey);
	CHECK(static_cast<asCScriptFunction*>(Retained->GetCallableSignature())->GetStableKey() == SignatureKey);
	CHECK((Retained->GetCallableSignature()->GetParamCount()) == (1u));
	CHECK(Kept->ValidateFrozenDefinitions());
}

TEST_CASE("AngelscriptCore.Compile.CallableSDK.BoundNamedCallbackReleasesItsReceiverExactlyOnce", "[Compile][CallableSDK]")
{
	CallableSDKTests::ReceiverDestructions = 0;
	FDetachedDefinitionFixture Fixture;
	asCObjectType* Type = Fixture.DefineType(TEXT("Target"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
	asCScriptFunction* Dtor = Fixture.DefineFunction(
		TEXT("Destruct"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {}, Type);
	CHECK((Fixture.Set->AddBehaviour(*Type, asBEHAVE_DESTRUCT, *Dtor)) == (asEDefinitionResult::Succeeded));
	asCScriptFunction* Value = Fixture.DefineFunction(TEXT("Value"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {}, Type);
	auto Reference = asCDataType::CreateType(Type, false); Reference.MakeReference(true);
	asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Reference, {});
	asSDefinitionParameter Fn;
	Fn.Name = "fn";
	Fn.Type = Fixture.Set->Primitive(ttInt64);
	asCScriptFunction* Invoke = Fixture.DefineFunction(
		TEXT("Invoke"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), MakeArrayView(&Fn, 1));
	asCScriptFunction* Shape = Fixture.DefineFunction(TEXT("DelegateShape"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
	CHECK(Fixture.FinalizeAndFreeze());
	FNativeEngineOwner Engine;
	CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
	CHECK((Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(CallableSDKTests::DestructReceiver), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
	asCByteCodeImageBuilder Builder;
	asUINT TypeSlot = 0;
	asUINT RunSlot = 0;
	asUINT InvokeSlot = 0;
	asUINT ShapeSlot = 0;
	CHECK((Builder.AddFunctionRequirement(*Shape, ShapeSlot)) == (asEByteCodeImageStatus::Succeeded));
	CHECK(CallableSDKTests::EmitReturn(Builder, *Value, 42));
	CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
	CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
	CHECK((Builder.AddFunctionRequirement(*Invoke, InvokeSlot)) == (asEByteCodeImageStatus::Succeeded));
	CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, 0)) == (asEByteCodeImageStatus::Succeeded));
	asSByteCodeOperand Obj = ByteLocal(2);
	CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
	asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
	CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
	CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
	CHECK((Builder.Emit(asBC_PopRPtr, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
	asSByteCodeOperand Ret = ByteImm16(0);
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
	CHECK((Context->Prepare(Invoke)) == (0));
	CHECK((Context->SetArgAddress(0, FirstDelegate)) == (0));
	CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
	CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
	CHECK((CallableSDKTests::ReceiverDestructions) == (0));
	Engine.Ptr->ReleaseScriptObject(First, Type);
	CHECK((CallableSDKTests::ReceiverDestructions) == (0));
	FirstDelegate->Release();
	Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE);
	CHECK((CallableSDKTests::ReceiverDestructions) == (1));
	Context->Release();
	Snapshot->Release();
}
