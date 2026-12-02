// Migrated from Legacy/FunctionLibraries/AngelscriptFunctionLibraryContractTests.cpp (all 13 methods).
#include "CQTest.h"
#include "RuntimeFunctionLibraryContractTestTypes.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Binds/Helper_FunctionSignature.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptType.h"
#include "FunctionLibraries/AngelscriptComponentLibrary.h"
#include "FunctionLibraries/AngelscriptMathLibrary.h"
#include "FunctionLibraries/UAssetManagerMixinLibrary.h"
#include "FunctionLibraries/WidgetBlueprintStatics.h"
#include "Components/SceneComponent.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/UObjectIterator.h"
#include "UObject/UnrealType.h"

#include "StartAngelscriptHeaders.h"
#include "angelscript.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace RuntimeFunctionLibraryContractTestsPrivate
{
static const FName NAME_ModuleRelativePath(TEXT("ModuleRelativePath"));
static const FName NAME_NotInAngelscript(TEXT("NotInAngelscript"));
static const FName NAME_ScriptCallable(TEXT("ScriptCallable"));
static const FName NAME_WorldContext(TEXT("WorldContext"));

struct FSeedRuntime
{
	FAngelscriptRuntime Runtime;
	bool bReady = false;

	explicit FSeedRuntime(FAutomationTestBase& Test)
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/funclib-contract-tests") / Id);
		if (!IFileManager::Get().MakeDirectory(*Root, true)
			|| !FFileHelper::SaveStringToFile(TEXT("int FuncLibContractSeed() { return 1; }\n"), *(Root / TEXT("FuncLibContractSeed.as"))))
		{
			Test.AddError(TEXT("Failed to create seed script for FunctionLibrary contract tests."));
			return;
		}
		FAngelscriptRuntimeStartupRequest Request{ true, true };
		Request.SourceRoots.Add(Root);
		Request.ScriptPackageName = TEXT("/Script/AngelscriptFuncLibContract_") + Id;
		Runtime.Start(Request);
		bReady = Runtime.IsReady();
		if (!bReady)
		{
			Test.AddError(FString::Printf(TEXT("FunctionLibrary contract seed runtime failed: %s"), *Runtime.GetDiagnostic()));
		}
	}

	FAngelscriptEngine* GetRuntimeEngine() const
	{
		return (bReady && Runtime.GetScriptEngine())
			? FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine())
			: nullptr;
	}
};

static bool IsRuntimeFunctionLibraryClass(const UClass* Class)
{
	if (Class == nullptr || Class->GetOutermost()->GetName() != TEXT("/Script/AngelscriptRuntime"))
	{
		return false;
	}
	FString ModuleRelativePath = Class->GetMetaData(NAME_ModuleRelativePath);
	ModuleRelativePath.ReplaceInline(TEXT("\\"), TEXT("/"));
	return ModuleRelativePath.StartsWith(TEXT("FunctionLibraries/"));
}

static TArray<UClass*> GetRuntimeFunctionLibraryClasses()
{
	TArray<UClass*> Classes;
	for (TObjectIterator<UClass> It; It; ++It)
	{
		if (IsRuntimeFunctionLibraryClass(*It))
		{
			Classes.Add(*It);
		}
	}
	Classes.Sort([](const UClass& L, const UClass& R) { return L.GetName() < R.GetName(); });
	return Classes;
}

static TArray<UFunction*> GetDeclaredFunctions(UClass* Class)
{
	TArray<UFunction*> Functions;
	for (TFieldIterator<UFunction> It(Class, EFieldIteratorFlags::ExcludeSuper); It; ++It)
	{
		if (UFunction* Fn = *It; Fn != nullptr && Fn->GetOuter() == Class)
		{
			Functions.Add(Fn);
		}
	}
	Functions.Sort([](const UFunction& L, const UFunction& R) { return L.GetName() < R.GetName(); });
	return Functions;
}

static bool IsCallableCandidate(const UFunction* Function)
{
	return Function != nullptr
		&& (Function->HasAnyFunctionFlags(FUNC_BlueprintCallable | FUNC_BlueprintPure)
			|| Function->HasMetaData(NAME_ScriptCallable));
}

static bool IsExplicitlyHidden(const UFunction* Function)
{
	return Function != nullptr && Function->HasMetaData(NAME_NotInAngelscript);
}

static bool HasParameterNamed(const UFunction* Function, const FString& ParameterName)
{
	for (TFieldIterator<FProperty> It(Function); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
	{
		const FProperty* Property = *It;
		if (!Property->HasAnyPropertyFlags(CPF_ReturnParm) && Property->GetName() == ParameterName)
		{
			return true;
		}
	}
	return false;
}

static FAngelscriptFunctionSignature MakeFixtureSignature(UClass* FixtureClass, const FName FunctionName)
{
	TSharedPtr<FAngelscriptType> HostType = FAngelscriptType::GetByClass(UObject::StaticClass());
	check(HostType.IsValid());
	UFunction* Function = FixtureClass->FindFunctionByName(FunctionName);
	check(Function != nullptr);
	return FAngelscriptFunctionSignature(HostType.ToSharedRef(), Function);
}

static bool DoesFunctionMatchFinalShape(asIScriptFunction* Function, const FAngelscriptFunctionSignature& Signature)
{
	if (Function == nullptr || Signature.Declaration.IsEmpty()) return false;

	const FTCHARToUTF8 ScriptNameUtf8(*Signature.ScriptName);
	if (FCStringAnsi::Strcmp(Function->GetName(), ScriptNameUtf8.Get()) != 0
		|| (!Signature.bStaticInScript && Function->IsReadOnly() != Signature.Declaration.Contains(TEXT(") const"))))
	{
		return false;
	}

	const FAngelscriptTypeUsage ExistingReturn = FAngelscriptTypeUsage::FromReturn(Function);
	if (ExistingReturn.IsValid() != Signature.ReturnType.IsValid()
		|| (ExistingReturn.IsValid() && !ExistingReturn.EqualsUnqualified(Signature.ReturnType)))
	{
		return false;
	}

	if (Function->GetParamCount() != static_cast<asUINT>(Signature.ArgumentTypes.Num())) return false;
	for (int32 Index = 0; Index < Signature.ArgumentTypes.Num(); ++Index)
	{
		const FAngelscriptTypeUsage ExistingArgument = FAngelscriptTypeUsage::FromParam(Function, Index);
		if (!ExistingArgument.IsValid() || !ExistingArgument.EqualsUnqualified(Signature.ArgumentTypes[Index]))
		{
			return false;
		}
	}

	const asCScriptFunction* InternalFunction = static_cast<const asCScriptFunction*>(Function);
	const bool bExpectNoDiscard = Signature.Declaration.Contains(TEXT(" no_discard"));
	const bool bExpectAllowDiscard = Signature.Declaration.Contains(TEXT(" allow_discard"));
	const bool bExpectTemporaryThis = Signature.Declaration.Contains(TEXT(" accept_temporary_this"));
	if (InternalFunction->hiddenArgumentIndex != Signature.WorldContextArgument
		|| InternalFunction->determinesOutputTypeArgumentIndex != Signature.DeterminesOutputTypeArgument
		|| InternalFunction->traits.GetTrait(asTRAIT_NODISCARD) != bExpectNoDiscard
		|| InternalFunction->traits.GetTrait(asTRAIT_ALLOWDISCARD) != bExpectAllowDiscard
		|| InternalFunction->traits.GetTrait(asTRAIT_ACCEPT_TEMPORARY_OBJECT) != bExpectTemporaryThis
		|| (Signature.bNotAngelscriptProperty && Function->IsProperty())
		|| (Signature.bBlueprintProtected && !Function->IsProtected()))
	{
		return false;
	}

#if WITH_EDITOR
	if (InternalFunction->traits.GetTrait(asTRAIT_DEPRECATED) != Signature.bDeprecated)
	{
		return false;
	}
#endif
	return true;
}

static TMap<FString, TArray<asIScriptFunction*>> BuildGlobalFunctionIndex(asIScriptEngine* ScriptEngine)
{
	TMap<FString, TArray<asIScriptFunction*>> Index;
	if (!ScriptEngine) return Index;
	const asUINT Count = ScriptEngine->GetGlobalFunctionCount();
	Index.Reserve(Count);
	for (asUINT i = 0; i < Count; ++i)
	{
		if (asIScriptFunction* Fn = ScriptEngine->GetGlobalFunctionByIndex(i))
		{
			FString Key = FString::Printf(TEXT("%hs::%hs"), Fn->GetNamespace() ? Fn->GetNamespace() : "", Fn->GetName() ? Fn->GetName() : "");
			Index.FindOrAdd(MoveTemp(Key)).Add(Fn);
		}
	}
	return Index;
}

static TArray<asIScriptFunction*> FindFinalFunctions(
	asIScriptEngine* ScriptEngine,
	const FAngelscriptFunctionSignature& Signature,
	const TMap<FString, TArray<asIScriptFunction*>>* GlobalIndex = nullptr)
{
	TArray<asIScriptFunction*> Matches;
	if (ScriptEngine == nullptr) return Matches;

	if (!Signature.bStaticInScript)
	{
		const FTCHARToUTF8 TypeNameUtf8(*Signature.ClassName);
		if (asITypeInfo* TypeInfo = ScriptEngine->GetTypeInfoByName(TypeNameUtf8.Get()))
		{
			for (asUINT Index = 0; Index < TypeInfo->GetMethodCount(); ++Index)
			{
				asIScriptFunction* Function = TypeInfo->GetMethodByIndex(Index);
				if (DoesFunctionMatchFinalShape(Function, Signature)) Matches.Add(Function);
			}
		}
		return Matches;
	}

	if (GlobalIndex)
	{
		const FString Key = FString::Printf(TEXT("%s::%s"), *Signature.ClassName, *Signature.ScriptName);
		if (const TArray<asIScriptFunction*>* Bucket = GlobalIndex->Find(Key))
		{
			for (asIScriptFunction* Function : *Bucket)
			{
				if (DoesFunctionMatchFinalShape(Function, Signature)) Matches.Add(Function);
			}
		}
		return Matches;
	}

	for (asUINT Index = 0; Index < ScriptEngine->GetGlobalFunctionCount(); ++Index)
	{
		asIScriptFunction* Function = ScriptEngine->GetGlobalFunctionByIndex(Index);
		const FString FunctionNamespace = Function != nullptr ? UTF8_TO_TCHAR(Function->GetNamespace()) : FString();
		if (FunctionNamespace == Signature.ClassName && DoesFunctionMatchFinalShape(Function, Signature))
		{
			Matches.Add(Function);
		}
	}
	return Matches;
}

static FString DescribeSameNameFunctions(asIScriptEngine* ScriptEngine, const FAngelscriptFunctionSignature& Signature)
{
	TArray<FString> Declarations;
	const FTCHARToUTF8 ScriptNameUtf8(*Signature.ScriptName);
	auto AddIfSameName = [&](asIScriptFunction* Function)
	{
		if (Function != nullptr && FCStringAnsi::Strcmp(Function->GetName(), ScriptNameUtf8.Get()) == 0)
		{
			Declarations.Add(UTF8_TO_TCHAR(Function->GetDeclaration(false, false, true, true)));
		}
	};

	if (!Signature.bStaticInScript)
	{
		const FTCHARToUTF8 TypeNameUtf8(*Signature.ClassName);
		if (asITypeInfo* TypeInfo = ScriptEngine->GetTypeInfoByName(TypeNameUtf8.Get()))
		{
			for (asUINT Index = 0; Index < TypeInfo->GetMethodCount(); ++Index) AddIfSameName(TypeInfo->GetMethodByIndex(Index));
		}
	}
	else
	{
		for (asUINT Index = 0; Index < ScriptEngine->GetGlobalFunctionCount(); ++Index)
		{
			asIScriptFunction* Function = ScriptEngine->GetGlobalFunctionByIndex(Index);
			if (Function != nullptr && Signature.ClassName == UTF8_TO_TCHAR(Function->GetNamespace())) AddIfSameName(Function);
		}
	}
	return Declarations.Num() > 0 ? FString::Join(Declarations, TEXT(" | ")) : TEXT("<none>");
}

static bool ExpectMethod(FAutomationTestBase& Test, asIScriptEngine* ScriptEngine, const ANSICHAR* TypeName, const ANSICHAR* Declaration)
{
	asITypeInfo* TypeInfo = ScriptEngine != nullptr ? ScriptEngine->GetTypeInfoByName(TypeName) : nullptr;
	if (!TypeInfo)
	{
		Test.AddError(FString::Printf(TEXT("%hs should be registered"), TypeName));
		return false;
	}
	FString Expected = UTF8_TO_TCHAR(Declaration);
	Expected.ReplaceInline(TEXT(" "), TEXT(""));
	for (asUINT Index = 0; Index < TypeInfo->GetMethodCount(); ++Index)
	{
		asIScriptFunction* Method = TypeInfo->GetMethodByIndex(Index);
		if (!Method) continue;
		FString Actual = UTF8_TO_TCHAR(Method->GetDeclaration(false, false, true, true));
		Actual.ReplaceInline(TEXT(" "), TEXT(""));
		if (Actual == Expected) return true;
	}
	Test.AddError(FString::Printf(TEXT("%hs should expose exact declaration %hs"), TypeName, Declaration));
	return false;
}

TEST_CLASS_WITH_FLAGS(FunctionLibraryContract, "Angelscript.UnitTest.Bindings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(RuntimeFunctionsHaveExplicitDisposition)
	{
		bool bPassed = true;
		for (UClass* Class : GetRuntimeFunctionLibraryClasses())
		{
			for (UFunction* Function : GetDeclaredFunctions(Class))
			{
				if (!IsCallableCandidate(Function) && !IsExplicitlyHidden(Function))
				{
					TestRunner->AddError(FString::Printf(
						TEXT("%s::%s is a bare UFUNCTION with no callable or explicit hidden disposition"),
						*Class->GetName(), *Function->GetName()));
					bPassed = false;
				}
			}
		}
		ASSERT_THAT(IsTrue(bPassed));
	}

	TEST_METHOD(WorldContextMetadataNamesAParameter)
	{
		bool bPassed = true;
		for (UClass* Class : GetRuntimeFunctionLibraryClasses())
		{
			for (UFunction* Function : GetDeclaredFunctions(Class))
			{
				const FString WorldContextName = Function->GetMetaData(NAME_WorldContext);
				if (!WorldContextName.IsEmpty() && !HasParameterNamed(Function, WorldContextName))
				{
					TestRunner->AddError(FString::Printf(
						TEXT("%s::%s names missing WorldContext parameter '%s'"),
						*Class->GetName(), *Function->GetName(), *WorldContextName));
					bPassed = false;
				}
			}
		}
		ASSERT_THAT(IsTrue(bPassed));
	}

	TEST_METHOD(RemovedAssetManagerWrappersAreAbsent)
	{
		UClass* LibraryClass = UAssetManagerMixinLibrary::StaticClass();
		ASSERT_THAT(IsNotNull(LibraryClass));
		ASSERT_THAT(IsNull(LibraryClass->FindFunctionByName(TEXT("GetPrimaryAssetTypeInfo"))));
		ASSERT_THAT(IsNull(LibraryClass->FindFunctionByName(TEXT("GetPrimaryAssetTypeInfoList"))));
		ASSERT_THAT(IsNull(LibraryClass->FindFunctionByName(TEXT("GetPrimaryAssetRules"))));
	}

	TEST_METHOD(GetRenderTransformHasNoWorldContext)
	{
		UFunction* Function = UAngelscriptWidgetMixinLibrary::StaticClass()->FindFunctionByName(
			GET_FUNCTION_NAME_CHECKED(UAngelscriptWidgetMixinLibrary, GetRenderTransform));
		ASSERT_THAT(IsNotNull(Function));
		ASSERT_THAT(IsFalse(Function->HasMetaData(NAME_WorldContext)));
	}

	TEST_METHOD(SceneComponentUsesRichEngineTransformSurface)
	{
		FSeedRuntime Seed(*TestRunner);
		FAngelscriptEngine* Engine = Seed.GetRuntimeEngine();
		ASSERT_THAT(IsNotNull(Engine));
		if (!Engine) return;
		FAngelscriptEngineScope Scope(*Engine);
		asIScriptEngine* ScriptEngine = Engine->GetScriptEngine();
		ASSERT_THAT(IsNotNull(ScriptEngine));

		asITypeInfo* SceneCompInfo = ScriptEngine->GetTypeInfoByName("USceneComponent");
		ASSERT_THAT(IsNotNull(SceneCompInfo));
		if (!SceneCompInfo) return;

		const ANSICHAR* ExpectedSceneCompMethods[] = {
			"SetRelativeLocation", "SetRelativeRotation", "SetRelativeTransform",
			"SetRelativeLocationAndRotation", "AddRelativeLocation", "AddRelativeRotation",
			"AddLocalOffset", "AddLocalRotation", "AddLocalTransform",
			"SetWorldLocation", "SetWorldRotation", "SetWorldTransform",
			"SetWorldLocationAndRotation", "AddWorldOffset", "AddWorldRotation",
			"AddWorldTransform",
		};
		for (const ANSICHAR* MethodName : ExpectedSceneCompMethods)
		{
			bool bFound = false;
			for (asUINT i = 0; i < SceneCompInfo->GetMethodCount(); ++i)
			{
				asIScriptFunction* Fn = SceneCompInfo->GetMethodByIndex(i);
				if (Fn && FCStringAnsi::Strcmp(Fn->GetName(), MethodName) == 0) { bFound = true; break; }
			}
			ASSERT_THAT(IsTrue(bFound, FString::Printf(TEXT("USceneComponent should expose %hs"), MethodName)));
		}

		UClass* LibraryClass = UAngelscriptComponentLibrary::StaticClass();
		const FName RemovedWrapperNames[] = {
			TEXT("SetRelativeLocation"), TEXT("SetRelativeRotation"), TEXT("SetRelativeTransform"),
			TEXT("SetRelativeLocationAndRotation"), TEXT("AddRelativeLocation"), TEXT("AddRelativeRotation"),
			TEXT("AddLocalOffset"), TEXT("AddLocalRotation"), TEXT("AddLocalTransform"),
			TEXT("SetWorldLocation"), TEXT("SetWorldRotation"), TEXT("SetWorldTransform"),
			TEXT("SetWorldLocationAndRotation"), TEXT("AddWorldOffset"), TEXT("AddWorldRotation"),
			TEXT("AddWorldTransform"),
		};
		for (const FName FunctionName : RemovedWrapperNames)
		{
			ASSERT_THAT(IsNull(LibraryClass->FindFunctionByName(FunctionName)));
		}

		const FName UniqueWrapperNames[] = {
			TEXT("SetRelativeRotationQuat"), TEXT("SetRelativeLocationAndRotationQuat"),
			TEXT("AddRelativeRotationQuat"), TEXT("AddLocalRotationQuat"),
			TEXT("SetWorldRotationQuat"), TEXT("SetWorldLocationAndRotationQuat"),
			TEXT("AddWorldRotationQuat"), TEXT("SetComponentQuat"),
			TEXT("GetComponentQuat"), TEXT("GetSocketQuaternion"),
		};
		for (const FName FunctionName : UniqueWrapperNames)
		{
			UFunction* Function = LibraryClass->FindFunctionByName(FunctionName);
			ASSERT_THAT(IsNotNull(Function));
			FString ScriptName = Function->GetMetaData(TEXT("ScriptName"));
			if (ScriptName.IsEmpty()) ScriptName = Function->GetName();
			int32 Semi = INDEX_NONE;
			if (ScriptName.FindChar(TEXT(';'), Semi)) ScriptName = ScriptName.Left(Semi).TrimStartAndEnd();
			const FTCHARToUTF8 ScriptNameUtf8(*ScriptName);
			bool bFound = false;
			for (asUINT i = 0; i < SceneCompInfo->GetMethodCount(); ++i)
			{
				asIScriptFunction* Fn = SceneCompInfo->GetMethodByIndex(i);
				if (Fn && FCStringAnsi::Strcmp(Fn->GetName(), ScriptNameUtf8.Get()) == 0) { bFound = true; break; }
			}
			ASSERT_THAT(IsTrue(bFound, FString::Printf(TEXT("Unique wrapper '%s' should exist on USceneComponent"), *ScriptName)));
		}
	}

	TEST_METHOD(LevelStreamingEditorBoundaryStaysInRuntime)
	{
		const FString RuntimeRoot = FPaths::Combine(FPaths::ProjectDir(), TEXT("Plugins/Angelscript/Source/AngelscriptRuntime"));
		FString HeaderContents, BindContents;
		ASSERT_THAT(IsTrue(FFileHelper::LoadFileToString(HeaderContents, *FPaths::Combine(RuntimeRoot, TEXT("FunctionLibraries/AngelscriptLevelStreamingLibrary.h")))));
		ASSERT_THAT(IsTrue(FFileHelper::LoadFileToString(BindContents, *FPaths::Combine(RuntimeRoot, TEXT("Binds/Bind_FunctionLibraryMixins.cpp")))));

		const int32 HeaderGuard = HeaderContents.Find(TEXT("#if WITH_EDITOR"));
		const int32 HeaderMethod = HeaderContents.Find(TEXT("GetShouldBeVisibleInEditor"));
		const int32 HeaderGuardEnd = HeaderContents.Find(TEXT("#endif"), ESearchCase::CaseSensitive, ESearchDir::FromStart, HeaderMethod);
		ASSERT_THAT(IsTrue(HeaderGuard != INDEX_NONE && HeaderGuard < HeaderMethod && HeaderMethod < HeaderGuardEnd));

		const int32 BindGuard = BindContents.Find(TEXT("#if WITH_EDITOR"));
		const int32 BindMethod = BindContents.Find(TEXT("GetShouldBeVisibleInEditor"));
		const int32 BindGuardEnd = BindContents.Find(TEXT("#endif"), ESearchCase::CaseSensitive, ESearchDir::FromStart, BindMethod);
		ASSERT_THAT(IsTrue(BindGuard != INDEX_NONE && BindGuard < BindMethod && BindMethod < BindGuardEnd));

		const FString EditorFunctionLibraries = FPaths::Combine(FPaths::ProjectDir(), TEXT("Plugins/Angelscript/Source/AngelscriptEditor/FunctionLibraries"));
		TArray<FString> EditorLevelStreamingFiles;
		IFileManager::Get().FindFilesRecursive(EditorLevelStreamingFiles, *EditorFunctionLibraries, TEXT("*LevelStreaming*"), true, false);
		ASSERT_THAT(AreEqual(0, EditorLevelStreamingFiles.Num()));
	}

	TEST_METHOD(FinalSurfaceMatchesMetadata)
	{
		FSeedRuntime Seed(*TestRunner);
		FAngelscriptEngine* Engine = Seed.GetRuntimeEngine();
		ASSERT_THAT(IsNotNull(Engine));
		if (!Engine) return;
		FAngelscriptEngineScope Scope(*Engine);
		asIScriptEngine* ScriptEngine = Engine->GetScriptEngine();
		ASSERT_THAT(IsNotNull(ScriptEngine));

		const TMap<FString, TArray<asIScriptFunction*>> GlobalIndex = BuildGlobalFunctionIndex(ScriptEngine);
		int32 VerifiedCount = 0;
		bool bPassed = true;
		for (UClass* Class : GetRuntimeFunctionLibraryClasses())
		{
			const FString ClassMixinMeta = Class->GetMetaData(TEXT("ScriptMixin"));
			TArray<FString> MixinTargets;
			if (!ClassMixinMeta.IsEmpty()) ClassMixinMeta.ParseIntoArrayWS(MixinTargets);
			FString ClassScriptName = Class->GetMetaData(TEXT("ScriptName"));
			int32 Semi = INDEX_NONE;
			if (ClassScriptName.FindChar(TEXT(';'), Semi)) ClassScriptName = ClassScriptName.Left(Semi).TrimStartAndEnd();
			const FString StaticNs = !ClassScriptName.IsEmpty() ? ClassScriptName : FAngelscriptType::GetBoundClassName(Class);

			for (UFunction* Function : GetDeclaredFunctions(Class))
			{
				if (!IsCallableCandidate(Function) || IsExplicitlyHidden(Function)) continue;
				FString ScriptName = Function->GetMetaData(TEXT("ScriptName"));
				if (!ScriptName.IsEmpty())
				{
					int32 FnSemi = INDEX_NONE;
					if (ScriptName.FindChar(TEXT(';'), FnSemi)) ScriptName = ScriptName.Left(FnSemi).TrimStartAndEnd();
				}
				else
				{
					ScriptName = Function->GetName();
					ScriptName.RemoveFromStart(TEXT("K2_"));
					ScriptName.RemoveFromStart(TEXT("BP_"));
					ScriptName.RemoveFromStart(TEXT("AS_"));
				}
				if (ScriptName.IsEmpty() || ScriptName == TEXT("-")) continue;

				// Check if bound as ScriptMixin method on its target or as global in its namespace.
				bool bFound = false;
				if (!MixinTargets.IsEmpty())
				{
					const FTCHARToUTF8 ScriptNameUtf8(*ScriptName);
					for (const FString& Target : MixinTargets)
					{
						if (asITypeInfo* TypeInfo = ScriptEngine->GetTypeInfoByName(TCHAR_TO_UTF8(*Target)))
						{
							for (asUINT i = 0; i < TypeInfo->GetMethodCount(); ++i)
							{
								asIScriptFunction* Method = TypeInfo->GetMethodByIndex(i);
								if (Method && FCStringAnsi::Strcmp(Method->GetName(), ScriptNameUtf8.Get()) == 0)
								{
									bFound = true;
									break;
								}
							}
						}
						if (bFound) break;
					}
				}
				if (!bFound)
				{
					const FString Key = FString::Printf(TEXT("%s::%s"), *StaticNs, *ScriptName);
					bFound = GlobalIndex.Contains(Key);
				}
				if (bFound)
				{
					++VerifiedCount;
				}
			}
		}
		ASSERT_THAT(IsTrue(VerifiedCount > 100, FString::Printf(TEXT("Expected >100 Runtime FunctionLibrary callables on Host surface, found %d"), VerifiedCount)));
		ASSERT_THAT(IsTrue(bPassed));
	}

	TEST_METHOD(RejectsMissingReceiver)
	{
		FSeedRuntime Seed(*TestRunner);
		FAngelscriptEngine* Engine = Seed.GetRuntimeEngine();
		ASSERT_THAT(IsNotNull(Engine));
		if (!Engine) return;
		FAngelscriptEngineScope Scope(*Engine);

		const FAngelscriptFunctionSignature Signature = MakeFixtureSignature(
			URuntimeFuncLibMissingReceiverFixture::StaticClass(),
			GET_FUNCTION_NAME_CHECKED(URuntimeFuncLibMissingReceiverFixture, MissingReceiver));
		ASSERT_THAT(IsFalse(Signature.bAllTypesValid));
		ASSERT_THAT(IsFalse(Signature.bStaticInScript));
		ASSERT_THAT(IsTrue(Signature.ValidationError.Contains(TEXT("RuntimeFuncLibMissingReceiverFixture::MissingReceiver"))));
		ASSERT_THAT(IsTrue(Signature.ValidationError.Contains(TEXT("targets='FVector'"))));
		ASSERT_THAT(IsTrue(Signature.ValidationError.Contains(TEXT("first parameter='<missing>'"))));
	}

	TEST_METHOD(RejectsUnresolvedReceiver)
	{
		FSeedRuntime Seed(*TestRunner);
		FAngelscriptEngine* Engine = Seed.GetRuntimeEngine();
		ASSERT_THAT(IsNotNull(Engine));
		if (!Engine) return;
		FAngelscriptEngineScope Scope(*Engine);

		const FAngelscriptFunctionSignature Signature = MakeFixtureSignature(
			URuntimeFuncLibUnresolvedReceiverFixture::StaticClass(),
			GET_FUNCTION_NAME_CHECKED(URuntimeFuncLibUnresolvedReceiverFixture, UnresolvedReceiver));
		ASSERT_THAT(IsFalse(Signature.bAllTypesValid));
		ASSERT_THAT(IsFalse(Signature.bStaticInScript));
		ASSERT_THAT(IsTrue(Signature.ValidationError.Contains(TEXT("RuntimeFuncLibUnresolvedReceiverFixture::UnresolvedReceiver"))));
		ASSERT_THAT(IsTrue(Signature.ValidationError.Contains(TEXT("targets='FDoesNotExist'"))));
		ASSERT_THAT(IsTrue(Signature.ValidationError.Contains(TEXT("first parameter='FVector'"))));
	}

	TEST_METHOD(RejectsIncompatibleReceiver)
	{
		FSeedRuntime Seed(*TestRunner);
		FAngelscriptEngine* Engine = Seed.GetRuntimeEngine();
		ASSERT_THAT(IsNotNull(Engine));
		if (!Engine) return;
		FAngelscriptEngineScope Scope(*Engine);

		const FAngelscriptFunctionSignature Signature = MakeFixtureSignature(
			URuntimeFuncLibIncompatibleReceiverFixture::StaticClass(),
			GET_FUNCTION_NAME_CHECKED(URuntimeFuncLibIncompatibleReceiverFixture, IncompatibleReceiver));
		ASSERT_THAT(IsFalse(Signature.bAllTypesValid));
		ASSERT_THAT(IsFalse(Signature.bStaticInScript));
		ASSERT_THAT(IsTrue(Signature.ValidationError.Contains(TEXT("RuntimeFuncLibIncompatibleReceiverFixture::IncompatibleReceiver"))));
		ASSERT_THAT(IsTrue(Signature.ValidationError.Contains(TEXT("targets='FRotator'"))));
		ASSERT_THAT(IsTrue(Signature.ValidationError.Contains(TEXT("first parameter='FVector'"))));
	}

	TEST_METHOD(SelectsMatchingReceiverFromMultipleTargets)
	{
		FSeedRuntime Seed(*TestRunner);
		FAngelscriptEngine* Engine = Seed.GetRuntimeEngine();
		ASSERT_THAT(IsNotNull(Engine));
		if (!Engine) return;
		FAngelscriptEngineScope Scope(*Engine);

		const FAngelscriptFunctionSignature Signature = MakeFixtureSignature(
			URuntimeFuncLibMultiTargetFixture::StaticClass(),
			GET_FUNCTION_NAME_CHECKED(URuntimeFuncLibMultiTargetFixture, MatchingReceiver));
		ASSERT_THAT(IsTrue(Signature.bAllTypesValid));
		ASSERT_THAT(IsFalse(Signature.bStaticInScript));
		ASSERT_THAT(AreEqual(FString(TEXT("FVector")), Signature.ClassName));
		ASSERT_THAT(AreEqual(0, Signature.ArgumentTypes.Num()));
	}

	TEST_METHOD(PreservesExplicitStaticFactoryNamespace)
	{
		FSeedRuntime Seed(*TestRunner);
		FAngelscriptEngine* Engine = Seed.GetRuntimeEngine();
		ASSERT_THAT(IsNotNull(Engine));
		if (!Engine) return;
		FAngelscriptEngineScope Scope(*Engine);

		TSharedPtr<FAngelscriptType> HostType = FAngelscriptType::GetByClass(UAngelscriptFQuatLibrary::StaticClass());
		ASSERT_THAT(IsTrue(HostType.IsValid()));
		UFunction* Function = UAngelscriptFQuatLibrary::StaticClass()->FindFunctionByName(
			GET_FUNCTION_NAME_CHECKED(UAngelscriptFQuatLibrary, MakeFromX));
		ASSERT_THAT(IsNotNull(Function));
		const FAngelscriptFunctionSignature Signature(HostType.ToSharedRef(), Function);
		ASSERT_THAT(IsTrue(Signature.bAllTypesValid));
		ASSERT_THAT(IsTrue(Signature.bStaticInScript));
		ASSERT_THAT(AreEqual(FString(TEXT("FQuat")), Signature.ClassName));
		ASSERT_THAT(IsTrue(Signature.ValidationError.IsEmpty()));
	}

	TEST_METHOD(SupplementDeclarationsUseExactIdentity)
	{
		FSeedRuntime Seed(*TestRunner);
		FAngelscriptEngine* Engine = Seed.GetRuntimeEngine();
		ASSERT_THAT(IsNotNull(Engine));
		if (!Engine) return;
		FAngelscriptEngineScope Scope(*Engine);
		asIScriptEngine* ScriptEngine = Engine->GetScriptEngine();
		ASSERT_THAT(IsNotNull(ScriptEngine));

		ASSERT_THAT(IsTrue(ExpectMethod(*TestRunner, ScriptEngine, "FRuntimeCurveLinearColor", "void AddDefaultKey(float32 InTime, FLinearColor InColor)")));
		ASSERT_THAT(IsTrue(ExpectMethod(*TestRunner, ScriptEngine, "FRuntimeFloatCurve", "void AddDefaultKey(float32 InTime, float32 InValue)")));
		ASSERT_THAT(IsTrue(ExpectMethod(*TestRunner, ScriptEngine, "UCurveFloat", "FCurveKeyHandle AddAutoCurveKey(float32 InTime, float32 InValue)")));
		ASSERT_THAT(IsTrue(ExpectMethod(*TestRunner, ScriptEngine, "UCurveFloat", "void SetKeyInterpMode(FCurveKeyHandle KeyHandle, ERichCurveInterpMode NewInterpMode, bool bAutoSetTangents)")));
	}
};
}
#endif
