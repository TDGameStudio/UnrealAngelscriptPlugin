#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "UObject/Package.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/GarbageCollection.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectGlobals.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptengine.h"
#include "as_property.h"
#include "EndAngelscriptHeaders.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
	struct FRuntimeObjectFixture
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/runtime-objects") / Id);
		bool Write(const FString& Code) const
		{
			return IFileManager::Get().MakeDirectory(*Root, true)
				&& FFileHelper::SaveStringToFile(Code, *(Root / TEXT("Objects.as")));
		}
		FAngelscriptRuntimeStartupRequest Request() const
		{
			FAngelscriptRuntimeStartupRequest Result{true, true};
			Result.SourceRoots.Add(Root);
			Result.ScriptPackageName = TEXT("/Script/AngelscriptObjectTest_") + Id;
			return Result;
		}
	};
}

TEST_CLASS_WITH_FLAGS(ObjectSemantics, "Angelscript.UnitTest.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(DefaultsConstructorAndReflectedWritesShareInstanceStorage)
	{
		FRuntimeObjectFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimePropertyObject\n"
			"{\n"
			" UPROPERTY()\n"
			" int Value = 17;\n"
			" URuntimePropertyObject() { Value += 5; }\n"
			" UFUNCTION()\n"
			" int Add(int Delta) { Value += Delta; return Value; }\n"
			"}\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* Class = Runtime.FindScriptClass(TEXT("URuntimePropertyObject"));
		ASSERT_THAT(IsNotNull(Class));
		FIntProperty* Value = FindFProperty<FIntProperty>(Class, TEXT("Value"));
		ASSERT_THAT(IsNotNull(Value));
		const int32 DefaultValue = Value->GetPropertyValue_InContainer(Class->GetDefaultObject());
		ASSERT_THAT(AreEqual(22, DefaultValue, *FString::Printf(TEXT("CDO Value=%d; expected member initialization 17 then constructor +5"), DefaultValue)));
		TStrongObjectPtr<UObject> First(NewObject<UObject>(GetTransientPackage(), Class));
		TStrongObjectPtr<UObject> Second(NewObject<UObject>(GetTransientPackage(), Class));
		ASSERT_THAT(IsNotNull(First.Get()));
		ASSERT_THAT(IsNotNull(Second.Get()));
		ASSERT_THAT(AreEqual(22, Value->GetPropertyValue_InContainer(First.Get()), TEXT("Instance construction runs once")));
		UFunction* Add = Class->FindFunctionByName(TEXT("Add"));
		ASSERT_THAT(IsNotNull(Add));
		struct FParameters { int32 Delta; int32 ReturnValue; } Parameters{8, MIN_int32};
		First->ProcessEvent(Add, &Parameters);
		ASSERT_THAT(AreEqual(30, Parameters.ReturnValue));
		ASSERT_THAT(AreEqual(30, Value->GetPropertyValue_InContainer(First.Get())));
		Value->SetPropertyValue_InContainer(First.Get(), 50);
		Parameters = {-7, MIN_int32};
		First->ProcessEvent(Add, &Parameters);
		ASSERT_THAT(AreEqual(43, Parameters.ReturnValue, TEXT("Script observes a native reflected write")));
		ASSERT_THAT(AreEqual(43, Value->GetPropertyValue_InContainer(First.Get())));
		ASSERT_THAT(AreEqual(22, Value->GetPropertyValue_InContainer(Second.Get()), TEXT("Instances do not share property storage")));
		ASSERT_THAT(AreEqual(22, Value->GetPropertyValue_InContainer(Class->GetDefaultObject()), TEXT("Instance writes do not mutate the CDO")));

		UPackage* BlueprintPackage = CreatePackage(*(TEXT("/Temp/RuntimePropertyBlueprint_") + Fixture.Id));
		BlueprintPackage->SetFlags(RF_Transient);
		TStrongObjectPtr<UBlueprint> Blueprint(FKismetEditorUtilities::CreateBlueprint(Class, BlueprintPackage,
			FName(*(TEXT("BP_RuntimeProperty_") + Fixture.Id)), BPTYPE_Normal,
			UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass(), TEXT("RuntimeObjectSemantics")));
		ASSERT_THAT(IsNotNull(Blueprint.Get()));
		FKismetEditorUtilities::CompileBlueprint(Blueprint.Get());
		ASSERT_THAT(IsNotNull(Blueprint->GeneratedClass));
		ASSERT_THAT(IsTrue(Blueprint->Status != BS_Error));
		Value->SetPropertyValue_InContainer(Blueprint->GeneratedClass->GetDefaultObject(), 99);
		TStrongObjectPtr<UObject> BlueprintInstance(NewObject<UObject>(GetTransientPackage(), Blueprint->GeneratedClass));
		ASSERT_THAT(AreEqual(99, Value->GetPropertyValue_InContainer(BlueprintInstance.Get()), TEXT("Blueprint defaults survive native instance construction")));
		Parameters = {1, MIN_int32};
		BlueprintInstance->ProcessEvent(Add, &Parameters);
		ASSERT_THAT(AreEqual(100, Parameters.ReturnValue));
		ASSERT_THAT(AreEqual(99, Value->GetPropertyValue_InContainer(Blueprint->GeneratedClass->GetDefaultObject())));

		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	TEST_METHOD(ReflectedReferenceKeepsTargetAliveUntilCleared)
	{
		FRuntimeObjectFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"class URuntimeGcLeaf\n"
			"{\n"
			" UPROPERTY()\n"
			" int Value;\n"
			"}\n"
			"class URuntimeGcOwner\n"
			"{\n"
			" UPROPERTY()\n"
			" URuntimeGcLeaf@ Target;\n"
			" UFUNCTION()\n"
			" int ReadTarget() { return Target.Value; }\n"
			"}\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* LeafClass = Runtime.FindScriptClass(TEXT("URuntimeGcLeaf"));
		UClass* OwnerClass = Runtime.FindScriptClass(TEXT("URuntimeGcOwner"));
		ASSERT_THAT(IsNotNull(LeafClass));
		ASSERT_THAT(IsNotNull(OwnerClass));
		FObjectProperty* Target = FindFProperty<FObjectProperty>(OwnerClass, TEXT("Target"));
		FIntProperty* Value = FindFProperty<FIntProperty>(LeafClass, TEXT("Value"));
		ASSERT_THAT(IsNotNull(Target));
		ASSERT_THAT(IsNotNull(Value));
		ASSERT_THAT(IsTrue(Target->PropertyClass == LeafClass, TEXT("The reflected reference retains its declared script class")));
		TStrongObjectPtr<UObject> Owner(NewObject<UObject>(GetTransientPackage(), OwnerClass));
		UObject* Leaf = NewObject<UObject>(GetTransientPackage(), LeafClass);
		ASSERT_THAT(IsNotNull(Owner.Get()));
		ASSERT_THAT(IsNotNull(Leaf));
		Value->SetPropertyValue_InContainer(Leaf, 53);
		Target->SetObjectPropertyValue_InContainer(Owner.Get(), Leaf);
		TWeakObjectPtr<UObject> WeakLeaf(Leaf);
		Leaf = nullptr;
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsTrue(WeakLeaf.IsValid(), TEXT("Only the rooted owner's UPROPERTY retains the target")));
		ASSERT_THAT(IsTrue(Target->GetObjectPropertyValue_InContainer(Owner.Get()) == WeakLeaf.Get()));
		UFunction* Read = OwnerClass->FindFunctionByName(TEXT("ReadTarget"));
		ASSERT_THAT(IsNotNull(Read));
		struct FResult { int32 ReturnValue; } Result{MIN_int32};
		Owner->ProcessEvent(Read, &Result);
		ASSERT_THAT(AreEqual(53, Result.ReturnValue, TEXT("The script can read the retained target after GC")));
		Target->SetObjectPropertyValue_InContainer(Owner.Get(), nullptr);
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsFalse(WeakLeaf.IsValid(), TEXT("Clearing the last reflected reference permits collection")));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}
	TEST_METHOD(UnreachableInstancesRunScriptDestructorsOnce)
	{
		FRuntimeObjectFixture Fixture;
		ASSERT_THAT(IsTrue(Fixture.Write(TEXT(
			"int RuntimeDestructionCount;\n"
			"class URuntimeDestructionTarget\n"
			"{\n"
			" ~URuntimeDestructionTarget() { RuntimeDestructionCount = RuntimeDestructionCount + 1; }\n"
			"}\n"
			"class URuntimeDestructionReader\n"
			"{\n"
			" UFUNCTION()\n"
			" int ReadCount() { return RuntimeDestructionCount; }\n"
			"}\n"))));
		FAngelscriptRuntime Runtime;
		Runtime.Start(Fixture.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		UClass* TargetClass = Runtime.FindScriptClass(TEXT("URuntimeDestructionTarget"));
		UClass* ReaderClass = Runtime.FindScriptClass(TEXT("URuntimeDestructionReader"));
		ASSERT_THAT(IsNotNull(TargetClass));
		ASSERT_THAT(IsNotNull(ReaderClass));
		TStrongObjectPtr<UObject> Reader(NewObject<UObject>(GetTransientPackage(), ReaderClass));
		TStrongObjectPtr<UObject> Retained(NewObject<UObject>(GetTransientPackage(), TargetClass));
		TWeakObjectPtr<UObject> Unretained(NewObject<UObject>(GetTransientPackage(), TargetClass));
		UFunction* Read = ReaderClass->FindFunctionByName(TEXT("ReadCount"));
		ASSERT_THAT(IsNotNull(Read));
		const auto ReadCount = [&]()
		{
			struct FResult { int32 ReturnValue; } Result{MIN_int32};
			Reader->ProcessEvent(Read, &Result);
			return Result.ReturnValue;
		};
		ASSERT_THAT(AreEqual(0, ReadCount()));
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsFalse(Unretained.IsValid()));
		ASSERT_THAT(AreEqual(1, ReadCount(), TEXT("Only the unreachable instance executes its script destructor")));
		Retained.Reset();
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(AreEqual(2, ReadCount()));
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(AreEqual(2, ReadCount(), TEXT("Repeated collection does not execute destructors twice")));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

	TEST_METHOD(StoppingOneRuntimeDetachesItsGcCallbackAndPreservesTheOther)
	{
		FRuntimeObjectFixture FixtureA, FixtureB;
		const FString Code = TEXT("int RuntimeDestructionCount; class URuntimeOwnedTarget { ~URuntimeOwnedTarget() { RuntimeDestructionCount += 1; } }");
		ASSERT_THAT(IsTrue(FixtureA.Write(Code)));
		ASSERT_THAT(IsTrue(FixtureB.Write(Code)));
		FAngelscriptRuntime A, B;
		A.Start(FixtureA.Request());
		B.Start(FixtureB.Request());
		ASSERT_THAT(IsTrue(A.IsReady(), *A.GetDiagnostic()));
		ASSERT_THAT(IsTrue(B.IsReady(), *B.GetDiagnostic()));
		TStrongObjectPtr<UObject> TargetA(NewObject<UObject>(GetTransientPackage(), A.FindScriptClass(TEXT("URuntimeOwnedTarget"))));
		TStrongObjectPtr<UObject> TargetB(NewObject<UObject>(GetTransientPackage(), B.FindScriptClass(TEXT("URuntimeOwnedTarget"))));
		auto* EngineA = static_cast<asCScriptEngine*>(A.GetScriptEngine());
		auto* EngineB = static_cast<asCScriptEngine*>(B.GetScriptEngine());
		auto* GlobalA = EngineA->FindGlobalProperty("", "RuntimeDestructionCount");
		auto* GlobalB = EngineB->FindGlobalProperty("", "RuntimeDestructionCount");
		ASSERT_THAT(IsNotNull(GlobalA));
		ASSERT_THAT(IsNotNull(GlobalB));
		void* CellA = nullptr;
		void* CellB = nullptr;
		const auto LeaseA = EngineA->AcquireBoundGlobalStorage(GlobalA->GetStableKey(), CellA);
		const auto LeaseB = EngineB->AcquireBoundGlobalStorage(GlobalB->GetStableKey(), CellB);
		ASSERT_THAT(IsTrue(bool(LeaseA) && bool(LeaseB)));
		ASSERT_THAT(IsTrue(CellA != CellB));
		ASSERT_THAT(AreEqual(0, *static_cast<int32*>(CellA)));
		ASSERT_THAT(AreEqual(0, *static_cast<int32*>(CellB)));
		A.Stop();
		const int32 StoppedCount = *static_cast<int32*>(CellA);
		TWeakObjectPtr<UObject> WeakA(TargetA.Get()), WeakB(TargetB.Get());
		TargetA.Reset();
		TargetB.Reset();
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsFalse(WeakA.IsValid()));
		ASSERT_THAT(IsFalse(WeakB.IsValid()));
		ASSERT_THAT(AreEqual(StoppedCount, *static_cast<int32*>(CellA), TEXT("A stopped Runtime no longer participates in later GC")));
		ASSERT_THAT(AreEqual(1, *static_cast<int32*>(CellB), TEXT("The remaining Runtime dispatches its own destructor once")));
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(AreEqual(1, *static_cast<int32*>(CellB)));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
	}

};
#endif
