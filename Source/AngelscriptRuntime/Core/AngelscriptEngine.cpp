#include "AngelscriptEngine.h"
#include "Runtime/AngelscriptGlobalReferences.h"
#include "UObject/ScriptDelegates.h"
#include "Misc/Guid.h"
#include "AngelscriptBinds.h"
#include "AngelscriptBindsInternal.h"
#include "AngelscriptBindDatabase.h"
#include "AngelscriptSourceProvider.h"
#include "AngelscriptMemoryTags.h"
#include "AngelscriptPerformanceStats.h"
#include "HAL/MallocLeakDetection.h"
#include "Binds/BlueprintEventSignatureRegistry.h"
#include "Binds/Bind_Primitives.h"
#include "Binds/Bind_FName.h"
#include "Binds/Bind_UObject_Runtime.h"
#include "Binds/Bind_UEnum.h"
#include "Binds/Bind_UStruct.h"
#include "Binds/Bind_Delegates.h"
#include "Binds/Helper_GetTypeInfo.h"
#include "Binds/Helper_ToString.h"
#include "frontend/Unreal/AngelscriptSinglePassASTLowering.h"
#include "frontend/Basic/as_diagnostic_renderer.h"
#include "frontend/Basic/as_diagnostics.h"
#include "frontend/Sema/as_ast_checks.h"
#include "ClassGenerator/AngelscriptClassGenerator.h"
#include "ClassGenerator/AngelscriptReloadObjectState.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASStruct.h"
#include "Artifacts/AngelscriptFunctionRoute.h"
#include "Debugging/AngelscriptDebugServer.h"
#include "Compilation/AngelscriptCompilationContext.h"
#include "Compilation/AngelscriptCompilationEvents.h"
#include "Core/AngelscriptEngineExtensionRegistry.h"
#include "Core/AngelscriptThreadingPolicy.h"
#include "ModuleCache/AngelscriptModuleCachePlanner.h"
#include "ModuleCache/AngelscriptModuleCacheStore.h"
#include "ModuleCache/AngelscriptModuleCacheWriter.h"
#include "ModuleCache/AngelscriptModuleDescCodec.h"

#include "Containers/Utf8String.h"
#include "Containers/StringConv.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/ScopedSlowTask.h"
#include "Misc/MessageDialog.h"
#include "Misc/ScopeExit.h"
#include "Async/Async.h"
#include "Async/ParallelFor.h"
#include "Engine/Engine.h"
#include "Subsystems/Subsystem.h"
#include "Subsystems/SubsystemCollection.h"
#include "Engine/AssetManager.h"
#include "UObject/Package.h"
#include "UObject/MetaData.h"
#include "UObject/UObjectHash.h"
#include "UObject/UnrealType.h"
#include "Engine/UserDefinedEnum.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Interfaces/IPluginManager.h"

#include "AngelscriptRuntimeModule.h"
#include "AngelscriptSubsystem.h"
#include "AngelscriptInclude.h"
#include "AngelscriptBinds.h"
#include "AngelscriptDocs.h"
#include "AngelscriptBindDatabase.h"
#include "Binds/Helper_ToString.h"

#include "StaticJIT/AngelscriptJITLibraryRouter.h"
#include "StaticJIT/AngelscriptJITLibraryRegistry.h"
#include "StaticJIT/AngelscriptJITBindingContext.h"
#include "StaticJIT/AngelscriptStaticJITGenerationSnapshot.h"
#include "RuntimeJIT/AngelscriptJITCoordinator.h"
#include "StaticJIT/StaticJITHeader.h"
#include "StaticJIT/BytecodeJIT/StaticJITBinds.h"

#include "Framework/Application/SlateApplication.h"
#include "HAL/ThreadSafeBool.h"
#include "Templates/Atomic.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SWindow.h"

#include "StartAngelscriptHeaders.h"
//#include "as_context.h"
#include "as_thread.h"
//#include "as_scriptengine.h"
//#include "as_scriptfunction.h"
//#include "as_objecttype.h"
//#include "as_module.h"
//#include "as_builder.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_decl.h"
#include "as_context.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_objecttype.h"
#include "as_typeinfo.h"
#include "as_module.h"
#include "as_builder.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_decl.h"
#include "as_definitions.h"
#include "as_definitions_codec.h"
#include "as_bytecode_image.h"
#include "as_bytecode_image_codec.h"
#include "as_execution_snapshot.h"
#include "as_engine_compile_registration.h"
#include "as_namespace.h"
#include "as_property.h"
#include "frontend/AST/as_type_context.h"
#include "EndAngelscriptHeaders.h"

#include "Testing/AngelscriptBindExecutionObservation.h"
#include "Testing/AngelscriptEnumTableBaselineProbe.h"
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
#include "Testing/AngelscriptScriptTestAutomation.h"
#endif
#include "Testing/AngelscriptScriptTestHotReloadRunner.h"
#include "Testing/AngelscriptScriptTestRegistry.h"
#include "Testing/AngelscriptScriptTestRunner.h"
#include "Testing/AngelscriptTestSettings.h"

#if WITH_AS_COVERAGE
#include "Extension/CodeCoverage/AngelscriptCodeCoverage.h"
#endif

DEFINE_LOG_CATEGORY(Angelscript);

static FName NAME_ReplicatedUsing("ReplicatedUsing");

namespace AngelscriptEngineBuilderJoin_Private
{
	int32 CountUtf16CodeUnitsFromUtf8Prefix(const uint8* Bytes, const uint32 ByteOffset)
	{
		int32 CodeUnits = 0;
		uint32 Index = 0;
		while (Index < ByteOffset)
		{
			const uint8 Lead = Bytes[Index];
			if (Lead < 0x80u)
			{
				++CodeUnits;
				++Index;
			}
			else if ((Lead & 0xE0u) == 0xC0u)
			{
				++CodeUnits;
				Index += 2u;
			}
			else if ((Lead & 0xF0u) == 0xE0u)
			{
				++CodeUnits;
				Index += 3u;
			}
			else if ((Lead & 0xF8u) == 0xF0u)
			{
				CodeUnits += 2;
				Index += 4u;
			}
			else
			{
				++CodeUnits;
				++Index;
			}
		}
		return CodeUnits;
	}

	TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe> BuildBuilderSourceForHost(
		const FAngelscriptModuleDesc& Host)
	{
		if (Host.Code.Num() == 1 && Host.Code[0].PrebuiltUtf8Source.IsValid())
		{
			return Host.Code[0].PrebuiltUtf8Source.ToSharedRef();
		}

		int32 TotalUtf8Bytes = 0;
		for (const FAngelscriptModuleDesc::FCodeSection& Section : Host.Code)
		{
			if (Section.PrebuiltUtf8Source.IsValid())
			{
				const FUtf8String& Utf8 = Section.PrebuiltUtf8Source->GetSourceText();
				TotalUtf8Bytes += Utf8.Len();
				if (Utf8.Len() > 0 && Utf8[Utf8.Len() - 1] != UTF8CHAR('\n'))
				{
					TotalUtf8Bytes += 1;
				}
			}
			else if (!Section.Code.IsEmpty())
			{
				const FTCHARToUTF8 Converted(*Section.Code, Section.Code.Len());
				TotalUtf8Bytes += Converted.Length();
				if (Converted.Length() > 0 && Converted.Get()[Converted.Length() - 1] != '\n')
				{
					TotalUtf8Bytes += 1;
				}
			}
		}

		FUtf8String CombinedUtf8;
		CombinedUtf8.Reserve(TotalUtf8Bytes);
		for (const FAngelscriptModuleDesc::FCodeSection& Section : Host.Code)
		{
			if (Section.PrebuiltUtf8Source.IsValid())
			{
				const FUtf8String& Utf8 = Section.PrebuiltUtf8Source->GetSourceText();
				if (Utf8.Len() > 0)
				{
					CombinedUtf8.AppendChars(Utf8.GetCharArray().GetData(), Utf8.Len());
					if (Utf8[Utf8.Len() - 1] != UTF8CHAR('\n'))
					{
						CombinedUtf8.AppendChar(UTF8CHAR('\n'));
					}
				}
			}
			else if (!Section.Code.IsEmpty())
			{
				const FTCHARToUTF8 Converted(*Section.Code, Section.Code.Len());
				if (Converted.Length() > 0)
				{
					CombinedUtf8.AppendChars(
						reinterpret_cast<const UTF8CHAR*>(Converted.Get()),
						Converted.Length());
					if (Converted.Get()[Converted.Length() - 1] != '\n')
					{
						CombinedUtf8.AppendChar(UTF8CHAR('\n'));
					}
				}
			}
		}

		return MakeShared<FAngelscriptSource, ESPMode::ThreadSafe>(
			Host.ModuleName,
			MoveTemp(CombinedUtf8));
	}

	FString BuilderFailure(const asCBuilder& Builder)
	{
		for (uint8 Stage = 0; Stage < uint8(asEBuilderStage::Failed); ++Stage)
		{
			if (const auto* Result = Builder.GetStageResult(asEBuilderStage(Stage));
				Result && !Result->Succeeded)
			{
				FString Failure = FString::Printf(
					TEXT("Stage %d: %s"),
					int32(Stage),
					*Result->Error);
				// Preserve compact file:line:col: message lines for existing diagnostic consumers
				// and append Clang-style source snippets, carets (^~~~), notes, and FixIt hints.
				const auto DiagnosticResult = Builder.CaptureDiagnosticResult();
				const auto AppendCompact = [&Failure, &DiagnosticResult](const asSDiagnosticRecord& Record)
				{
					if (const auto* Descriptor = asFindDiagnosticCatalog(Record.DiagnosticID))
					{
						const FString Message = asCDiagnosticRenderer::Render(Descriptor->Format, Record);
						asSPresumedLocation Location;
						if (Record.bHasLocation && DiagnosticResult->GetSources().TryGetPresumedLocation(Record.PrimaryRange.Begin, Location))
						{
							Failure += FString::Printf(TEXT("\n%s:%u:%u: %s"), *Location.FilePath, Location.Line, Location.Column, *Message);
						}
						else
						{
							Failure += TEXT("\n") + Message;
						}
					}
				};
				for (const auto& Group : DiagnosticResult->GetVisibleGroups())
				{
					AppendCompact(Group.Primary);
					for (const auto& Note : Group.Notes)
					{
						AppendCompact(Note);
					}
				}
				if (UAngelscriptSettings::Get().bUseClangStyleDiagnostics)
				{
					const asCDiagnosticRenderer Renderer;
					const FString ClangRendered = Renderer.FormatAllClang(*DiagnosticResult);
					if (!ClangRendered.IsEmpty())
					{
						Failure += TEXT("\n") + ClangRendered;
					}
				}
				if (!Result->Json.IsEmpty())
				{
					Failure += TEXT(" ") + Result->Json.Left(512);
				}
				return Failure;
			}
		}
		return TEXT("asCBuilder failed");
	}

	void ForwardBuilderDiagnostics(const asCBuilder& Builder, const FAngelscriptModuleDesc& Host, asCScriptEngine& ScriptEngine)
	{
		FAngelscriptEngine* Owner = FAngelscriptEngine::TryGetByScriptEngine(&ScriptEngine);
		if (!Owner) return;
		const auto Result = Builder.CaptureDiagnosticResult();
		const auto Forward = [&](const asSDiagnosticRecord& Record)
		{
			const auto* Descriptor = asFindDiagnosticCatalog(Record.DiagnosticID);
			if (!Descriptor) return;
			FAngelscriptEngine::FDiagnostic Diagnostic;
			Diagnostic.Message = asCDiagnosticRenderer::Render(Descriptor->Format, Record);
			Diagnostic.bIsError = Record.Severity == asEDiagnosticSeverity::Error;
			Diagnostic.bIsInfo = !Diagnostic.bIsError && Record.Severity != asEDiagnosticSeverity::Warning;
			if (Diagnostic.bIsError) Diagnostic.Message += TEXT("\n") + BuilderFailure(Builder);
			else if (!Diagnostic.bIsInfo && UAngelscriptSettings::Get().bUseClangStyleDiagnostics)
			{
				Diagnostic.Message = FString::Printf(TEXT("[AS%u] %s"), Record.DiagnosticID, *Diagnostic.Message);
				if (const TCHAR* Advice = asFindDiagnosticAdvice(Record.DiagnosticID))
				{
					Diagnostic.Message += FString::Printf(TEXT(" (help: %s)"), Advice);
				}
			}
			Diagnostic.Row = 0; Diagnostic.Column = 0;
			FString Filename = Host.ModuleName;
			asSPresumedLocation PresumedLocation;
			TConstArrayView<uint8> Bytes;
			if (Record.bHasLocation
				&& Host.Code.Num() == 1
				&& Result->GetSources().TryGetPresumedLocation(Record.PrimaryRange.Begin, PresumedLocation))
			{
				const auto& Section = Host.Code[0];
				Filename = !Section.AbsoluteFilename.IsEmpty() ? Section.AbsoluteFilename
					: !Section.VirtualPath.IsEmpty() ? Section.VirtualPath : Section.RelativeFilename;
				Diagnostic.Row = int32(PresumedLocation.Line);
				Diagnostic.Column = int32(PresumedLocation.Column);
			}
			else if (Record.bHasLocation && Result->GetSources().TryGetBytes(Record.PrimaryRange.Begin.FileID, Bytes)
				&& Record.PrimaryRange.Begin.ByteOffset <= uint32(Bytes.Num()))
			{
				int32 Offset = CountUtf16CodeUnitsFromUtf8Prefix(Bytes.GetData(), Record.PrimaryRange.Begin.ByteOffset);
				for (const auto& Section : Host.Code)
				{
					const int32 Length = Section.Code.Len();
					const int32 AddedNewline = Length && !Section.Code.EndsWith(TEXT("\n")) ? 1 : 0;
					if (Offset > Length || (Offset == Length && &Section != &Host.Code.Last()))
					{ Offset -= Length + AddedNewline; continue; }
					Filename = !Section.AbsoluteFilename.IsEmpty() ? Section.AbsoluteFilename
						: !Section.VirtualPath.IsEmpty() ? Section.VirtualPath : Section.RelativeFilename;
					Diagnostic.Row = 1; Diagnostic.Column = 1;
					for (int32 Index = 0; Index < FMath::Min(Offset, Length); ++Index)
						if (Section.Code[Index] == TEXT('\n')) { ++Diagnostic.Row; Diagnostic.Column = 1; }
						else ++Diagnostic.Column;
					break;
				}
			}
			Owner->ScriptCompileError(Filename, Diagnostic);
		};
		for (const auto& Group : Result->GetVisibleGroups())
		{
			Forward(Group.Primary);
			for (const auto& Note : Group.Notes) Forward(Note);
		}
	}

	void FillScriptConstructBehavior(asCObjectType& Type)
	{
		if (Type.beh.construct != 0 || Type.engine == nullptr)
		{
			return;
		}
		auto TryBind = [&Type](asCScriptFunction* Function)
		{
			const bool bNamedConstructor = Function
				&& Function->name == Type.name
				&& Function->GetParamCount() == 0;
			if (!Function
				|| Function->id <= 0
				|| Function->GetParamCount() != 0
				|| (Function->objectType != nullptr && Function->objectType != &Type)
				|| (!Function->traits.GetTrait(asTRAIT_CONSTRUCTOR) && !bNamedConstructor))
			{
				return false;
			}
			Type.beh.construct = Function->id;
			if (Type.beh.constructors.IndexOf(Function->id) < 0)
			{
				Type.beh.constructors.PushLast(Function->id);
			}
			return true;
		};
		for (asUINT Index = 0; Index < Type.methods.GetLength(); ++Index)
		{
			if (TryBind(Type.engine->GetScriptFunction(Type.methods[Index])))
			{
				return;
			}
		}
		if (asCDefinitions* Set = Type.GetDefinitions())
		{
			for (asCScriptFunction* Function : Set->GetFunctions())
			{
				if (TryBind(Function))
				{
					return;
				}
			}
		}
	}

	void AttachRegisteredType(asCModule& Shell, asCTypeInfo* Type)
	{
		if (!Type)
		{
			return;
		}
		if (Type->nameSpace != nullptr && Shell.defaultNamespace != Type->nameSpace)
		{
			Shell.defaultNamespace = Type->nameSpace;
		}
		if (asCObjectType* Object = CastToObjectType(Type))
		{
			FillScriptConstructBehavior(*Object);
		}
		if (Type->module == &Shell)
		{
			return;
		}
		if (Type->module)
		{
			return;
		}
		if (!Type->GetDefinitions())
		{
			Type->AddRefInternal();
		}
		Type->module = &Shell;
		if (asCObjectType* Object = CastToObjectType(Type))
		{
			FillScriptConstructBehavior(*Object);
			Shell.AddClassType(Object);
			return;
		}
		if (asCEnumType* Enum = CastToEnumType(Type))
		{
			Shell.AddEnumType(Enum);
			return;
		}
		if (asCCallableType* Callable = CastToCallableType(Type))
		{
			Shell.AddCallableType(Callable);
		}
	}

	bool AttachHostDescriptorsToShell(
		asCScriptEngine& ScriptEngine,
		FAngelscriptModuleDesc& Host,
		FString& OutError)
	{
		asCModule* Shell = Host.ScriptModule;
		if (!Shell)
		{
			OutError = FString::Printf(
				TEXT("Module %s has no asCModule shell to attach."),
				*Host.ModuleName);
			return false;
		}
		for (const TSharedRef<FAngelscriptClassDesc>& ClassDesc : Host.Classes)
		{
			if (ClassDesc->bIsStaticsClass)
			{
				continue;
			}
			const FString Namespace = ClassDesc->Namespace.IsSet() ? ClassDesc->Namespace.GetValue() : FString();
			asCTypeInfo* Type = ScriptEngine.FindType(TCHAR_TO_UTF8(*Namespace), TCHAR_TO_UTF8(*ClassDesc->ClassName));
			if (!Type)
			{
				OutError = FString::Printf(
					TEXT("Registered type %s was not found for module %s."),
					*ClassDesc->ClassName,
					*Host.ModuleName);
				return false;
			}
			AttachRegisteredType(*Shell, Type);
			if (!Shell->GetType(TCHAR_TO_UTF8(*ClassDesc->ClassName), Type->nameSpace))
			{
				OutError = FString::Printf(
					TEXT("Module %s cannot look up class %s after attach."),
					*Host.ModuleName,
					*ClassDesc->ClassName);
				return false;
			}
		}
		for (const TSharedRef<FAngelscriptEnumDesc>& EnumDesc : Host.Enums)
		{
			asCTypeInfo* Type = ScriptEngine.FindType(
				TCHAR_TO_UTF8(*EnumDesc->Namespace), TCHAR_TO_UTF8(*EnumDesc->EnumName));
			if (!Type)
			{
				OutError = FString::Printf(
					TEXT("Registered enum %s was not found for module %s."),
					*EnumDesc->EnumName,
					*Host.ModuleName);
				return false;
			}
			AttachRegisteredType(*Shell, Type);
			if (!Shell->GetType(TCHAR_TO_UTF8(*EnumDesc->EnumName), Type->nameSpace))
			{
				OutError = FString::Printf(
					TEXT("Module %s cannot look up enum %s after attach."),
					*Host.ModuleName,
					*EnumDesc->EnumName);
				return false;
			}
		}
		for (const TSharedRef<FAngelscriptDelegateDesc>& DelegateDesc : Host.Delegates)
		{
			asCTypeInfo* Type = static_cast<asCTypeInfo*>(
				Shell->GetTypeInfoByName(TCHAR_TO_ANSI(*DelegateDesc->DelegateName)));
			if (!Type)
			{
				Type = static_cast<asCTypeInfo*>(
					ScriptEngine.GetTypeInfoByName(TCHAR_TO_ANSI(*DelegateDesc->DelegateName)));
			}
			if (!Type)
			{
				OutError = FString::Printf(
					TEXT("Registered delegate %s was not found for module %s."),
					*DelegateDesc->DelegateName,
					*Host.ModuleName);
				return false;
			}
			AttachRegisteredType(*Shell, Type);
			if (!Shell->GetTypeInfoByName(TCHAR_TO_ANSI(*DelegateDesc->DelegateName)))
			{
				OutError = FString::Printf(
					TEXT("Module %s cannot look up delegate %s after attach."),
					*Host.ModuleName,
					*DelegateDesc->DelegateName);
				return false;
			}
		}
		return true;
	}

	TSharedPtr<asCTypeContext, ESPMode::ThreadSafe> CreateCompilationTypeContext(
		const asCDefinitions* Graph, const asCScriptEngine& ScriptEngine)
	{
		const auto HostContext = Graph ? Graph->GetIdentityContext() : nullptr;
		asSTypeContextOptions Options = HostContext ? HostContext->GetOptions() : asSTypeContextOptions{};
		Options.UseCharacterLiterals = ScriptEngine.GetEngineProperty(asEP_USE_CHARACTER_LITERALS) != 0;
		if (HostContext)
		{
			return MakeShared<asCTypeContext, ESPMode::ThreadSafe>(Options,
				MakeShared<asCStableIdentityRegistry, ESPMode::ThreadSafe>(HostContext->GetIdentityRegistryOwner()));
		}
		return MakeShared<asCTypeContext, ESPMode::ThreadSafe>(Options);
	}

	asCDefinitions* ScriptSetFromHost(FAngelscriptModuleDesc& Host)
	{
		if (Host.RuntimeDefinitions.IsValid()) return Host.RuntimeDefinitions->Get();
		auto FindSet = [](asCTypeInfo* Type) -> asCDefinitions*
		{
			return Type ? Type->GetDefinitions() : nullptr;
		};
		for (const TSharedRef<FAngelscriptClassDesc>& ClassDesc : Host.Classes)
		{
			if (ClassDesc->bIsStaticsClass)
			{
				continue;
			}
			asCTypeInfo* Type = nullptr;
			if (auto* Shell = Host.ScriptModule)
			{
				const FString Namespace = ClassDesc->Namespace.IsSet() ? ClassDesc->Namespace.GetValue() : FString();
				Type = Shell->engine->FindType(TCHAR_TO_UTF8(*Namespace), TCHAR_TO_UTF8(*ClassDesc->ClassName));
				if (Type && Type->module != Shell) Type = nullptr;
			}
			if (asCDefinitions* Set = FindSet(Type))
			{
				return Set;
			}
		}
		for (const TSharedRef<FAngelscriptEnumDesc>& EnumDesc : Host.Enums)
		{
			asCTypeInfo* Type = Host.ScriptModule ? Host.ScriptModule->engine->FindType(
				TCHAR_TO_UTF8(*EnumDesc->Namespace), TCHAR_TO_UTF8(*EnumDesc->EnumName)) : nullptr;
			if (Type && Type->module != Host.ScriptModule) Type = nullptr;
			if (asCDefinitions* Set = FindSet(Type))
			{
				return Set;
			}
		}

		for (const TSharedRef<FAngelscriptFunctionDesc>& FunctionDesc : Host.GlobalFunctions)
		{
			if (auto* Function = static_cast<asCScriptFunction*>(FunctionDesc->ScriptFunction))
				if (asCDefinitions* Set = Function->GetDefinitions()) return Set;
		}
		if (Host.ScriptModule != nullptr)
		{
			const asUINT FnCount = Host.ScriptModule->GetFunctionCount();
			for (asUINT Index = 0; Index < FnCount; ++Index)
			{
				if (asCScriptFunction* Function = static_cast<asCScriptFunction*>(Host.ScriptModule->GetFunctionByIndex(Index)))
				{
					if (asCDefinitions* Set = Function->GetDefinitions())
					{
						return Set;
					}
				}
			}
		}
		return nullptr;
	}

	void* CastNativeUObjectReference(void* Address, const asCObjectType* From, const asCObjectType* To)
	{
		auto IsUObjectFamily = [](const asCObjectType* Type)
		{
			TSet<const asCObjectType*> Seen;
			for (; Type && !Seen.Contains(Type); Type = Type->derivedFrom)
			{
				Seen.Add(Type);
				if (Type->GetUserData() == UObject::StaticClass()) return true;
			}
			return false;
		};
		if (!Address || !IsUObjectFamily(From) || !IsUObjectFamily(To)) return nullptr;
		const UClass* SourceClass = static_cast<UClass*>(From->GetUserData());
		const UClass* TargetClass = static_cast<UClass*>(To->GetUserData());
		if (!SourceClass || !TargetClass) return nullptr;
		UObject* Object = static_cast<UObject*>(Address);
		auto Matches = [Object](const UClass* Class)
		{
			return Class->HasAnyClassFlags(CLASS_Interface) ? Object->GetClass()->ImplementsInterface(Class) : Object->IsA(Class);
		};
		return Matches(SourceClass) && Matches(TargetClass) ? Object : nullptr;
	}

	struct FBuiltModuleCandidate
	{
		TUniquePtr<asCBuilder> Builder;
		TUniquePtr<asCDefinitions> Definitions;
		TMap<asSStableKey, std::shared_ptr<void>> ClassValues;
		TArray<TPair<asEBuilderStage, bool>> ObservedStages;
		FString Error;
		bool bSucceeded = false;
	};

	void RebaseDefinitionsForUnreal(asCDefinitions* Definitions, const FAngelscriptModuleDesc& Host)
	{
		if (!Definitions)
		{
			return;
		}
		TMap<asCObjectType*, int32> OriginalSizes;
		TMap<asCObjectType*, int32> NativePrefixes;
		for (asCTypeInfo* Type : Definitions->GetTypes())
			if (asCObjectType* Object = CastToObjectType(Type)) OriginalSizes.Add(Object, Object->size);
		for (const TSharedRef<FAngelscriptClassDesc>& ClassDesc : Host.Classes)
		{
			if (!ClassDesc->bSuperIsCodeClass || !ClassDesc->CodeSuperClass) continue;
			const int32 Prefix = ClassDesc->CodeSuperClass->GetPropertiesSize();
			for (auto& Pair : OriginalSizes)
				if (FCStringAnsi::Strcmp(Pair.Key->GetName(), TCHAR_TO_ANSI(*ClassDesc->ClassName)) == 0) NativePrefixes.Add(Pair.Key, Prefix);
		}
		TSet<asCObjectType*> Rebased;
		TFunction<void(asCObjectType*)> Rebase = [&](asCObjectType* Object)
		{
			if (!Object || !OriginalSizes.Contains(Object) || Rebased.Contains(Object)) return;
			Rebased.Add(Object);
			int32 Delta = 0;
			if (asCObjectType* Parent = Object->derivedFrom; Parent && OriginalSizes.Contains(Parent))
			{
				Rebase(Parent);
				Delta = Parent->size - OriginalSizes.FindChecked(Parent);
			}
			if (const int32* Prefix = NativePrefixes.Find(Object)) Delta = FMath::Max(Delta, *Prefix - Object->basePropertyOffset);
			if (Delta <= 0) return;
			// Preserve every finalized field alignment when adding native storage.
			Delta = Align(Delta, Object->alignment);
			for (asUINT Index = 0; Index < Object->localProperties.GetLength(); ++Index)
				if (asCObjectProperty* Property = Object->localProperties[Index]) Property->byteOffset += Delta;
			Object->size += Delta;
			Object->basePropertyOffset += Delta;
		};
		for (auto& Pair : OriginalSizes) Rebase(Pair.Key);
	}

	void FinalizeCandidateAfterEmit(
		const FAngelscriptModuleDesc& Host,
		const asCDefinitions* Graph,
		FBuiltModuleCandidate& OutCandidate)
	{
		if (!OutCandidate.Builder)
		{
			OutCandidate.Error = TEXT("Builder missing during candidate finalization.");
			return;
		}
		asCBuilder& Builder = *OutCandidate.Builder;
		const UAngelscriptSettings& DiagSettings = UAngelscriptSettings::Get();
#if !UE_BUILD_SHIPPING
		if (DiagSettings.bEnableStaticCodeChecks && Builder.GetCompilationSession() != nullptr)
		{
			asCASTCheckRunner CheckRunner;
			CheckRunner.AddDefaultAICodeChecks();
			CheckRunner.Run(*Builder.GetCompilationSession(), Builder.GetCompilationSession()->GetDiagnosticsEngine());
			if (DiagSettings.bTreatAngelscriptWarningsAsErrors
				&& Builder.CaptureDiagnosticResult()->HasWarningPolicyFailure())
			{
				OutCandidate.Error = BuilderFailure(Builder);
				return;
			}
		}
#endif
		if (!Builder.GetCompileOutput())
		{
			OutCandidate.Error = TEXT("Builder produced no CompileOutput.");
			return;
		}
		OutCandidate.Definitions = Builder.TakeDefinitions();
		if (!OutCandidate.Definitions)
		{
			OutCandidate.Error = TEXT("Builder produced no definitions.");
			return;
		}
		for (const TSharedRef<FAngelscriptClassDesc>& ClassDesc : Host.Classes)
		{
			if (ClassDesc->StaticClassGlobalVariableName.IsEmpty())
			{
				continue;
			}
			const FString Namespace = ClassDesc->Namespace.IsSet() ? ClassDesc->Namespace.GetValue() : FString();
			const asCGlobalProperty* Variable = nullptr;
			for (const asCGlobalProperty* Global : OutCandidate.Definitions->GetGlobals())
			{
				if (ClassDesc->StaticClassGlobalVariableName == UTF8_TO_TCHAR(Global->name.AddressOf())
					&& Namespace == UTF8_TO_TCHAR(Global->nameSpace->name.AddressOf()))
				{
					Variable = Global;
					break;
				}
			}
			const asCObjectType* Type = Variable ? CastToObjectType(Variable->type.GetTypeInfo()) : nullptr;
			if (!Type || !Variable->type.IsReadOnly() || Variable->type.IsObjectHandle()
				|| Type->GetTemplateDefinition() != Graph->FindType("TSubclassOf") || Type->templateSubTypes.GetLength() != 1
				|| Type->templateSubTypes[0].GetTypeInfo() != Graph->FindType("UObject")
				|| Type->size != sizeof(TSubclassOf<UObject>))
			{
				OutCandidate.Error = TEXT("Missing or invalid generated class-value declaration: ") + ClassDesc->StaticClassGlobalVariableName;
				return;
			}
			OutCandidate.ClassValues.Add(Variable->GetStableKey(), std::make_shared<TSubclassOf<UObject>>(nullptr));
		}
		OutCandidate.bSucceeded = true;
	}

	bool CreateModuleCandidateBuilder(
		const FAngelscriptModuleDesc& Host,
		const asCDefinitions* Graph,
		const TSharedPtr<asCTypeContext, ESPMode::ThreadSafe>& TypeContext,
		const TConstArrayView<asCDefinitions*> AttachedScriptSets,
		const int32 InnerWorkerCount,
		const bool bIncludeJITInstructions,
		const bool bTwoPhaseDeclarationFirst,
		FBuiltModuleCandidate& OutCandidate,
		const TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe>& SharedSymbolIndex = nullptr,
		const TMap<FString, bool>* PreprocessorFlags = nullptr)
	{
		OutCandidate = FBuiltModuleCandidate();
		// A retained source section may intentionally contain no declarations:
		// deleted-file candidates must still compile before old types retire.
		if (Host.Code.IsEmpty())
		{
			OutCandidate.Error = FString::Printf(
				TEXT("Module %s has no source for Initial Builder join."),
				*Host.ModuleName);
			return false;
		}

		TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
		Sources.Add(BuildBuilderSourceForHost(Host));

		asSBuilderOptions Options;
		Options.StableScope = FString::Printf(TEXT("compile-modules-initial:%s"), *Host.ModuleName);
		Options.TypeContext = TypeContext;
		Options.WorkerCount = FMath::Max(1, InnerWorkerCount);
		const UAngelscriptSettings& DiagSettings = UAngelscriptSettings::Get();
		Options.Diagnostics.bWarningsAsErrors = DiagSettings.bTreatAngelscriptWarningsAsErrors;
		Options.Diagnostics.ErrorReportLimit = FMath::Max(0, DiagSettings.DiagnosticErrorReportLimit);
		Options.bOptimizeByteCode = DiagSettings.bOptimizeByteCode;
		Options.bIncludeJITInstructions = bIncludeJITInstructions;
		Options.bTwoPhaseDeclarationFirst = bTwoPhaseDeclarationFirst;
		Options.TagSourceValueStorage = true;
		Options.ReadOnlyValueParameters = true;
		Options.NativeCallableLayouts = {sizeof(FScriptDelegate), alignof(FScriptDelegate), sizeof(FMulticastScriptDelegate), alignof(FMulticastScriptDelegate)};
		if (PreprocessorFlags != nullptr)
		{
			Options.PreprocessorFlags = *PreprocessorFlags;
			Options.PreprocessorIfdefRequiresEnabled = true;
		}
		if (SharedSymbolIndex.IsValid())
		{
			Options.SharedSymbolIndex = SharedSymbolIndex;
		}
		else
		{
			Options.Dependencies.Add(const_cast<asCDefinitions*>(Graph));
			for (asCDefinitions* Set : AttachedScriptSets)
			{
				Options.Dependencies.AddUnique(Set);
			}
		}
		OutCandidate.Builder = MakeUnique<asCBuilder>(Sources, Options);
		return true;
	}

	void BuildModuleCandidateThroughBuilder(
		FAngelscriptModuleDesc& Host,
		const asCDefinitions* Graph,
		const TSharedPtr<asCTypeContext, ESPMode::ThreadSafe>& TypeContext,
		const TConstArrayView<asCDefinitions*> AttachedScriptSets,
		const int32 InnerWorkerCount,
		const bool bIncludeJITInstructions,
		FBuiltModuleCandidate& OutCandidate,
		const TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe>& SharedSymbolIndex = nullptr,
		const FAngelscriptPreprocessorContext* PreprocessorContext = nullptr,
		FAngelscriptEngine* OwnerEngine = nullptr,
		const bool bRejectUETypeDeclarations = false)
	{
		TMap<FString, bool> PreprocessorFlagMap;
		const TMap<FString, bool>* PreprocessorFlagPtr = nullptr;
		if (PreprocessorContext != nullptr)
		{
			PreprocessorFlagMap = FAngelscriptSinglePassASTLowering::BuildPreprocessorFlagMap(*PreprocessorContext);
			PreprocessorFlagPtr = &PreprocessorFlagMap;
		}
		if (!CreateModuleCandidateBuilder(
			Host, Graph, TypeContext, AttachedScriptSets, InnerWorkerCount, bIncludeJITInstructions,
			/*bTwoPhaseDeclarationFirst=*/ false, OutCandidate, SharedSymbolIndex, PreprocessorFlagPtr))
		{
			return;
		}
		asCBuilder& Builder = *OutCandidate.Builder;
		const auto RunObserved = [&](asEBuilderStage Stage)
		{
			const bool bSucceeded = Builder.RunThrough(Stage);
			if (const auto* Result = Builder.GetStageResult(Stage))
			{
				OutCandidate.ObservedStages.Emplace(Stage, Result->Succeeded);
			}
			return bSucceeded;
		};
		const auto BroadcastPreprocessFailure = [&]()
		{
			if (!Host.bNeedsSinglePassLowering || !FAngelscriptCompilationEvents::HasListeners())
			{
				return;
			}
			FAngelscriptCompilationEvent Event;
			Event.Type = EAngelscriptCompilationEventType::PreprocessPostProcessCode;
			Event.Phase = TEXT("Preprocess.PostProcessCode");
			Event.bSucceeded = false;
			Event.bFailed = true;
			Event.PreprocessorSummary.Stage = EAngelscriptPreprocessorSummaryStage::PostProcessCode;
			Event.PreprocessorSummary.bSucceeded = false;
			Event.PreprocessorSummary.bHasError = true;
			Event.PreprocessorSummary.FileCount = 1;
			Event.PreprocessorSummary.ModuleCount = 1;
			FAngelscriptPreprocessorFileSummary FileSummary;
			FileSummary.ModuleName = Host.ModuleName;
			if (!Host.Code.IsEmpty())
			{
				FileSummary.RelativeFilename = Host.Code[0].RelativeFilename;
				FileSummary.AbsoluteFilename = !Host.Code[0].AbsoluteFilename.IsEmpty()
					? Host.Code[0].AbsoluteFilename : Host.Code[0].VirtualPath;
				FileSummary.ProcessedCodeCharacterCount = Host.Code[0].PrebuiltUtf8Source.IsValid()
					? Host.Code[0].PrebuiltUtf8Source->SourceText.Len()
					: Host.Code[0].Code.Len();
			}
			Event.PreprocessorSummary.ProcessedCodeCharacterCount = FileSummary.ProcessedCodeCharacterCount;
			Event.PreprocessorSummary.Files.Add(MoveTemp(FileSummary));
			FAngelscriptCompilationEvents::Broadcast(Event);
		};
		for (asEBuilderStage Stage : {asEBuilderStage::SourceReady, asEBuilderStage::DeclarationsCollected})
		{
			if (!RunObserved(Stage))
			{
				BroadcastPreprocessFailure();
				OutCandidate.Error = BuilderFailure(Builder);
				return;
			}
		}

		if (Host.bNeedsSinglePassLowering)
		{
			FAngelscriptPreprocessorContext LocalContext;
			const FAngelscriptPreprocessorContext* EffectiveContext = PreprocessorContext;
			if (EffectiveContext == nullptr)
			{
				LocalContext = FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();
				EffectiveContext = &LocalContext;
			}
			FAngelscriptSinglePassModuleUnit Unit;
			Unit.Module = &Host;
			Unit.Builder = &Builder;
			if (!Host.Code.IsEmpty())
			{
				Unit.RelativeFilename = !Host.Code[0].RelativeFilename.IsEmpty()
					? Host.Code[0].RelativeFilename : Host.Code[0].VirtualPath;
				Unit.AbsoluteFilename = !Host.Code[0].AbsoluteFilename.IsEmpty()
					? Host.Code[0].AbsoluteFilename : Host.Code[0].VirtualPath;
			}
			FString LowerError;
			FString LowerFailureFilename;
			if (!FAngelscriptSinglePassASTLowering::LowerAndProjectBatch(
				*EffectiveContext, OwnerEngine, MakeArrayView(&Unit, 1), LowerError, &LowerFailureFilename))
			{
				const FString RawReason = LowerError.IsEmpty() ? TEXT("Single-pass AST lowering failed.") : LowerError;
				const FString& FailFile = !LowerFailureFilename.IsEmpty() ? LowerFailureFilename : Unit.AbsoluteFilename;
				OutCandidate.Error = !FailFile.IsEmpty()
					? FString::Printf(TEXT("Preprocess failed: %s: %s"), *FailFile, *RawReason)
					: FString::Printf(TEXT("Preprocess failed: %s"), *RawReason);
				return;
			}
			Host.bNeedsSinglePassLowering = false;
		}

		if (bRejectUETypeDeclarations
			&& (!Host.Classes.IsEmpty() || !Host.Enums.IsEmpty() || !Host.Delegates.IsEmpty()))
		{
			OutCandidate.Error = TEXT("Transient snippet fast path does not allow UE type declarations.");
			return;
		}

		for (asEBuilderStage Stage : {asEBuilderStage::DefinitionsBuilt, asEBuilderStage::LayoutsFinalized})
		{
			if (!RunObserved(Stage))
			{
				OutCandidate.Error = BuilderFailure(Builder);
				return;
			}
		}

		RebaseDefinitionsForUnreal(Builder.GetDefinitions(), Host);
		if (!RunObserved(asEBuilderStage::ByteCodeEmitted))
		{
			OutCandidate.Error = BuilderFailure(Builder);
			return;
		}
		FinalizeCandidateAfterEmit(Host, Graph, OutCandidate);
	}

	struct FBuiltByteCodeCapture
	{
		TArray<uint8> EncodedBytes;
		TArray<asSByteCodeRequirement> Requirements;
		bool bValid = false;
	};

	void PatchVirtualPathScriptSectionIndices(
		asCScriptEngine& ScriptEngine,
		const FAngelscriptModuleDesc& Host,
		const asCDefinitions* RegisteredDefinitions)
	{
		if (RegisteredDefinitions == nullptr
			|| Host.Code.Num() != 1
			|| !Host.Code[0].AbsoluteFilename.IsEmpty()
			|| Host.Code[0].VirtualPath.IsEmpty())
		{
			return;
		}
		const int SectionIndex = ScriptEngine.GetScriptSectionNameIndex(TCHAR_TO_UTF8(*Host.Code[0].VirtualPath));
		for (asCScriptFunction* Function : RegisteredDefinitions->GetFunctions())
		{
			if (!Function || !Function->scriptData) continue;
			Function->scriptData->scriptSectionIdx = SectionIndex;
			if (asCExecutableFunction* Executable = ScriptEngine.FindPublishedExecutable(Function->GetStableKey());
				Executable && Executable->scriptData)
			{
				Executable->scriptData->scriptSectionIdx = SectionIndex;
			}
		}
	}

	bool CommitCachedModuleArtifact(
		asCScriptEngine& ScriptEngine,
		const asCDefinitions* HostGraph,
		FAngelscriptModuleDesc& Host,
		TUniquePtr<asCDefinitions> DecodedDefs,
		TUniquePtr<asCByteCodeImage> ByteCode,
		FString& OutError,
		asCDefinitions*& OutDefinitions,
		TArray<asSDeferredByteCodeLink>* OutDeferredByteCodes = nullptr)
	{
		OutDefinitions = nullptr;
		if (!DecodedDefs || !ByteCode || !HostGraph)
		{
			OutError = TEXT("Cached module artifact missing definitions or bytecode.");
			return false;
		}

		TMap<asSStableKey, std::shared_ptr<void>> ClassValues;
		for (const TSharedRef<FAngelscriptClassDesc>& ClassDesc : Host.Classes)
		{
			if (ClassDesc->StaticClassGlobalVariableName.IsEmpty())
			{
				continue;
			}
			const FString Namespace = ClassDesc->Namespace.IsSet() ? ClassDesc->Namespace.GetValue() : FString();
			const asCGlobalProperty* Variable = nullptr;
			for (const asCGlobalProperty* Global : DecodedDefs->GetGlobals())
			{
				if (ClassDesc->StaticClassGlobalVariableName == UTF8_TO_TCHAR(Global->name.AddressOf())
					&& Namespace == UTF8_TO_TCHAR(Global->nameSpace->name.AddressOf()))
				{
					Variable = Global;
					break;
				}
			}
			const asCObjectType* Type = Variable ? CastToObjectType(Variable->type.GetTypeInfo()) : nullptr;
			if (!Type || !Variable->type.IsReadOnly() || Variable->type.IsObjectHandle()
				|| Type->GetTemplateDefinition() != HostGraph->FindType("TSubclassOf") || Type->templateSubTypes.GetLength() != 1
				|| Type->templateSubTypes[0].GetTypeInfo() != HostGraph->FindType("UObject")
				|| Type->size != sizeof(TSubclassOf<UObject>))
			{
				OutError = TEXT("Cached module missing or invalid generated class-value declaration: ") + ClassDesc->StaticClassGlobalVariableName;
				return false;
			}
			ClassValues.Add(Variable->GetStableKey(), std::make_shared<TSubclassOf<UObject>>(nullptr));
		}

		DecodedDefs->AdoptEmittedByteCode(MoveTemp(ByteCode));
		TArray<TUniquePtr<asCDefinitions>> Units;
		Units.Add(MoveTemp(DecodedDefs));
		asCDefinitions* const RegisteredDefinitions = Units[0].Get();

		asCEngineCompileRegistration Registration(ScriptEngine, MoveTemp(ClassValues));
		const TMap<const asCTypeInfo*, int> EmptyTypeIds;
		const TMap<const asCScriptFunction*, int> EmptyFunctionIds;
		const asERegistrationResult Registered = Registration.Register(MoveTemp(Units), EmptyTypeIds, EmptyFunctionIds, OutDeferredByteCodes);
		if (Registered != asERegistrationResult::Succeeded)
		{
			FAngelscriptEngine* OwningEng = FAngelscriptEngine::TryGetByScriptEngine(&ScriptEngine);
			const FString Diag = OwningEng ? OwningEng->FormatDiagnostics() : FString();
			OutError = FString::Printf(TEXT("Cached module Register failed for %s: %d%s%s"),
				*Host.ModuleName, int32(Registered), Diag.IsEmpty() ? TEXT("") : TEXT(" | "), *Diag);
			return false;
		}

		const FTCHARToUTF8 NameUtf8(*Host.ModuleName);
		if (ScriptEngine.GetModule(NameUtf8.Get()))
		{
			OutError = FString::Printf(TEXT("Cached module shell name conflict: %s"), *Host.ModuleName);
			return false;
		}
		asCModule* Shell = asNEW(asCModule)(NameUtf8.Get(), &ScriptEngine);
		if (!Shell)
		{
			OutError = FString::Printf(TEXT("Could not allocate asCModule shell for cached module %s."), *Host.ModuleName);
			return false;
		}
		ScriptEngine.scriptModules.PushLast(Shell);
		ScriptEngine.scriptModulesByName.Add(Shell);
		Host.ScriptModule = Shell;

		for (const TSharedRef<FAngelscriptFunctionDesc>& FunctionDesc : Host.GlobalFunctions)
		{
			asCScriptFunction* Function = ScriptEngine.FindFunction(FunctionDesc->Semantic.StableDeclarationKey);
			if (!Function || Shell->AttachDeclaredGlobalFunction(Function) < 0)
			{
				OutError = FString::Printf(TEXT("Cached module %s failed to attach global function %s."), *Host.ModuleName, *FunctionDesc->FunctionName);
				return false;
			}
			FunctionDesc->ScriptFunction = Function;
		}

		if (!AttachHostDescriptorsToShell(ScriptEngine, Host, OutError))
		{
			return false;
		}

		for (asCTypeInfo* Type : RegisteredDefinitions->GetTypes())
		{
			if (asCObjectType* Object = CastToObjectType(Type);
				Object && Object->IsInterface() && Object->GetDefinitions() == RegisteredDefinitions)
			{
				AttachRegisteredType(*Shell, Object);
			}
		}

		PatchVirtualPathScriptSectionIndices(ScriptEngine, Host, RegisteredDefinitions);

		Host.RuntimeDefinitions = MakeShared<asCDefinitionGraphLease, ESPMode::ThreadSafe>(RegisteredDefinitions->RetainGraph());
		OutDefinitions = RegisteredDefinitions;
		return true;
	}

	bool CommitBuiltModuleCandidate(
		asCScriptEngine& ScriptEngine,
		FAngelscriptModuleDesc& Host,
		FBuiltModuleCandidate& Candidate,
		const bool bReplaceExisting,
		int32& TempNameIndex,
		FString& OutError,
		asCDefinitions*& OutDefinitions,
		const TFunction<void(asEBuilderStage, bool)>& ObserveStage,
		const TFunction<void(const FAngelscriptModuleDesc&, const asCDefinitions&, FBuiltByteCodeCapture&&)>& OnModuleCommitted = {},
		const bool bRetainBuilder = false,
		const bool bEncodeByteCodeForCache = true,
		TArray<asSDeferredByteCodeLink>* OutDeferredByteCodes = nullptr)
	{
		OutDefinitions = nullptr;
		if (ObserveStage)
		{
			for (const TPair<asEBuilderStage, bool>& Observed : Candidate.ObservedStages)
			{
				ObserveStage(Observed.Key, Observed.Value);
			}
		}
		if (Candidate.Builder)
		{
			ForwardBuilderDiagnostics(*Candidate.Builder, Host, ScriptEngine);
		}
		if (!Candidate.bSucceeded)
		{
			OutError = Candidate.Error;
			return false;
		}

		const asCCompileOutput* Output = Candidate.Builder->GetCompileOutput();
		TArray<TUniquePtr<asCDefinitions>> Units;
		Units.Add(MoveTemp(Candidate.Definitions));
		asCModule* Relocated = nullptr;
		FString RelocatedName;
		if (bReplaceExisting)
		{
			Relocated = static_cast<asCModule*>(
				ScriptEngine.GetModule(TCHAR_TO_ANSI(*Host.ModuleName)));
			if (Relocated)
			{
				RelocatedName = UTF8_TO_TCHAR(Relocated->GetName());
				const FString TrashName = FString::Printf(
					TEXT("%s_RELOAD_%d"),
					*Host.ModuleName,
					TempNameIndex++);
				Relocated->SetName(TCHAR_TO_ANSI(*TrashName));
			}
		}
		asCEngineCompileRegistration Registration(ScriptEngine, MoveTemp(Candidate.ClassValues));
		asCDefinitions* const RegisteredDefinitions = Units[0].Get();
		FBuiltByteCodeCapture ByteCodeCapture;
		if (OnModuleCommitted)
		{
			if (const asCByteCodeImage* EmittedBC = RegisteredDefinitions ? RegisteredDefinitions->PeekEmittedByteCode() : nullptr)
			{
				ByteCodeCapture.Requirements = EmittedBC->Requirements;
				if (!bEncodeByteCodeForCache
					|| asCByteCodeImageCodec::Encode(*EmittedBC, ByteCodeCapture.EncodedBytes) == asEByteCodeImageStatus::Succeeded)
				{
					ByteCodeCapture.bValid = true;
				}
			}
			else if (!bEncodeByteCodeForCache)
			{
				ByteCodeCapture.bValid = true;
			}
		}
		const asERegistrationResult Registered =
			Registration.Register(MoveTemp(Units), *Output, OutDeferredByteCodes);
		if (Registered != asERegistrationResult::Succeeded)
		{
			if (Relocated)
			{
				Relocated->SetName(TCHAR_TO_ANSI(*RelocatedName));
			}
			OutError = FString::Printf(
				TEXT("Register failed: %d"),
				int32(Registered));
			return false;
		}
		for (const TSharedRef<FAngelscriptModuleDesc>& OutputModule :
			Output->GetDefinitionOutput().GetModules())
		{
			if (OutputModule->ModuleName != Host.ModuleName || !OutputModule->ScriptModule)
			{
				continue;
			}
			Host.ScriptModule = OutputModule->ScriptModule;
			Host.GlobalFunctions = OutputModule->GlobalFunctions;
			for (const TSharedRef<FAngelscriptDelegateDesc>& Projected : OutputModule->Delegates)
			{
				bool bExists = false;
				for (const TSharedRef<FAngelscriptDelegateDesc>& Existing : Host.Delegates)
				{
					if (Existing->DelegateName != Projected->DelegateName)
					{
						continue;
					}
					bExists = true;
					Existing->bIsDynamic = Projected->bIsDynamic;
					Existing->bIsMulticast = Projected->bIsMulticast;
					if (!Existing->Signature.IsValid())
					{
						Existing->Signature = Projected->Signature;
					}
					break;
				}
				if (!bExists)
				{
					Host.Delegates.Add(Projected);
				}
			}
			break;
		}
		if (Host.ScriptModule == nullptr)
		{
			OutError = FString::Printf(
				TEXT("Module %s received no asCModule shell."),
				*Host.ModuleName);
			return false;
		}
		if (!AttachHostDescriptorsToShell(ScriptEngine, Host, OutError)) return false;
		// Pure script interfaces have no UE reflection descriptor, but still
		// belong to the module that compiled their definition graph.
		for (asCTypeInfo* Type : RegisteredDefinitions->GetTypes())
		{
			if (asCObjectType* Object = CastToObjectType(Type);
				Object && Object->IsInterface() && Object->GetDefinitions() == RegisteredDefinitions)
			{
				AttachRegisteredType(*Host.ScriptModule, Object);
			}
		}
        // The detached Builder groups declarations by module identity. Keep the
        // memory provider's authored source identity on both registered views.
        PatchVirtualPathScriptSectionIndices(ScriptEngine, Host, RegisteredDefinitions);

		Host.RuntimeDefinitions = MakeShared<asCDefinitionGraphLease, ESPMode::ThreadSafe>(RegisteredDefinitions->RetainGraph());
		if (bRetainBuilder && Candidate.Builder)
		{
			Host.StaticJITRetainedBuilder = TSharedPtr<asCBuilder, ESPMode::ThreadSafe>(Candidate.Builder.Release());
		}
		if (OnModuleCommitted && ByteCodeCapture.bValid)
		{
			OnModuleCommitted(Host, *RegisteredDefinitions, MoveTemp(ByteCodeCapture));
		}
		OutDefinitions = RegisteredDefinitions;
		return true;
	}

	static FCriticalSection GEngineTypeContextLock;
	static TMap<const asCScriptEngine*, TSharedPtr<asCTypeContext, ESPMode::ThreadSafe>> GEngineTypeContexts;
	static TMap<const asCScriptEngine*, TMap<FString, asCDefinitions*>> GEnginePublishedScriptSets;

	TSharedPtr<asCTypeContext, ESPMode::ThreadSafe> GetOrCreateEngineTypeContext(
		const asCDefinitions* Graph,
		const asCScriptEngine& ScriptEngine)
	{
		FScopeLock Lock(&GEngineTypeContextLock);
		if (TSharedPtr<asCTypeContext, ESPMode::ThreadSafe>* Existing = GEngineTypeContexts.Find(&ScriptEngine))
		{
			if (Existing->IsValid())
			{
				return *Existing;
			}
		}
		TSharedPtr<asCTypeContext, ESPMode::ThreadSafe> Created = CreateCompilationTypeContext(Graph, ScriptEngine);
		GEngineTypeContexts.Add(&ScriptEngine, Created);
		return Created;
	}

	void RecordPublishedScriptSet(const asCScriptEngine* ScriptEngine, const FString& ModuleName, asCDefinitions* Set)
	{
		if (ScriptEngine == nullptr || ModuleName.IsEmpty() || Set == nullptr || ModuleName.Contains(TEXT("Immediate.")))
		{
			return;
		}
		FScopeLock Lock(&GEngineTypeContextLock);
		GEnginePublishedScriptSets.FindOrAdd(ScriptEngine).Add(ModuleName, Set);
	}

	void RemovePublishedScriptSet(const asCScriptEngine* ScriptEngine, const FString& ModuleName)
	{
		if (ScriptEngine == nullptr || ModuleName.IsEmpty())
		{
			return;
		}
		FScopeLock Lock(&GEngineTypeContextLock);
		if (TMap<FString, asCDefinitions*>* Map = GEnginePublishedScriptSets.Find(ScriptEngine))
		{
			Map->Remove(ModuleName);
		}
	}

	void CollectPublishedScriptSets(
		const asCScriptEngine* ScriptEngine,
		const TSet<FString>& ExcludeModuleNames,
		TArray<asCDefinitions*>& OutSets)
	{
		if (ScriptEngine == nullptr)
		{
			return;
		}
		FScopeLock Lock(&GEngineTypeContextLock);
		if (const TMap<FString, asCDefinitions*>* Map = GEnginePublishedScriptSets.Find(ScriptEngine))
		{
			for (const TPair<FString, asCDefinitions*>& Pair : *Map)
			{
				if (Pair.Value != nullptr && !ExcludeModuleNames.Contains(Pair.Key))
				{
					OutSets.AddUnique(Pair.Value);
				}
			}
		}
	}

	TMap<FString, asCDefinitions*> SnapshotPublishedScriptSets(const asCScriptEngine* ScriptEngine)
	{
		if (ScriptEngine == nullptr)
		{
			return {};
		}
		FScopeLock Lock(&GEngineTypeContextLock);
		if (const TMap<FString, asCDefinitions*>* Map = GEnginePublishedScriptSets.Find(ScriptEngine))
		{
			return *Map;
		}
		return {};
	}

	void RestorePublishedScriptSets(const asCScriptEngine* ScriptEngine, TMap<FString, asCDefinitions*>&& Saved)
	{
		if (ScriptEngine == nullptr)
		{
			return;
		}
		FScopeLock Lock(&GEngineTypeContextLock);
		if (Saved.IsEmpty())
		{
			GEnginePublishedScriptSets.Remove(ScriptEngine);
		}
		else
		{
			GEnginePublishedScriptSets.Add(ScriptEngine, MoveTemp(Saved));
		}
	}

	void ClearEngineTypeContext(const asCScriptEngine* ScriptEngine)
	{
		if (ScriptEngine == nullptr)
		{
			return;
		}
		FScopeLock Lock(&GEngineTypeContextLock);
		GEngineTypeContexts.Remove(ScriptEngine);
		GEnginePublishedScriptSets.Remove(ScriptEngine);
	}

	bool CompileInitialModulesThroughBuilder(
		asCScriptEngine& ScriptEngine,
		const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules,
		const bool bReplaceExisting,
		int32& TempNameIndex,
		FString& OutError,
		FString* OutFailureFilename = nullptr,
        const TFunction<void(const TSharedRef<FAngelscriptModuleDesc>&,asEBuilderStage,bool)>& ObserveStage = {},
		TConstArrayView<asCDefinitions*> InitialAttachedScriptSets = {},
		const TFunction<void(const FAngelscriptModuleDesc&, const asCDefinitions&, FBuiltByteCodeCapture&&)>& OnModuleCommitted = {},
		TArray<asCDefinitions*>* OutAttachedScriptSets = nullptr,
		TSharedPtr<asCTypeContext, ESPMode::ThreadSafe> SharedTypeContext = nullptr,
		const bool bRetainBuildersForStaticJIT = false,
		const bool bEncodeByteCodeForCache = true,
		const TSet<const asCDefinitions*>* ExcludedScriptSets = nullptr)
	{
		TArray<TSharedRef<FAngelscriptModuleDesc>> Pending;
		TSet<FString> SeenNames;
		for (const TSharedRef<FAngelscriptModuleDesc>& Module : Modules)
		{
			if (Module->bLoadedPrecompiledCode || Module->ScriptModule != nullptr)
			{
				continue;
			}
			if (Module->ModuleName.IsEmpty())
			{
				OutError = TEXT("Initial Builder join requires ModuleName.");
				return false;
			}
			if (SeenNames.Contains(Module->ModuleName))
			{
				OutError = FString::Printf(
					TEXT("Duplicate module %s"),
					*Module->ModuleName);
				return false;
			}
			SeenNames.Add(Module->ModuleName);
			Pending.Add(Module);
		}
		if (Pending.IsEmpty())
		{
			return true;
		}

		FString HostDiagnostic;
		if (!FAngelscriptBind::EnsureSharedDefinitionsCollection(HostDiagnostic))
		{
			OutError = HostDiagnostic.IsEmpty()
				? TEXT("Process host capture failed.")
				: HostDiagnostic;
			return false;
		}
		const UE::Angelscript::Private::FAngelscriptBindCollection* Host =
			FAngelscriptBind::GetSharedDefinitionsCollection();
		const asCDefinitions* Graph = Host ? Host->GetSharedDefinitions() : nullptr;
		if (!Graph || Graph->GetState() != asEDefinitionState::Frozen)
		{
			OutError = TEXT("HostProcess graph is not frozen.");
			return false;
		}
		FAngelscriptEngine* OwningEngine = FAngelscriptEngine::TryGetByScriptEngine(&ScriptEngine);
		if (OwningEngine == nullptr)
		{
			OwningEngine = FAngelscriptEngine::TryGetCurrentEngine();
		}
		if (FAngelscriptTypeDatabase* TypeDatabase = OwningEngine ? OwningEngine->GetTypeDatabase() : nullptr)
		{
			if (!TypeDatabase->TypesByAngelscriptName.Contains(TEXT("int")))
			{
				FAngelscriptType::Register(*TypeDatabase, MakeShared<FIntType>());
			}
		}

		// Deterministic lexical ordering by ModuleName.
		Pending.Sort([](const auto& Left, const auto& Right)
		{
			return Left->ModuleName.Compare(Right->ModuleName, ESearchCase::CaseSensitive) < 0;
		});

		const auto TypeContext = SharedTypeContext.IsValid() ? SharedTypeContext : GetOrCreateEngineTypeContext(Graph, ScriptEngine);
		const int32 TotalWorkers = FAngelscriptThreadingPolicy::ResolveCompilerWorkerCount();
		TArray<asCDefinitions*> AttachedScriptSets;
		AttachedScriptSets.Append(InitialAttachedScriptSets.GetData(), InitialAttachedScriptSets.Num());

		TUniquePtr<asCSharedSymbolIndex> SharedSymbolIndex;
		bool bSharedIndexReady = false;
		if (TypeContext.IsValid() && Graph != nullptr)
		{
			SharedSymbolIndex = MakeUnique<asCSharedSymbolIndex>(TypeContext.ToSharedRef());
			bSharedIndexReady = SharedSymbolIndex->SetHostDefinitions(const_cast<asCDefinitions*>(Graph))
				&& SharedSymbolIndex->AppendDefinitionsBatch(InitialAttachedScriptSets, ExcludedScriptSets);
		}

		const bool bIncludeJITInstructions =
			ScriptEngine.GetEngineProperty(asEP_INCLUDE_JIT_INSTRUCTIONS) != 0;

		const TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> InitialSnapshot =
			bSharedIndexReady
				? TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe>(SharedSymbolIndex->FreezeSnapshot())
				: nullptr;

		FAngelscriptEngine* OwnerEngine = FAngelscriptEngine::TryGetByScriptEngine(&ScriptEngine);
		const FAngelscriptPreprocessorContext PreprocessorContext =
			(OwnerEngine != nullptr && FAngelscriptEngine::TryGetCurrentEngine() != OwnerEngine)
				? FAngelscriptPreprocessorContext::CreateFromEngine(*OwnerEngine)
				: FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();
		const TMap<FString, bool> PreprocessorFlagMap =
			FAngelscriptSinglePassASTLowering::BuildPreprocessorFlagMap(PreprocessorContext);

		// Single-module fast path: no sibling cross-module dependencies exist, so run the
		// single-phase Builder directly (avoids two-phase snapshot overhead and preserves
		// exact single-module stage-failure observability).
		if (Pending.Num() == 1)
		{
			FBuiltModuleCandidate SingleCandidate;
			BuildModuleCandidateThroughBuilder(
				*Pending[0],
				Graph,
				TypeContext,
				AttachedScriptSets,
				TotalWorkers,
				bIncludeJITInstructions,
				SingleCandidate,
				InitialSnapshot,
				&PreprocessorContext,
				OwnerEngine);
			asCDefinitions* CompiledDefinitions = nullptr;
			if (!CommitBuiltModuleCandidate(
				ScriptEngine,
				*Pending[0],
				SingleCandidate,
				bReplaceExisting,
				TempNameIndex,
				OutError,
				CompiledDefinitions,
				[&](asEBuilderStage Stage, bool bSucceeded)
				{
					if (ObserveStage)
					{
						ObserveStage(Pending[0], Stage, bSucceeded);
					}
				},
				OnModuleCommitted,
				bRetainBuildersForStaticJIT,
				bEncodeByteCodeForCache))
			{
				if (OutFailureFilename && !Pending[0]->Code.IsEmpty())
				{
					*OutFailureFilename = Pending[0]->Code[0].AbsoluteFilename;
				}
				return false;
			}
			AttachedScriptSets.AddUnique(CompiledDefinitions);
			RecordPublishedScriptSet(&ScriptEngine, Pending[0]->ModuleName, CompiledDefinitions);
			if (OutAttachedScriptSets)
			{
				*OutAttachedScriptSets = MoveTemp(AttachedScriptSets);
			}
			return true;
		}

		// =====================================================================
		// 3-Barrier Two-Phase Parallel Pipeline
		//   Phase 1A (Parallel): SourceReady -> DeclarationsCollected for ALL modules
		//   Phase 1B (Minimal AST declaration-type waves): DeclarationsResolved ->
		//       DefinitionsBuilt -> LayoutsFinalized -> UE Rebase -> DefinitionsFrozen
		//   Phase 2  (100% Parallel across ALL modules, zero wave barriers):
		//       RefreshSharedSymbolIndex(FullSnapshot) -> BodiesAnalyzed ->
		//       ASTVerified -> ByteCodeEmitted
		// =====================================================================
		TArray<FBuiltModuleCandidate> Candidates;
		Candidates.SetNum(Pending.Num());

		auto RunObservedStage = [](FBuiltModuleCandidate& Candidate, asEBuilderStage Stage) -> bool
		{
			asCBuilder& Builder = *Candidate.Builder;
			const bool bSucceeded = Builder.RunThrough(Stage);
			if (const auto* Result = Builder.GetStageResult(Stage))
			{
				Candidate.ObservedStages.Emplace(Stage, Result->Succeeded);
			}
			if (!bSucceeded)
			{
				Candidate.Error = BuilderFailure(Builder);
			}
			return bSucceeded;
		};

		// Barrier 1: Phase 1A — parallel lex + preprocess + declaration AST collection for ALL modules.
		const int32 InnerWorkers = Pending.Num() == 1 ? TotalWorkers : 1;
		auto RunPhase1AOne = [&](int32 Index)
		{
			FBuiltModuleCandidate& Candidate = Candidates[Index];
			if (!CreateModuleCandidateBuilder(
				*Pending[Index],
				Graph,
				TypeContext,
				AttachedScriptSets,
				InnerWorkers,
				bIncludeJITInstructions,
				/*bTwoPhaseDeclarationFirst=*/ bSharedIndexReady,
				Candidate,
				InitialSnapshot,
				&PreprocessorFlagMap))
			{
				return;
			}
			if (!RunObservedStage(Candidate, asEBuilderStage::SourceReady)) return;
			RunObservedStage(Candidate, asEBuilderStage::DeclarationsCollected);
		};
		if (TotalWorkers > 1 && Pending.Num() > 1)
		{
			ParallelFor(Pending.Num(), RunPhase1AOne, EParallelForFlags::Unbalanced);
		}
		else
		{
			for (int32 Index = 0; Index < Pending.Num(); ++Index)
			{
				RunPhase1AOne(Index);
			}
		}

		// Check Phase 1A failures deterministically in lexical order.
		for (int32 Index = 0; Index < Pending.Num(); ++Index)
		{
			if (!Candidates[Index].Error.IsEmpty()
				|| !Candidates[Index].Builder
				|| Candidates[Index].Builder->GetStage() != asEBuilderStage::DeclarationsCollected)
			{
				if (Candidates[Index].Builder)
				{
					ForwardBuilderDiagnostics(*Candidates[Index].Builder, *Pending[Index], ScriptEngine);
				}
				if (ObserveStage)
				{
					for (const TPair<asEBuilderStage, bool>& Observed : Candidates[Index].ObservedStages)
					{
						ObserveStage(Pending[Index], Observed.Key, Observed.Value);
					}
				}
				if (FAngelscriptCompilationEvents::HasListeners())
				{
					FAngelscriptCompilationEvent Event;
					Event.Type = EAngelscriptCompilationEventType::PreprocessPostProcessCode;
					Event.Phase = TEXT("Preprocess.PostProcessCode");
					Event.bSucceeded = false;
					Event.bFailed = true;
					Event.PreprocessorSummary.Stage = EAngelscriptPreprocessorSummaryStage::PostProcessCode;
					Event.PreprocessorSummary.bSucceeded = false;
					Event.PreprocessorSummary.bHasError = true;
					for (const TSharedRef<FAngelscriptModuleDesc>& PendingMod : Pending)
					{
						if (!PendingMod->bNeedsSinglePassLowering)
						{
							continue;
						}
						FAngelscriptPreprocessorFileSummary FileSummary;
						FileSummary.ModuleName = PendingMod->ModuleName;
						if (!PendingMod->Code.IsEmpty())
						{
							FileSummary.RelativeFilename = PendingMod->Code[0].RelativeFilename;
							FileSummary.AbsoluteFilename = !PendingMod->Code[0].AbsoluteFilename.IsEmpty()
								? PendingMod->Code[0].AbsoluteFilename : PendingMod->Code[0].VirtualPath;
							FileSummary.ProcessedCodeCharacterCount = PendingMod->Code[0].PrebuiltUtf8Source.IsValid()
								? PendingMod->Code[0].PrebuiltUtf8Source->SourceText.Len()
								: PendingMod->Code[0].Code.Len();
						}
						Event.PreprocessorSummary.ProcessedCodeCharacterCount += FileSummary.ProcessedCodeCharacterCount;
						Event.PreprocessorSummary.Files.Add(MoveTemp(FileSummary));
					}
					Event.PreprocessorSummary.FileCount = Event.PreprocessorSummary.Files.Num();
					Event.PreprocessorSummary.ModuleCount = Event.PreprocessorSummary.Files.Num();
					if (Event.PreprocessorSummary.FileCount > 0)
					{
						FAngelscriptCompilationEvents::Broadcast(Event);
					}
				}
				OutError = Candidates[Index].Error.IsEmpty() ? TEXT("Phase 1A declaration collection failed.") : Candidates[Index].Error;
				if (OutFailureFilename && !Pending[Index]->Code.IsEmpty())
				{
					*OutFailureFilename = Pending[Index]->Code[0].AbsoluteFilename;
				}
				return false;
			}
		}

		// Single-pass AST lowering and UE descriptor projection across all raw-source modules
		// right after DeclarationsCollected and before building the AST dependency graph.
		TArray<FAngelscriptSinglePassModuleUnit> SinglePassUnits;
		for (int32 Index = 0; Index < Pending.Num(); ++Index)
		{
			if (Pending[Index]->bNeedsSinglePassLowering)
			{
				FAngelscriptSinglePassModuleUnit& Unit = SinglePassUnits.AddDefaulted_GetRef();
				Unit.Module = &Pending[Index].Get();
				Unit.Builder = Candidates[Index].Builder.Get();
				if (!Pending[Index]->Code.IsEmpty())
				{
					Unit.RelativeFilename = !Pending[Index]->Code[0].RelativeFilename.IsEmpty()
						? Pending[Index]->Code[0].RelativeFilename : Pending[Index]->Code[0].VirtualPath;
					Unit.AbsoluteFilename = !Pending[Index]->Code[0].AbsoluteFilename.IsEmpty()
						? Pending[Index]->Code[0].AbsoluteFilename : Pending[Index]->Code[0].VirtualPath;
				}
			}
		}
		if (!SinglePassUnits.IsEmpty())
		{
			if (!FAngelscriptSinglePassASTLowering::LowerAndProjectBatch(
				PreprocessorContext, OwnerEngine, SinglePassUnits, OutError, OutFailureFilename))
			{
				const FString RawReason = OutError.IsEmpty() ? TEXT("Single-pass AST lowering failed.") : OutError;
				if (OutFailureFilename && !OutFailureFilename->IsEmpty())
				{
					OutError = FString::Printf(TEXT("Preprocess failed: %s: %s"), **OutFailureFilename, *RawReason);
				}
				else
				{
					OutError = FString::Printf(TEXT("Preprocess failed: %s"), *RawReason);
				}
				return false;
			}
			for (FAngelscriptSinglePassModuleUnit& Unit : SinglePassUnits)
			{
				Unit.Module->bNeedsSinglePassLowering = false;
			}
		}

		// Build exact AST declaration-type dependency graph (replacing the old ad-hoc text scan).
		TMap<FString, int32> ModuleIndices;
		TMap<FString, int32> TypeOwners;
		TMap<FString, int32> ConstOwners;
		auto RegisterOwner = [](TMap<FString, int32>& Map, const FString& Name, int32 OwnerIdx)
		{
			if (Name.IsEmpty()) return;
			if (int32* Prev = Map.Find(Name))
			{
				if (*Prev != OwnerIdx) *Prev = INDEX_NONE;
			}
			else
			{
				Map.Add(Name, OwnerIdx);
			}
		};
		for (int32 Index = 0; Index < Pending.Num(); ++Index)
		{
			ModuleIndices.Add(Pending[Index]->ModuleName, Index);
			const asCCompilationSession* Session = Candidates[Index].Builder->GetCompilationSession();
			const asCTranslationUnitDecl* TU = Session ? Session->GetTranslationUnit() : nullptr;
			if (!TU) continue;
			TFunction<void(const asCDeclContext&, const FString&)> CollectDeclaredSymbols =
				[&](const asCDeclContext& Ctx, const FString& Scope)
			{
				for (const asCDecl* Decl : Ctx.GetDecls())
				{
					if (const auto* Ns = dyn_cast<asCNamespaceDecl>(Decl))
					{
						const FString NextScope = Scope.IsEmpty() ? Ns->GetName() : (Scope + TEXT("::") + Ns->GetName());
						CollectDeclaredSymbols(*Ns, NextScope);
					}
					else if (const auto* Rec = dyn_cast<asCRecordDecl>(Decl))
					{
						const FString QName = Scope.IsEmpty() ? Rec->GetName() : (Scope + TEXT("::") + Rec->GetName());
						RegisterOwner(TypeOwners, Rec->GetName(), Index);
						RegisterOwner(TypeOwners, QName, Index);
						RegisterOwner(ConstOwners, Rec->GetName(), Index);
						RegisterOwner(ConstOwners, QName, Index);
						CollectDeclaredSymbols(*Rec, QName);
					}
					else if (const auto* Callable = dyn_cast<asCCallableTypeDecl>(Decl))
					{
						const FString QName = Scope.IsEmpty() ? Callable->GetName() : (Scope + TEXT("::") + Callable->GetName());
						RegisterOwner(TypeOwners, Callable->GetName(), Index);
						RegisterOwner(TypeOwners, QName, Index);
					}
					else if (const auto* Alias = dyn_cast<asCTypeAliasDecl>(Decl))
					{
						const FString QName = Scope.IsEmpty() ? Alias->GetName() : (Scope + TEXT("::") + Alias->GetName());
						RegisterOwner(TypeOwners, Alias->GetName(), Index);
						RegisterOwner(TypeOwners, QName, Index);
					}
					else if (const auto* EnumConst = dyn_cast<asCEnumConstantDecl>(Decl))
					{
						const FString QName = Scope.IsEmpty() ? EnumConst->GetName() : (Scope + TEXT("::") + EnumConst->GetName());
						RegisterOwner(ConstOwners, EnumConst->GetName(), Index);
						RegisterOwner(ConstOwners, QName, Index);
					}
					else if (const auto* Var = dyn_cast<asCVarDecl>(Decl))
					{
						if (Var->GetTypeSyntax().bConst)
						{
							const FString QName = Scope.IsEmpty() ? Var->GetName() : (Scope + TEXT("::") + Var->GetName());
							RegisterOwner(ConstOwners, Var->GetName(), Index);
							RegisterOwner(ConstOwners, QName, Index);
						}
					}
				}
			};
			CollectDeclaredSymbols(*TU, FString());
		}

		TArray<TSet<int32>> StrictLayoutDeps;
		TArray<TSet<int32>> DeclTypeDeps;
		StrictLayoutDeps.SetNum(Pending.Num());
		DeclTypeDeps.SetNum(Pending.Num());

		auto ResolveTypeOwner = [&](const FString& RawName, const FString& Scope) -> int32
		{
			if (RawName.IsEmpty()) return INDEX_NONE;
			if (!Scope.IsEmpty() && !RawName.Contains(TEXT("::")))
			{
				if (const int32* Found = TypeOwners.Find(Scope + TEXT("::") + RawName))
				{
					if (*Found != INDEX_NONE) return *Found;
				}
			}
			if (const int32* Found = TypeOwners.Find(RawName))
			{
				return *Found;
			}
			const int32 ColonIdx = RawName.Find(TEXT("::"), ESearchCase::CaseSensitive, ESearchDir::FromEnd);
			if (ColonIdx != INDEX_NONE && ColonIdx + 2 < RawName.Len())
			{
				if (const int32* Found = TypeOwners.Find(RawName.Mid(ColonIdx + 2)))
				{
					return *Found;
				}
			}
			return INDEX_NONE;
		};

		for (int32 Index = 0; Index < Pending.Num(); ++Index)
		{
			for (const FString& Import : Pending[Index]->ImportedModules)
			{
				if (const int32* Owner = ModuleIndices.Find(Import); Owner && *Owner != Index)
				{
					DeclTypeDeps[Index].Add(*Owner);
				}
			}
			const asCCompilationSession* Session = Candidates[Index].Builder->GetCompilationSession();
			const asCTranslationUnitDecl* TU = Session ? Session->GetTranslationUnit() : nullptr;
			if (!TU) continue;

			const TConstArrayView<asSDirectiveProcessResult> Preprocessed = Candidates[Index].Builder->GetPreprocessedSources();

			TFunction<void(const asSTypeSyntax&, const FString&, bool)> RecordTypeSyntax =
				[&](const asSTypeSyntax& Syntax, const FString& Scope, bool bStrictLayout)
			{
				if (!Syntax.IsValid()) return;
				const FString QName = Syntax.GetQualifiedName();
				const int32 Owner = ResolveTypeOwner(QName, Scope);
				if (Owner != INDEX_NONE && Owner != Index)
				{
					DeclTypeDeps[Index].Add(Owner);
					if (bStrictLayout && !Syntax.bHandle && Syntax.Reference == asETypeReferenceDirection::None)
					{
						StrictLayoutDeps[Index].Add(Owner);
					}
				}
				for (const asSTypeSyntax& Arg : Syntax.GenericArguments)
				{
					// Generic arguments (e.g. TArray<S>) need the type's definition in Phase 1B,
					// but container storage is heap-allocated so it is not a direct value-layout cycle.
					RecordTypeSyntax(Arg, Scope, /*bStrictLayout=*/ false);
				}
			};

			auto RecordInitializerConstTokens = [&](const asCSourceRange& Range)
			{
				if (!Range.IsOrdered()) return;
				for (const asSDirectiveProcessResult& Source : Preprocessed)
				{
					if (Source.SnapshotID != Range.Begin.SnapshotID) continue;
					for (const asCToken& Tok : Source.ActiveTokens)
					{
						if (Tok.Kind == asETokenKind::Identifier
							&& Tok.Range.Begin.FileID == Range.Begin.FileID
							&& Tok.Range.Begin.ByteOffset >= Range.Begin.ByteOffset
							&& Tok.Range.End.ByteOffset <= Range.End.ByteOffset)
						{
							TConstArrayView<uint8> Bytes;
							asCSourceManager SrcMgr(Session->GetASTContext().GetSources());
							if (SrcMgr.TryGetBytes(Tok.Range, Bytes) && !Bytes.IsEmpty())
							{
								const FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
								const FString Ident = FString::ConstructFromPtrSize(Conv.Get(), Conv.Length());
								if (const int32* Owner = ConstOwners.Find(Ident); Owner && *Owner != INDEX_NONE && *Owner != Index)
								{
									DeclTypeDeps[Index].Add(*Owner);
								}
							}
						}
					}
				}
			};

			TFunction<void(const asCDeclContext&, const FString&, bool)> CollectDeclEdges =
				[&](const asCDeclContext& Ctx, const FString& Scope, bool bInsideRecord)
			{
				for (const asCDecl* Decl : Ctx.GetDecls())
				{
					if (const auto* Ns = dyn_cast<asCNamespaceDecl>(Decl))
					{
						const FString NextScope = Scope.IsEmpty() ? Ns->GetName() : (Scope + TEXT("::") + Ns->GetName());
						CollectDeclEdges(*Ns, NextScope, false);
					}
					else if (const auto* Rec = dyn_cast<asCRecordDecl>(Decl))
					{
						for (const FString& BaseName : Rec->GetUnresolvedBases())
						{
							const int32 Owner = ResolveTypeOwner(BaseName, Scope);
							if (Owner != INDEX_NONE && Owner != Index)
							{
								StrictLayoutDeps[Index].Add(Owner);
								DeclTypeDeps[Index].Add(Owner);
							}
						}
						const FString NextScope = Scope.IsEmpty() ? Rec->GetName() : (Scope + TEXT("::") + Rec->GetName());
						CollectDeclEdges(*Rec, NextScope, true);
					}
					else if (const auto* Var = dyn_cast<asCVarDecl>(Decl))
					{
						const bool bStrictField = bInsideRecord
							&& !Var->GetTypeSyntax().bHandle
							&& Var->GetTypeSyntax().Reference == asETypeReferenceDirection::None;
						RecordTypeSyntax(Var->GetTypeSyntax(), Scope, bStrictField);
						if (!bInsideRecord && Var->HasDeferredInitializer())
						{
							const auto& Syn = Var->GetTypeSyntax();
							const bool bAuto = Syn.NameParts.Num() == 1 && Syn.NameParts[0] == TEXT("auto");
							if (Syn.bConst || bAuto)
							{
								RecordInitializerConstTokens(Var->GetDeferredInitializerRange());
							}
						}
					}
					else if (const auto* Fn = dyn_cast<asCFunctionDecl>(Decl))
					{
						RecordTypeSyntax(Fn->GetReturnTypeSyntax(), Scope, false);
						for (const asCVarDecl* Param : Fn->GetParameters())
						{
							if (Param) RecordTypeSyntax(Param->GetTypeSyntax(), Scope, false);
						}
					}
					else if (const auto* Callable = dyn_cast<asCCallableTypeDecl>(Decl))
					{
						RecordTypeSyntax(Callable->GetReturnTypeSyntax(), Scope, false);
						for (const asCVarDecl* Param : Callable->GetParameters())
						{
							if (Param) RecordTypeSyntax(Param->GetTypeSyntax(), Scope, false);
						}
					}
					else if (const auto* Alias = dyn_cast<asCTypeAliasDecl>(Decl))
					{
						RecordTypeSyntax(Alias->GetTypeSyntax(), Scope, false);
					}
					else if (const auto* EnumConst = dyn_cast<asCEnumConstantDecl>(Decl))
					{
						if (EnumConst->HasDeferredInitializer())
						{
							RecordInitializerConstTokens(EnumConst->GetDeferredInitializerRange());
						}
					}
				}
			};
			CollectDeclEdges(*TU, FString(), false);
		}

		// Validate strict layout/inheritance acyclicity (true cyclic inheritance or value-member cycles).
		{
			TSet<int32> LayoutDone;
			while (LayoutDone.Num() < Pending.Num())
			{
				bool bProgress = false;
				for (int32 Index = 0; Index < Pending.Num(); ++Index)
				{
					if (LayoutDone.Contains(Index)) continue;
					bool bReady = true;
					for (int32 Dep : StrictLayoutDeps[Index])
					{
						if (!LayoutDone.Contains(Dep)) { bReady = false; break; }
					}
					if (bReady)
					{
						LayoutDone.Add(Index);
						bProgress = true;
					}
				}
				if (!bProgress)
				{
					OutError = TEXT("Cyclic script inheritance or by-value struct layout dependency.");
					for (int32 Index = 0; Index < Pending.Num(); ++Index)
					{
						if (!LayoutDone.Contains(Index))
						{
							OutError += TEXT(" ") + Pending[Index]->ModuleName;
							if (OutFailureFilename && OutFailureFilename->IsEmpty() && !Pending[Index]->Code.IsEmpty())
							{
								*OutFailureFilename = Pending[Index]->Code[0].AbsoluteFilename;
							}
						}
					}
					return false;
				}
			}
		}

		// Partition Phase 1B into minimal AST declaration-type waves.
		TArray<TArray<int32>> DeclWaves;
		{
			TSet<int32> Placed;
			while (Placed.Num() < Pending.Num())
			{
				TArray<int32> Wave;
				for (int32 Index = 0; Index < Pending.Num(); ++Index)
				{
					if (Placed.Contains(Index)) continue;
					bool bReady = true;
					for (int32 Dep : DeclTypeDeps[Index])
					{
						if (!Placed.Contains(Dep)) { bReady = false; break; }
					}
					if (bReady) Wave.Add(Index);
				}
				if (Wave.IsEmpty())
				{
					// Non-strict declaration-signature cycle (e.g. mutual handle fields):
					// break deterministically by picking remaining modules whose strict layout deps are satisfied.
					for (int32 Index = 0; Index < Pending.Num(); ++Index)
					{
						if (Placed.Contains(Index)) continue;
						bool bStrictReady = true;
						for (int32 Dep : StrictLayoutDeps[Index])
						{
							if (!Placed.Contains(Dep)) { bStrictReady = false; break; }
						}
						if (bStrictReady) Wave.Add(Index);
					}
					if (Wave.IsEmpty())
					{
						for (int32 Index = 0; Index < Pending.Num(); ++Index)
						{
							if (!Placed.Contains(Index)) Wave.Add(Index);
						}
					}
				}
				for (int32 Index : Wave) Placed.Add(Index);
				DeclWaves.Add(MoveTemp(Wave));
			}
		}

		// Barrier 2: Phase 1B — DeclarationsResolved -> DefinitionsBuilt -> LayoutsFinalized -> UE Rebase -> DefinitionsFrozen.
		if (bSharedIndexReady)
		{
			for (const TArray<int32>& DeclWave : DeclWaves)
			{
				const TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> DeclSnapshot(
					SharedSymbolIndex->FreezeSnapshot());
				auto RunPhase1BOne = [&](int32 Slot)
				{
					const int32 ModIdx = DeclWave[Slot];
					FBuiltModuleCandidate& Candidate = Candidates[ModIdx];
					asCBuilder& Builder = *Candidate.Builder;
					if (!Builder.RefreshSharedSymbolIndex(DeclSnapshot))
					{
						Candidate.Error = TEXT("Phase 1B RefreshSharedSymbolIndex failed.");
						return;
					}
					if (!RunObservedStage(Candidate, asEBuilderStage::DefinitionsBuilt)) return;
					if (!RunObservedStage(Candidate, asEBuilderStage::LayoutsFinalized)) return;
					RebaseDefinitionsForUnreal(Builder.GetDefinitions(), *Pending[ModIdx]);
					if (!Builder.RunStage(asEBuilderStage::DefinitionsFrozen))
					{
						Candidate.Error = BuilderFailure(Builder);
						return;
					}
				};
				if (TotalWorkers > 1 && DeclWave.Num() > 1)
				{
					ParallelFor(DeclWave.Num(), RunPhase1BOne, EParallelForFlags::Unbalanced);
				}
				else
				{
					for (int32 Slot = 0; Slot < DeclWave.Num(); ++Slot)
					{
						RunPhase1BOne(Slot);
					}
				}

				TArray<asCDefinitions*> WaveFrozenDefs;
				WaveFrozenDefs.Reserve(DeclWave.Num());
				for (int32 Slot = 0; Slot < DeclWave.Num(); ++Slot)
				{
					const int32 ModIdx = DeclWave[Slot];
					FBuiltModuleCandidate& Candidate = Candidates[ModIdx];
					if (!Candidate.Error.IsEmpty() || Candidate.Builder->GetStage() != asEBuilderStage::DefinitionsFrozen)
					{
						ForwardBuilderDiagnostics(*Candidate.Builder, *Pending[ModIdx], ScriptEngine);
						if (ObserveStage)
						{
							for (const TPair<asEBuilderStage, bool>& Observed : Candidate.ObservedStages)
							{
								ObserveStage(Pending[ModIdx], Observed.Key, Observed.Value);
							}
						}
						OutError = Candidate.Error.IsEmpty() ? TEXT("Phase 1B declaration freeze failed.") : Candidate.Error;
						if (OutFailureFilename && !Pending[ModIdx]->Code.IsEmpty())
						{
							*OutFailureFilename = Pending[ModIdx]->Code[0].AbsoluteFilename;
						}
						return false;
					}
					if (asCDefinitions* Defs = Candidate.Builder->GetDefinitions())
					{
						WaveFrozenDefs.Add(Defs);
					}
				}
				if (!WaveFrozenDefs.IsEmpty() && !SharedSymbolIndex->AppendDefinitionsBatch(WaveFrozenDefs))
				{
					OutError = TEXT("Failed to append Phase 1B frozen definitions to SharedSymbolIndex.");
					return false;
				}
			}

			// Barrier 3: Phase 2 — 100% parallel BodiesAnalyzed -> ASTVerified -> ByteCodeEmitted across ALL modules!
			const TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> FullSnapshot(
				SharedSymbolIndex->FreezeSnapshot());
			auto RunPhase2One = [&](int32 Index)
			{
				FBuiltModuleCandidate& Candidate = Candidates[Index];
				asCBuilder& Builder = *Candidate.Builder;
				if (!Builder.RefreshSharedSymbolIndex(FullSnapshot))
				{
					Candidate.Error = TEXT("Phase 2 RefreshSharedSymbolIndex failed.");
					return;
				}
				if (!RunObservedStage(Candidate, asEBuilderStage::ByteCodeEmitted))
				{
					return;
				}
				FinalizeCandidateAfterEmit(*Pending[Index], Graph, Candidate);
			};
			if (TotalWorkers > 1 && Pending.Num() > 1)
			{
				ParallelFor(Pending.Num(), RunPhase2One, EParallelForFlags::Unbalanced);
			}
			else
			{
				for (int32 Index = 0; Index < Pending.Num(); ++Index)
				{
					RunPhase2One(Index);
				}
			}

			// Commit ALL modules in deterministic Phase 1B topological wave order on the
			// calling thread: Pass 1 registers all definitions (guaranteeing every Set's
			// declaration dependencies are registered before it), then Pass 2 links all
			// bytecode images (supporting reverse-alphabetical and mutual A <-> B calls).
			TArray<asSDeferredByteCodeLink> DeferredByteCodes;
			TArray<int32> DeferredByteCodeModuleIndices;
			DeferredByteCodes.Reserve(Pending.Num());
			DeferredByteCodeModuleIndices.Reserve(Pending.Num());
			for (const TArray<int32>& DeclWave : DeclWaves)
			{
				for (int32 Index : DeclWave)
				{
					const TSharedRef<FAngelscriptModuleDesc>& Module = Pending[Index];
					asCDefinitions* CompiledDefinitions = nullptr;
					if (!CommitBuiltModuleCandidate(
						ScriptEngine,
						*Module,
						Candidates[Index],
						bReplaceExisting,
						TempNameIndex,
						OutError,
						CompiledDefinitions,
						[&](asEBuilderStage Stage, bool bSucceeded)
						{
							if (ObserveStage)
							{
								ObserveStage(Module, Stage, bSucceeded);
							}
						},
						OnModuleCommitted,
						bRetainBuildersForStaticJIT,
						bEncodeByteCodeForCache,
						&DeferredByteCodes))
					{
						if (OutFailureFilename && !Module->Code.IsEmpty())
						{
							*OutFailureFilename = Module->Code[0].AbsoluteFilename;
						}
						return false;
					}
					while (DeferredByteCodeModuleIndices.Num() < DeferredByteCodes.Num())
					{
						DeferredByteCodeModuleIndices.Add(Index);
					}
					AttachedScriptSets.AddUnique(CompiledDefinitions);
					RecordPublishedScriptSet(&ScriptEngine, Module->ModuleName, CompiledDefinitions);
				}
			}
			for (int32 LinkIdx = 0; LinkIdx < DeferredByteCodes.Num(); ++LinkIdx)
			{
				const int32 ModIdx = DeferredByteCodeModuleIndices.IsValidIndex(LinkIdx) ? DeferredByteCodeModuleIndices[LinkIdx] : 0;
				const asERegistrationResult LinkResult = asCEngineCompileRegistration::LinkDeferredByteCode(
					ScriptEngine, MoveTemp(DeferredByteCodes[LinkIdx]));
				if (LinkResult != asERegistrationResult::Succeeded)
				{
					OutError = FString::Printf(TEXT("Deferred bytecode link failed for %s: %d"),
						*Pending[ModIdx]->ModuleName, int32(LinkResult));
					if (OutFailureFilename && !Pending[ModIdx]->Code.IsEmpty())
					{
						*OutFailureFilename = Pending[ModIdx]->Code[0].AbsoluteFilename;
					}
					return false;
				}
				PatchVirtualPathScriptSectionIndices(ScriptEngine, *Pending[ModIdx], ScriptSetFromHost(*Pending[ModIdx]));
			}
		}
		else
		{
			// Fallback when SharedSymbolIndex is unavailable: sequential waves through single-phase builder.
			for (const TArray<int32>& Wave : DeclWaves)
			{
				for (int32 ModIdx : Wave)
				{
					const TSharedRef<FAngelscriptModuleDesc>& Module = Pending[ModIdx];
					BuildModuleCandidateThroughBuilder(
						*Module, Graph, TypeContext, AttachedScriptSets, TotalWorkers, bIncludeJITInstructions, Candidates[ModIdx]);
					asCDefinitions* CompiledDefinitions = nullptr;
					if (!CommitBuiltModuleCandidate(
						ScriptEngine, *Module, Candidates[ModIdx], bReplaceExisting, TempNameIndex, OutError, CompiledDefinitions,
						[&](asEBuilderStage Stage, bool bSucceeded) { if (ObserveStage) ObserveStage(Module, Stage, bSucceeded); },
						OnModuleCommitted, bRetainBuildersForStaticJIT, bEncodeByteCodeForCache))
					{
						if (OutFailureFilename && !Module->Code.IsEmpty()) *OutFailureFilename = Module->Code[0].AbsoluteFilename;
						return false;
					}
					AttachedScriptSets.AddUnique(CompiledDefinitions);
					RecordPublishedScriptSet(&ScriptEngine, Module->ModuleName, CompiledDefinitions);
				}
			}
		}
		if (OutAttachedScriptSets)
		{
			*OutAttachedScriptSets = MoveTemp(AttachedScriptSets);
		}
		return true;
	}
}

static TArray<FAngelscriptEngine*> GAngelscriptEngineContextStack;
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
static thread_local int32 GAngelscriptEngineResolutionSuppressionDepthForTesting = 0;
#endif
static TArray<FName> GLegacyStaticNames;
static TMap<FName, int32> GLegacyStaticNamesByIndex;
static int32 GAngelscriptPackageRefCount = 0;
FAngelscriptEngine::FAngelscriptDebugStack* GAngelscriptStack = nullptr;
// GAngelscriptEngine removed — engine resolution now uses FAngelscriptEngineContextStack
static bool GAngelscriptLineReentry = false;

namespace AngelscriptStaticTypeInfo_Private
{
	static TArray<FAngelscriptStaticTypeInfoClearer>& GetClearers()
	{
		static TArray<FAngelscriptStaticTypeInfoClearer> Clearers;
		return Clearers;
		}
}

void FAngelscriptStaticTypeInfoRegistry::RegisterClearer(FAngelscriptStaticTypeInfoClearer Clearer)
{
	if (Clearer == nullptr)
	{
		return;
	}

	TArray<FAngelscriptStaticTypeInfoClearer>& Clearers = AngelscriptStaticTypeInfo_Private::GetClearers();
	if (!Clearers.Contains(Clearer))
	{
		Clearers.Add(Clearer);
	}
}

void FAngelscriptStaticTypeInfoRegistry::ClearForEngine(asIScriptEngine* ScriptEngine)
{
	if (ScriptEngine == nullptr)
	{
		return;
	}

	for (FAngelscriptStaticTypeInfoClearer Clearer : AngelscriptStaticTypeInfo_Private::GetClearers())
	{
		Clearer(ScriptEngine);
	}
}

static int32 GAngelscriptRecompileAvoidance = 1;
static FAutoConsoleVariableRef CVar_AngelscriptRecompileAvoidance(TEXT("angelscript.UseRecompileAvoidance"), GAngelscriptRecompileAvoidance, TEXT(""));

namespace AngelscriptEnginePackages_Private
{
	static constexpr const TCHAR* ScriptPackageName = TEXT("/Script/Angelscript");
}

namespace AngelscriptEngineCompilationEvents_Private
{
	void AddModuleSummary(FAngelscriptCompilationEvent& Event, const TSharedRef<FAngelscriptModuleDesc>& Module)
	{
		Event.ModuleNames.AddUnique(Module->ModuleName);
		for (const FAngelscriptModuleDesc::FCodeSection& Section : Module->Code)
		{
			Event.FileNames.AddUnique(Section.RelativeFilename);
		}

		for (const FString& ImportedModuleName : Module->ImportedModules)
		{
			Event.ImportedModuleNames.AddUnique(ImportedModuleName);
		}

		Event.ImportCount += Module->ImportedModules.Num();
		Event.ClassCount += Module->Classes.Num();
		for (const TSharedRef<FAngelscriptClassDesc>& ClassDesc : Module->Classes)
		{
			Event.FunctionCount += ClassDesc->Methods.Num();
		}

		Event.bLoadedPrecompiledCode |= Module->bLoadedPrecompiledCode;
		Event.bLoadedIncrementalCache |= Module->bLoadedIncrementalCache;
	}

	void FinalizeModuleCounts(FAngelscriptCompilationEvent& Event)
	{
		Event.ModuleCount = Event.ModuleNames.Num();
		Event.FileCount = Event.FileNames.Num();
	}

	void AddModulesSummary(FAngelscriptCompilationEvent& Event, const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules)
	{
		for (const TSharedRef<FAngelscriptModuleDesc>& Module : Modules)
		{
			AddModuleSummary(Event, Module);
		}
		FinalizeModuleCounts(Event);
	}

	void AddDiagnosticSummary(FAngelscriptCompilationEvent& Event, const TMap<FString, FAngelscriptEngine::FDiagnostics>& Diagnostics)
	{
		for (const TPair<FString, FAngelscriptEngine::FDiagnostics>& DiagnosticSet : Diagnostics)
		{
			for (const FAngelscriptEngine::FDiagnostic& Diagnostic : DiagnosticSet.Value.Diagnostics)
			{
				++Event.DiagnosticCount;
				Event.Messages.Add(Diagnostic.Message);
			}
		}
	}

	void BroadcastCompileEvent(
		EAngelscriptCompilationEventType EventType,
		FName Phase,
		uint64 CompilationRunId,
		ECompileType CompileType,
		EAngelscriptCompileCachePolicy CachePolicy,
		const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules)
	{
		if (!FAngelscriptCompilationEvents::HasListeners())
		{
			return;
		}

		FAngelscriptCompilationEvent Event;
		Event.Type = EventType;
		Event.Phase = Phase;
		Event.CompilationRunId = CompilationRunId;
		Event.CompileType = CompileType;
		Event.CachePolicy = CachePolicy;
		AddModulesSummary(Event, Modules);
		FAngelscriptCompilationEvents::Broadcast(Event);
	}

	void BroadcastModuleEvent(
		EAngelscriptCompilationEventType EventType,
		FName Phase,
		uint64 CompilationRunId,
		ECompileType CompileType,
		EAngelscriptCompileCachePolicy CachePolicy,
		const TSharedRef<FAngelscriptModuleDesc>& Module,
		bool bSucceeded,
		bool bJitAvailable = false,
		bool bJitHandoff = false)
	{
		if (!FAngelscriptCompilationEvents::HasListeners())
		{
			return;
		}

		FAngelscriptCompilationEvent Event;
		Event.Type = EventType;
		Event.Phase = Phase;
		Event.CompilationRunId = CompilationRunId;
		Event.CompileType = CompileType;
		Event.CachePolicy = CachePolicy;
		Event.bSucceeded = bSucceeded;
		Event.bFailed = !bSucceeded;
		Event.bJitAvailable = bJitAvailable;
		Event.bJitHandoff = bJitHandoff;
		AddModuleSummary(Event, Module);
		FinalizeModuleCounts(Event);
		FAngelscriptCompilationEvents::Broadcast(Event);
	}
}

static UObject* GAmbientWorldContext = nullptr;
class asCThreadLocalData* FAngelscriptEngine::GameThreadTLD = nullptr;
thread_local FAngelscriptContextPool GAngelscriptContextPool;

bool PrepareAngelscriptContextWithLog(asIScriptContext* Context, asIScriptFunction* ScriptFunction, const TCHAR* Callsite)
{
	check(Context != nullptr);
	check(ScriptFunction != nullptr);

	const int32 PrepareResult = Context->Prepare(ScriptFunction);
	if (PrepareResult >= 0)
	{
		return true;
	}

	UE_LOG(
		Angelscript,
		Error,
		TEXT("Failed to prepare Angelscript context for '%s' using '%s' (Result=%d, ContextEngine=%p, FunctionEngine=%p)."),
		Callsite != nullptr ? Callsite : TEXT("<unknown>"),
		ANSI_TO_TCHAR(ScriptFunction->GetDeclaration(true, true, false, true)),
		PrepareResult,
		Context->GetEngine(),
		ScriptFunction->GetEngine());
	return false;
}

bool FAngelscriptEngine::CanCastScriptObjectToUnrealInterface(asITypeInfo* RuntimeType, asITypeInfo* TargetType, void* ObjectPtr)
{
	if (RuntimeType == nullptr || TargetType == nullptr || ObjectPtr == nullptr)
	{
		return false;
	}

	UClass* TargetClass = reinterpret_cast<UClass*>(TargetType->GetUserData());
	if (TargetClass == nullptr || !TargetClass->HasAnyClassFlags(CLASS_Interface))
	{
		return false;
	}

	UObject* Object = reinterpret_cast<UObject*>(ObjectPtr);
	UClass* ObjectClass = Object != nullptr ? Object->GetClass() : nullptr;
	const bool bImplementsInterface = ObjectClass != nullptr && ObjectClass->ImplementsInterface(TargetClass);
	UE_LOG(
		Angelscript,
		Display,
		TEXT("QuickScriptInterfaceCast runtimeType=%hs targetType=%hs targetClass=%s objectClass=%s implements=%s"),
		RuntimeType->GetName(),
		TargetType->GetName(),
		*TargetClass->GetName(),
		ObjectClass != nullptr ? *ObjectClass->GetName() : TEXT("<null>"),
		bImplementsInterface ? TEXT("true") : TEXT("false"));
	return bImplementsInterface;
}

struct FAngelscriptEngineLifetimeToken
{
};

void LogAngelscriptException(asIScriptContext* Context);
void AngelscriptLineCallback(asCContext* Context);
void AngelscriptStackPopCallback(asCContext* Context, void* OldStackFrameStart, void* OldStackFrameEnd);
void AngelscriptLoopDetectionCallback(asCContext* Context);

static asCContext* TryTakeContextFromPool(TArray<asCContext*>& Pool, asIScriptEngine* DesiredScriptEngine)
{
	if (Pool.Num() == 0)
	{
		return nullptr;
	}

	if (DesiredScriptEngine == nullptr)
	{
		return Pool.Pop(EAllowShrinking::No);
	}

	for (int32 Index = Pool.Num() - 1; Index >= 0; --Index)
	{
		asCContext* Candidate = Pool[Index];
		if (Candidate != nullptr && Candidate->GetEngine() == DesiredScriptEngine)
		{
			Pool.RemoveAtSwap(Index, 1, EAllowShrinking::No);
			return Candidate;
		}
	}

	return nullptr;
}

static void ReleaseContextsForScriptEngine(TArray<asCContext*>& Pool, asIScriptEngine* ScriptEngine)
{
	if (ScriptEngine == nullptr)
	{
		return;
	}

	for (int32 Index = Pool.Num() - 1; Index >= 0; --Index)
	{
		asCContext* Context = Pool[Index];
		if (Context == nullptr || Context->GetEngine() != ScriptEngine)
		{
			continue;
		}

		check(Context->GetState() != asEXECUTION_ACTIVE);
		check(Context->GetState() != asEXECUTION_SUSPENDED);
		Context->Unprepare();
		Context->Release();
		Pool.RemoveAtSwap(Index, 1, EAllowShrinking::No);
	}
}

static void ReleaseAllContextsInPool(TArray<asCContext*>& Pool)
{
	for (asCContext* Context : Pool)
	{
		if (Context == nullptr)
		{
			continue;
		}

		check(Context->GetState() != asEXECUTION_ACTIVE);
		check(Context->GetState() != asEXECUTION_SUSPENDED);
		if (Context->GetState() != asEXECUTION_UNINITIALIZED)
		{
			check(Context->Unprepare() >= 0);
		}
		Context->Release();
	}

	Pool.Empty();
}

static asCContext* CreateConfiguredContext(asIScriptEngine* ScriptEngine)
{
	check(ScriptEngine != nullptr);

	auto* Context = static_cast<asCContext*>(ScriptEngine->CreateContext());
	Context->SetExceptionCallback(asFUNCTION(LogAngelscriptException), 0, asCALL_CDECL);
#if WITH_AS_DEBUGVALUES || WITH_AS_DEBUGSERVER
	Context->SetLineCallback(AngelscriptLineCallback);
	Context->SetStackPopCallback(AngelscriptStackPopCallback);
#endif
#if WITH_EDITOR
	if (!IsRunningCommandlet())
	{
		Context->SetLoopDetectionCallback(AngelscriptLoopDetectionCallback);
	}
#elif !UE_BUILD_TEST && !UE_BUILD_SHIPPING
	Context->SetLoopDetectionCallback(AngelscriptLoopDetectionCallback);
#endif
	return Context;
}

static void ResetContextForPooling(asCContext* Context)
{
	check(Context != nullptr);
	check(Context->GetState() != asEXECUTION_ACTIVE);
	check(Context->GetState() != asEXECUTION_SUSPENDED);
	check(Context->Unprepare() >= 0);
}

static void SetAmbientWorldContext(UObject* NewWorldContext)
{
	if (NewWorldContext != nullptr && !NewWorldContext->IsValidLowLevelFast(false))
	{
		NewWorldContext = nullptr;
	}

	*(UObject* volatile*)&GAmbientWorldContext = NewWorldContext;
	check(FAngelscriptEngine::CanUseGameThreadData());

#if WITH_EDITOR
	extern ANGELSCRIPTRUNTIME_API void SetAngelscriptWorldContextAvailable(bool bAvailable);
	SetAngelscriptWorldContextAvailable(
		(NewWorldContext != nullptr)
		&& !NewWorldContext->HasAnyFlags(RF_ArchetypeObject | RF_ClassDefaultObject)
		&& (NewWorldContext->GetWorld() != nullptr));
#endif
}

static void SyncAmbientWorldContextFromCurrentEngine()
{
	if (FAngelscriptEngine* CurrentEngine = FAngelscriptEngine::TryGetCurrentEngine())
	{
		SetAmbientWorldContext(CurrentEngine->GetCurrentWorldContextObject());
		return;
	}

	SetAmbientWorldContext(nullptr);
}

UObject* FAngelscriptEngine::GetAmbientWorldContext()
{
	return GAmbientWorldContext;
}

bool FAngelscriptEngine::IsSimulatingCookedForCurrentContext()
{
	if (FAngelscriptEngine* Eng = TryGetCurrentEngine()) return Eng->bSimulateCooked;
	return false;
}

bool FAngelscriptEngine::IsTestingErrorsForCurrentContext()
{
	if (FAngelscriptEngine* Eng = TryGetCurrentEngine()) return Eng->bTestErrors;
	return false;
}

bool FAngelscriptEngine::IsHotReloadingForCurrentContext()
{
	if (FAngelscriptEngine* Eng = TryGetCurrentEngine()) return Eng->bIsHotReloading;
	return false;
}

bool FAngelscriptEngine::IsForcingPreprocessEditorCodeForCurrentContext()
{
	if (FAngelscriptEngine* Eng = TryGetCurrentEngine()) return Eng->bForcePreprocessEditorCode;
	return false;
}

void LogAngelscriptError(asSMessageInfo* Message, void* DataPtr);
void LogAngelscriptException(asIScriptContext* Context);
void AngelscriptLineCallback(asCContext* Context);
void AngelscriptStackPopCallback(asCContext* Context, void* OldStackFrameStart, void* OldStackFrameEnd);
void AngelscriptLoopDetectionCallback(asCContext* Context);

bool MakePathRelativeTo_IgnoreCase(FString& InPath, const TCHAR* InRelativeTo);

asIScriptContext* AngelscriptRequestContext(asIScriptEngine* Engine, void* Data);
void AngelscriptReturnContext(asIScriptEngine* Engine, asIScriptContext* Context, void* Data);

void FAngelscriptEngineContextStack::Push(FAngelscriptEngine* Engine)
{
	if (Engine != nullptr)
	{
		GAngelscriptEngineContextStack.Add(Engine);
	}
}

void FAngelscriptEngineContextStack::Pop(FAngelscriptEngine* Engine)
{
	if (Engine == nullptr || GAngelscriptEngineContextStack.Num() == 0)
	{
		return;
	}

	ensureAlwaysMsgf(GAngelscriptEngineContextStack.Last() == Engine, TEXT("Angelscript engine context stack pop order mismatch."));
	if (GAngelscriptEngineContextStack.Last() == Engine)
	{
		GAngelscriptEngineContextStack.Pop();
	}
}

FAngelscriptEngine* FAngelscriptEngineContextStack::Peek()
{
	return GAngelscriptEngineContextStack.Num() > 0 ? GAngelscriptEngineContextStack.Last() : nullptr;
}

bool FAngelscriptEngineContextStack::IsEmpty()
{
	return GAngelscriptEngineContextStack.Num() == 0;
}

#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
TArray<FAngelscriptEngine*> FAngelscriptEngineContextStack::SnapshotAndClear()
{
	TArray<FAngelscriptEngine*> Saved = MoveTemp(GAngelscriptEngineContextStack);
	GAngelscriptEngineContextStack.Empty();
	return Saved;
}

void FAngelscriptEngineContextStack::RestoreSnapshot(TArray<FAngelscriptEngine*>&& SavedStack)
{
	GAngelscriptEngineContextStack = MoveTemp(SavedStack);
}

void FAngelscriptEngineContextStack::PushEngineResolutionSuppressionForTesting()
{
	++GAngelscriptEngineResolutionSuppressionDepthForTesting;
}

void FAngelscriptEngineContextStack::PopEngineResolutionSuppressionForTesting()
{
	checkf(GAngelscriptEngineResolutionSuppressionDepthForTesting > 0,
		TEXT("Angelscript engine-resolution suppression scope underflow."));
	--GAngelscriptEngineResolutionSuppressionDepthForTesting;
}

bool FAngelscriptEngineContextStack::IsEngineResolutionSuppressedForTesting()
{
	return GAngelscriptEngineResolutionSuppressionDepthForTesting > 0;
}

FScopedAngelscriptEngineResolutionSuppressionForTesting::FScopedAngelscriptEngineResolutionSuppressionForTesting()
{
	FAngelscriptEngineContextStack::PushEngineResolutionSuppressionForTesting();
}

FScopedAngelscriptEngineResolutionSuppressionForTesting::~FScopedAngelscriptEngineResolutionSuppressionForTesting()
{
	FAngelscriptEngineContextStack::PopEngineResolutionSuppressionForTesting();
}
#endif

FAngelscriptEngineScope::FAngelscriptEngineScope(FAngelscriptEngine& InEngine, UObject* InWorldContext)
	: Engine(&InEngine)
{
	PreviousEngineWorldContext = InEngine.WorldContextObject;
	FAngelscriptEngineContextStack::Push(Engine);
	UE_LOG(Angelscript, VeryVerbose, TEXT("[EngineScope] Push engine=%p stackDepth=%d worldCtx=%s"),
		Engine, GAngelscriptEngineContextStack.Num(),
		InWorldContext ? *InWorldContext->GetName() : TEXT("none"));
	if (InWorldContext != nullptr)
	{
		PreviousWorldContext = GAmbientWorldContext;
		InEngine.WorldContextObject = InWorldContext;
		SetAmbientWorldContext(InWorldContext);
		bChangedWorldContext = true;
	}
	else
	{
		SyncAmbientWorldContextFromCurrentEngine();
	}
}

FAngelscriptEngineScope::~FAngelscriptEngineScope()
{
	Reset();
}

FAngelscriptEngineScope::FAngelscriptEngineScope(FAngelscriptEngineScope&& Other) noexcept
	: Engine(Other.Engine)
	, PreviousWorldContext(Other.PreviousWorldContext)
	, PreviousEngineWorldContext(Other.PreviousEngineWorldContext)
	, bChangedWorldContext(Other.bChangedWorldContext)
{
	Other.Engine = nullptr;
	Other.PreviousWorldContext = nullptr;
	Other.PreviousEngineWorldContext = nullptr;
	Other.bChangedWorldContext = false;
}

FAngelscriptEngineScope& FAngelscriptEngineScope::operator=(FAngelscriptEngineScope&& Other) noexcept
{
	if (this != &Other)
	{
		Reset();
		Engine = Other.Engine;
		PreviousWorldContext = Other.PreviousWorldContext;
		PreviousEngineWorldContext = Other.PreviousEngineWorldContext;
		bChangedWorldContext = Other.bChangedWorldContext;
		Other.Engine = nullptr;
		Other.PreviousWorldContext = nullptr;
		Other.PreviousEngineWorldContext = nullptr;
		Other.bChangedWorldContext = false;
	}
	return *this;
}

void FAngelscriptEngineScope::Reset()
{
	if (Engine == nullptr)
	{
		return;
	}

	UE_LOG(Angelscript, VeryVerbose, TEXT("[EngineScope] Pop engine=%p stackDepthBefore=%d"),
		Engine, GAngelscriptEngineContextStack.Num());

	if (bChangedWorldContext)
	{
		Engine->WorldContextObject = PreviousEngineWorldContext;
	}

	FAngelscriptEngineContextStack::Pop(Engine);
	SyncAmbientWorldContextFromCurrentEngine();
	Engine = nullptr;
	PreviousWorldContext = nullptr;
	PreviousEngineWorldContext = nullptr;
	bChangedWorldContext = false;
}

FAngelscriptEngineConfig FAngelscriptEngineConfig::FromCurrentProcess()
{
	FAngelscriptEngineConfig Config;
	auto AddJITConfigurationError = [&Config](const FString& Error)
	{
		if (!Config.JITConfigurationError.IsEmpty())
		{
			Config.JITConfigurationError += TEXT("; ");
		}
		Config.JITConfigurationError += Error;
	};
	FString JITMode;
	if (FParse::Value(FCommandLine::Get(), TEXT("-as-jit-mode="), JITMode)
		&& !FAngelscriptJITConfiguration::TryParseExecutionMode(
			JITMode, Config.JITExecutionMode))
	{
		Config.bJITExecutionModeValid = false;
		Config.bRuntimeJITConfigurationValid = false;
		Config.JITExecutionMode = EAngelscriptJITExecutionMode::VMOnly;
		AddJITConfigurationError(FString::Printf(
			TEXT("Unknown JIT execution mode '%s'"), *JITMode));
	}
	FString RuntimeBackend;
	if (FParse::Value(
		FCommandLine::Get(),
		TEXT("-as-runtime-jit-backend="),
		RuntimeBackend)
		&& !RuntimeBackend.Equals(TEXT("none"), ESearchCase::IgnoreCase)
		&& !FAngelscriptRuntimeJITBackendId::TryParse(
			RuntimeBackend, Config.RuntimeJITBackend))
	{
		Config.bRuntimeJITConfigurationValid = false;
		AddJITConfigurationError(FString::Printf(
			TEXT("Invalid Runtime JIT BackendId '%s'"), *RuntimeBackend));
	}
	FString RuntimeCompilePolicy;
	if (FParse::Value(
		FCommandLine::Get(),
		TEXT("-as-runtime-jit-compile="),
		RuntimeCompilePolicy)
		&& !FAngelscriptJITConfiguration::TryParseCompilePolicy(
			RuntimeCompilePolicy, Config.RuntimeJITCompilePolicy))
	{
		Config.bRuntimeJITConfigurationValid = false;
		AddJITConfigurationError(FString::Printf(
			TEXT("Unknown Runtime JIT compile policy '%s'"),
			*RuntimeCompilePolicy));
	}
	Config.bForceThreadedInitialize = FParse::Param(FCommandLine::Get(), TEXT("as-force-threaded-initialize"));
	Config.bSkipThreadedInitialize = FParse::Param(FCommandLine::Get(), TEXT("as-skip-threaded-initialize"));
	Config.bSimulateCooked = FParse::Param(FCommandLine::Get(), TEXT("as-simulate-cooked"));
	Config.bTestErrors = FParse::Param(FCommandLine::Get(), TEXT("as-test-errors"));
	Config.bForcePreprocessEditorCode = FParse::Param(FCommandLine::Get(), TEXT("as-force-preprocess-editor-code"));
	Config.bDevelopmentMode = FParse::Param(FCommandLine::Get(), TEXT("as-development-mode"));
	Config.bUseCanonicalStagedCompiler = FParse::Param(
		FCommandLine::Get(), TEXT("as-canonical-staged-compiler"));
	Config.bSkipWriteBindDB = FParse::Param(FCommandLine::Get(), TEXT("as-skip-write-bind-db"));
	Config.bWriteBindDB = FParse::Param(FCommandLine::Get(), TEXT("as-write-bind-db"));
	Config.bExitOnError = FParse::Param(FCommandLine::Get(), TEXT("as-exit-on-error"));
	Config.bDumpDocumentation = FParse::Param(FCommandLine::Get(), TEXT("dump-as-doc"));
	FParse::Value(FCommandLine::Get(), TEXT("-asdebugport="), Config.DebugServerPort);
#if WITH_EDITOR
	Config.bIsEditor = GIsEditor;
#else
	Config.bIsEditor = false;
#endif
	Config.bRunningCommandlet = IsRunningCommandlet();
	Config.bIsUnattended = FApp::IsUnattended();
	return Config;
}

EAngelscriptStartupCompileFailureResponse
ResolveAngelscriptStartupCompileFailureResponse(
	const FAngelscriptEngineConfig& Config,
	bool bInteractiveRetryAvailable)
{
	if (Config.bRunningCommandlet
		|| Config.bExitOnError
		|| Config.bIsUnattended
		|| !bInteractiveRetryAvailable)
	{
		return EAngelscriptStartupCompileFailureResponse::RequestExit;
	}

	return EAngelscriptStartupCompileFailureResponse::InteractiveRetry;
}

FAngelscriptStartupCompileFailureExitRequest
ResolveAngelscriptStartupCompileFailureExitRequest(
	const FAngelscriptEngineConfig& Config)
{
	(void)Config;
	FAngelscriptStartupCompileFailureExitRequest Request;
	Request.bForce = true;
	Request.Status = 3;
	return Request;
}

FAngelscriptEngineDependencies FAngelscriptEngineDependencies::CreateDefault()
{
	FAngelscriptEngineDependencies Dependencies;
	Dependencies.GetProjectDir = []()
	{
		return FPaths::ProjectDir();
	};
	Dependencies.ConvertRelativePathToFull = [](const FString& Path)
	{
		return FPaths::ConvertRelativePathToFull(Path);
	};
	Dependencies.DirectoryExists = [](const FString& Path)
	{
		return IFileManager::Get().DirectoryExists(*Path);
	};
	Dependencies.MakeDirectory = [](const FString& Path, bool bTree)
	{
		return IFileManager::Get().MakeDirectory(*Path, bTree);
	};
	Dependencies.GetEnabledPluginScriptRoots = []()
	{
		TArray<FString> ScriptRoots;
		for (const TSharedRef<IPlugin>& Plugin : IPluginManager::Get().GetEnabledPluginsWithContent())
		{
			ScriptRoots.Add(Plugin->GetBaseDir() / TEXT("Script"));
		}
		return ScriptRoots;
	};
	Dependencies.GetEnabledPluginScriptRootDescriptors = []()
	{
		TArray<FAngelscriptPluginScriptRoot> ScriptRoots;
		for (const TSharedRef<IPlugin>& Plugin : IPluginManager::Get().GetEnabledPluginsWithContent())
		{
			FAngelscriptPluginScriptRoot& ScriptRoot = ScriptRoots.AddDefaulted_GetRef();
			ScriptRoot.PluginName = Plugin->GetName();
			ScriptRoot.ScriptRoot = Plugin->GetBaseDir() / TEXT("Script");
		}
		return ScriptRoots;
	};
	Dependencies.SourceProvider = MakeShared<FAngelscriptDiskSourceProvider>();
	Dependencies.HandleStartupCompileFailureExit =
		[](const FAngelscriptStartupCompileFailureExitRequest& Request)
		{
			GIsCriticalError = true;
			FPlatformMisc::RequestExitWithStatus(
				Request.bForce,
				Request.Status);
		};
	return Dependencies;
}

FAngelscriptEngine::FAngelscriptEngine()
	: LifetimeToken(MakeShared<FAngelscriptEngineLifetimeToken>())
{
	bRuntimeContext = true;
}

FAngelscriptEngine::FAngelscriptEngine(FBindingConstruction)
	: LifetimeToken(MakeShared<FAngelscriptEngineLifetimeToken>())
{
	bBindingOnly = true;
}

FAngelscriptEngine::FAngelscriptEngine(const FAngelscriptEngineConfig& InConfig, const FAngelscriptEngineDependencies& InDependencies)
	: LifetimeToken(MakeShared<FAngelscriptEngineLifetimeToken>())
	, RuntimeConfig(InConfig)
	, Dependencies(InDependencies)
{
	if (RuntimeConfig.bOverridePackagedRuntimeReloadMode)
	{
		PackagedRuntimeReloadMode = RuntimeConfig.PackagedRuntimeReloadMode;
		PackagedRuntimeReloadScanIntervalSeconds = FMath::Max(
			0.1f,
			RuntimeConfig.PackagedRuntimeReloadScanIntervalSeconds);
	}

	// Editor source changes remain owned by AngelscriptEditor's directory
	// watcher and class-reinstancing path. This policy only governs a
	// non-editor Runtime engine, including packaged Development/Shipping.
	if (RuntimeConfig.bIsEditor)
	{
		PackagedRuntimeReloadMode =
			EAngelscriptPackagedRuntimeReloadMode::Disabled;
	}
	if (!Dependencies.SourceProvider.IsValid())
	{
		Dependencies.SourceProvider = MakeShared<FAngelscriptDiskSourceProvider>();
	}
}

#if WITH_ANGELSCRIPT_UNITTESTS
namespace
{
	TAtomic<int32> GStaticJITGenerationEngineCreateCount{0};
	TAtomic<int32> GStaticJITGenerationEngineLiveCount{0};
	TAtomic<int32> GStaticJITGenerationEnginePeakLiveCount{0};
}
#endif

FAngelscriptEngine::~FAngelscriptEngine()
{
	UE_LOG(Angelscript, Verbose, TEXT("[EngineLifecycle] Destroying engine=%p"), this);
	FlushPendingModuleCacheTasks();
#if WITH_ANGELSCRIPT_UNITTESTS
	if (RuntimeConfig.Purpose == EAngelscriptEnginePurpose::StaticJITGeneration)
	{
		--GStaticJITGenerationEngineLiveCount;
	}
#endif
	Shutdown();
}

FString FAngelscriptEngine::MakeModuleName(const FString& ModuleName) const
{
	return ModuleName;
}

TUniquePtr<FAngelscriptEngine> FAngelscriptEngine::Create(const FAngelscriptEngineConfig& InConfig, const FAngelscriptEngineDependencies& InDependencies)
{
	TUniquePtr<FAngelscriptEngine> EngineInstance = MakeUnique<FAngelscriptEngine>(InConfig, InDependencies);
	UE_LOG(Angelscript, Verbose, TEXT("[EngineLifecycle] Create -> %p (bSkipInitialCompile=%d)"),
		EngineInstance.Get(),
		InConfig.bSkipInitialCompile ? 1 : 0);
	const bool bInitialized = InConfig.bSkipInitialCompile
		? EngineInstance->InitializeWithoutInitialCompile()
		: EngineInstance->Initialize();
	if (!bInitialized)
	{
		EngineInstance.Reset();
	}
#if WITH_ANGELSCRIPT_UNITTESTS
	else if (InConfig.Purpose == EAngelscriptEnginePurpose::StaticJITGeneration)
	{
		++GStaticJITGenerationEngineCreateCount;
		++GStaticJITGenerationEngineLiveCount;
		const int32 LiveNow = GStaticJITGenerationEngineLiveCount;
		if (LiveNow > GStaticJITGenerationEnginePeakLiveCount)
		{
			GStaticJITGenerationEnginePeakLiveCount = LiveNow;
		}
	}
#endif
	return EngineInstance;
}

#if WITH_ANGELSCRIPT_UNITTESTS
int32 FAngelscriptEngine::GetStaticJITGenerationEngineCreateCountForTests()
{
	return GStaticJITGenerationEngineCreateCount;
}

int32 FAngelscriptEngine::GetStaticJITGenerationEngineLiveCountForTests()
{
	return GStaticJITGenerationEngineLiveCount;
}

int32 FAngelscriptEngine::GetStaticJITGenerationEnginePeakLiveCountForTests()
{
	return GStaticJITGenerationEnginePeakLiveCount;
}

void FAngelscriptEngine::ResetStaticJITGenerationEngineCreateCountForTests()
{
	GStaticJITGenerationEngineCreateCount = 0;
	GStaticJITGenerationEnginePeakLiveCount =
		static_cast<int32>(GStaticJITGenerationEngineLiveCount);
}
#endif

#if WITH_EDITOR && ENGINE_MAJOR_VERSION >= 5
	void AngelscriptResolveObjectPtr(void** PointerToObjectPtr)
	{
		(void)((FObjectPtr*)PointerToObjectPtr)->Get();
	}
#endif

bool FAngelscriptEngine::IsInitialized()
{
	if (FAngelscriptEngineContextStack::Peek() != nullptr)
	{
		return true;
	}

#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	if (FAngelscriptEngineContextStack::IsEngineResolutionSuppressedForTesting())
	{
		return false;
	}
#endif


	return false;
}

UObject* FAngelscriptEngine::TryGetCurrentWorldContextObject()
{
	if (FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine())
	{
		return CurrentEngine->GetCurrentWorldContextObject();
	}

	return GAmbientWorldContext;
}

bool FAngelscriptEngine::ShouldUseEditorScriptsForCurrentContext()
{
	if (FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine())
	{
		return CurrentEngine->ShouldUseEditorScripts();
	}

	return false;
}

bool FAngelscriptEngine::IsScriptDevelopmentModeForCurrentContext()
{
	if (FAngelscriptEngine* Eng = TryGetCurrentEngine()) return Eng->bScriptDevelopmentMode;
	return false;
}

FAngelscriptEngine* FAngelscriptEngine::TryGetCurrentEngine()
{
	if (asIScriptContext* ActiveContext = asGetActiveContext())
	{
		return TryGetByScriptEngine(ActiveContext->GetEngine());
	}

	if (FAngelscriptEngine* ScopedEngine = FAngelscriptEngineContextStack::Peek())
	{
		return ScopedEngine;
	}

#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	if (FAngelscriptEngineContextStack::IsEngineResolutionSuppressedForTesting())
	{
		return nullptr;
	}
#endif


	return nullptr;
}

namespace
{
	uint8 GAngelscriptRuntimeEngineOwnerUserDataKey = 0;
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	uint64 GBindingNativeEngineAllocationCount = 0;
#endif

	asPWORD GetAngelscriptRuntimeEngineOwnerUserDataType()
	{
		return reinterpret_cast<asPWORD>(
			& GAngelscriptRuntimeEngineOwnerUserDataKey);
	}
}

FAngelscriptEngine* FAngelscriptEngine::TryGetByScriptEngine(
	const asIScriptEngine* ScriptEngine)
{
	if (ScriptEngine == nullptr)
	{
		return nullptr;
	}

	FAngelscriptEngine* const Owner = static_cast<FAngelscriptEngine*>(
		ScriptEngine->GetUserData(
			GetAngelscriptRuntimeEngineOwnerUserDataType()));
	return Owner != nullptr && Owner->Engine == ScriptEngine
		? Owner
		: nullptr;
}

#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
uint64 FAngelscriptEngine::GetBindingNativeEngineAllocationCountForTesting()
{
	return GBindingNativeEngineAllocationCount;
}
#endif

static void SeedHostClassFunctionBindings(FAngelscriptBindState& State,
    const UE::Angelscript::Private::FAngelscriptBindCollection& Host)
{
    for (const auto& ClassEntry : Host.GetHostClassFunctionBindings())
    {
        auto& TargetFunctions = State.ClassFunctionBindings.FindOrAdd(ClassEntry.Key);
        for (const auto& FunctionEntry : ClassEntry.Value)
        {
            TargetFunctions.FindOrAdd(FunctionEntry.Key, FunctionEntry.Value);
        }
    }
}

TUniquePtr<FAngelscriptEngine> FAngelscriptEngine::CreateForBindings(FAngelscriptBindingDiagnostic& Diagnostic)
{
	Diagnostic.Stage = EAngelscriptBindingStage::Recording;
	if (!FAngelscriptBind::PrepareForEngineInitialization(Diagnostic.Message))
	{
		return {};
	}

	if (!FAngelscriptBind::EnsureSharedDefinitionsCollection(Diagnostic.Message))
	{
		return {};
	}

	const UE::Angelscript::Private::FAngelscriptBindCollection* Host =
		FAngelscriptBind::GetSharedDefinitionsCollection();
	if (!Host)
	{
		Diagnostic.Message = TEXT("Process host collection is unavailable after capture.");
		return {};
	}

	return CreateForBindings(*Host, Diagnostic);
}

TUniquePtr<FAngelscriptEngine> FAngelscriptEngine::CreateForBindings(
	const UE::Angelscript::Private::FAngelscriptBindCollection& Collection,
	FAngelscriptBindingDiagnostic& Diagnostic)
{
	Diagnostic = {};
	Diagnostic.Stage = EAngelscriptBindingStage::Engine;
	const asCDefinitions* Graph = Collection.GetSharedDefinitions();
	if (!Graph || Graph->GetState() != asEDefinitionState::Frozen)
	{
		Diagnostic.Message = TEXT("CreateForBindings requires a frozen HostProcess collection.");
		return {};
	}
	auto Owner = TUniquePtr<FAngelscriptEngine>(new FAngelscriptEngine(FBindingConstruction{}));
	Owner->Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	++GBindingNativeEngineAllocationCount;
#endif
	if (!Owner->Engine)
	{
		Diagnostic.Message = TEXT("Could not create the native binding Engine.");
		return {};
	}
	Owner->Engine->SetUserData(Owner.Get(), GetAngelscriptRuntimeEngineOwnerUserDataType());
	Owner->Engine->SetNativeReferenceCastCallback(&AngelscriptEngineBuilderJoin_Private::CastNativeUObjectReference);
	Owner->TypeDatabase = MakeUnique<FAngelscriptTypeDatabase>();
	Owner->BindState = MakeUnique<FAngelscriptBindState>();
	Owner->BindState->SkipBindNames = Collection.GetHostSkipFunctionNames();
	Owner->BindState->SkipBindClasses = Collection.GetHostSkipClasses();
	SeedHostClassFunctionBindings(*Owner->BindState, Collection);
	Owner->ToStringList = MakeUnique<TArray<FToStringType>>();
	const asERegistrationResult Injected = Owner->Engine->InjectDefinitions(*Graph);
	if (Injected != asERegistrationResult::Succeeded
		&& Injected != asERegistrationResult::AlreadyRegistered)
	{
		Diagnostic.Message = TEXT("Could not inject the retained HostProcess graph.");
		return {};
	}
	Owner->bReadyForPublication = true;
	Diagnostic = {};
	return Owner;
}

asERegistrationResult FAngelscriptEngine::InjectDefinitions(const asCDefinitions& Graph)
{
	if (!Engine)
	{
		return asERegistrationResult::InvalidState;
	}
	return Engine->InjectDefinitions(Graph);
}

const FAngelscriptTypeBindInfoInstallation* FAngelscriptEngine::GetBindingInstallation() const { return nullptr; }
asIScriptContext* FAngelscriptEngine::GetBindingContext() const { return BindingContexts.IsEmpty() ? nullptr : BindingContexts[0]; }
int32 FAngelscriptEngine::GetBindingContextCount() const { return BindingContexts.Num(); }
bool FAngelscriptEngine::IsBindingEngine() const { return bBindingOnly; }

asIScriptContext* FAngelscriptEngine::CreateBindingContext()
{
	if (!bBindingOnly || bShuttingDownBindings || !Engine) return nullptr;
	auto* Context = Engine->CreateContext();
	if (Context) BindingContexts.Add(Context);
	return Context;
}

void FAngelscriptEngine::ShutdownBindings()
{
	if (bShuttingDownBindings) return;
	bShuttingDownBindings = true;
	if (Engine) Engine->SetNativeReferenceCastCallback(nullptr);
	bReadyForPublication = false;
	for (auto* Context : BindingContexts)
	{
		Context->Abort();
		Context->Unprepare();
		Context->Release();
	}
	BindingContexts.Reset();
	auto* ScriptEngine = Engine;
	if (ScriptEngine)
	{
		// Keep the owner address valid through native cleanup and sidecar release.
		AngelscriptEngineBuilderJoin_Private::ClearEngineTypeContext(ScriptEngine);
		ScriptEngine->AddRef();
		ScriptEngine->ShutDownAndRelease();
	}
	TypeDatabase.Reset();
	BindState.Reset();
	if (ScriptEngine)
	{
		ScriptEngine->SetUserData(nullptr, GetAngelscriptRuntimeEngineOwnerUserDataType());
		Engine = nullptr;
		ScriptEngine->Release();
	}
	LifetimeToken.Reset();
}

FAngelscriptEngine* FAngelscriptEngine::TryGetGlobalEngine()
{
	return TryGetCurrentEngine();
}

void FAngelscriptEngine::SetGlobalEngine(FAngelscriptEngine* InEngine)
{
	SyncAmbientWorldContextFromCurrentEngine();
}

void FAngelscriptEngine::AssignWorldContext(UObject* NewWorldContext)
{
	if (FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine())
	{
		CurrentEngine->WorldContextObject = NewWorldContext;
	}

	SetAmbientWorldContext(NewWorldContext);
}

FAngelscriptEngine& FAngelscriptEngine::Get()
{
	FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine();
	if (UNLIKELY(CurrentEngine == nullptr))
	{
		UE_LOG(Angelscript, Error, TEXT("[EngineResolve] Get() failed: no engine available. contextStack=%d. "
			"Likely missing FAngelscriptEngineScope in the calling context."),
			GAngelscriptEngineContextStack.Num());
	}
	checkf(CurrentEngine != nullptr, TEXT("Attempted to use angelscript manager before initialization. Make sure FAngelscriptRuntimeModule::InitializeAngelscript has been called."));
	return *CurrentEngine;
}

FAngelscriptEngine& FAngelscriptEngine::GetOrCreate()
{
	FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine();
	checkf(CurrentEngine != nullptr, TEXT("GetOrCreate() is deprecated. Engine must be created by RuntimeModule or Subsystem."));
	return *CurrentEngine;
}

bool FAngelscriptEngine::DestroyGlobal()
{
	return false;
}

FString FAngelscriptEngine::GetScriptRootDirectory()
{
	FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine();
	if (UNLIKELY(CurrentEngine == nullptr))
	{
		UE_LOG(Angelscript, Error, TEXT("[EngineResolve] GetScriptRootDirectory() failed: no engine available. contextStack=%d. "
			"Likely missing FAngelscriptEngineScope in the calling context."),
			GAngelscriptEngineContextStack.Num());
	}
	checkf(CurrentEngine != nullptr, TEXT("Attempted to access Angelscript script roots before an engine was available."));
	const auto& AllRootPaths = CurrentEngine->AllRootPaths;
	// The first root in the list of roots is the game project root.
	return AllRootPaths.IsEmpty() ? TEXT("") : CurrentEngine->AllRootPaths[0];
}

UPackage* FAngelscriptEngine::GetPackage()
{
	FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine();
	if (UNLIKELY(CurrentEngine == nullptr))
	{
		UE_LOG(Angelscript, Error, TEXT("[EngineResolve] GetPackage() failed: no engine available. contextStack=%d. "
			"Likely missing FAngelscriptEngineScope in the calling context."),
			GAngelscriptEngineContextStack.Num());
	}
	checkf(CurrentEngine != nullptr, TEXT("Attempted to access the Angelscript package before an engine was available."));
	return CurrentEngine->AngelscriptPackage;
}

bool FAngelscriptEngine::ShouldInitializeThreaded()
{
	if (RuntimeConfig.bIsEditor)
	{
		return RuntimeConfig.bForceThreadedInitialize;
	}

#if AS_USE_BIND_DB
	// Defensive measure (pending verification), NOT a known hard requirement.
	//
	// Hazelight upstream runs cooked initialization on a worker thread by default and it
	// works there, so threaded cooked init is not inherently unsafe. The cooked crash we
	// originally chased was actually an ordering bug: Load(Binds.Cache) ran before this
	// engine's owned FAngelscriptBindDatabase was constructed, so the cache populated the
	// fallback LegacyBindDatabase and bind-time readers saw an empty database (every
	// reflected engine type unregistered). That root cause is fixed in Initialize_AnyThread()
	// by constructing BindDatabase before the Load call.
	//
	// We still force game-thread init for cooked builds as a precaution, because this fork's
	// engine-scoped-state refactor may have introduced other worker-thread hazards that have
	// not yet been validated against a packaged build. Once a threaded cooked run is verified
	// end-to-end, this block can be removed to regain upstream's parallel-init startup.
	if (!RuntimeConfig.bForceThreadedInitialize)
	{
		return false;
	}
#endif

	return !RuntimeConfig.bSkipThreadedInitialize;
}

namespace
{
	bool ExecuteThreadedInitializationAndWait(TFunction<bool()> InitializationWork)
	{
		TAtomic<bool> bInitializationDone(false);
		TAtomic<bool> bInitializationSucceeded(false);
		AsyncTask(
			ENamedThreads::AnyHiPriThreadHiPriTask,
			[InitializationWork = MoveTemp(InitializationWork),
			 &bInitializationDone,
			 &bInitializationSucceeded]() mutable
			{
				bInitializationSucceeded.Store(InitializationWork());
				bInitializationDone.Store(true);
			});

		while (!bInitializationDone.Load())
		{
			FCoreDelegates::OnAsyncLoadingFlushUpdate.Broadcast();
			FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
			FPlatformProcess::Sleep(0.002f);
		}

		return bInitializationSucceeded.Load();
	}

	struct FHostScriptObjectType final : FAngelscriptType
	{
		virtual FString GetAngelscriptTypeName() const override
		{
			return TEXT("UObject");
		}

		virtual FString GetAngelscriptTypeName(const FAngelscriptTypeUsage& Usage) const override
		{
			if (Usage.ScriptClass != nullptr)
			{
				return ANSI_TO_TCHAR(Usage.ScriptClass->GetName());
			}
			return TEXT("UObject");
		}

		virtual UClass* GetClass(const FAngelscriptTypeUsage&) const override
		{
			return UObject::StaticClass();
		}

		bool CanCreateProperty(const FAngelscriptTypeUsage& Usage) const override
		{
			return Usage.ScriptClass != nullptr;
		}

		FProperty* CreateProperty(const FAngelscriptTypeUsage& Usage, const FPropertyParams& Params) const override
		{
			auto* Property = new FObjectProperty(Params.Outer, Params.PropertyName);
			UClass* PropertyClass = UObject::StaticClass();
			if (Usage.ScriptClass != nullptr)
			{
				if (void* UserData = Usage.ScriptClass->GetUserData())
				{
					if (reinterpret_cast<UPTRINT>(UserData) > 0xFFFF)
					{
						if (UClass* AsClass = Cast<UClass>(static_cast<UObject*>(UserData)))
						{
							PropertyClass = AsClass;
						}
					}
				}
			}
			Property->PropertyClass = PropertyClass;
			return Property;
		}
	};

	void SeedHostScriptObjectType(FAngelscriptTypeDatabase& Database, bool bHasNativeUObject = false)
	{
		if (!Database.ScriptObjectType.IsValid())
		{
			Database.ScriptObjectType = MakeShared<FHostScriptObjectType>();
		}
		if (!bHasNativeUObject && !Database.TypesByAngelscriptName.Contains(TEXT("UObject")))
		{
			FAngelscriptType::Register(Database, Database.ScriptObjectType.ToSharedRef());
		}
		if (!Database.TypesByAngelscriptName.Contains(TEXT("FName")))
		{
			FAngelscriptType::Register(Database, MakeShared<FNameType>());
		}
	}

	void SeedHostScriptDelegateTypes(FAngelscriptTypeDatabase& Database, FAngelscriptBindDatabase& BindDatabase)
	{
		if (!Database.ScriptDelegateType.IsValid())
		{
			Database.ScriptDelegateType = MakeShared<FScriptDelegateType>(BindDatabase);
		}
		if (!Database.ScriptMulticastDelegateType.IsValid())
		{
			Database.ScriptMulticastDelegateType = MakeShared<FMulticastScriptDelegateType>(BindDatabase);
		}
	}
}

#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
ANGELSCRIPTRUNTIME_API bool GAngelscriptRunThreadedInitializationResultTransportForTesting(
	const bool bWorkerResult)
{
	return ExecuteThreadedInitializationAndWait([bWorkerResult]()
	{
		return bWorkerResult;
	});
}
#endif


namespace AngelscriptEngineRuntimeHelpers_Private
{
#if WITH_METADATA
	void RehashRuntimePackageMetadata(UPackage& Package)
	{
		// UE remaps path keys in place during Rename; rebuild their hash buckets.
		auto& ObjectMetadata = Package.GetMetaData().ObjectMetaDataMap;
		auto RemappedMetadata = MoveTemp(ObjectMetadata);
		ObjectMetadata.Reserve(RemappedMetadata.Num());
		for (auto& Entry : RemappedMetadata)
		{
			ObjectMetadata.Add(Entry.Key, MoveTemp(Entry.Value));
		}
	}
#endif

	void CaptureRuntimeCompilerMessage(asSMessageInfo* Message, void* UserData)
	{
		auto& Context = *static_cast<FAngelscriptEngine*>(UserData);
		FAngelscriptEngine::FDiagnostic Diagnostic;
		Diagnostic.Message = ANSI_TO_TCHAR(Message->message);
		Diagnostic.Row = Message->row;
		Diagnostic.Column = Message->col;
		Diagnostic.bIsError = Message->type == asMSGTYPE_ERROR;
		Diagnostic.bIsInfo = Message->type == asMSGTYPE_INFORMATION;
		Context.ScriptCompileError(ANSI_TO_TCHAR(Message->section), Diagnostic);
	}
}

bool FAngelscriptEngine::InitializeRuntimeSubsystems(FString& OutDiagnostic)
{
	check(bRuntimeContext && Engine != nullptr);
	Engine->SetUserData(this, GetAngelscriptRuntimeEngineOwnerUserDataType());
	ConfigSettings = GetMutableDefault<UAngelscriptSettings>();
	RuntimeConfig.bUseCanonicalStagedCompiler = true;
	RuntimeConfig.bIsEditor = GIsEditor;
	RuntimeConfig.bRunningCommandlet = IsRunningCommandlet();
	bForcePreprocessEditorCode = RuntimeConfig.bForcePreprocessEditorCode;
	bUseEditorScripts = WITH_EDITOR && ((GIsEditor && !IsRunningCommandlet()) || RuntimeConfig.bForcePreprocessEditorCode);
	TypeDatabase = MakeUnique<FAngelscriptTypeDatabase>();
	BindState = MakeUnique<FAngelscriptBindState>();
	ToStringList = MakeUnique<TArray<FToStringType>>();
	BindDatabase = MakeUnique<FAngelscriptBindDatabase>();
	BlueprintEventSignatureRegistry = MakeUnique<FBlueprintEventSignatureRegistry>();
	DocumentationState = MakeUnique<FAngelscriptDocumentationState>();
	if (!Engine->SetCompilerPipeline(asCOMPILER_PIPELINE_CANONICAL))
	{
		OutDiagnostic = TEXT("Runtime requires the canonical compiler pipeline.");
		Engine->SetUserData(nullptr, GetAngelscriptRuntimeEngineOwnerUserDataType());
		return false;
	}
	struct FProperty { asEEngineProp Name; asPWORD Value; } Properties[] = {
		{asEP_ALLOW_UNSAFE_REFERENCES, 1}, {asEP_USE_CHARACTER_LITERALS, 1},
		{asEP_ALLOW_MULTILINE_STRINGS, 1}, {asEP_SCRIPT_SCANNER, 1},
		{asEP_OPTIMIZE_BYTECODE, 1}, {asEP_AUTO_GARBAGE_COLLECT, 0},
		{asEP_ALTER_SYNTAX_NAMED_ARGS, 1}, {asEP_DISALLOW_VALUE_ASSIGN_FOR_REF_TYPE, 1},
		{asEP_ALLOW_IMPLICIT_HANDLE_TYPES, 1}, {asEP_REQUIRE_ENUM_SCOPE, 1},
		{asEP_ALWAYS_IMPL_DEFAULT_CONSTRUCT, 1}, {asEP_ALWAYS_IMPL_DEFAULT_COPY, 1},
		{asEP_ALWAYS_IMPL_DEFAULT_COPY_CONSTRUCT, 1}, {asEP_MEMBER_INIT_MODE, 0},
		{asEP_TYPECHECK_SWITCH_ENUMS, 1},
		{asEP_FLOAT_IS_FLOAT64, ConfigSettings->bScriptFloatIsFloat64 ? 1u : 0u},
#if AS_CAN_GENERATE_JIT
		{asEP_INCLUDE_JIT_INSTRUCTIONS, 1},
#endif
	};
	for (const FProperty& Property : Properties)
	{
		Engine->SetEngineProperty(Property.Name, Property.Value);
	}
	InstallJITCoordinator();
	Engine->SetMessageCallback(asFUNCTION(AngelscriptEngineRuntimeHelpers_Private::CaptureRuntimeCompilerMessage), this, asCALL_CDECL);
	Engine->SetContextCallbacks(&AngelscriptRequestContext, &AngelscriptReturnContext, nullptr);
	// These are the shared UObject allocation hooks, not a legacy startup service.
	asSetAllocScriptObjectFunction(&UASClass::AllocScriptObject, &UASClass::FinishConstructObject);
	asSetAbortConstructObjectFunction(&UASClass::AbortConstructObject);
	GameThreadTLD = asCThreadManager::GetLocalData();
	{
		FAngelscriptEngineScope Scope(*this);
		if (!BindScriptTypes())
		{
			OutDiagnostic = TEXT("Runtime host type adapter preparation failed.");
			Engine->ClearMessageCallback();
			Engine->SetUserData(nullptr, GetAngelscriptRuntimeEngineOwnerUserDataType());
			return false;
		}
	}
	Engine->SetNativeReferenceCastCallback(&AngelscriptEngineBuilderJoin_Private::CastNativeUObjectReference);
	return true;
}

struct FAngelscriptEngine::FPendingDependencyRequirements
{
	TArray<asSByteCodeRequirement> Requirements;
};

bool FAngelscriptEngine::CompileRuntimeModules(
	const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules,
	const FString& PackageName, TFunctionRef<void()> OnPublishing, FString& OutDiagnostic)
{
	check(bRuntimeContext && Engine);
	if (FindPackage(nullptr, *PackageName))
	{
		OutDiagnostic = TEXT("Runtime script package already exists: ") + PackageName;
		return false;
	}
	FAngelscriptEngineScope Scope(*this);
	FMemMark MemoryMark(FMemStack::Get());
	// Compile the complete SDK candidate before creating any reflected UObject.
	Engine->BeginTemplateInstanceBuildTracking();
	Engine->deferValidationOfTemplateTypes = true;
	Engine->deferCalculatingTemplateSize = true;
	Engine->RequestBuild();
	Engine->PrepareEngine();
	FString FailureFilename;
	const bool bRetainBuildersForStaticJIT =
		RuntimeConfig.Purpose == EAngelscriptEnginePurpose::StaticJITGeneration
		|| RuntimeConfig.bRequireCanonicalASTForStaticJITGeneration;
	const bool bBuilt = AngelscriptEngineBuilderJoin_Private::CompileInitialModulesThroughBuilder(
		*Engine, Modules, false, TempNameIndex, OutDiagnostic, &FailureFilename,
		{}, {},
		[this](const FAngelscriptModuleDesc& CommittedDesc,
			const asCDefinitions&,
			AngelscriptEngineBuilderJoin_Private::FBuiltByteCodeCapture&& ByteCodeCapture)
		{
			auto Entry = MakeShared<FPendingDependencyRequirements>();
			Entry->Requirements = MoveTemp(ByteCodeCapture.Requirements);
			PendingDependencyRequirements.Add(CommittedDesc.ModuleName, MoveTemp(Entry));
		},
		nullptr, nullptr, bRetainBuildersForStaticJIT, /*bEncodeByteCodeForCache=*/ false);
	Engine->deferValidationOfTemplateTypes = false;
	Engine->deferCalculatingTemplateSize = false;
	Engine->BuildCompleted();
	Engine->EndTemplateInstanceBuildTracking();
	if (!bBuilt)
	{
		const FString CompileDiagnostics = FormatDiagnostics();
		if (!CompileDiagnostics.IsEmpty()) OutDiagnostic += TEXT("\n") + CompileDiagnostics;
		if (!FailureFilename.IsEmpty()) OutDiagnostic = FailureFilename + TEXT(": ") + OutDiagnostic;
		return false;
	}

	OnPublishing();
	const FString CandidatePackageName = PackageName + TEXT("_Candidate_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	AngelscriptPackage = CreatePackage(*CandidatePackageName);
	if (!AngelscriptPackage)
	{
		OutDiagnostic = TEXT("Could not create the Runtime script package: ") + PackageName;
		return false;
	}
	bRuntimePackageRooted = !AngelscriptPackage->IsRooted();
	if (bRuntimePackageRooted) AngelscriptPackage->AddToRoot();
	AngelscriptPackage->SetFlags(RF_Transient);
	TArray<TSharedRef<FAngelscriptModuleDesc>> Published;
	// Reuse the existing ClassGen handoff on the already compiled module shells.
	// The Builder join skips these shells; no legacy Engine initialization runs.
	const auto BuilderDiagnostics = Diagnostics;
	const ECompileResult Result = CompileModules(
		ECompileType::Initial,
		Modules,
		Published,
		{});
	// ClassGen's compile entry resets diagnostics; retain successful Builder warnings.
	for (const auto& File : BuilderDiagnostics)
	{
		for (const FDiagnostic& Captured : File.Value.Diagnostics)
		{
			const FDiagnostics* Existing = Diagnostics.Find(File.Key);
			const bool bAlreadyPresent = Existing && Existing->Diagnostics.ContainsByPredicate([&Captured](const FDiagnostic& Current)
			{ return Current.Row == Captured.Row && Current.Column == Captured.Column && Current.Message == Captured.Message
				&& Current.bIsError == Captured.bIsError && Current.bIsInfo == Captured.bIsInfo; });
			if (!bAlreadyPresent) ScriptCompileError(File.Key, Captured);
		}
	}
	if (Result != ECompileResult::FullyHandled || Published.Num() != Modules.Num())
	{
		OutDiagnostic = TEXT("Runtime type publication failed: ") + FormatDiagnostics();
		return false;
	}
	for (const TSharedRef<FAngelscriptModuleDesc>& Module : Published)
	{
		if (Module->bCompileError || Module->bModuleSwapInError || !Module->ScriptModule)
		{
			OutDiagnostic = TEXT("Runtime module was not usable after type publication: ") + Module->ModuleName;
			const FString PublicationDiagnostics = FormatDiagnostics();
			if (!PublicationDiagnostics.IsEmpty()) OutDiagnostic += TEXT("\n") + PublicationDiagnostics;
			return false;
		}
		for (const auto& ClassDesc : Module->Classes)
			if (const auto* Class = Cast<UASClass>(ClassDesc->Class); Class && !Class->DefaultObjectInitializationError.IsEmpty())
			{
				OutDiagnostic = Class->DefaultObjectInitializationError;
				return false;
			}
	}
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	if (!RuntimePublicationFailureForTesting.IsEmpty())
	{
		OutDiagnostic = RuntimePublicationFailureForTesting;
		return false;
	}
#endif
	if (!AngelscriptPackage->Rename(*PackageName, nullptr, REN_DontCreateRedirectors | REN_NonTransactional))
	{
		OutDiagnostic = TEXT("Could not publish the Runtime package: ") + PackageName;
		return false;
	}
#if WITH_METADATA
	AngelscriptEngineRuntimeHelpers_Private::RehashRuntimePackageMetadata(*AngelscriptPackage);
#endif
	AngelscriptPackage->ClearFlags(RF_Transient);
	AngelscriptPackage->SetPackageFlags(PKG_CompiledIn);
	bRuntimePackagePublished = true;
	bIsInitialCompileFinished = true;
	bReadyForPublication = true;
#if WITH_AS_DEBUGSERVER
	// Isolated StartupRequest engines only start a DebugServer when DebugServerPort is explicitly requested,
	// preserving isolation (e.g. DiskStartup tests) and avoiding port 27099 contention with the host Editor engine.
	if (DebugServer == nullptr
		&& RuntimeConfig.Purpose != EAngelscriptEnginePurpose::StaticJITGeneration
		&& StartupRequest.DebugServerPort.IsSet()
		&& StartupRequest.DebugServerPort.GetValue() > 0)
	{
		DebugServer = new FAngelscriptDebugServer(this, StartupRequest.DebugServerPort.GetValue());
	}
#endif
	return true;
}

struct FAngelscriptEngine::FReloadCapturedModuleArtifact
{
	TArray<uint8> EncodedModuleDesc;
	TArray<uint8> EncodedByteCode;
	TArray<asSByteCodeRequirement> Requirements;
};

bool FAngelscriptEngine::ResolveModuleCacheEnabled() const
{
	if (RuntimeConfig.Purpose == EAngelscriptEnginePurpose::StaticJITGeneration)
	{
		// StaticJIT generation requires fresh source/AST compilation to freeze StaticJITGenerationSnapshot.
		return false;
	}
	if (StartupRequest.bEnableModuleCache.IsSet())
	{
		return StartupRequest.bEnableModuleCache.GetValue();
	}
	if (!StartupRequest.InMemorySources.IsEmpty())
	{
		// In-memory sources are transient and must not read/write the project disk cache unless explicitly opted in.
		return false;
	}
	if (GIsAutomationTesting)
	{
		// Keep isolated Editor Automation tests independent of cross-test disk cache unless explicitly opted in.
		return false;
	}
	if (!UE::Angelscript::ModuleCache::FModuleCacheStore::IsCacheEnabledByGlobalConfig())
	{
		return false;
	}
	const UAngelscriptSettings* Settings = GetDefault<UAngelscriptSettings>();
	return Settings ? Settings->bEnableModuleCache : true;
}

bool FAngelscriptEngine::BuildRuntimeModuleCacheStoreConfig(
	UE::Angelscript::ModuleCache::FModuleCacheStoreConfig& OutConfig,
	FString& OutDiagnostic) const
{
	using namespace UE::Angelscript::ModuleCache;

	check(bRuntimeContext && Engine);
	FString HostDiagnostic;
	if (!FAngelscriptBind::EnsureSharedDefinitionsCollection(HostDiagnostic))
	{
		OutDiagnostic = HostDiagnostic.IsEmpty() ? TEXT("Process host capture failed.") : HostDiagnostic;
		return false;
	}
	const UE::Angelscript::Private::FAngelscriptBindCollection* Host = FAngelscriptBind::GetSharedDefinitionsCollection();
	const asCDefinitions* HostGraph = Host ? Host->GetSharedDefinitions() : nullptr;
	if (!HostGraph || HostGraph->GetState() != asEDefinitionState::Frozen)
	{
		OutDiagnostic = TEXT("HostProcess graph is not frozen.");
		return false;
	}

	const UAngelscriptSettings* Settings = GetDefault<UAngelscriptSettings>();
	const bool bOptimizeByteCode = Settings ? Settings->bOptimizeByteCode : false;

	FCompatFingerprintInput CompatInput;
	CompatInput.HostDefinitions = HostGraph;
	CompatInput.bOptimizeByteCode = bOptimizeByteCode;
	CompatInput.bFloatIsFloat64 = HostGraph->GetOptions().FloatIsFloat64;
	CompatInput.bExpandDefaultArrayToTemplate = HostGraph->GetOptions().ExpandDefaultArrayToTemplate;
	CompatInput.bIncludeJITInstructions = Engine->GetEngineProperty(asEP_INCLUDE_JIT_INSTRUCTIONS) != 0;
	if (Settings)
	{
		CompatInput.ActivePreprocessorDefines = Settings->PreprocessorFlags;
	}
#if WITH_EDITOR
	CompatInput.ActivePreprocessorDefines.AddUnique(TEXT("EDITOR"));
#endif
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	CompatInput.ActivePreprocessorDefines.AddUnique(TEXT("TEST"));
#endif

	const FCompatFingerprint Compat = FModuleCacheStore::ComputeCompatFingerprint(CompatInput);

	OutConfig = FModuleCacheStoreConfig{};
	OutConfig.WritableOverlayRoot = !StartupRequest.CacheOverlayRootOverride.IsEmpty()
		? StartupRequest.CacheOverlayRootOverride
		: FModuleCacheStore::GetDefaultWritableOverlayRoot();
	OutConfig.ReadOnlyCookedBaseRoot = !StartupRequest.CookedCacheBaseRootOverride.IsEmpty()
		? StartupRequest.CookedCacheBaseRootOverride
		: FModuleCacheStore::GetDefaultCookedBaseRoot();
	OutConfig.Compat = Compat;
	OutConfig.bAllowWrites = StartupRequest.bAllowCacheWrites;
	return true;
}

bool FAngelscriptEngine::CompileRuntimeModulesFromCacheAndSources(
	const TArray<FAngelscriptSource>& Sources,
	const TMap<FString, FAngelscriptHash256>& SourceHashes,
	const TMap<FString, TPair<int64, int64>>& SourceFileStats,
	const UE::Angelscript::ModuleCache::FModuleCacheIndex* PreloadedIndex,
	const UE::Angelscript::ModuleCache::FModuleCacheStoreConfig* PrebuiltStoreConfig,
	IAngelscriptSourceProvider& Provider,
	const FString& PackageName,
	TFunctionRef<void()> OnPublishing,
	FString& OutDiagnostic,
	int32& OutPublishedCount)
{
	using namespace UE::Angelscript::ModuleCache;

	check(bRuntimeContext && Engine);
	OutPublishedCount = 0;
	LastModuleCacheStats = FModuleCacheStats{};

	FModuleCacheStoreConfig StoreConfig;
	if (PrebuiltStoreConfig != nullptr)
	{
		StoreConfig = *PrebuiltStoreConfig;
	}
	else if (!BuildRuntimeModuleCacheStoreConfig(StoreConfig, OutDiagnostic))
	{
		return false;
	}

	const UE::Angelscript::Private::FAngelscriptBindCollection* Host = FAngelscriptBind::GetSharedDefinitionsCollection();
	const asCDefinitions* HostGraph = Host ? Host->GetSharedDefinitions() : nullptr;
	if (!HostGraph || HostGraph->GetState() != asEDefinitionState::Frozen)
	{
		OutDiagnostic = TEXT("HostProcess graph is not frozen.");
		return false;
	}

	const FCompatFingerprint Compat = StoreConfig.Compat;

	FModuleCacheStore Store(StoreConfig);
	if (StartupRequest.CacheOverlayRootOverride.IsEmpty() && StoreConfig.bAllowWrites)
	{
		FModuleCacheStore::PruneStaleCompatDirsAsync(StoreConfig.WritableOverlayRoot, Compat.ToShortDirName(), 14);
	}

	const FModuleCacheIndex CachedIndex = PreloadedIndex != nullptr ? *PreloadedIndex : Store.LoadMergedIndex();
	const TMap<FString, FModuleSourceGroup> CurrentGroups = FModuleCachePlanner::GroupSourcesByModule(Sources, SourceHashes, &SourceFileStats);
	LastModuleCacheStats.TotalModules = CurrentGroups.Num();

	FStaticCachePlan Plan = FModuleCachePlanner::PlanStatic(CurrentGroups, CachedIndex);

	// 1. Pre-decode and verify all candidate hit modules in parallel (disk read + DescCodec + ByteCodeCodec + Verifier).
	TArray<FString> CandidateHitNames;
	CandidateHitNames.Reserve(Plan.CleanCandidateHits.Num() + Plan.EarlyCutoffCandidates.Num());
	for (const FString& Name : Plan.CleanCandidateHits) CandidateHitNames.Add(Name);
	for (const FString& Name : Plan.EarlyCutoffCandidates) CandidateHitNames.Add(Name);

	TMap<FString, FPreDecodedModuleArtifact> PreDecodedHits;
	FModuleCachePlanner::PreDecodeAndVerifyParallel(Store, CandidateHitNames, PreDecodedHits, LastModuleCacheStats.DecodeVerifyMs);

	for (const FString& Name : CandidateHitNames)
	{
		const FPreDecodedModuleArtifact* Decoded = PreDecodedHits.Find(Name);
		if (!Decoded || !Decoded->bValid)
		{
			UE_LOG(Angelscript, Warning, TEXT("ModuleCache: invalid or unreadable cache artifact for '%s'; falling back to source compile."), *Name);
			Plan.DirectMissModules.Add(Name);
			++LastModuleCacheStats.FallbackModules;
		}
	}

	// 2. Execute topological waves: decode+link hits, compile misses with early cutoff.
	FAngelscriptEngineScope Scope(*this);
	FMemMark MemoryMark(FMemStack::Get());
	Engine->BeginTemplateInstanceBuildTracking();
	Engine->deferValidationOfTemplateTypes = true;
	Engine->deferCalculatingTemplateSize = true;
	Engine->RequestBuild();
	Engine->PrepareEngine();

	TArray<asCDefinitions*> AttachedScriptSets;
	TMap<FString, const asCDefinitions*> AllScriptDefsByName;
	TMap<FString, FModuleCacheHeader> FinalHeadersByName;
	TMap<FString, FModuleCacheHeader> RecompiledHeadersByName;
	TSet<FString> AccumulatedDeltaTopLevelNames = Plan.DeletedTopLevelNames;
	TArray<TSharedRef<FAngelscriptModuleDesc>> AllPublishedModules;
	TArray<FModuleCacheArtifact> ArtifactsToWrite;

	bool bWavesSucceeded = true;
	const int32 TotalWorkers = FAngelscriptThreadingPolicy::ResolveCompilerWorkerCount();
	const auto SharedWaveTypeContext = AngelscriptEngineBuilderJoin_Private::GetOrCreateEngineTypeContext(HostGraph, *Engine);

	for (const TArray<FString>& Wave : Plan.TopologicalWaves)
	{
		TArray<FString> WaveHits;
		TArray<FString> WaveMisses;

		for (const FString& ModuleName : Wave)
		{
			const FPreDecodedModuleArtifact* PreDecoded = PreDecodedHits.Find(ModuleName);
			const bool bEligibleHit = !Plan.DirectMissModules.Contains(ModuleName)
				&& PreDecoded && PreDecoded->bValid
				&& FModuleCachePlanner::CanModuleEarlyCutoff(
					PreDecoded->Artifact.Header,
					RecompiledHeadersByName,
					Plan.DeletedModules,
					AccumulatedDeltaTopLevelNames);

			if (bEligibleHit)
			{
				WaveHits.Add(ModuleName);
			}
			else
			{
				WaveMisses.Add(ModuleName);
			}
		}

		// 2a. Decode & commit WaveHits (definitions decode in parallel against read-only PriorWaveDeps; register/link serially).
		if (!WaveHits.IsEmpty())
		{
			TArray<asCDefinitions*> PriorWaveDeps;
			PriorWaveDeps.Reserve(1 + AttachedScriptSets.Num());
			PriorWaveDeps.Add(const_cast<asCDefinitions*>(HostGraph));
			for (asCDefinitions* Upstream : AttachedScriptSets)
			{
				PriorWaveDeps.Add(Upstream);
			}

			TArray<TUniquePtr<asCDefinitions>> DecodedDefsArray;
			DecodedDefsArray.SetNum(WaveHits.Num());
			TArray<bool> DecodedOk;
			DecodedOk.Init(false, WaveHits.Num());

			const double DecodeDefsStart = FPlatformTime::Seconds();
			auto DecodeDefsOne = [&](int32 Slot)
			{
				const FPreDecodedModuleArtifact& Pre = PreDecodedHits[WaveHits[Slot]];
				const asEDefinitionsCodecStatus Status = asCDefinitionsCodec::Decode(
					Pre.Artifact.DefinitionsBytes,
					PriorWaveDeps,
					DecodedDefsArray[Slot]);
				DecodedOk[Slot] = (Status == asEDefinitionsCodecStatus::Succeeded && DecodedDefsArray[Slot].IsValid());
			};

			if (TotalWorkers > 1 && WaveHits.Num() > 1)
			{
				ParallelFor(WaveHits.Num(), DecodeDefsOne, EParallelForFlags::Unbalanced);
			}
			else
			{
				for (int32 Slot = 0; Slot < WaveHits.Num(); ++Slot)
				{
					DecodeDefsOne(Slot);
				}
			}
			LastModuleCacheStats.DecodeVerifyMs += (FPlatformTime::Seconds() - DecodeDefsStart) * 1000.0;

			const double LinkStart = FPlatformTime::Seconds();
			TArray<asSDeferredByteCodeLink> CachedDeferredByteCodes;
			CachedDeferredByteCodes.Reserve(WaveHits.Num());
			for (int32 Slot = 0; Slot < WaveHits.Num(); ++Slot)
			{
				const FString& ModuleName = WaveHits[Slot];
				FPreDecodedModuleArtifact& Pre = PreDecodedHits[ModuleName];
				if (!DecodedOk[Slot])
				{
					UE_LOG(Angelscript, Warning, TEXT("ModuleCache: asCDefinitionsCodec::Decode failed for '%s'; falling back to source compile."), *ModuleName);
					++LastModuleCacheStats.FallbackModules;
					WaveMisses.Add(ModuleName);
					continue;
				}

				// Relocate cached Code section AbsoluteFilename/VirtualPath to the live workspace's Sources
				// so cached .asmod artifacts remain 100% relocatable across machines and directories.
				if (const FModuleSourceGroup* LiveGroup = CurrentGroups.Find(ModuleName))
				{
					for (FAngelscriptModuleDesc::FCodeSection& Section : Pre.ModuleDesc->Code)
					{
						for (int32 SrcIdx : LiveGroup->SourceIndices)
						{
							const FAngelscriptSource& LiveSrc = Sources[SrcIdx];
							const FString LiveRel = !LiveSrc.RelativeFilename.IsEmpty() ? LiveSrc.RelativeFilename : LiveSrc.Path;
							if (Section.RelativeFilename == LiveRel)
							{
								Section.AbsoluteFilename = LiveSrc.AbsoluteFilename;
								if (!LiveSrc.VirtualPath.ToString().IsEmpty())
								{
									Section.VirtualPath = LiveSrc.VirtualPath.ToString();
								}
								break;
							}
						}
					}
				}

				asCDefinitions* RegisteredDefs = nullptr;
				FString CommitErr;
				if (!AngelscriptEngineBuilderJoin_Private::CommitCachedModuleArtifact(
					*Engine,
					HostGraph,
					*Pre.ModuleDesc,
					MoveTemp(DecodedDefsArray[Slot]),
					MoveTemp(Pre.ByteCode),
					CommitErr,
					RegisteredDefs,
					&CachedDeferredByteCodes))
				{
					OutDiagnostic = CommitErr;
					bWavesSucceeded = false;
					break;
				}

				AttachedScriptSets.AddUnique(RegisteredDefs);
				AllScriptDefsByName.Add(ModuleName, RegisteredDefs);
				FinalHeadersByName.Add(ModuleName, Pre.Artifact.Header);
				AllPublishedModules.Add(Pre.ModuleDesc.ToSharedRef());

				if (Pre.bFromOverlay) ++LastModuleCacheStats.HitFromOverlay;
				else ++LastModuleCacheStats.HitFromCookedBase;
				if (Plan.EarlyCutoffCandidates.Contains(ModuleName)) ++LastModuleCacheStats.EarlyCutoffHits;
			}
			if (bWavesSucceeded)
			{
				for (asSDeferredByteCodeLink& DeferredLink : CachedDeferredByteCodes)
				{
					const asERegistrationResult LinkResult = asCEngineCompileRegistration::LinkDeferredByteCode(
						*Engine, MoveTemp(DeferredLink));
					if (LinkResult != asERegistrationResult::Succeeded)
					{
						OutDiagnostic = FString::Printf(TEXT("Cached module deferred bytecode link failed: %d"), int32(LinkResult));
						bWavesSucceeded = false;
						break;
					}
				}
				if (bWavesSucceeded)
				{
					for (const FString& ModuleName : WaveHits)
					{
						if (const FPreDecodedModuleArtifact* PrePtr = PreDecodedHits.Find(ModuleName); PrePtr && PrePtr->ModuleDesc.IsValid())
						{
							AngelscriptEngineBuilderJoin_Private::PatchVirtualPathScriptSectionIndices(
								*Engine, *PrePtr->ModuleDesc, AngelscriptEngineBuilderJoin_Private::ScriptSetFromHost(*PrePtr->ModuleDesc));
						}
					}
				}
			}
			LastModuleCacheStats.LinkRegisterMs += (FPlatformTime::Seconds() - LinkStart) * 1000.0;

			if (!bWavesSucceeded)
			{
				break;
			}
		}

		// 2b. Build raw module shells & compile WaveMisses via single-pass asCBuilder (reusing AttachedScriptSets from prior/current hit waves).
		if (!WaveMisses.IsEmpty())
		{
			const double CompileStart = FPlatformTime::Seconds();
			TArray<FAngelscriptRawModuleBuildInput> RawInputs;
			for (const FString& ModuleName : WaveMisses)
			{
				const FModuleSourceGroup& Group = CurrentGroups[ModuleName];
				for (int32 SrcIdx : Group.SourceIndices)
				{
					RawInputs.Add(FAngelscriptRawModuleBuildInput{ &Sources[SrcIdx], false });
				}
			}
			TArray<TSharedRef<FAngelscriptModuleDesc>> MissedModules;
			FString ShellError;
			if (!FAngelscriptSinglePassASTLowering::BuildRawModuleShells(
				RawInputs, &Provider, MissedModules, ShellError))
			{
				OutDiagnostic = TEXT("Source load failed: ") + ShellError;
				bWavesSucceeded = false;
				break;
			}
			FString FailureFilename;
			TArray<asCDefinitions*> UpdatedAttachedSets;
			struct FCapturedMissedModule
			{
				const FAngelscriptModuleDesc* Desc = nullptr;
				const asCDefinitions* Defs = nullptr;
				AngelscriptEngineBuilderJoin_Private::FBuiltByteCodeCapture ByteCodeCapture;
			};
			TArray<FCapturedMissedModule> CapturedMissedModules;
			CapturedMissedModules.Reserve(MissedModules.Num());

			const bool bBuilt = AngelscriptEngineBuilderJoin_Private::CompileInitialModulesThroughBuilder(
				*Engine,
				MissedModules,
				/*bReplaceExisting=*/ false,
				TempNameIndex,
				OutDiagnostic,
				&FailureFilename,
				/*ObserveStage=*/ {},
				AttachedScriptSets,
				[&](const FAngelscriptModuleDesc& CommittedDesc,
					const asCDefinitions& CommittedDefs,
					AngelscriptEngineBuilderJoin_Private::FBuiltByteCodeCapture&& ByteCodeCapture)
				{
					AllScriptDefsByName.Add(CommittedDesc.ModuleName, &CommittedDefs);
					CapturedMissedModules.Add(FCapturedMissedModule{ &CommittedDesc, &CommittedDefs, MoveTemp(ByteCodeCapture) });
				},
				&UpdatedAttachedSets,
				SharedWaveTypeContext);
			LastModuleCacheStats.CompileMs += (FPlatformTime::Seconds() - CompileStart) * 1000.0;

			if (!bBuilt)
			{
				const FString CompileDiagnostics = FormatDiagnostics();
				if (!CompileDiagnostics.IsEmpty()) OutDiagnostic += TEXT("\n") + CompileDiagnostics;
				if (!FailureFilename.IsEmpty()) OutDiagnostic = FailureFilename + TEXT(": ") + OutDiagnostic;
				bWavesSucceeded = false;
				break;
			}

			// Pass 1: pre-populate export summaries for all newly compiled modules in this wave
			// so reverse-alphabetical and mutual cross-module references resolve exact provider digests.
			for (const FCapturedMissedModule& Cap : CapturedMissedModules)
			{
				if (!Cap.Desc || !Cap.Defs) continue;
				AS_NAMESPACE_QUALIFIER asSDefinitionsExportSummary ExportSummary;
				if (AS_NAMESPACE_QUALIFIER asCDefinitionsCodec::ComputeExportSummary(*Cap.Defs, ExportSummary)
					== AS_NAMESPACE_QUALIFIER asEDefinitionsCodecStatus::Succeeded)
				{
					FModuleCacheHeader PreHeader;
					PreHeader.ModuleName = Cap.Desc->ModuleName;
					PreHeader.ExportedInterfaceHash = ExportSummary.InterfaceHash;
					PreHeader.TopLevelSymbolNames = MoveTemp(ExportSummary.TopLevelSymbolNames);
					PreHeader.ExportedSymbolContracts = MoveTemp(ExportSummary.SymbolContractDigests);
					FinalHeadersByName.Add(Cap.Desc->ModuleName, MoveTemp(PreHeader));
				}
			}

			// Pass 2: build complete FModuleCacheArtifact with accurate ResolvedDependencies and SymbolRequirements.
			for (FCapturedMissedModule& Cap : CapturedMissedModules)
			{
				if (!Cap.Desc || !Cap.Defs) continue;
				if (const FModuleSourceGroup* Group = CurrentGroups.Find(Cap.Desc->ModuleName))
				{
					FModuleCacheArtifact NewArtifact;
					if (FModuleCachePlanner::BuildModuleCacheArtifactFromCapturedByteCode(
						Compat,
						*Group,
						*Cap.Desc,
						*Cap.Defs,
						MoveTemp(Cap.ByteCodeCapture.EncodedBytes),
						Cap.ByteCodeCapture.Requirements,
						AllScriptDefsByName,
						FinalHeadersByName,
						NewArtifact))
					{
						if (const FModuleCacheHeader* OldHeader = CachedIndex.Modules.Find(Cap.Desc->ModuleName))
						{
							const TSet<FString> Delta = FModuleCachePlanner::ComputeDeltaTopLevelNames(
								OldHeader->TopLevelSymbolNames,
								NewArtifact.Header.TopLevelSymbolNames);
							AccumulatedDeltaTopLevelNames.Append(Delta);
						}
						else
						{
							const TSet<FString> Delta = FModuleCachePlanner::ComputeDeltaTopLevelNames(
								{},
								NewArtifact.Header.TopLevelSymbolNames);
							AccumulatedDeltaTopLevelNames.Append(Delta);
						}
						FinalHeadersByName.Add(Cap.Desc->ModuleName, NewArtifact.Header);
						RecompiledHeadersByName.Add(Cap.Desc->ModuleName, NewArtifact.Header);
						ArtifactsToWrite.Add(MoveTemp(NewArtifact));
					}
				}
			}

			AttachedScriptSets = MoveTemp(UpdatedAttachedSets);
			LastModuleCacheStats.CompiledModules += MissedModules.Num();
			AllPublishedModules.Append(MissedModules);
		}
	}

	Engine->deferValidationOfTemplateTypes = false;
	Engine->deferCalculatingTemplateSize = false;
	Engine->BuildCompleted();
	Engine->EndTemplateInstanceBuildTracking();

	if (!bWavesSucceeded)
	{
		return false;
	}

	// 3. Publish all modules through UE ClassGen (CompileInitialModulesThroughBuilder skips them since ScriptModule != nullptr).
	if (!CompileRuntimeModules(AllPublishedModules, PackageName, OnPublishing, OutDiagnostic))
	{
		return false;
	}

	OutPublishedCount = AllPublishedModules.Num();
	ActiveModuleCacheCompat = Compat;
	ActiveModuleCacheHeaders = FinalHeadersByName;
	PopulateModuleDependencyIndexFromCacheHeaders(FinalHeadersByName);

	// 4. Persist newly compiled artifacts + remove deleted overlay entries into ModuleCache.aspack.
	if (StoreConfig.bAllowWrites && (!ArtifactsToWrite.IsEmpty() || !Plan.DeletedModules.IsEmpty() || CachedIndex.Modules.Num() != FinalHeadersByName.Num()))
	{
		LastModuleCacheStats.WrittenModules = ArtifactsToWrite.Num();

		FModuleCacheWriteBatch WriteBatch;
		WriteBatch.StoreConfig = StoreConfig;
		WriteBatch.UpdatedArtifacts = MoveTemp(ArtifactsToWrite);
		WriteBatch.DeletedModules = Plan.DeletedModules.Array();
		if (HostGraph && !IFileManager::Get().FileExists(*Store.GetOverlayPackPath()))
		{
			// Retain immutable HostGraph lease so HostSnapshot encoding runs off the main thread.
			WriteBatch.OptionalHostGraphLease = MakeShared<asCDefinitionGraphLease, ESPMode::ThreadSafe>(const_cast<asCDefinitions*>(HostGraph)->RetainGraph());
		}

		GetOrCreateAsyncModuleCacheWriter().Enqueue(MoveTemp(WriteBatch), StartupRequest.bSynchronousCacheWrite);
	}

	UE_LOG(Angelscript, Log,
		TEXT("ModuleCache[%s]: total=%d hit(overlay=%d,cooked=%d,earlyCutoff=%d) compiled=%d fallback=%d written=%d (decode=%.1fms compile=%.1fms link=%.1fms)"),
		*Compat.ToShortDirName(),
		LastModuleCacheStats.TotalModules,
		LastModuleCacheStats.HitFromOverlay,
		LastModuleCacheStats.HitFromCookedBase,
		LastModuleCacheStats.EarlyCutoffHits,
		LastModuleCacheStats.CompiledModules,
		LastModuleCacheStats.FallbackModules,
		LastModuleCacheStats.WrittenModules,
		LastModuleCacheStats.DecodeVerifyMs,
		LastModuleCacheStats.CompileMs,
		LastModuleCacheStats.LinkRegisterMs);

	return true;
}

void FAngelscriptEngine::PopulateModuleDependencyIndexFromCacheHeaders(
	const TMap<FString, UE::Angelscript::ModuleCache::FModuleCacheHeader>& HeadersByName)
{
	ModuleDependencyIndex.Reset();

	TMap<const asCDefinitions*, FString> DefsToModuleName;
	TMap<FString, const asCDefinitions*> ModuleToDefs;
	for (const TSharedRef<FAngelscriptModuleDesc>& ActiveMod : GetActiveModules())
	{
		if (ActiveMod->RuntimeDefinitions.IsValid() && ActiveMod->RuntimeDefinitions->Get())
		{
			const asCDefinitions* Defs = ActiveMod->RuntimeDefinitions->Get();
			DefsToModuleName.Add(Defs, ActiveMod->ModuleName);
			ModuleToDefs.Add(ActiveMod->ModuleName, Defs);
		}
	}

	for (const TPair<FString, UE::Angelscript::ModuleCache::FModuleCacheHeader>& Pair : HeadersByName)
	{
		TSet<FString> LayoutDeps;
		TSet<AS_NAMESPACE_QUALIFIER asSStableKey> ExportedLayoutKeys;
		if (const asCDefinitions* const* FoundDefs = ModuleToDefs.Find(Pair.Key))
		{
			FAngelscriptModuleDependencyIndex::ExtractLayoutMetadata(
				**FoundDefs, DefsToModuleName, LayoutDeps, ExportedLayoutKeys);
		}
		ModuleDependencyIndex.UpsertModule(Pair.Value, MoveTemp(LayoutDeps), MoveTemp(ExportedLayoutKeys));
	}
}

void FAngelscriptEngine::UpdateModuleDependencyIndex(
	const TArray<TSharedRef<FAngelscriptModuleDesc>>& CompiledModules,
	const TArray<FString>& RemovedModules,
	const TArray<FAngelscriptSource>* Sources,
	const TMap<FString, FAngelscriptHash256>* SourceHashes)
{
	using namespace UE::Angelscript::ModuleCache;

	for (const FString& Removed : RemovedModules)
	{
		ModuleDependencyIndex.RemoveModule(Removed);
		PendingDependencyRequirements.Remove(Removed);
	}

	if (CompiledModules.IsEmpty())
	{
		return;
	}

	TMap<FString, FModuleSourceGroup> CurrentGroups;
	if (Sources != nullptr && SourceHashes != nullptr)
	{
		CurrentGroups = FModuleCachePlanner::GroupSourcesByModule(*Sources, *SourceHashes);
	}

	TMap<FString, const asCDefinitions*> AllScriptDefsByName;
	TMap<const asCDefinitions*, FString> DefsToModuleName;
	for (const TSharedRef<FAngelscriptModuleDesc>& ActiveMod : GetActiveModules())
	{
		if (ActiveMod->RuntimeDefinitions.IsValid() && ActiveMod->RuntimeDefinitions->Get())
		{
			const asCDefinitions* Defs = ActiveMod->RuntimeDefinitions->Get();
			AllScriptDefsByName.Add(ActiveMod->ModuleName, Defs);
			DefsToModuleName.Add(Defs, ActiveMod->ModuleName);
		}
	}

	// Pass 1: build export summaries for all freshly compiled modules so mutual references
	// and intra-batch dependencies resolve exact ExportedInterfaceHash / ContractDigests.
	TMap<FString, FModuleCacheHeader> WorkingHeaders = ModuleDependencyIndex.GetAllHeaders();
	TMap<FString, FModuleSourceGroup> ResolvedGroups;
	ResolvedGroups.Reserve(CompiledModules.Num());

	for (const TSharedRef<FAngelscriptModuleDesc>& Mod : CompiledModules)
	{
		if (Mod->bCompileError || Mod->bModuleSwapInError)
		{
			continue;
		}
		const asCDefinitions* Defs = (Mod->RuntimeDefinitions.IsValid() ? Mod->RuntimeDefinitions->Get() : nullptr);
		if (!Defs)
		{
			continue;
		}
		FModuleSourceGroup Group;
		if (const FModuleSourceGroup* FoundGroup = CurrentGroups.Find(Mod->ModuleName))
		{
			Group = *FoundGroup;
		}
		else
		{
			Group.ModuleName = Mod->ModuleName;
			for (const FAngelscriptModuleDesc::FCodeSection& Section : Mod->Code)
			{
				FSourceFileHashEntry Entry;
				Entry.RelativePath = Section.RelativeFilename;
				Group.SourceFileHashes.Add(MoveTemp(Entry));
			}
			Group.SourceFileHashes.Sort([](const FSourceFileHashEntry& A, const FSourceFileHashEntry& B)
			{
				return A.RelativePath.Compare(B.RelativePath, ESearchCase::CaseSensitive) < 0;
			});
		}
		ResolvedGroups.Add(Mod->ModuleName, Group);

		AS_NAMESPACE_QUALIFIER asSDefinitionsExportSummary Summary;
		if (AS_NAMESPACE_QUALIFIER asCDefinitionsCodec::ComputeExportSummary(*Defs, Summary)
			== AS_NAMESPACE_QUALIFIER asEDefinitionsCodecStatus::Succeeded)
		{
			FModuleCacheHeader PreHeader;
			PreHeader.ModuleName = Mod->ModuleName;
			PreHeader.ExportedInterfaceHash = Summary.InterfaceHash;
			PreHeader.TopLevelSymbolNames = MoveTemp(Summary.TopLevelSymbolNames);
			PreHeader.ExportedSymbolContracts = MoveTemp(Summary.SymbolContractDigests);
			WorkingHeaders.Add(Mod->ModuleName, MoveTemp(PreHeader));
		}
	}

	// Pass 2: build complete FModuleCacheHeader + layout metadata for every compiled module.
	for (const TSharedRef<FAngelscriptModuleDesc>& Mod : CompiledModules)
	{
		if (Mod->bCompileError || Mod->bModuleSwapInError)
		{
			continue;
		}
		const asCDefinitions* Defs = (Mod->RuntimeDefinitions.IsValid() ? Mod->RuntimeDefinitions->Get() : nullptr);
		const FModuleSourceGroup* Group = ResolvedGroups.Find(Mod->ModuleName);
		if (!Defs || !Group)
		{
			continue;
		}

		TConstArrayView<AS_NAMESPACE_QUALIFIER asSByteCodeRequirement> Reqs;
		if (const TSharedPtr<FPendingDependencyRequirements>* CapturedReqs = PendingDependencyRequirements.Find(Mod->ModuleName);
			CapturedReqs && CapturedReqs->IsValid())
		{
			Reqs = MakeArrayView((*CapturedReqs)->Requirements);
		}

		FModuleCacheHeader Header;
		if (FModuleCachePlanner::BuildModuleHeader(
			ActiveModuleCacheCompat,
			*Group,
			*Mod,
			*Defs,
			Reqs,
			AllScriptDefsByName,
			WorkingHeaders,
			Header))
		{
			TSet<FString> LayoutDeps;
			TSet<AS_NAMESPACE_QUALIFIER asSStableKey> ExportedLayoutKeys;
			FAngelscriptModuleDependencyIndex::ExtractLayoutMetadata(
				*Defs, DefsToModuleName, LayoutDeps, ExportedLayoutKeys);
			WorkingHeaders.Add(Mod->ModuleName, Header);
			ModuleDependencyIndex.UpsertModule(Header, MoveTemp(LayoutDeps), MoveTemp(ExportedLayoutKeys));
		}
		PendingDependencyRequirements.Remove(Mod->ModuleName);
	}
}

void FAngelscriptEngine::PersistReloadedModulesToCache(
	const TArray<FAngelscriptSource>& Sources,
	const TMap<FString, FAngelscriptHash256>& SourceHashes,
	const TArray<TSharedRef<FAngelscriptModuleDesc>>& CompiledModules,
	const TArray<FString>& RemovedModules)
{
	using namespace UE::Angelscript::ModuleCache;

	if (!ResolveModuleCacheEnabled() || !StartupRequest.bAllowCacheWrites || !ActiveModuleCacheCompat.IsValid())
	{
		PendingReloadCacheCaptures.Reset();
		return;
	}

	const TMap<FString, FModuleSourceGroup> CurrentGroups =
		FModuleCachePlanner::GroupSourcesByModule(Sources, SourceHashes);

	TMap<FString, const asCDefinitions*> AllScriptDefsByName;
	for (const TSharedRef<FAngelscriptModuleDesc>& ActiveMod : GetActiveModules())
	{
		if (ActiveMod->RuntimeDefinitions.IsValid() && ActiveMod->RuntimeDefinitions->Get())
		{
			AllScriptDefsByName.Add(ActiveMod->ModuleName, ActiveMod->RuntimeDefinitions->Get());
		}
	}

	for (const FString& Removed : RemovedModules)
	{
		ActiveModuleCacheHeaders.Remove(Removed);
	}

	TArray<FModuleCacheArtifact> ArtifactsToWrite;
	for (const TSharedRef<FAngelscriptModuleDesc>& Mod : CompiledModules)
	{
		TSharedPtr<FReloadCapturedModuleArtifact>* Captured = PendingReloadCacheCaptures.Find(Mod->ModuleName);
		const FModuleSourceGroup* Group = CurrentGroups.Find(Mod->ModuleName);
		const asCDefinitions* Defs = (Mod->RuntimeDefinitions.IsValid() ? Mod->RuntimeDefinitions->Get() : nullptr);
		if (!Captured || !Captured->IsValid() || !Group || !Defs)
		{
			continue;
		}
		FModuleCacheArtifact Artifact;
		TArray<uint8> ByteCodeCopy = (*Captured)->EncodedByteCode;
		if (FModuleCachePlanner::BuildModuleCacheArtifactFromCapturedByteCode(
			ActiveModuleCacheCompat,
			*Group,
			*Mod,
			*Defs,
			MoveTemp(ByteCodeCopy),
			(*Captured)->Requirements,
			AllScriptDefsByName,
			ActiveModuleCacheHeaders,
			Artifact))
		{
			if (!(*Captured)->EncodedModuleDesc.IsEmpty())
			{
				Artifact.ModuleDescBytes = (*Captured)->EncodedModuleDesc;
			}
			ActiveModuleCacheHeaders.Add(Mod->ModuleName, Artifact.Header);
			ArtifactsToWrite.Add(MoveTemp(Artifact));
		}
	}
	PendingReloadCacheCaptures.Reset();

	if (ArtifactsToWrite.IsEmpty() && RemovedModules.IsEmpty())
	{
		return;
	}

	FModuleCacheStoreConfig StoreConfig;
	StoreConfig.WritableOverlayRoot = !StartupRequest.CacheOverlayRootOverride.IsEmpty()
		? StartupRequest.CacheOverlayRootOverride
		: FModuleCacheStore::GetDefaultWritableOverlayRoot();
	StoreConfig.ReadOnlyCookedBaseRoot = !StartupRequest.CookedCacheBaseRootOverride.IsEmpty()
		? StartupRequest.CookedCacheBaseRootOverride
		: FModuleCacheStore::GetDefaultCookedBaseRoot();
	StoreConfig.Compat = ActiveModuleCacheCompat;
	StoreConfig.bAllowWrites = StartupRequest.bAllowCacheWrites;

	FModuleCacheWriteBatch WriteBatch;
	WriteBatch.StoreConfig = StoreConfig;
	WriteBatch.UpdatedArtifacts = MoveTemp(ArtifactsToWrite);
	WriteBatch.DeletedModules = RemovedModules;

	GetOrCreateAsyncModuleCacheWriter().Enqueue(MoveTemp(WriteBatch), StartupRequest.bSynchronousCacheWrite);
}

UE::Angelscript::ModuleCache::FAsyncModuleCacheWriter& FAngelscriptEngine::GetOrCreateAsyncModuleCacheWriter() const
{
	if (!AsyncModuleCacheWriter.IsValid())
	{
		AsyncModuleCacheWriter = MakeShared<UE::Angelscript::ModuleCache::FAsyncModuleCacheWriter, ESPMode::ThreadSafe>();
	}
	return *AsyncModuleCacheWriter;
}

void FAngelscriptEngine::FlushPendingCacheWrites() const
{
	if (AsyncModuleCacheWriter.IsValid())
	{
		AsyncModuleCacheWriter->Flush();
	}
}

bool FAngelscriptEngine::HasPendingCacheWrites() const
{
	return AsyncModuleCacheWriter.IsValid() && AsyncModuleCacheWriter->HasPendingWrites();
}

void FAngelscriptEngine::FlushPendingModuleCacheTasks() const
{
	FlushPendingCacheWrites();
}

bool FAngelscriptEngine::ExportCookedModuleCache(const FString& TargetCookedRoot, FString& OutError) const
{
	using namespace UE::Angelscript::ModuleCache;

	FlushPendingCacheWrites();

	if (!IsReady() || !ActiveModuleCacheCompat.IsValid())
	{
		OutError = TEXT("Engine is not ready or module cache compatibility fingerprint is unavailable.");
		return false;
	}
	if (TargetCookedRoot.IsEmpty())
	{
		OutError = TEXT("TargetCookedRoot cannot be empty.");
		return false;
	}

	FModuleCacheStoreConfig ReadConfig;
	ReadConfig.WritableOverlayRoot = !StartupRequest.CacheOverlayRootOverride.IsEmpty()
		? StartupRequest.CacheOverlayRootOverride
		: FModuleCacheStore::GetDefaultWritableOverlayRoot();
	ReadConfig.ReadOnlyCookedBaseRoot = !StartupRequest.CookedCacheBaseRootOverride.IsEmpty()
		? StartupRequest.CookedCacheBaseRootOverride
		: FModuleCacheStore::GetDefaultCookedBaseRoot();
	ReadConfig.Compat = ActiveModuleCacheCompat;
	ReadConfig.bAllowWrites = false;

	FModuleCacheStore ReaderStore(ReadConfig);
	const FString TargetCompatDir = FPaths::Combine(TargetCookedRoot, ActiveModuleCacheCompat.ToShortDirName());
	if (!IFileManager::Get().MakeDirectory(*TargetCompatDir, true))
	{
		OutError = TEXT("Failed to create cooked module cache directory: ") + TargetCompatDir;
		return false;
	}

	TArray<FModuleCacheArtifact> ExportedArtifacts;
	ExportedArtifacts.Reserve(ActiveModuleCacheHeaders.Num());
	for (const TPair<FString, FModuleCacheHeader>& Pair : ActiveModuleCacheHeaders)
	{
		FModuleCacheArtifact Art;
		if (!ReaderStore.ReadArtifact(Pair.Key, Art))
		{
			OutError = TEXT("Missing cached artifact for module during cook export: ") + Pair.Key;
			return false;
		}
		Art.Header.Compression = ECompressionKind::None;
		ExportedArtifacts.Add(MoveTemp(Art));
	}

	TArray<uint8> HostSnapshotBytes;
	ReaderStore.ReadHostSnapshot(HostSnapshotBytes);

	const FString TargetPackPath = FPaths::Combine(TargetCompatDir, FModuleCacheStore::PackFilename);
	if (!FModuleCacheStore::WriteCompactPackFile(TargetPackPath, ActiveModuleCacheCompat, ExportedArtifacts, HostSnapshotBytes))
	{
		OutError = TEXT("Failed to write cooked ModuleCache.aspack to: ") + TargetPackPath;
		return false;
	}

	return true;
}

bool FAngelscriptEngine::PrepareRuntimeGlobalReferences(FString& OutDiagnostic)
{
	if (!bRuntimeContext) return true;
	RuntimeGlobalReferences = MakeUnique<FAngelscriptGlobalReferences>();
	return RuntimeGlobalReferences->Prepare(*static_cast<asCScriptEngine*>(Engine), OutDiagnostic);
}

void FAngelscriptEngine::CollectRuntimeGlobalReferences(FReferenceCollector& Collector) const
{
	if (RuntimeGlobalReferences && Engine && TypeDatabase)
		RuntimeGlobalReferences->Collect(*static_cast<asCScriptEngine*>(Engine), *TypeDatabase, Collector);
}

void FAngelscriptEngine::RetireRuntimeContext()
{
	if (!Engine) return;
	// Native collections can outlive this SDK. Deinitialize their owned script
	// instances while callbacks still have valid functions and type storage.
	TArray<UClass*> OwnedSubsystemClasses;
	for (UClass* ClassObject : TObjectRange<UClass>())
	{
		const UASClass* ScriptClass = UASClass::GetFirstASClass(ClassObject);
		if (ScriptClass && ScriptClass->OwnerScriptEngine == Engine
			&& ClassObject->IsChildOf(USubsystem::StaticClass()))
			OwnedSubsystemClasses.Add(ClassObject);
	}
	for (UClass* Class : OwnedSubsystemClasses)
		FSubsystemCollectionBase::DeactivateExternalSubsystem(Class);
	Engine->SetNativeReferenceCastCallback(nullptr);
	UninstallJITCoordinator();
	bReadyForPublication = false;
	FunctionRouteState.Reset();
	ReleaseContextsForScriptEngine(GAngelscriptContextPool.FreeContexts, Engine);
	ReleaseContextsForScriptEngine(GlobalContextPool, Engine);
	InterfaceMethodSignatures.Reset();
	// A surviving UE instance must lose every route into SDK-owned memory first.
	for (UClass* ClassObject : TObjectRange<UClass>())
	{
		auto* Class = Cast<UASClass>(ClassObject);
		if (!Class || Class->OwnerScriptEngine != Engine) continue;
		Class->ScriptTypePtr = nullptr;
		Class->OwnerScriptEngine = nullptr;
		Class->ConstructFunction = nullptr;
		Class->DefaultsFunction = nullptr;
		for (TFieldIterator<UFunction> It(Class, EFieldIteratorFlags::ExcludeSuper); It; ++It)
		{
			if (auto* Function = Cast<UASFunction>(*It))
			{
				Function->ScriptFunction = nullptr;
				Function->ValidateFunction = nullptr;
			}
		}
		if (Class->IsRooted()) Class->RemoveFromRoot();
		Class->ClearFlags(RF_Standalone);
	}
	auto RetirePackage = [&](UPackage* Package, bool bPublished, bool bRooted)
	{
		if (!Package) return;
		ForEachObjectWithPackage(Package, [](UObject* Object)
		{
			if (auto* Struct = Cast<UASStruct>(Object))
			{
				Struct->ScriptType = nullptr;
				Struct->UpdateScriptType();
			}
			if (Object->IsRooted()) Object->RemoveFromRoot();
			Object->ClearFlags(RF_Standalone);
			return true;
		}, false);
		if (bPublished)
		{
			// Reflection objects may outlive their SDK. Retire this owner's public
			// name without collecting or replacing objects still held by UE.
			const FString RetiredName = Package->GetName() + TEXT("_Retired_")
				+ FGuid::NewGuid().ToString(EGuidFormats::Digits);
			const ERenameFlags RenameFlags = REN_DontCreateRedirectors | REN_NonTransactional;
			if (Package->Rename(*RetiredName, nullptr, RenameFlags | REN_Test)
				&& Package->Rename(*RetiredName, nullptr, RenameFlags))
			{
#if WITH_METADATA
				AngelscriptEngineRuntimeHelpers_Private::RehashRuntimePackageMetadata(*Package);
#endif
				Package->ClearPackageFlags(PKG_CompiledIn);
				Package->SetFlags(RF_Transient);
			}
			else
			{
				UE_LOG(Angelscript, Error, TEXT("Could not retire the stopped Runtime package: %s"), *Package->GetName());
			}
		}
		if (bRooted) Package->RemoveFromRoot();
	};
	RetirePackage(AngelscriptPackage, bRuntimePackagePublished, bRuntimePackageRooted);
	bRuntimePackagePublished = false;
	bRuntimePackageRooted = false;
	FAngelscriptStaticTypeInfoRegistry::ClearForEngine(Engine);
	AngelscriptEngineBuilderJoin_Private::ClearEngineTypeContext(Engine);
	ActiveClassesByName.Reset();
	ActiveEnumsByName.Reset();
	ActiveDelegatesByName.Reset();
	ActiveModules.Reset();
	ModulesByScriptModule.Reset();
	TransientSnippetModules.Reset();
	RuntimeGlobalReferences.Reset();
	AngelscriptPackage = nullptr;
	Engine->SetUserData(nullptr, GetAngelscriptRuntimeEngineOwnerUserDataType());
}

bool FAngelscriptEngine::Initialize()
{
	NextCompileASTRetentionPolicy = RuntimeConfig.InitialASTRetentionPolicy;
	if (bReadyForPublication)
	{
		return true;
	}
	if (Engine != nullptr)
	{
		return false;
	}

	bReadyForPublication = false;
	FAngelscriptEngineScope ScopedInitializingEngine(*this);

	PreInitialize_GameThread();

	if (ShouldInitializeThreaded())
	{
		const bool bInitializationSucceeded = ExecuteThreadedInitializationAndWait([this]()
		{
			FGCScopeGuard GCLock;

			auto* RealGameThreadTLD = GameThreadTLD;
			GameThreadTLD = asCThreadManager::GetLocalData();
			GameThreadTLD->primaryContext = RealGameThreadTLD->primaryContext;

			const bool bSucceeded = Initialize_AnyThread();

			GameThreadTLD->primaryContext = nullptr;
			GameThreadTLD = RealGameThreadTLD;
			return bSucceeded;
		});

		if (!bInitializationSucceeded)
		{
			#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
			FAngelscriptBindExecutionObservation::RecordPublicationResult(this, false);
			#endif
			return false;
		}
	}
	else
	{
		if (!Initialize_AnyThread())
		{
			#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
			FAngelscriptBindExecutionObservation::RecordPublicationResult(this, false);
			#endif
			return false;
		}
	}

	PostInitialize_GameThread();
	bReadyForPublication = true;
	if (RuntimeConfig.Purpose != EAngelscriptEnginePurpose::StaticJITGeneration)
	{
		FAngelscriptEngineExtensionRegistry::Get().AttachEngine(*this);
		bExtensionsAttached = true;
	}
	#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	FAngelscriptBindExecutionObservation::RecordPublicationResult(this, true);
	#endif
	return true;
}

bool FAngelscriptEngine::InitializeWithoutInitialCompile()
{
	if (Engine != nullptr)
	{
		return bReadyForPublication;
	}
	NextCompileASTRetentionPolicy = RuntimeConfig.InitialASTRetentionPolicy;
	bReadyForPublication = false;
	FAngelscriptEngineScope ScopedInitializingEngine(*this);

	bSimulateCooked = RuntimeConfig.bSimulateCooked;
	bTestErrors = RuntimeConfig.bTestErrors;
	bForcePreprocessEditorCode = RuntimeConfig.bForcePreprocessEditorCode;
	bOverrideTargetPreprocessorFlags =
		RuntimeConfig.bOverrideTargetPreprocessorFlags;
	bTargetEditor = RuntimeConfig.bTargetEditor;
	bTargetEditorOnlyData = RuntimeConfig.bTargetEditorOnlyData;
	bTargetRelease = RuntimeConfig.bTargetRelease;
	bTargetTest = RuntimeConfig.bTargetTest;
	bUseEditorScripts = WITH_EDITOR
		&& ((RuntimeConfig.bIsEditor && !RuntimeConfig.bRunningCommandlet) || bForcePreprocessEditorCode)
		&& !bSimulateCooked;
	bCollectStaticJITCompatibilityBinds =
		RuntimeConfig.bCollectStaticJITCompatibilityBinds;
	bScriptDevelopmentMode = RuntimeConfig.bIsEditor || RuntimeConfig.bDevelopmentMode;

	PreInitialize_GameThread();

	Engine->SetEngineProperty(asEP_ALLOW_UNSAFE_REFERENCES, 1);
	Engine->SetEngineProperty(asEP_USE_CHARACTER_LITERALS, 1);
	Engine->SetEngineProperty(asEP_ALLOW_MULTILINE_STRINGS, 1);
	Engine->SetEngineProperty(asEP_SCRIPT_SCANNER, 1);
	Engine->SetEngineProperty(asEP_OPTIMIZE_BYTECODE, 1);
	Engine->SetEngineProperty(asEP_AUTO_GARBAGE_COLLECT, 0);
	Engine->SetEngineProperty(asEP_ALTER_SYNTAX_NAMED_ARGS, 1);
	Engine->SetEngineProperty(asEP_DISALLOW_VALUE_ASSIGN_FOR_REF_TYPE, 1);
	Engine->SetEngineProperty(asEP_ALLOW_IMPLICIT_HANDLE_TYPES, 1);
	Engine->SetEngineProperty(asEP_REQUIRE_ENUM_SCOPE, 1);
	Engine->SetEngineProperty(asEP_ALWAYS_IMPL_DEFAULT_CONSTRUCT, 1);
	Engine->SetEngineProperty(asEP_ALWAYS_IMPL_DEFAULT_COPY, 1);
	Engine->SetEngineProperty(asEP_ALWAYS_IMPL_DEFAULT_COPY_CONSTRUCT, 1);
	Engine->SetEngineProperty(asEP_MEMBER_INIT_MODE, 0);
	Engine->SetEngineProperty(asEP_TYPECHECK_SWITCH_ENUMS, 1);
	Engine->SetEngineProperty(asEP_FLOAT_IS_FLOAT64, ConfigSettings->bScriptFloatIsFloat64 ? 1 : 0);
	Engine->SetEngineProperty(asEP_ALLOW_DOUBLE_TYPE, ConfigSettings->bDeprecateDoubleType ? 0 : 1);
	Engine->SetEngineProperty(asEP_WARN_ON_FLOAT_CONSTANTS_FOR_DOUBLES, ConfigSettings->bWarnOnFloatConstantsForDoubleValues ? 1 : 0);
	Engine->SetEngineProperty(asEP_WARN_INTEGER_DIVISION, ConfigSettings->bWarnIntegerDivision ? 1 : 0);

	Engine->SetEngineProperty(asEP_AUTOMATIC_IMPORTS, 1);

	// Editor-hosted generation must configure target-dependent bytecode
	// properties exactly as the requested packaged target would. Shipping/Test
	// builds omit line cues even though the commandlet host has debug support.
#if UE_BUILD_SHIPPING || UE_BUILD_TEST
	const bool bBuildWithoutLineCues = true;
#else
	const bool bBuildWithoutLineCues =
		bOverrideTargetPreprocessorFlags && bTargetRelease;
#endif
	if (bBuildWithoutLineCues)
	{
		Engine->SetEngineProperty(asEP_BUILD_WITHOUT_LINE_CUES, 1);
	}

	Engine->SetMessageCallback(asFUNCTION(LogAngelscriptError), 0, asCALL_CDECL);
	Engine->SetContextCallbacks(&AngelscriptRequestContext, &AngelscriptReturnContext, nullptr);

	// Construct the engine's owned databases as direct TUniquePtr<...> fields
	// on FAngelscriptEngine.
	if (!TypeDatabase.IsValid())
	{
		TypeDatabase = MakeUnique<FAngelscriptTypeDatabase>();
	}
	if (!BindState.IsValid())
	{
		BindState = MakeUnique<FAngelscriptBindState>();
	}
	if (!ToStringList.IsValid())
	{
		ToStringList = MakeUnique<TArray<FToStringType>>();
	}
	if (!BindDatabase.IsValid())
	{
		LLM_SCOPE_BYTAG(Angelscript);
		BindDatabase = MakeUnique<FAngelscriptBindDatabase>();
	}
	if (!BlueprintEventSignatureRegistry.IsValid())
	{
		BlueprintEventSignatureRegistry = MakeUnique<FBlueprintEventSignatureRegistry>();
	}
	if (!DocumentationState.IsValid())
	{
		DocumentationState = MakeUnique<FAngelscriptDocumentationState>();
	}
#if AS_CAN_GENERATE_JIT
	if (!NativeFormState.IsValid())
	{
		NativeFormState = MakeUnique<FAngelscriptNativeFormState>();
	}
#endif

	{
		FAngelscriptEngineScope ScopedTestingEngine(*this);
		if (!BindScriptTypes())
		{
			#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
			FAngelscriptBindExecutionObservation::RecordPublicationResult(this, false);
			#endif
			return false;
		}
		if (TypeDatabase.IsValid())
		{
			SeedHostScriptObjectType(*TypeDatabase);
			if (BindDatabase.IsValid())
			{
				SeedHostScriptDelegateTypes(*TypeDatabase, *BindDatabase);
			}
		}
	}
	if (RuntimeConfig.Purpose != EAngelscriptEnginePurpose::StaticJITGeneration)
	{
		GameThreadTLD->primaryContext = CreateContext();
	}
	bIsInitialCompileFinished = true;

#if WITH_AS_DEBUGSERVER
	const int32 EffectiveDebugServerPort = StartupRequest.DebugServerPort.IsSet()
		? StartupRequest.DebugServerPort.GetValue()
		: RuntimeConfig.DebugServerPort;
	if (RuntimeConfig.Purpose != EAngelscriptEnginePurpose::StaticJITGeneration
		&& EffectiveDebugServerPort > 0)
	{
		DebugServer = new FAngelscriptDebugServer(this, EffectiveDebugServerPort);
	}
#endif

#if WITH_AS_COVERAGE
	if (RuntimeConfig.Purpose != EAngelscriptEnginePurpose::StaticJITGeneration)
	{
		FAngelscriptCodeCoverageExtension::EnsureAttached(*this);
	}
#endif

	bReadyForPublication = true;
	if (RuntimeConfig.Purpose != EAngelscriptEnginePurpose::StaticJITGeneration)
	{
		FAngelscriptEngineExtensionRegistry::Get().AttachEngine(*this);
		bExtensionsAttached = true;
	}
	#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	FAngelscriptBindExecutionObservation::RecordPublicationResult(this, true);
	#endif
	return true;
}

void FAngelscriptEngine::AcquireProcessPackages()
{
	check(IsInGameThread());

	if (bHoldsProcessPackageReference)
	{
		return;
	}

	using namespace AngelscriptEnginePackages_Private;

	AngelscriptPackage = CreatePackage(ScriptPackageName);
	check(AngelscriptPackage != nullptr);
	AngelscriptPackage->SetFlags(RF_Public | RF_Standalone);
	AngelscriptPackage->SetPackageFlags(PKG_CompiledIn);
	if (GAngelscriptPackageRefCount++ == 0 && !AngelscriptPackage->IsRooted())
	{
		AngelscriptPackage->AddToRoot();
	}

	bHoldsProcessPackageReference = true;
}

void FAngelscriptEngine::ReleaseProcessPackages()
{
	if (!bHoldsProcessPackageReference)
	{
		AngelscriptPackage = nullptr;
		return;
	}

	if (AngelscriptPackage != nullptr && GAngelscriptPackageRefCount > 0 && --GAngelscriptPackageRefCount == 0)
	{
		if (AngelscriptPackage->IsValidLowLevelFast() && AngelscriptPackage->IsRooted())
		{
			AngelscriptPackage->RemoveFromRoot();
		}
		if (AngelscriptPackage->IsValidLowLevelFast())
		{
			AngelscriptPackage->ClearFlags(RF_Standalone);
		}
	}

	bHoldsProcessPackageReference = false;
	AngelscriptPackage = nullptr;
}

FAngelscriptTypeDatabase* FAngelscriptEngine::GetTypeDatabase() const
{
	// TUniquePtr<>::Get() returns nullptr when empty, preserving the
	// pre-flatten "nullptr before Initialize*()" contract without needing
	// an extra IsValid() guard.
	return TypeDatabase.Get();
}

FAngelscriptBindState* FAngelscriptEngine::GetBindState() const
{
	return BindState.Get();
}

FBlueprintEventSignatureRegistry* FAngelscriptEngine::GetBlueprintEventSignatureRegistry() const
{
	return BlueprintEventSignatureRegistry.Get();
}

FAngelscriptDocumentationState* FAngelscriptEngine::GetDocumentationState() const
{
	return DocumentationState.Get();
}

#if AS_CAN_GENERATE_JIT
FAngelscriptNativeFormState* FAngelscriptEngine::GetNativeFormState() const
{
	return NativeFormState.Get();
}

FAngelscriptNativeFormState* FAngelscriptEngine::EnsureNativeFormState()
{
	check(Engine != nullptr && bCollectStaticJITCompatibilityBinds);
	if (!NativeFormState)
		NativeFormState = MakeUnique<FAngelscriptNativeFormState>();
	return NativeFormState.Get();
}
#endif

TArray<FToStringType>* FAngelscriptEngine::GetToStringList() const
{
	return ToStringList.Get();
}

FAngelscriptBindDatabase* FAngelscriptEngine::GetBindDatabase() const
{
	return BindDatabase.Get();
}

#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
int32 FAngelscriptEngine::GetLocalPooledContextCountForTesting(asIScriptEngine* ScriptEngine)
{
	int32 MatchCount = 0;
	for (asCContext* Context : GAngelscriptContextPool.FreeContexts)
	{
		if (Context != nullptr && (ScriptEngine == nullptr || Context->GetEngine() == ScriptEngine))
		{
			++MatchCount;
		}
	}

	return MatchCount;
}

FAngelscriptProcessPackageReferenceCounts
FAngelscriptEngine::GetProcessPackageReferenceCountsForTesting()
{
	FAngelscriptProcessPackageReferenceCounts Counts;
	Counts.AngelscriptPackage = GAngelscriptPackageRefCount;
	return Counts;
}

int32 FAngelscriptEngine::GetToStringEntryCountForTesting() const
{
	if (TArray<FToStringType>* List = GetToStringList())
	{
		return List->Num();
	}
	return 0;
}

FAngelscriptBindDatabase& FAngelscriptEngine::GetBindDatabaseForTesting() const
{
	check(BindDatabase.IsValid());
	return *BindDatabase;
}

void FAngelscriptEngine::SetUseEditorScriptsForTesting(bool bEnabled)
{
	bUseEditorScripts = bEnabled;
}
#endif

const FName& FAngelscriptEngine::GetStaticName(int32 Index)
{
	return GetStaticNames()[Index];
}

FName FAngelscriptEngine::ResolveStaticName(
	const int32 Index,
	const FString& CanonicalName)
{
	const FName ExpectedName(*CanonicalName);
	const TArray<FName>& Names = GetStaticNames();
	if (Names.IsValidIndex(Index) && Names[Index] == ExpectedName)
	{
		return Names[Index];
	}

	// Cache V2 may execute this bytecode in a fresh Engine whose static-name
	// registration order differs from the producer. The index is only a hot-path
	// hint; canonical text is the cross-Engine authority and needs no table write.
	return ExpectedName;
}

bool FAngelscriptEngine::TryGetStaticName(int32 Index, FName& OutName)
{
	const TArray<FName>& Names = GetStaticNames();
	if (!Names.IsValidIndex(Index))
	{
		return false;
	}

	OutName = Names[Index];
	return true;
}

static FCriticalSection GAngelscriptStaticNamesMutex;

int32 FAngelscriptEngine::GetOrAddStaticName(FName Name)
{
	FScopeLock Lock(&GAngelscriptStaticNamesMutex);
	TArray<FName>* Names = &GLegacyStaticNames;
	TMap<FName, int32>* NamesByIndex = &GLegacyStaticNamesByIndex;
	if (FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine())
	{
		Names = &CurrentEngine->StaticNames;
		NamesByIndex = &CurrentEngine->StaticNamesByIndex;
	}

	if (int32* FoundIndex = NamesByIndex->Find(Name))
	{
		return *FoundIndex;
	}

	const int32 Index = Names->Emplace(Name);
	NamesByIndex->Add(Name, Index);
	return Index;
}

int32 FAngelscriptEngine::GetStaticNameCount()
{
	return GetStaticNames().Num();
}

void FAngelscriptEngine::ReserveStaticNames(int32 Count)
{
	FScopeLock Lock(&GAngelscriptStaticNamesMutex);
	if (FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine())
	{
		CurrentEngine->StaticNames.Reserve(Count);
		CurrentEngine->StaticNamesByIndex.Reserve(Count);
		return;
	}

	GLegacyStaticNames.Reserve(Count);
	GLegacyStaticNamesByIndex.Reserve(Count);
}

void FAngelscriptEngine::ResetStaticNames()
{
	FScopeLock Lock(&GAngelscriptStaticNamesMutex);
	if (FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine())
	{
		CurrentEngine->StaticNames.Reset();
		CurrentEngine->StaticNamesByIndex.Reset();
		return;
	}

	GLegacyStaticNames.Reset();
	GLegacyStaticNamesByIndex.Reset();
}

void FAngelscriptEngine::AddStaticNameFromPrecompiled(FName Name)
{
	TArray<FName>* Names = &GLegacyStaticNames;
	TMap<FName, int32>* NamesByIndex = &GLegacyStaticNamesByIndex;
	if (FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine())
	{
		Names = &CurrentEngine->StaticNames;
		NamesByIndex = &CurrentEngine->StaticNamesByIndex;
	}

	const int32 Index = Names->Add(Name);
	NamesByIndex->Add(Name, Index);
}

const TArray<FName>& FAngelscriptEngine::GetStaticNames()
{
	if (FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine())
	{
		return CurrentEngine->StaticNames;
	}

	return GLegacyStaticNames;
}

bool FAngelscriptEngine::DiscardModule(const TCHAR* ModuleName)
{
	if (Engine == nullptr)
		return false;

	AngelscriptEngineBuilderJoin_Private::RemovePublishedScriptSet(Engine, FString(ModuleName));

	asIScriptEngine* ScriptEngine = Engine;
	ReleaseContextsForScriptEngine(GAngelscriptContextPool.FreeContexts, ScriptEngine);
	{
		FScopeLock Lock(&GlobalContextPoolLock);
		ReleaseContextsForScriptEngine(GlobalContextPool, ScriptEngine);
	}

	const FString InternalModuleName = MakeModuleName(ModuleName);
	const bool bIsTransientSnippet = TransientSnippetModules.Remove(InternalModuleName) > 0;
	TSharedPtr<FAngelscriptModuleDesc> ModuleToDiscard = GetModule(ModuleName);
	asCModule* ScriptModuleToDiscard = ModuleToDiscard.IsValid() && ModuleToDiscard->ScriptModule != nullptr
		? static_cast<asCModule*>(ModuleToDiscard->ScriptModule)
		: nullptr;
	auto AnsiName = StringCast<ANSICHAR>(*InternalModuleName);
	if (ScriptModuleToDiscard == nullptr || Engine->scriptModulesByName.FindFirst(AnsiName.Get()) != ScriptModuleToDiscard)
	{
		return false;
	}

	asCDefinitions* TransientDefinitions = bIsTransientSnippet && ModuleToDiscard.IsValid()
		? AngelscriptEngineBuilderJoin_Private::ScriptSetFromHost(*ModuleToDiscard)
		: nullptr;

	ScriptModuleToDiscard->RemoveTypesAndGlobalsFromEngineAvailability();
	if (TransientDefinitions != nullptr)
	{
		TArray<asCDefinitions*> RetiredSets;
		RetiredSets.Add(TransientDefinitions);
		Engine->RetireDefinitionSets(RetiredSets);
	}
	ScriptModuleToDiscard->Discard();
	if (bIsTransientSnippet)
	{
		Engine->DeleteDiscardedModules();
	}

	if (ModuleToDiscard.IsValid())
	{
		if (ModuleToDiscard->ScriptModule != nullptr)
		{
			ModulesByScriptModule.Remove(ModuleToDiscard->ScriptModule);
		}

		for (const TSharedRef<FAngelscriptClassDesc>& Class : ModuleToDiscard->Classes)
		{
			if (UASClass* ScriptClass = Cast<UASClass>(Class->Class))
			{
				ScriptClass->ScriptTypePtr = nullptr;
				ScriptClass->OwnerScriptEngine = nullptr;
				ScriptClass->ConstructFunction = nullptr;
				ScriptClass->DefaultsFunction = nullptr;

				for (TFieldIterator<UFunction> FunctionIt(ScriptClass, EFieldIteratorFlags::ExcludeSuper); FunctionIt; ++FunctionIt)
				{
					if (UASFunction* ScriptFunction = Cast<UASFunction>(*FunctionIt))
					{
						ScriptFunction->ScriptFunction = nullptr;
						ScriptFunction->ValidateFunction = nullptr;
					}
				}
			}

			if (UASStruct* ScriptStruct = Cast<UASStruct>(Class->Struct))
			{
				ScriptStruct->ScriptType = nullptr;
				ScriptStruct->UpdateScriptType();
			}

			ActiveClassesByName.Remove(Class->ClassName);
		}

		for (const TSharedRef<FAngelscriptEnumDesc>& Enum : ModuleToDiscard->Enums)
		{
			ActiveEnumsByName.Remove(Enum->EnumName);
		}

		for (const TSharedRef<FAngelscriptDelegateDesc>& Delegate : ModuleToDiscard->Delegates)
		{
			ActiveDelegatesByName.Remove(Delegate->DelegateName);
		}

		for (const FAngelscriptModuleDesc::FCodeSection& Section : ModuleToDiscard->Code)
		{
			const FFilenamePair FilenamePair{ Section.AbsoluteFilename, Section.RelativeFilename, Section.VirtualPath };
			FileHotReloadState.Remove(MakeSourceStateKey(FilenamePair));
			if (!Section.RelativeFilename.IsEmpty())
			{
				FileHotReloadState.Remove(Section.RelativeFilename);
			}
			PreviouslyFailedReloadFiles.Remove(FilenamePair);
			QueuedFullReloadFiles.Remove(FilenamePair);
			Diagnostics.Remove(Section.AbsoluteFilename);
			LastEmittedDiagnostics.Remove(Section.AbsoluteFilename);
		}

		FileChangesDetectedForReload.RemoveAll([&ModuleToDiscard](const FFilenamePair& FilenamePair)
		{
			for (const FAngelscriptModuleDesc::FCodeSection& Section : ModuleToDiscard->Code)
			{
				if (FilenamePair.AbsolutePath == Section.AbsoluteFilename && FilenamePair.RelativePath == Section.RelativeFilename)
				{
					return true;
				}
			}

			return false;
		});

		FileDeletionsDetectedForReload.RemoveAll([&ModuleToDiscard](const FFilenamePair& FilenamePair)
		{
			for (const FAngelscriptModuleDesc::FCodeSection& Section : ModuleToDiscard->Code)
			{
				if (FilenamePair.AbsolutePath == Section.AbsoluteFilename && FilenamePair.RelativePath == Section.RelativeFilename)
				{
					return true;
				}
			}

			return false;
		});
	}

	//[UE++]: Remove module record from ActiveModules so GetModuleByModuleName returns null after discard
	ActiveModules.Remove(InternalModuleName);
	if (!bIsTransientSnippet)
	{
		RebuildFunctionRouteSnapshot();
		if (JITCoordinator != nullptr)
		{
			JITCoordinator->ProcessRuntimeSafePoint(*this);
		}
	}
	//[UE--]
	return true;
}

// Set once an owned engine is released during process exit. Game-thread only; the
// exit purge that reads it is single-threaded, so a plain bool is sufficient.
static bool GAngelscriptEnginesReleasedForExit = false;

#if WITH_ANGELSCRIPT_NATIVE_MODULE_FUNCTION_ADDRESS
void GAngelscriptNativeModuleFunctionBindingUnregisterEngine(FAngelscriptEngine& Engine);
#endif

bool FAngelscriptEngine::AreEnginesReleasedForExit()
{
	return GAngelscriptEnginesReleasedForExit;
}

#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
void FAngelscriptEngine::EnsureScriptTestHotReloadRunnerForTesting()
{
	if (ScriptTestHotReloadRunner == nullptr)
	{
		ScriptTestHotReloadRunner =
			new FAngelscriptScriptTestHotReloadRunner();
	}
}
#endif

void FAngelscriptEngine::Shutdown()
{
	if (bRuntimeContext)
	{
		Stop();
		return;
	}
	if (bBindingOnly)
	{
		ShutdownBindings(); return;
	}
	bReadyForPublication = false;
	const bool bStaticJITGeneration = RuntimeConfig.Purpose
		== EAngelscriptEnginePurpose::StaticJITGeneration;
	const bool bHadAttachedExtensions = bExtensionsAttached;
	bExtensionsAttached = false;
	const bool bHadInitializedEngine = Engine != nullptr;

	if (bPackagedRuntimeReloadQueued)
	{
		bPackagedRuntimeReloadQueued = false;
		FAngelscriptRuntimeReloadResult Cancelled;
		Cancelled.Outcome = EAngelscriptRuntimeReloadOutcome::Cancelled;
		Cancelled.Diagnostics =
			TEXT("The queued Runtime reload was cancelled by Engine shutdown.");
		CompletedPackagedRuntimeReloadResult.Emplace(MoveTemp(Cancelled));
	}

	const bool bShouldReleaseOwnedEngine = Engine != nullptr;

	UE_LOG(Angelscript, Verbose, TEXT("[EngineLifecycle] Shutdown engine=%p hadEngine=%s willRelease=%s"),
		this,
		bHadInitializedEngine ? TEXT("true") : TEXT("false"),
		bShouldReleaseOwnedEngine ? TEXT("true") : TEXT("false"));

#if WITH_ANGELSCRIPT_NATIVE_MODULE_FUNCTION_ADDRESS
	// The native-module bridge keeps explicit engine targets so late feature
	// arrival and unload can update each engine-owned binding table. Detach this
	// target before BindState is reset; queued replay then observes an invalidated
	// target record instead of retaining a raw engine pointer past Shutdown().
	GAngelscriptNativeModuleFunctionBindingUnregisterEngine(*this);
#endif

	if (!bStaticJITGeneration && bHadInitializedEngine && IsInGameThread())
	{
		// Active reflected tests retain script functions, suite instances, and
		// callbacks owned by this engine. Cancel the leaves and close the
		// suite-level Automation session before any AS-owned state is detached
		// or released.
		FAngelscriptScriptTestRunner::CancelEngine(
			this,
			TEXT("The owning AngelScript engine is shutting down."));
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
		FAngelscriptScriptTestAutomation::Get()
			.CancelEngineBeforeShutdown(this);
#endif
	}

	// The automatic hot-reload scheduler owns a separate All-hook session.
	// Destroy it while engine extensions and the old script generation are
	// still usable so its destructor can run AfterAll safely.
	if (ScriptTestHotReloadRunner != nullptr)
	{
		delete ScriptTestHotReloadRunner;
		ScriptTestHotReloadRunner = nullptr;
	}

	if (bHadAttachedExtensions)
	{
		FAngelscriptEngineExtensionRegistry::Get().DetachEngine(*this);
	}

#if WITH_AS_COVERAGE
	// Full initialization can attach coverage before direct binding completes.
	// Clean that one extension precisely when initialization fails before the
	// registry lifecycle begins; never broadcast a detach to unrelated extensions.
	if (!bStaticJITGeneration)
	{
		FAngelscriptCodeCoverageExtension::EnsureDetached(*this);
	}
#endif

#if !UE_BUILD_SHIPPING
	if (OnScreenMessagesHandle.IsValid())
	{
		FCoreDelegates::OnGetOnScreenMessages.Remove(
			OnScreenMessagesHandle);
		OnScreenMessagesHandle.Reset();
	}
#endif

	// Single-owner releases: the engine releases its own fields directly.
#if WITH_AS_DEBUGSERVER
	if (bShouldReleaseOwnedEngine && DebugServer != nullptr)
	{
		delete DebugServer;
		DebugServer = nullptr;
	}
#endif

	if (bShouldReleaseOwnedEngine)
	{
		UninstallJITCoordinator();
	}

	if (bShouldReleaseOwnedEngine
		&& GameThreadTLD != nullptr
		&& GameThreadTLD->primaryContext != nullptr
		&& GameThreadTLD->primaryContext->GetEngine() == Engine)
	{
		GameThreadTLD->primaryContext->Release();
		GameThreadTLD->primaryContext = nullptr;
	}

	if (bShouldReleaseOwnedEngine && Engine != nullptr)
	{
		ReleaseContextsForScriptEngine(GAngelscriptContextPool.FreeContexts, Engine);
	}

	for (asCContext* Context : GlobalContextPool)
	{
		if (Context != nullptr)
		{
			Context->Release();
		}
	}
	GlobalContextPool.Empty();
	InterfaceMethodSignatures.Empty();

	if (bShouldReleaseOwnedEngine && Engine != nullptr)
	{
		for (UClass* ClassObj : TObjectRange<UClass>())
		{
			UASClass* ASClass = Cast<UASClass>(ClassObj);
			if (ASClass == nullptr || ASClass->OwnerScriptEngine != Engine)
				continue;
			ASClass->ScriptTypePtr = nullptr;
			ASClass->OwnerScriptEngine = nullptr;
			ASClass->ConstructFunction = nullptr;
			ASClass->DefaultsFunction = nullptr;

			for (TFieldIterator<UFunction> FunctionIt(ASClass, EFieldIteratorFlags::ExcludeSuper); FunctionIt; ++FunctionIt)
			{
				if (UASFunction* ScriptFunction = Cast<UASFunction>(*FunctionIt))
				{
					ScriptFunction->ScriptFunction = nullptr;
					ScriptFunction->ValidateFunction = nullptr;
				}
			}

			if (ASClass->IsRooted())
			{
				ASClass->RemoveFromRoot();
			}
			ASClass->ClearFlags(RF_Standalone);
		}
	}

	if (!bStaticJITGeneration
		&& bShouldReleaseOwnedEngine && AngelscriptPackage != nullptr)
	{
		ForEachObjectWithPackage(AngelscriptPackage, [](UObject* Obj)
		{
			if (UASStruct* Struct = Cast<UASStruct>(Obj))
			{
				Struct->ScriptType = nullptr;
				Struct->UpdateScriptType();
				if (Struct->IsRooted())
				{
					Struct->RemoveFromRoot();
				}
				Struct->ClearFlags(RF_Standalone);
			}
			else if (UDelegateFunction* DelegateFunc = Cast<UDelegateFunction>(Obj))
			{
				if (DelegateFunc->IsRooted())
				{
					DelegateFunc->RemoveFromRoot();
				}
				DelegateFunc->ClearFlags(RF_Standalone);
			}
			else if (UUserDefinedEnum* ScriptEnum = Cast<UUserDefinedEnum>(Obj))
			{
				if (ScriptEnum->IsRooted())
				{
					ScriptEnum->RemoveFromRoot();
				}
				ScriptEnum->ClearFlags(RF_Standalone);
			}
			return true;
		}, false);
	}

	// A StaticJIT generation snapshot borrows Engine-local function/type
	// coordinates and its Canonical AST leases may retain the matching Runtime
// type generation. Invalidate every AST lease while the script Engine is still
// alive, including leases reachable from external shared snapshot owners.
// Waiting for FAngelscriptEngine member destruction would release a retained
// retired-module carrier after ShutDownAndRelease(), when its function/type
// cleanup can no longer consult a valid Engine. Pointer-free snapshot rows may
// remain readable by external audit owners after this detach.
#if AS_CAN_GENERATE_JIT
	if (StaticJITGenerationSnapshot.IsValid())
	{
		StaticJITGenerationSnapshot->ReleaseEngineLocalASTLeases();
	}
	StaticJITGenerationSnapshot.Reset();
#endif

	// Engine teardown: the engine releases its own fields directly here.
	if (bShouldReleaseOwnedEngine && Engine != nullptr)
	{
		// If we are releasing during process exit, the UObject system may still purge
		// script-backed structs after this point (PurgeAllUObjectsOnExit). Mark engines
		// as released so UASStruct destruction skips running script destructors against
		// the now-freed engine instead of crashing.
		if (IsEngineExitRequested())
		{
			GAngelscriptEnginesReleasedForExit = true;
		}

		Engine->SetUserData(
			nullptr,
			GetAngelscriptRuntimeEngineOwnerUserDataType());
		FAngelscriptStaticTypeInfoRegistry::ClearForEngine(Engine);
		// Drop script-enum -> asITypeInfo* entries before AS engine release so
		// any late access in the teardown window cannot read a dangling pointer.
		AngelscriptEngineBuilderJoin_Private::ClearEngineTypeContext(Engine);
		ScriptEnumTypeLookupByName.Reset();
		Engine->ShutDownAndRelease();
	}
	Engine = nullptr;
	JITCoordinator = nullptr;
#if WITH_AS_DEBUGSERVER
	DebugServer = nullptr;
#endif

	// Clear the engine-owned type / bind / registry databases.
	// ScriptEngine->ShutDownAndRelease() above
	// has already destroyed every script function that held a userData pointer
	// to a heap-allocated FBlueprintEventSignature, so the registry can be
	// safely cleared here. Optional extension-owned process caches are not
	// owned by the core runtime shutdown path.
	if (bShouldReleaseOwnedEngine)
	{
		TypeDatabase.Reset();
		BindState.Reset();
		ToStringList.Reset();
		BindDatabase.Reset();
		StaticNames.Reset();
		StaticNamesByIndex.Reset();

		BlueprintEventSignatureRegistry.Reset();
		DocumentationState.Reset();
#if AS_CAN_GENERATE_JIT
		NativeFormState.Reset();
#endif

		if (!bStaticJITGeneration)
		{
			extern TMap<TObjectKey<UClass>, TMap<FString, TWeakObjectPtr<UFunction>>>
				GBlueprintEventsByScriptName;
			GBlueprintEventsByScriptName.Empty();

#if WITH_EDITOR
			extern void ResetCachedEditorClasses();
			ResetCachedEditorClasses();
#endif
		}

	}

	ActiveModules.Empty();
	ModulesByScriptModule.Empty();
	TransientSnippetModules.Empty();
	AllRootPaths.Empty();
	QueuedFullReloadFiles.Empty();
	PreviouslyFailedReloadFiles.Empty();

	if (!bStaticJITGeneration
		&& bShouldReleaseOwnedEngine && bHadInitializedEngine)
	{
		SyncAmbientWorldContextFromCurrentEngine();
	}

	// Release process-wide AS packages via the refcount-protected helper.
	// Phase 4 of clone-removal eliminated SourceEngine / SourceLifetimeToken
	// / SharedState fields, so the original Clone-aware reset block is gone.
	if (bShouldReleaseOwnedEngine)
	{
		ReleaseProcessPackages();
	}
	AngelscriptPackage = nullptr;
	LifetimeToken.Reset();
	WorldContextObject = nullptr;
}

FInterfaceMethodSignature* FAngelscriptEngine::RegisterInterfaceMethodSignature(FName FunctionName)
{
	TUniquePtr<FInterfaceMethodSignature> Signature = MakeUnique<FInterfaceMethodSignature>();
	Signature->FunctionName = FunctionName;
	FInterfaceMethodSignature* RawSignature = Signature.Get();
	InterfaceMethodSignatures.Add(MoveTemp(Signature));
	return RawSignature;
}

void FAngelscriptEngine::ReleaseInterfaceMethodSignature(FInterfaceMethodSignature* Signature)
{
	if (Signature == nullptr)
	{
		return;
	}

	for (int32 Index = 0; Index < InterfaceMethodSignatures.Num(); ++Index)
	{
		if (InterfaceMethodSignatures[Index].Get() == Signature)
		{
			InterfaceMethodSignatures.RemoveAt(Index);
			return;
		}
	}
}

void FAngelscriptEngine::PreInitialize_GameThread()
{
	const bool bStaticJITGeneration = RuntimeConfig.Purpose
		== EAngelscriptEnginePurpose::StaticJITGeneration;
	/**
	 * Tell angelscript to use the appropriate allocators.
	 */
	asSetAllocScriptObjectFunction(&UASClass::AllocScriptObject, &UASClass::FinishConstructObject);
	asSetAbortConstructObjectFunction(&UASClass::AbortConstructObject);

	// A new full engine starts a fresh script-engine epoch. Dropping thread-local free
	// contexts here prevents later engine allocations from aliasing stale pooled entries.
	// A disposable generation Engine is not a new process epoch and must leave
	// contexts owned by the primary Engine untouched. Request/return already
	// filters by exact asIScriptEngine, and generation teardown removes only its
	// own entries.
	if (!bStaticJITGeneration)
	{
		ReleaseAllContextsInPool(GAngelscriptContextPool.FreeContexts);
	}

	ConfigSettings = GetMutableDefault<UAngelscriptSettings>();

#if WITH_EDITOR && ENGINE_MAJOR_VERSION >= 5
	// In editor, we need to be able to resolve object pointers to make
	// unreal's access tracking and lazy resolving work.
	asSetResolveObjectPtrFunction(&AngelscriptResolveObjectPtr);
#endif

	/**
	 * Set up angelscript engine, used to bind c++ functions
	 * and compile script modules.
	 */
	Engine = (asCScriptEngine*)asCreateScriptEngine(ANGELSCRIPT_VERSION);
	const bool bSelectedCompilerPipeline = Engine->SetCompilerPipeline(
		RuntimeConfig.bUseCanonicalStagedCompiler
			? asCOMPILER_PIPELINE_CANONICAL
			: asCOMPILER_PIPELINE_LEGACY);
	checkf(bSelectedCompilerPipeline,
		TEXT("AngelScript rejected the configured whole-Engine source compiler pipeline."));
	Engine->SetUserData(
		this,
		GetAngelscriptRuntimeEngineOwnerUserDataType());
#if AS_CAN_GENERATE_JIT
	const int IncludeJITInstructionsResult =
		Engine->SetEngineProperty(asEP_INCLUDE_JIT_INSTRUCTIONS, 1);
	checkf(IncludeJITInstructionsResult == asSUCCESS,
		TEXT("AngelScript failed to enable the bytecode entry points required by StaticJIT Providers."));
	InstallJITCoordinator();
	(void)IncludeJITInstructionsResult;
#endif

	// Set up thread local data for game thread
	GameThreadTLD = asCThreadManager::GetLocalData();

	if (bStaticJITGeneration)
	{
		// Generation observes any packages owned by the primary Runtime Engine;
		// it neither creates nor roots them and therefore has nothing shared to
		// release on teardown.
		using namespace AngelscriptEnginePackages_Private;
		AngelscriptPackage = FindPackage(nullptr, ScriptPackageName);
	}
	else
	{
		AcquireProcessPackages();
	}
}

TArray<FString> FAngelscriptEngine::DiscoverScriptRoots(bool bOnlyProjectRoot) const
{
	TArray<FString> RootPaths;
	for (const FAngelscriptSourceRoot& ScriptRoot : DiscoverScriptRootDescriptors(bOnlyProjectRoot))
	{
		RootPaths.Add(ScriptRoot.AbsolutePath);
	}
	return RootPaths;
}

namespace AngelscriptEngineScriptRoots_Private
{
	FString NormalizeScriptRootPathForCompare(const FString& InPath)
	{
		FString Path = FPaths::ConvertRelativePathToFull(InPath);
		FPaths::NormalizeDirectoryName(Path);
		return Path;
	}

	bool AreScriptRootDescriptorsInSyncWithRootPaths(
		const TArray<FAngelscriptSourceRoot>& ScriptRoots,
		const TArray<FString>& RootPaths)
	{
		if (ScriptRoots.Num() != RootPaths.Num())
		{
			return false;
		}

		for (int32 Index = 0; Index < ScriptRoots.Num(); ++Index)
		{
			if (NormalizeScriptRootPathForCompare(ScriptRoots[Index].AbsolutePath)
				!= NormalizeScriptRootPathForCompare(RootPaths[Index]))
			{
				return false;
			}
		}

		return true;
	}

	TArray<FAngelscriptSourceRoot> MakeGameRootDescriptorsFromRootPaths(const TArray<FString>& RootPaths)
	{
		TArray<FAngelscriptSourceRoot> Roots;
		Roots.Reserve(RootPaths.Num());
		for (const FString& Path : RootPaths)
		{
			Roots.Add(FAngelscriptSourceRoot::FromGameRoot(Path));
		}
		return Roots;
	}
}

TArray<FAngelscriptSourceRoot> FAngelscriptEngine::DiscoverScriptRootDescriptors(bool bOnlyProjectRoot) const
{
	check(Dependencies.GetProjectDir);
	check(Dependencies.ConvertRelativePathToFull);
	check(Dependencies.DirectoryExists);
	check(Dependencies.MakeDirectory);
	check(Dependencies.GetEnabledPluginScriptRoots || Dependencies.GetEnabledPluginScriptRootDescriptors);

	FString RootPath = Dependencies.ConvertRelativePathToFull(Dependencies.GetProjectDir() / TEXT("Script"));

	// Create the script root folder if it doesn't exist
	if (RuntimeConfig.bIsEditor && !Dependencies.DirectoryExists(RootPath))
	{
		Dependencies.MakeDirectory(RootPath, true);
	}

	// Find all plugin script roots
	TArray<FAngelscriptSourceRoot> DiscoveredRootPaths;

	if (!bOnlyProjectRoot)
	{
		if (Dependencies.GetEnabledPluginScriptRootDescriptors)
		{
			for (const FAngelscriptPluginScriptRoot& PluginScriptRoot : Dependencies.GetEnabledPluginScriptRootDescriptors())
			{
				const FString ScriptPath = Dependencies.ConvertRelativePathToFull(PluginScriptRoot.ScriptRoot);
				if (Dependencies.DirectoryExists(ScriptPath) && ScriptPath != RootPath)
				{
					DiscoveredRootPaths.Add(FAngelscriptSourceRoot::FromPluginRoot(PluginScriptRoot.PluginName, ScriptPath));
				}
			}
		}
		else
		{
			for (const FString& PluginScriptRoot : Dependencies.GetEnabledPluginScriptRoots())
			{
				const FString ScriptPath = Dependencies.ConvertRelativePathToFull(PluginScriptRoot);
				if (Dependencies.DirectoryExists(ScriptPath) && ScriptPath != RootPath)
				{
					DiscoveredRootPaths.Add(FAngelscriptSourceRoot::FromGameRoot(ScriptPath));
				}
			}
		}

		// Make the search order somewhat deterministic
		DiscoveredRootPaths.Sort([](const FAngelscriptSourceRoot& A, const FAngelscriptSourceRoot& B)
		{
			return A.AbsolutePath < B.AbsolutePath;
		});
	}

	// Inject the project root first in the list so GetModuleByFilename looks there first.
	DiscoveredRootPaths.Insert(FAngelscriptSourceRoot::FromGameRoot(RootPath), 0);

	return DiscoveredRootPaths;
}

TArray<FAngelscriptSourceRoot> FAngelscriptEngine::GetEffectiveScriptRootDescriptors() const
{
	using namespace AngelscriptEngineScriptRoots_Private;

	if (AllScriptRoots.Num() != 0)
	{
		if (AllRootPaths.Num() == 0 || AreScriptRootDescriptorsInSyncWithRootPaths(AllScriptRoots, AllRootPaths))
		{
			return AllScriptRoots;
		}
	}

	return MakeGameRootDescriptorsFromRootPaths(AllRootPaths);
}

TArray<FString> FAngelscriptEngine::MakeAllScriptRoots(bool bOnlyProjectRoot)
{
	FAngelscriptEngine TemporaryEngine;
	return TemporaryEngine.DiscoverScriptRoots(bOnlyProjectRoot);
}

bool FAngelscriptEngine::Initialize_AnyThread()
{
	const bool bStaticJITGeneration = RuntimeConfig.Purpose
		== EAngelscriptEnginePurpose::StaticJITGeneration;
	bSimulateCooked = RuntimeConfig.bSimulateCooked;
	bTestErrors = RuntimeConfig.bTestErrors;
	bForcePreprocessEditorCode = RuntimeConfig.bForcePreprocessEditorCode;
	bOverrideTargetPreprocessorFlags =
		RuntimeConfig.bOverrideTargetPreprocessorFlags;
	bTargetEditor = RuntimeConfig.bTargetEditor;
	bTargetEditorOnlyData = RuntimeConfig.bTargetEditorOnlyData;
	bTargetRelease = RuntimeConfig.bTargetRelease;
	bTargetTest = RuntimeConfig.bTargetTest;
	bUseEditorScripts = WITH_EDITOR
		&& ((RuntimeConfig.bIsEditor && !RuntimeConfig.bRunningCommandlet) || bForcePreprocessEditorCode)
		&& !bSimulateCooked;

	Engine->SetEngineProperty(asEP_ALLOW_UNSAFE_REFERENCES, 1);
	Engine->SetEngineProperty(asEP_USE_CHARACTER_LITERALS, 1);
	Engine->SetEngineProperty(asEP_ALLOW_MULTILINE_STRINGS, 1);
	Engine->SetEngineProperty(asEP_SCRIPT_SCANNER, 1);

	Engine->SetEngineProperty(asEP_OPTIMIZE_BYTECODE, 1);

	Engine->SetEngineProperty(asEP_AUTO_GARBAGE_COLLECT, 0);
	Engine->SetEngineProperty(asEP_ALTER_SYNTAX_NAMED_ARGS, 1);

	Engine->SetEngineProperty(asEP_DISALLOW_VALUE_ASSIGN_FOR_REF_TYPE, 1);
	Engine->SetEngineProperty(asEP_ALLOW_IMPLICIT_HANDLE_TYPES, 1);
	Engine->SetEngineProperty(asEP_REQUIRE_ENUM_SCOPE, 1);
	Engine->SetEngineProperty(asEP_ALWAYS_IMPL_DEFAULT_CONSTRUCT, 1);
	Engine->SetEngineProperty(asEP_ALWAYS_IMPL_DEFAULT_COPY, 1);
	Engine->SetEngineProperty(asEP_ALWAYS_IMPL_DEFAULT_COPY_CONSTRUCT, 1);
	Engine->SetEngineProperty(asEP_MEMBER_INIT_MODE, 0);


	Engine->SetEngineProperty(asEP_TYPECHECK_SWITCH_ENUMS, 1);

	Engine->SetEngineProperty(asEP_FLOAT_IS_FLOAT64, ConfigSettings->bScriptFloatIsFloat64 ? 1 : 0);
	Engine->SetEngineProperty(asEP_ALLOW_DOUBLE_TYPE, ConfigSettings->bDeprecateDoubleType ? 0 : 1);
	Engine->SetEngineProperty(asEP_WARN_ON_FLOAT_CONSTANTS_FOR_DOUBLES, ConfigSettings->bWarnOnFloatConstantsForDoubleValues ? 1 : 0);
	Engine->SetEngineProperty(asEP_WARN_INTEGER_DIVISION, ConfigSettings->bWarnIntegerDivision ? 1 : 0);

	Engine->SetEngineProperty(asEP_AUTOMATIC_IMPORTS, 1);

#if UE_BUILD_SHIPPING || UE_BUILD_TEST
	const bool bBuildWithoutLineCues = true;
#else
	const bool bBuildWithoutLineCues =
		bOverrideTargetPreprocessorFlags && bTargetRelease;
#endif
	if (bBuildWithoutLineCues)
	{
		Engine->SetEngineProperty(asEP_BUILD_WITHOUT_LINE_CUES, 1);
	}

	Engine->SetMessageCallback(asFUNCTION(LogAngelscriptError), 0, asCALL_CDECL);
	Engine->SetContextCallbacks(&AngelscriptRequestContext, &AngelscriptReturnContext, nullptr);

	bCollectStaticJITCompatibilityBinds =
		RuntimeConfig.bCollectStaticJITCompatibilityBinds;
	bScriptDevelopmentMode = RuntimeConfig.bIsEditor || RuntimeConfig.bDevelopmentMode;

	// Wait with the plugin script roots until we know we need them
	AllScriptRoots = DiscoverScriptRootDescriptors(/*bOnlyProjectRoot =*/ true);
	AllRootPaths.Reset(AllScriptRoots.Num());
	for (const FAngelscriptSourceRoot& ScriptRoot : AllScriptRoots)
	{
		AllRootPaths.Add(ScriptRoot.AbsolutePath);
	}

	/*
	Start the debug server that external tools can connect to.
	*/
#if WITH_AS_DEBUGSERVER
	const int32 EffectiveDebugServerPort = StartupRequest.DebugServerPort.IsSet()
		? StartupRequest.DebugServerPort.GetValue()
		: RuntimeConfig.DebugServerPort;
	if (!bStaticJITGeneration
		&& EffectiveDebugServerPort > 0
		&& (FApp::HasProjectName() || StartupRequest.DebugServerPort.IsSet()))
	{
		DebugServer = new FAngelscriptDebugServer(this, EffectiveDebugServerPort);
	}
#endif

#if WITH_AS_COVERAGE
	if (!bStaticJITGeneration)
	{
		FAngelscriptCodeCoverageExtension::EnsureAttached(*this);
	}
#endif

	// The bind database must exist on this engine before Binds.Cache is loaded. The lifecycle
	// mutates this owned instance directly so initialization never depends on ambient engine
	// resolution or accidentally writes a process fallback database.
	if (!BindDatabase.IsValid())
	{
		LLM_SCOPE_BYTAG(Angelscript);
		BindDatabase = MakeUnique<FAngelscriptBindDatabase>();
	}

#if AS_USE_BIND_DB
	{
		AS_PERF_SCOPE_STARTUP_BIND_DATABASE();
		FAngelscriptScopeTimer Timer(TEXT("load bind database"));
		BindDatabase->Load(
			GetScriptRootDirectory() / TEXT("Binds.Cache"),
			bCollectStaticJITCompatibilityBinds);
	}
#endif	
	// Construct the engine's owned databases. See Initialize() /
	// InitializeWithoutInitialCompile() for the matching short path.
	if (!TypeDatabase.IsValid())
	{
		TypeDatabase = MakeUnique<FAngelscriptTypeDatabase>();
	}
	if (!BindState.IsValid())
	{
		BindState = MakeUnique<FAngelscriptBindState>();
	}
	if (!ToStringList.IsValid())
	{
		ToStringList = MakeUnique<TArray<FToStringType>>();
	}
	if (!BindDatabase.IsValid())
	{
		LLM_SCOPE_BYTAG(Angelscript);
		BindDatabase = MakeUnique<FAngelscriptBindDatabase>();
	}
	if (!BlueprintEventSignatureRegistry.IsValid())
	{
		BlueprintEventSignatureRegistry = MakeUnique<FBlueprintEventSignatureRegistry>();
	}
	if (!DocumentationState.IsValid())
	{
		DocumentationState = MakeUnique<FAngelscriptDocumentationState>();
	}
#if AS_CAN_GENERATE_JIT
	if (!NativeFormState.IsValid())
	{
		NativeFormState = MakeUnique<FAngelscriptNativeFormState>();
	}
#endif
	//Set everything up for angelscript usage.
	{
		FAngelscriptScopeTimer Timer(TEXT("== bindings total =="));
		if (!BindScriptTypes())
		{
			return false;
		}
	}
	
#if !AS_USE_BIND_DB
	// If we aren't using the database, write it during cook
	const bool bSkipWriteBindDB = RuntimeConfig.bSkipWriteBindDB
		|| bStaticJITGeneration;
	const bool bForceWriteBindDB = RuntimeConfig.bWriteBindDB;
	if (!bStaticJITGeneration
		&& ((RuntimeConfig.bRunningCommandlet && !bSkipWriteBindDB)
			|| bForceWriteBindDB))
	{
		UE_LOG(Angelscript, Log, TEXT("Writing angelscript bind database to Binds.Cache file"));
		BindDatabase->Save(GetScriptRootDirectory() / TEXT("Binds.Cache"));
	}

#elif AS_USE_BIND_DB
	BindDatabase->Clear();
#endif

	// Cache V2 always starts from authoritative source or a validated Cache V2
	// generation. Legacy PrecompiledScript*.Cache files are never opened here.
	ReserveStaticNames(7000);

	// Setup thread local data
	if (!bStaticJITGeneration)
	{
		GameThreadTLD->primaryContext = CreateContext();
	}

	// Perform the initial compile of all script files
	InitialCompile();

#if AS_CAN_HOTRELOAD
	if (!bStaticJITGeneration)
	{
		ScriptTestHotReloadRunner =
			new FAngelscriptScriptTestHotReloadRunner();
	}
#endif

	// Use the checker thread if we want to detect hot reloads,
	// but we don't have access to the editor. In editor, the AngelscriptEditor
	// module will use the directory watcher system to detect reloads instead.
	bUseHotReloadCheckerThread = !bStaticJITGeneration
		&& bScriptDevelopmentMode
		&& !RuntimeConfig.bIsEditor
		&& PackagedRuntimeReloadMode ==
			EAngelscriptPackagedRuntimeReloadMode::Disabled;
	if (bUseHotReloadCheckerThread)
		StartHotReloadThread();

#if !UE_BUILD_SHIPPING
	if (!bStaticJITGeneration)
	{
		OnScreenMessagesHandle =
			FCoreDelegates::OnGetOnScreenMessages.AddRaw(
				this, &FAngelscriptEngine::GetOnScreenMessages);
	}
#endif
	UpdateLineCallbackState();
	return true;
}

bool FAngelscriptEngine::IsCollectingStaticJITCompatibilityBinds()
{
	if (FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine())
	{
		return CurrentEngine->bCollectStaticJITCompatibilityBinds;
	}

	return false;
}

void FAngelscriptEngine::PostInitialize_GameThread()
{
	if (RuntimeConfig.Purpose == EAngelscriptEnginePurpose::StaticJITGeneration)
	{
		return;
	}
	PrimePackagedRuntimeReloadState();
	GetOnInitialCompileFinished().Broadcast();
}

void FAngelscriptEngine::StartHotReloadThread()
{
	if (!bUseHotReloadCheckerThread)
		return;
	if (bHotReloadThreadStarted)
		return;
	bHotReloadThreadStarted = true;

	// Do a check to start with before starting the thread,
	// this will pre-fill all the timestamps. Discard the actual file change events.
	CheckForFileChanges();
	FileChangesDetectedForReload.Empty();

#if AS_CAN_HOTRELOAD
	struct FAngelscriptHotReloadThread : public FRunnable
	{
		bool bRunning = true;

		uint32 Run() override
		{
			auto& Manager = FAngelscriptEngine::Get();
			while(bRunning)
			{
				if (!Manager.bUseHotReloadCheckerThread)
					break;

				if (Manager.bWaitingForHotReloadResults)
				{
					Manager.CheckForFileChanges();
					Manager.bWaitingForHotReloadResults = false;
				}
				FPlatformProcess::Sleep(0.001f);
			}
			return 0;
		}

		void Stop() override { bRunning = false; }
		void Exit() override { bRunning = false; }
	};

	FRunnableThread::Create(new FAngelscriptHotReloadThread(), TEXT("AngelscriptHotReload"), 0, EThreadPriority::TPri_Lowest);
#endif
}

asCContext* FAngelscriptEngine::CreateContext()
{
	// Create a new context
	auto* Context = (asCContext*)Engine->CreateContext();
	Context->SetExceptionCallback(asFUNCTION(LogAngelscriptException), 0, asCALL_CDECL);
#if WITH_AS_DEBUGVALUES || WITH_AS_DEBUGSERVER
	Context->SetLineCallback(AngelscriptLineCallback);
	Context->SetStackPopCallback(AngelscriptStackPopCallback);
#endif
#if WITH_EDITOR
	if (!IsRunningCommandlet())
		Context->SetLoopDetectionCallback(AngelscriptLoopDetectionCallback);
#elif !UE_BUILD_TEST && !UE_BUILD_SHIPPING
	Context->SetLoopDetectionCallback(AngelscriptLoopDetectionCallback);
#endif
	return Context;
}

asIScriptContext* AngelscriptRequestContext(asIScriptEngine* Engine, void* Data)
{
	// Take a context from the thread-local pool if we have one
	auto& LocalPool = GAngelscriptContextPool;
	if (asCContext* Context = TryTakeContextFromPool(LocalPool.FreeContexts, Engine))
	{
		check(Context->GetState() != asEXECUTION_ACTIVE);
		check(Context->GetState() != asEXECUTION_SUSPENDED);
		return Context;
	}

	return CreateConfiguredContext(Engine);
}

void AngelscriptReturnContext(asIScriptEngine* Engine, asIScriptContext* Context, void* Data)
{
	asCContext* ConcreteContext = static_cast<asCContext*>(Context);
	ResetContextForPooling(ConcreteContext);

	// Return context to the thread local context poos
	auto& LocalPool = GAngelscriptContextPool;
	if (LocalPool.FreeContexts.Num() < AS_MAX_POOLED_CONTEXTS)
	{
		LocalPool.FreeContexts.Push(ConcreteContext);
		return;
	}

	// Can't add to global pool, just deallocate
	Context->Release();
}

FAngelscriptPooledContextBase::FAngelscriptPooledContextBase()
{
	Init(asCThreadManager::GetLocalData(), nullptr);
}

FAngelscriptPooledContextBase::FAngelscriptPooledContextBase(asIScriptEngine* DesiredScriptEngine)
{
	Init(asCThreadManager::GetLocalData(), DesiredScriptEngine);
}

FAngelscriptGameThreadScopeWorldContext::FAngelscriptGameThreadScopeWorldContext(
	UObject* WorldContext, asIScriptEngine* DesiredScriptEngine)
	: OwnerEngine(DesiredScriptEngine
		? FAngelscriptEngine::TryGetByScriptEngine(DesiredScriptEngine)
		: FAngelscriptEngine::TryGetCurrentEngine())
	, PreviousWorldContext(FAngelscriptEngine::GetAmbientWorldContext())
	, PreviousOwnerWorldContext(OwnerEngine ? OwnerEngine->GetCurrentWorldContextObject() : nullptr)
{
	if (OwnerEngine) OwnerEngine->WorldContextObject = WorldContext;
	SetAmbientWorldContext(WorldContext);
}

FAngelscriptGameThreadScopeWorldContext::~FAngelscriptGameThreadScopeWorldContext()
{
	if (OwnerEngine) OwnerEngine->WorldContextObject = PreviousOwnerWorldContext;
	SetAmbientWorldContext(PreviousWorldContext);
}

FAngelscriptContext::FAngelscriptContext(UObject* WorldContext, asIScriptEngine* DesiredScriptEngine)
	: FAngelscriptPooledContextBase(asCThreadManager::GetLocalData(), DesiredScriptEngine)
{
	if (FAngelscriptEngine::CanUseGameThreadData())
		WorldContextScope.Emplace(WorldContext, (*this)->GetEngine());
}

FAngelscriptGameThreadContext::FAngelscriptGameThreadContext(UObject* WorldContext, asIScriptEngine* DesiredScriptEngine)
	: FAngelscriptPooledContextBase(FAngelscriptEngine::GameThreadTLD, DesiredScriptEngine)
	, WorldContextScope(WorldContext, (*this)->GetEngine())
{
}

void FAngelscriptPooledContextBase::PrepareExternal(asIScriptFunction* Function)
{
	(*this)->Prepare(Function);
}

void FAngelscriptPooledContextBase::ExecuteExternal()
{
	(*this)->Execute();
}

void FAngelscriptPooledContextBase::Init(asCThreadLocalData* tld, asIScriptEngine* DesiredScriptEngine)
{
	asCContext* ActiveContext = tld->activeContext;
	if (ActiveContext != nullptr)
	{
		auto State = ActiveContext->m_status;
		if (State == asEXECUTION_ACTIVE
			&& (DesiredScriptEngine == nullptr || ActiveContext->GetEngine() == DesiredScriptEngine))
		{
			Context = ActiveContext;
			Context->PushState();
			bWasNested = true;
			return;
		}
	}

	// Take a context from the thread-local pool if we have one
	auto& LocalPool = GAngelscriptContextPool;
	if (DesiredScriptEngine == nullptr)
	{
		if (FAngelscriptEngine* CurrentEngine = FAngelscriptEngine::TryGetCurrentEngine())
		{
			DesiredScriptEngine = CurrentEngine->GetScriptEngine();
		}
	}

	if (asCContext* MatchingContext = TryTakeContextFromPool(LocalPool.FreeContexts, DesiredScriptEngine))
	{
		Context = MatchingContext;
		check(Context->GetState() != asEXECUTION_ACTIVE);
		check(Context->GetState() != asEXECUTION_SUSPENDED);
		bWasNested = false;
		return;
	}

	// Take a context from the global pool if we have one
	if (FAngelscriptEngine* CurrentEngine = FAngelscriptEngine::TryGetCurrentEngine())
	{
		if (DesiredScriptEngine == nullptr || CurrentEngine->GetScriptEngine() == DesiredScriptEngine)
		{
			FScopeLock Lock(&CurrentEngine->GlobalContextPoolLock);
			if (asCContext* MatchingContext = TryTakeContextFromPool(CurrentEngine->GlobalContextPool, DesiredScriptEngine))
			{
				Context = MatchingContext;
				Context->MovedToNewThread();
				check(Context->GetState() != asEXECUTION_ACTIVE);
				check(Context->GetState() != asEXECUTION_SUSPENDED);
				bWasNested = false;
				return;
			}
		}
	}

	// Create a new context if none was found
	if (DesiredScriptEngine != nullptr)
	{
		Context = CreateConfiguredContext(DesiredScriptEngine);
	}
	else
	{
		auto& Manager = FAngelscriptEngine::Get();
		Context = Manager.CreateContext();
	}
	bWasNested = false;
}

FAngelscriptPooledContextBase::FAngelscriptPooledContextBase(FAngelscriptPooledContextBase&& Other)
{
	Context = Other.Context;
	bWasNested = Other.bWasNested;
	Other.Context = nullptr;
}

FAngelscriptPooledContextBase::~FAngelscriptPooledContextBase()
{
	if (Context == nullptr)
		return;

	if (bWasNested)
	{
		Context->PopState();
		return;
	}

	ResetContextForPooling(Context);

	// Return context to the thread local context poos
	auto& LocalPool = GAngelscriptContextPool;
	if (LocalPool.FreeContexts.Num() < AS_MAX_POOLED_CONTEXTS)
	{
		LocalPool.FreeContexts.Push(Context);
		return;
	}

	// Local context pool is full, return it to the global one
	FAngelscriptEngine* CurrentEngine = FAngelscriptEngine::TryGetCurrentEngine();
	if (CurrentEngine != nullptr && CurrentEngine->GetScriptEngine() == Context->GetEngine())
	{
		FScopeLock Lock(&CurrentEngine->GlobalContextPoolLock);
		if (CurrentEngine->GlobalContextPool.Num() < AS_MAX_POOLED_CONTEXTS)
		{
			CurrentEngine->GlobalContextPool.Push(Context);
			return;
		}
	}

	// Global context pool is also full, just deallocate the context
	Context->Release();
}

FAngelscriptContextPool::~FAngelscriptContextPool()
{
	// NOTE: Don't access FAngelscriptEngine here since this destructor is being called at the destruction of every thread (it's a thread_local)
	// and there's no guarantee AngelscriptManager is still around (e.g. if another global static destroys a thread in the destructor).
	if (IsEngineExitRequested())
		return;
	for (auto* Context : FreeContexts)
		Context->Release();
}

#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
static FString GForcedProcessHostCaptureFailureForTesting;

void FAngelscriptEngine::SetForcedProcessHostCaptureFailureForTesting(const FString& Diagnostic)
{
	GForcedProcessHostCaptureFailureForTesting = Diagnostic;
}
#endif

bool FAngelscriptEngine::BindScriptTypes()
{
	AS_PERF_SCOPE_STARTUP_BIND_SCRIPT_TYPES();
	LLM_SCOPE_BYTAG(Angelscript);
	MALLOCLEAK_SCOPED_CONTEXT(TEXT("Angelscript/BindScriptTypes"));

	#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	FAngelscriptBindExecutionObservation::BeginBindScriptTypesTiming();
	FAngelscriptEnumTableBaselineProbe::Reset();
	ON_SCOPE_EXIT
	{
		FAngelscriptBindExecutionObservation::EndBindScriptTypesTiming();
		FAngelscriptEnumTableBaselineProbe::MaybeAutoDump();
	};
	#endif

	FString HostDiagnostic;
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	if (!GForcedProcessHostCaptureFailureForTesting.IsEmpty())
	{
		UE_LOG(
			Angelscript,
			Error,
			TEXT("Process host capture failed: %s"),
			*GForcedProcessHostCaptureFailureForTesting);
		return false;
	}
#endif
	if (!FAngelscriptBind::EnsureSharedDefinitionsCollection(HostDiagnostic))
	{
		UE_LOG(Angelscript, Error, TEXT("Process host capture failed: %s"), *HostDiagnostic);
		return false;
	}

	const UE::Angelscript::Private::FAngelscriptBindCollection* Host =
		FAngelscriptBind::GetSharedDefinitionsCollection();
	const asCDefinitions* Graph = Host ? Host->GetSharedDefinitions() : nullptr;
	if (!Graph || Graph->GetState() != asEDefinitionState::Frozen)
	{
		UE_LOG(Angelscript, Error, TEXT("Process host capture failed: host graph is not frozen."));
		return false;
	}

	const asERegistrationResult Injected = InjectDefinitions(*Graph);
	if (Injected != asERegistrationResult::Succeeded
		&& Injected != asERegistrationResult::AlreadyRegistered)
	{
		UE_LOG(Angelscript, Error, TEXT("Could not inject the retained HostProcess graph."));
		return false;
	}

	// Non-type Host effects are copied into each context,never shared as mutable state.
	if (FAngelscriptBindState* TargetState = GetBindState())
	{
		TargetState->SkipBindNames = Host->GetHostSkipFunctionNames();
		TargetState->SkipBindClasses = Host->GetHostSkipClasses();
		SeedHostClassFunctionBindings(*TargetState, *Host);
	}

	// HostProcess inject does not replay Bind_BlueprintType TypeDatabase
	// adapters. Preprocess ResolveSuperClass still looks up UObject there.
	if (FAngelscriptTypeDatabase* SeedDatabase = GetTypeDatabase())
	{
		SeedHostScriptObjectType(*SeedDatabase, Graph->FindType("UObject") != nullptr);
		if (FAngelscriptBindDatabase* RuntimeBindDatabase = GetBindDatabase())
		{
			PrepareRuntimeUObjectTypeAdapters(*SeedDatabase, *RuntimeBindDatabase, *Graph);
            PrepareRuntimeScriptEnumTypeAdapter(*SeedDatabase,*RuntimeBindDatabase);
            PrepareRuntimeScriptStructTypeAdapter(*SeedDatabase,*RuntimeBindDatabase);
			for (const TObjectPtr<UScriptStruct>& Struct : Host->GetHostStructTypes())
			{
				const FString Name = Struct->GetStructCPPName();
				if (SeedDatabase->TypesByAngelscriptName.Contains(Name)) continue;
				auto Type = MakeShared<FUStructType>(Struct, Name, *RuntimeBindDatabase);
				Type->ScriptTypeInfo = Engine->GetTypeInfoByName(TCHAR_TO_UTF8(*Name));
				if (!Type->ScriptTypeInfo) return false;
				FAngelscriptType::Register(*SeedDatabase, Type);
			}
			for (asCTypeInfo* Info : Graph->GetTypes())
			{
				if ((Info->GetFlags() & asOBJ_ENUM) == 0) continue;
				UEnum* Enum = static_cast<UEnum*>(Info->GetUserData());
				if (!Enum) continue;
				if (!SeedDatabase->TypesByAngelscriptName.Contains(Enum->GetName()))
					FAngelscriptType::Register(*SeedDatabase, MakeShared<FEnumType>(Enum, *RuntimeBindDatabase));
				RuntimeBindDatabase->BoundEnums.AddUnique(Enum);
				GetScriptEnumTypeLookup().Add(*Enum->GetName(), Info);
			}
		}
		if (FAngelscriptBindDatabase* SeedBindDatabase = GetBindDatabase())
		{
			SeedHostScriptDelegateTypes(*SeedDatabase, *SeedBindDatabase);
		}
		if (!SeedDatabase->TypesByAngelscriptName.Contains(TEXT("int")))
		{
			FAngelscriptType::Register(*SeedDatabase, MakeShared<FIntType>());
		}
		// SDK graph injection does not populate UE property adapters. Install the
		// captured native adapters in this context's own mutable lookup tables.
		for (const auto& Entry : Host->GetHostTypeAdapters())
		{
			if (!SeedDatabase->TypesByAngelscriptName.Contains(Entry.Key))
				FAngelscriptType::Register(*SeedDatabase, Entry.Value);
			if (asIStringFactory* Factory = Entry.Value->GetStringFactory())
				if (Engine->RegisterStringFactory(TCHAR_TO_UTF8(*Entry.Key), Factory) < 0) return false;
		}
		PrepareRuntimePrimitiveTypeAdapters(*SeedDatabase, Engine->GetEngineProperty(asEP_FLOAT_IS_FLOAT64) != 0);
	}
	return true;
}

void FAngelscriptEngine::FindScriptFiles(
	IFileManager& FileManager,
	const FString& RelativeRoot,
	const FString& SearchDirectory,
	const TCHAR* Pattern,
	TArray<FFilenamePair>& OutFilenames,
	bool bSkipDevelopmentScripts,
	bool bSkipEditorScripts)
{
	FString CurrentSearch = SearchDirectory / Pattern;

	TArray<FString> LocalFiles;
	FileManager.FindFiles(LocalFiles, *CurrentSearch, true, false);

	for (const FString& FoundFile : LocalFiles)
	{
		OutFilenames.Add(FFilenamePair{
			SearchDirectory / FoundFile,
			RelativeRoot / FoundFile
			});
	}

	TArray<FString> LocalDirs;
	FString RecursiveDirSearch = SearchDirectory / TEXT("*");
	FileManager.FindFiles(LocalDirs, *RecursiveDirSearch, false, true);

	// FindFiles can return the same dir twice on Linux sometimes so eliminate dupes.
	for (const FString& FoundDirectory : TSet<FString>(LocalDirs))
	{
		if (bSkipDevelopmentScripts)
		{
			if (FoundDirectory == TEXT("Examples"))
				continue;
			if (FoundDirectory == TEXT("Dev"))
				continue;
		}

		if (bSkipEditorScripts)
		{
			if (FoundDirectory == TEXT("Editor"))
				continue;
		}

		FindScriptFiles(
			FileManager,
			RelativeRoot / FoundDirectory,
			SearchDirectory / FoundDirectory,
			Pattern,
			OutFilenames,
			bSkipDevelopmentScripts,
			bSkipEditorScripts
		);
	}
}

void FAngelscriptEngine::FindAllScriptFilenames(TArray<FFilenamePair>& OutFilenames)
{
	TArray<FAngelscriptSource> Sources;
	FindAllScriptSources(Sources);

	OutFilenames.Reserve(OutFilenames.Num() + Sources.Num());
	for (const FAngelscriptSource& Source : Sources)
	{
		OutFilenames.Add(FFilenamePair{
			Source.AbsoluteFilename,
			Source.RelativeFilename,
			Source.VirtualPath.ToString()
		});
	}
}

void FAngelscriptEngine::FindAllScriptSources(TArray<FAngelscriptSource>& OutSources)
{
	const bool bSkipDevelopmentScripts = !ShouldUseEditorScripts();
	const bool bSkipEditorScripts = bSkipDevelopmentScripts;

	check(Dependencies.SourceProvider.IsValid());
	Dependencies.SourceProvider->FindSources(
		GetEffectiveScriptRootDescriptors(),
		bSkipDevelopmentScripts,
		bSkipEditorScripts,
		OutSources);
}

namespace AngelscriptEngineSourceProvider_Private
{
	FAngelscriptSource MakeSourceFromFilenamePair(const FAngelscriptEngine::FFilenamePair& Filename)
	{
		FAngelscriptVirtualPath VirtualPath;
		if (FAngelscriptVirtualPath::TryParse(Filename.VirtualPath, VirtualPath))
		{
			if (VirtualPath.GetSourceKind() == EAngelscriptSourceKind::Plugin)
			{
				return FAngelscriptSource::FromPluginFile(
					VirtualPath.GetMountName(),
					Filename.RelativePath,
					Filename.AbsolutePath);
			}

			if (VirtualPath.GetSourceKind() == EAngelscriptSourceKind::Game)
			{
				return FAngelscriptSource::FromGameFile(
					Filename.RelativePath,
					Filename.AbsolutePath);
			}

			FAngelscriptSource Source;
			Source.VirtualPath = VirtualPath;
			Source.ModuleName = VirtualPath.ToModuleName();
			Source.RelativeFilename = VirtualPath.GetRelativePath();
			Source.AbsoluteFilename = Filename.AbsolutePath;
			Source.SourceKind = VirtualPath.GetSourceKind();
			return Source;
		}

		return FAngelscriptSource::FromGameFile(Filename.RelativePath, Filename.AbsolutePath);
	}
}

FString FAngelscriptEngine::MakeSourceStateKey(const FFilenamePair& Filename) const
{
	return Filename.VirtualPath.IsEmpty() ? Filename.RelativePath : Filename.VirtualPath;
}

bool FAngelscriptEngine::HasAnyDebugServerClients()
{
#if WITH_AS_DEBUGSERVER
	if (DebugServer == nullptr)
		return false;
	if (DebugServer->HasAnyClients())
		return true;
#endif
	return false;
}

void FAngelscriptEngine::ReplaceScriptAssetContent(FString AssetName, TArray<FString> AssetContent)
{
#if WITH_AS_DEBUGSERVER
	FAngelscriptReplaceAssetDefinition Message;
	Message.AssetName = AssetName;
	Message.Lines = AssetContent;
	DebugServer->SendMessageToAll(EDebugMessageType::ReplaceAssetDefinition, Message);
#endif
}

void FAngelscriptEngine::InitialCompile()
{
	AS_PERF_SCOPE_COMPILE_INITIAL();
	const bool bStaticJITGeneration = RuntimeConfig.Purpose
		== EAngelscriptEnginePurpose::StaticJITGeneration;
	FAngelscriptCompilationEventSuppressionScope SuppressCompilationEvents(
		bStaticJITGeneration);
#if AS_CAN_GENERATE_JIT
	// An external owner may retain the previous immutable result. Its
	// Engine-local AST generation must still be released before this Engine
	// replaces the result; pointer-free audit rows remain owned by that result.
	if (StaticJITGenerationSnapshot.IsValid())
	{
		StaticJITGenerationSnapshot->ReleaseEngineLocalASTLeases();
	}
	StaticJITGenerationSnapshot.Reset();
	StaticJITGenerationCompilePassCount = 0;
#endif

	bool bSuccess = true;
	TArray<TSharedRef<FAngelscriptModuleDesc>> ModulesToCompile;
	TArray<FFilenamePair> Filenames;
	TArray<FAngelscriptSource> Sources;

	ResetDiagnostics();

	// Make sure we scan all plugins for script roots as well.
	AllScriptRoots = DiscoverScriptRootDescriptors();
	AllRootPaths.Reset(AllScriptRoots.Num());
	for (const FAngelscriptSourceRoot& ScriptRoot : AllScriptRoots)
	{
		AllRootPaths.Add(ScriptRoot.AbsolutePath);
	}
	for (const FString& Path : AllRootPaths)
	{
		UE_LOG(Angelscript, Display, TEXT("Angelscript root path: %s"), *Path);
	}
	const FAngelscriptPreprocessorContext PreprocessorContext =
		FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();

	{
		FAngelscriptScopeTimer Timer(TEXT("load script files from disk"));

		/* Add all files from the script root recursively.*/
		FindAllScriptSources(Sources);

		TArray<FAngelscriptRawModuleBuildInput> RawInputs;
		RawInputs.Reserve(Sources.Num());
		for (const FAngelscriptSource& Source : Sources)
		{
			Filenames.Add(FFilenamePair{
				Source.AbsoluteFilename,
				Source.RelativeFilename,
				Source.VirtualPath.ToString()
			});
			RawInputs.Add(FAngelscriptRawModuleBuildInput{ &Source, false });
		}

		FString ShellError;
		bSuccess = FAngelscriptSinglePassASTLowering::BuildRawModuleShells(
			RawInputs,
			Dependencies.SourceProvider.Get(),
			ModulesToCompile,
			ShellError,
			&PreprocessorContext);
		if (!bSuccess)
		{
			UE_LOG(Angelscript, Error, TEXT("Failed to load script sources: %s"), *ShellError);
		}
	}

	if (bSuccess)
	{
		TArray<TSharedRef<FAngelscriptModuleDesc>> CompiledModules;
		ECompileResult Result = CompileModules(
			ECompileType::Initial,
			ModulesToCompile,
			CompiledModules,
			{});
		if (Result == ECompileResult::Error)
		{
			bSuccess = false;
		}
	}
	else if (!bSuccess)
	{
		UE_LOG(Angelscript, Error, TEXT("Angelscript preprocessing failed!"));
	}

	if (bSuccess && !bStaticJITGeneration)
	{
		const FAngelscriptJITLibraryRouteRefreshResult StaticJITRouting =
			FAngelscriptJITLibraryRouter::Refresh(*this);
		if (!StaticJITRouting.IsApplied())
		{
			UE_LOG(Angelscript, Warning, TEXT("%s"),
				*StaticJITRouting.Detail);
		}
		else if (StaticJITRouting.PublishedNativeCount > 0)
		{
			UE_LOG(Angelscript, Display, TEXT("%s"),
				*StaticJITRouting.Detail);
		}
		else
		{
			UE_LOG(Angelscript, Verbose, TEXT("%s"),
				*StaticJITRouting.Detail);
		}
	}

	bool bInteractiveStartupRetryAvailable = false;
#if PLATFORM_DESKTOP
	bInteractiveStartupRetryAvailable = FSlateApplication::IsInitialized();
#endif

	const EAngelscriptStartupCompileFailureResponse StartupFailureResponse =
		ResolveAngelscriptStartupCompileFailureResponse(
			RuntimeConfig,
			bInteractiveStartupRetryAvailable);

	// Noninteractive hosts must never wait on a Slate modal. UE's Windows launch
	// loop does not propagate a graceful RequestExitWithStatus code through
	// GuardedMain, so close the Cache service lifecycle and emit the explicitly
	// requested report synchronously before a deterministic forced failure exit.
	// BeginEngineShutdown only changes the mutation phase; it does not flush or
	// publish. The previously persisted Store remains authoritative because a
	// failed startup never publishes a replacement Generation.
	if (!bSuccess
		&& StartupFailureResponse
			== EAngelscriptStartupCompileFailureResponse::RequestExit)
	{
		const FAngelscriptStartupCompileFailureExitRequest ExitRequest =
			ResolveAngelscriptStartupCompileFailureExitRequest(RuntimeConfig);
		UE_LOG(Angelscript, Error,
			TEXT("[StartupCompileFailure] Cannot run after startup compile failure. Requesting %s exit with status %u (commandlet=%s exitOnError=%s unattended=%s interactiveRetryAvailable=%s)."),
			ExitRequest.bForce ? TEXT("immediate") : TEXT("graceful"),
			static_cast<uint32>(ExitRequest.Status),
			RuntimeConfig.bRunningCommandlet ? TEXT("true") : TEXT("false"),
			RuntimeConfig.bExitOnError ? TEXT("true") : TEXT("false"),
			RuntimeConfig.bIsUnattended ? TEXT("true") : TEXT("false"),
			bInteractiveStartupRetryAvailable ? TEXT("true") : TEXT("false"));

		Dependencies.HandleStartupCompileFailureExit(ExitRequest);
	}
	else if (!bSuccess)
	{
		bool bPreviousUseHotReloadCheckerThread = bUseHotReloadCheckerThread;

		// Next hot-reload compiles everything, since it's hard to tell what needs reloading.
		for (const FFilenamePair& Filename : Filenames)
			PreviouslyFailedReloadFiles.Add(Filename);

		FThreadSafeBool bErrorResponseDone(false);
		auto ShowErrorDialog = [&]()
		{
			ON_SCOPE_EXIT
			{
				bErrorResponseDone = true;
			};

#if !PLATFORM_DESKTOP
			const FString CompileDiagnostics = FormatDiagnostics();
			const FString Message = FString::Printf(
				TEXT("Angelscript code failed to compile at engine startup:")
				TEXT("\n\n%s"),
				*CompileDiagnostics);

			UE_LOG(Angelscript, Error, TEXT("[StartupCompileFailure] Cannot display reload dialog on non-desktop platform. Requesting exit.\n%s"), *CompileDiagnostics);
			FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Message));
			GIsCriticalError = true;
			FPlatformMisc::RequestExit(true);
			return;
#else
			if (!FSlateApplication::IsInitialized())
			{
				const FString CompileDiagnostics = FormatDiagnostics();
				const FString Message = FString::Printf(
					TEXT("Angelscript code failed to compile at engine startup, but Slate is not initialized so the retry window cannot be shown.")
					TEXT("\n\n%s"),
					*CompileDiagnostics);

				UE_LOG(Angelscript, Error, TEXT("[StartupCompileFailure] Slate is not initialized; cannot display compile-error retry dialog. Requesting exit.\n%s"), *CompileDiagnostics);
				FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Message));
				GIsCriticalError = true;
				FPlatformMisc::RequestExit(true);
				return;
			}

			// Prematurely start the hot reload thread since we will be using it in our modal window
			bUseHotReloadCheckerThread = true;
			StartHotReloadThread();
			UE_LOG(Angelscript, Warning, TEXT("[StartupCompileFailure] Initial compile failed. Opening modal retry dialog for %d failed file(s)."), PreviouslyFailedReloadFiles.Num());

			auto OpenScriptButton = SNew(SButton)
				.Text(FText::FromString("Open Angelscript workspace (VS Code)"))
				.OnClicked_Lambda([this]() -> FReply
				{
					const UAngelscriptSettings* Settings = ConfigSettings != nullptr ? ConfigSettings : GetDefault<UAngelscriptSettings>();
					FString WorkspacePath;
					if (Settings != nullptr && !Settings->VSCodeWorkspacePath.IsEmpty())
					{
						WorkspacePath = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), Settings->VSCodeWorkspacePath);
					}
					else
					{
						WorkspacePath = AllRootPaths.IsEmpty() ? FPaths::ProjectDir() / TEXT("Script") : AllRootPaths[0];
					}

					UE_LOG(Angelscript, Display, TEXT("[StartupCompileFailure] Opening Angelscript workspace in VS Code: %s"), *WorkspacePath);
					FPlatformMisc::OsExecute(nullptr, TEXT("code"), *FString::Printf(TEXT("\"%s\""), *WorkspacePath));
					return FReply::Handled();
				});

			auto PromptWindow = SNew(SWindow)
				.Title(FText::FromString("Angelscript Compile Errors"))
				.ClientSize(FVector2D(800, 600))
				.SizingRule(ESizingRule::UserSized);

			TSharedPtr<SMultiLineEditableTextBox> PromptText;
			PromptWindow->SetContent(
				SNew(SBorder)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.FillHeight(1.f)
					.Padding(10.f)
					[
						SAssignNew(PromptText, SMultiLineEditableTextBox)
						.IsReadOnly(true)
						.AutoWrapText(true)
					]

					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(10.f, 5.f, 10.f, 10.f)
					.HAlign(HAlign_Right)
					[
						OpenScriptButton
					]
				]);

			auto TickHandle = FSlateApplication::Get().GetOnModalLoopTickEvent().AddLambda([&](float DeltaTime)
			{
				if (PreviouslyFailedReloadFiles.Num() == 0)
				{
					// We succesfully compiled! Close the prompt.
					UE_LOG(Angelscript, Display, TEXT("[StartupCompileFailure] Startup compile errors resolved by hot reload. Closing retry dialog."));
					FSlateApplication::Get().RequestDestroyWindow(PromptWindow);
					bSuccess = true;
				}

				// Show an error and prompt for retry
				const FString CompileDiagnostics = FormatDiagnostics();
				const FText Message = FText::FromString(FString::Printf(
					TEXT("Angelscript code failed to compile at engine startup.\n")
					TEXT("Various assets will not load correctly without working angelscript code.\n")
					TEXT("\n\nPlease fix the errors and save the script files to proceed to open the editor.")
					TEXT("\n\n%s"),
					*CompileDiagnostics));
				if (!PromptText->GetText().EqualTo(Message))
				{
					PromptText->SetText(Message);
				}

				// Make sure we detect hot reloads when we need them
				CheckForHotReload(ECompileType::FullReload);

				// Run the debug server if we have one to send diagnostics through
	#if WITH_AS_DEBUGSERVER
				if (DebugServer != nullptr)
					DebugServer->ProcessMessages();
#endif
			});

			UE_LOG(Angelscript, Display, TEXT("[StartupCompileFailure] Showing startup compile-error modal dialog."));
			FSlateApplication::Get().AddModalWindow(PromptWindow, nullptr);
			FSlateApplication::Get().GetOnModalLoopTickEvent().Remove(TickHandle);
			UE_LOG(Angelscript, Display, TEXT("[StartupCompileFailure] Startup compile-error modal dialog closed. success=%s"), bSuccess ? TEXT("true") : TEXT("false"));

			if (!bSuccess)
			{
				UE_LOG(Angelscript, Error, TEXT("[StartupCompileFailure] Startup compile errors were not resolved before dialog close. Requesting exit."));
				GIsCriticalError = true;
				FPlatformMisc::RequestExit(true);
				return;
			}
#endif
		};

		if (IsInGameThread())
		{
			ShowErrorDialog();
		}
		else
		{
			AsyncTask(ENamedThreads::GameThread, [&]() { ShowErrorDialog(); });

			while (!bErrorResponseDone)
				FPlatformProcess::Sleep(0.01f);
		}

		// Reset the hot reload detection mmethod we were using
		bUseHotReloadCheckerThread = bPreviousUseHotReloadCheckerThread;
	}

	// In order to provide proper support for tests that need the AssetManager
	// and UPrimaryDataAsset already created, we need to delay the test discovery
	// until the initial scan is finished.
	if (!bStaticJITGeneration)
	{
		FCoreDelegates::GetOnPostEngineInit().AddLambda([&]()
		{
			UAssetManager* AssetManager = UAssetManager::GetIfInitialized();
			if (AssetManager != nullptr)
			{
				AssetManager->CallOrRegister_OnCompletedInitialScan(
					FSimpleMulticastDelegate::FDelegate::CreateLambda([&]() {
						DiscoverTests();
						bCompletedAssetScan = true;
					})
				);
			}
			else
			{
				UE_LOG(Angelscript, Warning, TEXT("Asset Manager was not ready in PostEngineInit. Tests are discovered without completing an initial asset scan."));
				DiscoverTests();
			}
		});
	}

	bDidInitialCompileSucceed = bSuccess;
	bIsInitialCompileFinished = true;

#if WITH_EDITOR
	if (RuntimeConfig.bDumpDocumentation)
	{
		FAngelscriptDocs::DumpDocumentation(Engine);
		FPlatformMisc::RequestExit(false);
	}
#endif
}

void FAngelscriptEngine::DiscoverTests()
{
	const bool bDiscoveryEnabled =
		WITH_DEV_AUTOMATION_TESTS
		&& GetDefault<UAngelscriptTestSettings>()->bEnableTestDiscovery
		&& !bSimulateCooked
#if WITH_EDITOR
		&& !IsRunningCookCommandlet();
#else
		;
#endif
	const TArray<TSharedRef<FAngelscriptModuleDesc>> ActiveModuleList =
		GetActiveModules();
	const FAngelscriptScriptTestRegistryBuildResult ScriptSuiteResult =
		FAngelscriptScriptTestRegistry::Get().Rebuild(
			ActiveModuleList,
			bDiscoveryEnabled);
	for (const FAngelscriptScriptTestDiagnostic& Diagnostic :
		ScriptSuiteResult.Diagnostics)
	{
		FAngelscriptEngine::FDiagnostic EngineDiagnostic;
		EngineDiagnostic.Row = Diagnostic.SourceLine;
		EngineDiagnostic.Column = 1;
		EngineDiagnostic.bIsError = true;
		EngineDiagnostic.bIsInfo = false;
		EngineDiagnostic.Message = Diagnostic.Message;
		ScriptCompileError(Diagnostic.SourceFile, EngineDiagnostic);
	}

	if (!bDiscoveryEnabled)
	{
		return;
	}
}

bool FAngelscriptEngine::PerformHotReload(
	ECompileType CompileType,
	const TArray<FFilenamePair>& InReloadFiles,
	ECompileResult* OutCompileResult,
	const bool bRejectStructuralChanges)
{
	AS_PERF_SCOPE_RELOAD_HOT_RELOAD();
	if (OutCompileResult != nullptr)
	{
		*OutCompileResult = ECompileResult::Error;
	}

	TGuardValue<bool> ScopeHotReloading(bIsHotReloading, true);
	FAngelscriptScopeTimer Timer(TEXT("==script reload total =="));

	// Create progress indicator
	FScopedSlowTask SlowTask(3.f, FText::FromString(TEXT("Angelscript Hot Reload")));
	if (CompileType == ECompileType::FullReload && bIsInitialCompileFinished)
		SlowTask.MakeDialogDelayed(0.5f);
	SlowTask.EnterProgressFrame(0.5f);

	const FAngelscriptPreprocessorContext PreprocessorContext =
		FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();

	TSet<FFilenamePair> AlreadyDeletedFiles;
	TArray<FFilenamePair> FileList;
	FileList.Append(InReloadFiles);

	// Any files we tried to reload before but failed to should also be reload now.
	auto& FileManager = IFileManager::Get();
	for (auto& FailedFile : PreviouslyFailedReloadFiles)
	{
		// If it was already deleted before, remember that
		if (!FileManager.FileExists(*FailedFile.AbsolutePath))
			AlreadyDeletedFiles.Add(FailedFile);

		FileList.AddUnique(FailedFile);
	}
	PreviouslyFailedReloadFiles.Empty();

	// Start with only directly changed/deleted files; CompileModules uses
	// FAngelscriptModuleDependencyIndex + symbol-level early cutoff to pull in
	// only genuinely affected consumer modules.
	TSet<FFilenamePair> FilesToHotReload;
	if (FileList.Num() > 0)
	{
		FilesToHotReload.Append(FileList);
	}

	// Build raw module shells for all directly changed/deleted files
	TSet<FString> DeletedModuleNames;
	TArray<FAngelscriptSource> ReloadSources;
	TArray<bool> ReloadDeletedFlags;
	ReloadSources.Reserve(FilesToHotReload.Num());
	ReloadDeletedFlags.Reserve(FilesToHotReload.Num());
	for (const auto& PathPair : FilesToHotReload)
	{
		const bool bTreatAsDeleted = AlreadyDeletedFiles.Num() != 0 && AlreadyDeletedFiles.Contains(PathPair);
		if (bTreatAsDeleted)
		{
			for (const TPair<FName, TSharedRef<FAngelscriptModuleDesc>>& ActivePair : ActiveModules)
			{
				for (const FAngelscriptModuleDesc::FCodeSection& Section : ActivePair.Value->Code)
				{
					if ((!PathPair.AbsolutePath.IsEmpty() && Section.AbsoluteFilename == PathPair.AbsolutePath)
						|| (!PathPair.RelativePath.IsEmpty() && Section.RelativeFilename == PathPair.RelativePath))
					{
						DeletedModuleNames.Add(ActivePair.Value->ModuleName);
						break;
					}
				}
			}
		}
		ReloadSources.Add(AngelscriptEngineSourceProvider_Private::MakeSourceFromFilenamePair(PathPair));
		ReloadDeletedFlags.Add(bTreatAsDeleted);
	}

	TArray<FAngelscriptRawModuleBuildInput> ReloadInputs;
	ReloadInputs.Reserve(ReloadSources.Num());
	for (int32 Index = 0; Index < ReloadSources.Num(); ++Index)
	{
		ReloadInputs.Add(FAngelscriptRawModuleBuildInput{ &ReloadSources[Index], ReloadDeletedFlags[Index] });
	}

	TArray<TSharedRef<FAngelscriptModuleDesc>> ModulesToCompile;
	FString ReloadShellError;
	if (!FAngelscriptSinglePassASTLowering::BuildRawModuleShells(
		ReloadInputs,
		Dependencies.SourceProvider.Get(),
		ModulesToCompile,
		ReloadShellError,
		&PreprocessorContext))
	{
		UE_LOG(Angelscript, Error, TEXT("Hot reload failed loading sources (%s). Keeping all old angelscript code."), *ReloadShellError);
		PreviouslyFailedReloadFiles.Append(FileList);
		EmitDiagnostics();
		return false;
	}

	// Notify for progress after source loading
	SlowTask.EnterProgressFrame(2.5f);

	// Retire any leaf that still owns objects from a module which
	// is about to be replaced. This deliberately happens before class
	// generation swaps the module so AfterEach/teardown callbacks still
	// execute against the generation that created the leaf.
	TSet<FString> ReloadedModuleNames;
	ReloadedModuleNames.Reserve(ModulesToCompile.Num());
	for (const TSharedRef<FAngelscriptModuleDesc>& Module : ModulesToCompile)
	{
		ReloadedModuleNames.Add(Module->ModuleName);
	}
	if (!ReloadedModuleNames.IsEmpty())
	{
		FAngelscriptScriptTestRunner::CancelModules(
			ReloadedModuleNames,
			TEXT("the owning AngelScript module is being hot reloaded"));
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
		FAngelscriptScriptTestAutomation::Get().
			CancelModulesBeforeReload(ReloadedModuleNames);
#endif
		if (ScriptTestHotReloadRunner != nullptr)
		{
			ScriptTestHotReloadRunner->CancelModulesBeforeReload(
				ReloadedModuleNames);
		}
	}

	TArray<TSharedRef<FAngelscriptModuleDesc>> CompiledModules;
	FAngelscriptCompileOptions CompileOptions;
	CompileOptions.CachePolicy =
		EAngelscriptCompileCachePolicy::ForceClean;
	CompileOptions.bRejectStructuralChanges = bRejectStructuralChanges;
	CompileOptions.RemovedModuleNames = MoveTemp(DeletedModuleNames);
	CompileOptions.ExpandDependentModules =
		[this, PreprocessorContext](
			const TSet<FString>& ModuleNames,
			TArray<TSharedRef<FAngelscriptModuleDesc>>& OutModules) -> bool
		{
			if (!ModuleNames.IsEmpty())
			{
				FAngelscriptScriptTestRunner::CancelModules(
					ModuleNames,
					TEXT("the owning AngelScript module is being hot reloaded"));
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
				FAngelscriptScriptTestAutomation::Get().CancelModulesBeforeReload(ModuleNames);
#endif
				if (ScriptTestHotReloadRunner != nullptr)
				{
					ScriptTestHotReloadRunner->CancelModulesBeforeReload(ModuleNames);
				}
			}
			TArray<FAngelscriptSource> DepSources;
			for (const FString& ModName : ModuleNames)
			{
				if (const TSharedRef<FAngelscriptModuleDesc>* Existing = ActiveModules.Find(MakeModuleName(ModName)))
				{
					for (const FAngelscriptModuleDesc::FCodeSection& Section : (*Existing)->Code)
					{
						DepSources.Add(AngelscriptEngineSourceProvider_Private::MakeSourceFromFilenamePair(
							FFilenamePair{ Section.AbsoluteFilename, Section.RelativeFilename, Section.VirtualPath }));
					}
				}
			}
			TArray<FAngelscriptRawModuleBuildInput> DepInputs;
			DepInputs.Reserve(DepSources.Num());
			for (const FAngelscriptSource& DepSource : DepSources)
			{
				DepInputs.Add(FAngelscriptRawModuleBuildInput{ &DepSource, false });
			}
			FString DepShellError;
			return FAngelscriptSinglePassASTLowering::BuildRawModuleShells(
				DepInputs,
				Dependencies.SourceProvider.Get(),
				OutModules,
				DepShellError,
				&PreprocessorContext);
		};
	ECompileResult Result =
		CompileModules(
			CompileType,
			ModulesToCompile,
			CompiledModules,
			CompileOptions);
	if (OutCompileResult != nullptr)
	{
		*OutCompileResult = Result;
	}
	if (Result == ECompileResult::ErrorNeedFullReload)
	{
		return false;
	}
	else if (Result == ECompileResult::Error)
	{
		return false;
	}

	// CompileModules has now returned, so the Cache V2 compile mutation guard is
	// released and the accepted module swap/current-function snapshot is the
	// authoritative Engine state. Re-match copied Provider catalogs here before
	// post-compile consumers observe the hot-reload result. A failed compile
	// returns above and therefore cannot replace the last-good bindings.
	const FAngelscriptJITLibraryRouteRefreshResult StaticJITRouting =
		FAngelscriptJITLibraryRouter::Refresh(*this);
	if (!StaticJITRouting.IsApplied())
	{
		UE_LOG(Angelscript, Warning, TEXT("%s"), *StaticJITRouting.Detail);
	}
	else if (StaticJITRouting.PublishedNativeCount > 0)
	{
		UE_LOG(Angelscript, Display, TEXT("%s"), *StaticJITRouting.Detail);
	}
	else
	{
		UE_LOG(Angelscript, Verbose, TEXT("%s"), *StaticJITRouting.Detail);
	}

	// In the scenario where the initial compile fails and the user presses "Try Again" GEngine is nullptr.
	// Since the unit tests assumes an existing GEngine we need to skip the unit testing in that case.
	// Asset Manager initial scan should be completed also to queue tests for executing after hot reload finishes.
	if(Result == ECompileResult::FullyHandled || Result == ECompileResult::PartiallyHandled)
	{
		FAngelscriptPostCompileClassCollection& PostCompileDelegate = GetPostCompileClassCollection();
			if (PostCompileDelegate.IsBound())
				PostCompileDelegate.Broadcast(CompiledModules);

#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
		if (bIsInitialCompileFinished && bCompletedAssetScan)
		{
			// Publish exactly once at the successful hot-reload transaction
			// boundary. Failed preprocess/compile paths retain the previous
			// immutable registry generation.
			DiscoverTests();
			if (GIsEditor
				&& GEngine != nullptr
				&& ScriptTestHotReloadRunner != nullptr
				&& ScriptTestHotReloadRunner->
					ShouldRunTestsOnHotReload())
			{
				ScriptTestHotReloadRunner->PrepareTests(
					CompiledModules);
			}
		}
#endif
	}

#if WITH_AS_DEBUGSERVER
	// Make sure all our breakpoints are applied to modules that might be newly compiled now
	if (DebugServer != nullptr)
		DebugServer->ReapplyBreakpoints();
#endif

	return true;
}

bool FAngelscriptEngine::VerifyPropertySpecifiers(const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules)
{
	bool bPassedVerification = true;
	for (const TSharedRef<FAngelscriptModuleDesc>& Module : Modules)
	{
		for (const TSharedRef<FAngelscriptClassDesc>& Class : Module->Classes)
		{
			for (const TSharedRef<FAngelscriptPropertyDesc>& Property : Class->Properties)
			{
				FString* RepNotifyFunc = Property->Meta.Find(NAME_ReplicatedUsing);
				bPassedVerification &= VerifyRepFunc(RepNotifyFunc, Property, Class, Module);


			}
		}
	}

	return bPassedVerification;
}

bool FAngelscriptEngine::VerifyRepFunc(FString* FuncName, const TSharedRef<FAngelscriptPropertyDesc>& Property,
	const TSharedRef<FAngelscriptClassDesc>& Class, const TSharedRef<FAngelscriptModuleDesc>& Module)
{
	if (FuncName != nullptr)
	{
		auto FuncDesc = Class->GetMethod(*FuncName);
		// First make sure we can find the method
		if (!FuncDesc.IsValid())
		{
			ScriptCompileError(Module, Property->LineNumber,
				FString::Printf(TEXT("The function '%s' which is specified for %s on property %s::%s "
									 "could not be found within the script class. (It also has to be UFUNCTION())"),
					**FuncName,
					*Property->PropertyName,
					*Class->ClassName,
					*Property->PropertyName
				)
			);
			return false;
		}

		// Having an ReplicatedUsing callback with 0 arguments is OK, we only need to verify the argument if we actually
		// have one!
		if (FuncDesc->Arguments.Num() > 0)
		{
			if (FuncDesc->Arguments.Num() > 1)
			{
				ScriptCompileError(Module, FuncDesc->LineNumber,
					FString::Printf(TEXT("The function '%s' which is specified for ReplicatedUsing on property %s::%s "
										 "can not have more than 1 argument."),
						**FuncName,
						*Class->ClassName,
						*Property->PropertyName
					)
				);
				return false;
			}

			const FAngelscriptTypeUsage& FuncArgType = FuncDesc->Arguments[0].Type;
			const FAngelscriptTypeUsage& PropType = Property->PropertyType;

			// The type of the argument in the function has to be the same as the type of the variable we're
			// replicating!
			if (!FuncArgType.EqualsUnqualified(PropType))
			{
				ScriptCompileError(Module, FuncDesc->LineNumber,
					FString::Printf(TEXT("The function '%s' which is specified for ReplicatedUsing on property %s::%s "
										 "takes an argument of type '%s', but the value replicated is of type '%s'."),
						**FuncName,
						*Class->ClassName,
						*Property->PropertyName,
						*FuncArgType.GetFriendlyTypeName(),
						*PropType.GetFriendlyTypeName()
					)
				);
				return false;
			}
		}
	}
	return true;
}

void FAngelscriptEngine::CheckForHotReload(ECompileType CompileType)
{
	ProcessQueuedHotReload(CompileType, nullptr, nullptr);
}

void FAngelscriptEngine::PushHotReloadApplicationFreeze()
{
	++HotReloadApplicationFreezeCount;
}

void FAngelscriptEngine::PopHotReloadApplicationFreeze()
{
	if (HotReloadApplicationFreezeCount > 0)
	{
		--HotReloadApplicationFreezeCount;
	}
}

bool FAngelscriptEngine::IsHotReloadApplicationFrozen() const
{
	return HotReloadApplicationFreezeCount > 0;
}

bool FAngelscriptEngine::TryProcessQueuedHotReload()
{
	return ProcessQueuedHotReload(
		ECompileType::SoftReloadOnly,
		nullptr,
		nullptr);
}

bool FAngelscriptEngine::ProcessQueuedHotReload(
	ECompileType CompileType,
	ECompileResult* OutCompileResult,
	TArray<FFilenamePair>* OutConsumedFiles,
	const bool bRejectStructuralChanges)
{
	if (IsHotReloadApplicationFrozen())
	{
		return false;
	}

	// A test callback can itself modify a script file (for example through a
	// helper command). Never consume the queued changes while script code is
	// still on the stack; the next engine tick will process the same queue.
	if (FAngelscriptScriptTestRunner::IsExecutingScriptCallback())
		return false;

	if (bUseHotReloadCheckerThread)
	{
		// Still waiting for hot reload results to come back,
		// so don't do anything for now.
		if (bWaitingForHotReloadResults)
			return false;
	}

	// Check if anything is queued for hot reload
	TArray<FFilenamePair> FileList;

	FileList.Append(FileChangesDetectedForReload);
	FileChangesDetectedForReload.Empty();

	// If any files were deleted, this should also cause a hotreload
	// We delay hotreloads from deletions slightly so if this was a rename instead of a delete we will see the new file right away
	if (FileList.Num() != 0 || FPlatformTime::Seconds() - LastFileChangeDetectedTime > 0.2)
	{
		for (const auto& DeletedFile : FileDeletionsDetectedForReload)
			FileList.AddUnique(DeletedFile);
		FileDeletionsDetectedForReload.Empty();
	}

	if (CompileType != ECompileType::SoftReloadOnly)
	{
		for (const auto& QueuedFile : QueuedFullReloadFiles)
			FileList.AddUnique(QueuedFile);
		QueuedFullReloadFiles.Empty();
	}

	if (FileList.Num() != 0)
	{
		UE_LOG(Angelscript, Log, TEXT("Primary engine consuming %d queued script file change(s) for hot reload."), FileList.Num());

		if (OutConsumedFiles != nullptr)
		{
			*OutConsumedFiles = FileList;
		}

		// The background scanner or explicit packaged request gave us work;
		// compilation and activation still happen on this game-thread safe point.
		PerformHotReload(
			CompileType,
			FileList,
			OutCompileResult,
			bRejectStructuralChanges);
		if (bUseHotReloadCheckerThread)
		{
			bWaitingForHotReloadResults = true;
		}
		return true;
	}

	if (OutConsumedFiles != nullptr)
	{
		OutConsumedFiles->Reset();
	}
	if (bUseHotReloadCheckerThread)
	{
		bWaitingForHotReloadResults = true;
	}
	return false;
}

EAngelscriptRuntimeReloadRequestStatus
FAngelscriptEngine::RequestPackagedRuntimeReload()
{
#if !AS_CAN_HOTRELOAD
	return EAngelscriptRuntimeReloadRequestStatus::Disabled;
#else
	if (RuntimeConfig.bIsEditor
		|| PackagedRuntimeReloadMode ==
			EAngelscriptPackagedRuntimeReloadMode::Disabled)
	{
		return EAngelscriptRuntimeReloadRequestStatus::Disabled;
	}

	if (Engine == nullptr)
	{
		return EAngelscriptRuntimeReloadRequestStatus::ShuttingDown;
	}

	if (bPackagedRuntimeReloadQueued
		|| bIsHotReloading
		|| CompletedPackagedRuntimeReloadResult.IsSet())
	{
		return EAngelscriptRuntimeReloadRequestStatus::Busy;
	}

	bPackagedRuntimeReloadQueued = true;
	return EAngelscriptRuntimeReloadRequestStatus::Queued;
#endif
}

bool FAngelscriptEngine::ConsumePackagedRuntimeReloadResult(
	FAngelscriptRuntimeReloadResult& OutResult)
{
	if (!CompletedPackagedRuntimeReloadResult.IsSet())
	{
		return false;
	}

	OutResult = MoveTemp(CompletedPackagedRuntimeReloadResult.GetValue());
	CompletedPackagedRuntimeReloadResult.Reset();
	return true;
}

void FAngelscriptEngine::PrimePackagedRuntimeReloadState()
{
#if AS_CAN_HOTRELOAD
	if (RuntimeConfig.bIsEditor
		|| PackagedRuntimeReloadMode ==
			EAngelscriptPackagedRuntimeReloadMode::Disabled
		|| bPackagedRuntimeReloadPrimed)
	{
		return;
	}

	// The first content scan establishes the baseline and must never present
	// every startup source as a post-startup edit.
	CheckForFileChanges();
	FileChangesDetectedForReload.Reset();
	FileDeletionsDetectedForReload.Reset();
	bPackagedRuntimeReloadPrimed = true;
	NextPackagedRuntimeReloadScan =
		FPlatformTime::Seconds() + PackagedRuntimeReloadScanIntervalSeconds;
#endif
}

void FAngelscriptEngine::CollectChangedModuleNames(
	const TArray<FFilenamePair>& Files,
	TArray<FString>& OutModuleNames) const
{
	OutModuleNames.Reset();
	for (const FFilenamePair& File : Files)
	{
		bool bMatchedActiveModule = false;
		for (const TPair<FString, TSharedRef<FAngelscriptModuleDesc>>& Pair :
			ActiveModules)
		{
			for (const auto& Section : Pair.Value->Code)
			{
				if (Section.RelativeFilename == File.RelativePath
					|| Section.AbsoluteFilename == File.AbsolutePath)
				{
					OutModuleNames.AddUnique(Pair.Value->ModuleName);
					bMatchedActiveModule = true;
					break;
				}
			}
		}

		// New files have no active descriptor yet. Their established module
		// convention is the relative filename without the .as suffix.
		if (!bMatchedActiveModule)
		{
			OutModuleNames.AddUnique(
				FPaths::GetBaseFilename(File.RelativePath));
		}
	}
	OutModuleNames.Sort();
}

void FAngelscriptEngine::TickPackagedRuntimeReload()
{
#if AS_CAN_HOTRELOAD
	if (RuntimeConfig.bIsEditor
		|| PackagedRuntimeReloadMode ==
			EAngelscriptPackagedRuntimeReloadMode::Disabled)
	{
		return;
	}

	PrimePackagedRuntimeReloadState();
	const double CurrentTime = FPlatformTime::Seconds();
	if (PackagedRuntimeReloadMode ==
			EAngelscriptPackagedRuntimeReloadMode::Automatic
		&& !bPackagedRuntimeReloadQueued
		&& !CompletedPackagedRuntimeReloadResult.IsSet()
		&& CurrentTime >= NextPackagedRuntimeReloadScan)
	{
		bPackagedRuntimeReloadQueued = true;
	}

	if (!bPackagedRuntimeReloadQueued
		|| bIsHotReloading
		|| FAngelscriptScriptTestRunner::IsExecutingScriptCallback())
	{
		return;
	}

	bPackagedRuntimeReloadQueued = false;
	NextPackagedRuntimeReloadScan =
		CurrentTime + PackagedRuntimeReloadScanIntervalSeconds;
	CheckForFileChanges();

	ECompileResult CompileResult = ECompileResult::Error;
	TArray<FFilenamePair> ConsumedFiles;
	bool bAttempted = false;
	if (!FileDeletionsDetectedForReload.IsEmpty())
	{
		// Removing a live module is structural by definition. Packaged Runtime
		// rejects the whole observed transaction without asking the preprocessor
		// to synthesize an unload against live UObject/class state.
		ConsumedFiles = FileChangesDetectedForReload;
		for (const FFilenamePair& Deleted : FileDeletionsDetectedForReload)
		{
			ConsumedFiles.AddUnique(Deleted);
		}
		FileChangesDetectedForReload.Reset();
		FileDeletionsDetectedForReload.Reset();
		CompileResult = ECompileResult::ErrorNeedFullReload;
		bAttempted = true;
	}
	else
	{
		bAttempted = ProcessQueuedHotReload(
			ECompileType::SoftReloadOnly,
			&CompileResult,
			&ConsumedFiles,
			true);
	}

	FAngelscriptRuntimeReloadResult Result;
	CollectChangedModuleNames(ConsumedFiles, Result.ChangedModuleNames);
	Result.RecompiledModuleCount = Result.ChangedModuleNames.Num();
	Result.CacheMissCount = bAttempted
		? Result.RecompiledModuleCount
		: 0;
	if (!bAttempted)
	{
		Result.Outcome = EAngelscriptRuntimeReloadOutcome::NoChanges;
		Result.Diagnostics = TEXT("No loose AngelScript source changes were detected.");
	}
	else if (CompileResult == ECompileResult::FullyHandled
		|| CompileResult == ECompileResult::PartiallyHandled)
	{
		Result.Outcome = EAngelscriptRuntimeReloadOutcome::AppliedCodeOnly;
		Result.Diagnostics = TEXT("The code-only generation was activated at the game-thread safe point.");
	}
	else if (CompileResult == ECompileResult::ErrorNeedFullReload)
	{
		Result.Outcome = EAngelscriptRuntimeReloadOutcome::RequiresRestart;
		Result.Diagnostics = TEXT("A structural change requires restart; the last good active generation was retained.");
	}
	else
	{
		Result.Outcome = EAngelscriptRuntimeReloadOutcome::CompileFailed;
		Result.Diagnostics = TEXT("Compilation failed; the last good active generation was retained.");
	}

	UE_LOG(Angelscript, Display,
		TEXT("[RuntimeReload] Outcome=%u ChangedModules=%s ChangedKeys=%s Detail=%s"),
		static_cast<uint32>(Result.Outcome),
		*FString::Join(Result.ChangedModuleNames, TEXT(",")),
		*FString::Join(Result.ChangedModuleKeys, TEXT(",")),
		*Result.Diagnostics);
	CompletedPackagedRuntimeReloadResult.Emplace(MoveTemp(Result));
#endif
}

static bool HasGameWorld()
{
	for(const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		// Context.World() can be null when running with auto login in PIE
		if(Context.World() != nullptr && Context.World()->IsGameWorld())
		{
			return true;
		}
	}
	return false;
}

static bool ShouldActivateJITCoordinator(const FAngelscriptJITCoordinatorConfig& Config)
{
	if (Config.ExecutionMode == EAngelscriptJITExecutionMode::VMOnly)
	{
		return false;
	}
	if (Config.ExecutionMode == EAngelscriptJITExecutionMode::RuntimeOnly
		|| Config.ExecutionMode == EAngelscriptJITExecutionMode::StaticAOTOnly)
	{
		return true;
	}
	// Auto mode: activate if any Runtime JIT backend/injected factory is configured
	if (Config.RuntimeBackendId.IsValid() || !Config.InjectedFactories.IsEmpty())
	{
		return true;
	}
	return false;
}

void FAngelscriptEngine::InstallJITCoordinator()
{
#if AS_CAN_GENERATE_JIT
	if (Engine == nullptr)
	{
		return;
	}
	if (!JITCVarListenerHandle.IsValid())
	{
		JITCVarListenerHandle = FAngelscriptJITConfiguration::RegisterCVarChangeListener(
			FSimpleDelegate::CreateLambda([this]()
			{
				ReconfigureJITFromCurrentCVars();
			}));
	}
	if (JITCoordinator != nullptr)
	{
		return;
	}
	const FAngelscriptJITCoordinatorConfig CoordinatorConfig =
		FAngelscriptJITConfiguration::ResolveEffectiveConfig(RuntimeConfig);
	if (!ShouldActivateJITCoordinator(CoordinatorConfig))
	{
		return;
	}
	JITCoordinator = new FAngelscriptJITCoordinator(Engine, CoordinatorConfig);
	const int SetJITCompilerResult = Engine->SetJITCompiler(JITCoordinator);
	checkf(SetJITCompilerResult == asSUCCESS,
		TEXT("AngelScript failed to install its Engine-local JIT Coordinator."));
	(void)SetJITCompilerResult;
#endif
}

void FAngelscriptEngine::UninstallJITCoordinator()
{
#if AS_CAN_GENERATE_JIT
	if (JITCVarListenerHandle.IsValid())
	{
		FAngelscriptJITConfiguration::UnregisterCVarChangeListener(JITCVarListenerHandle);
		JITCVarListenerHandle.Reset();
	}
	if (JITCoordinator != nullptr)
	{
		JITCoordinator->Shutdown();
		delete JITCoordinator;
		JITCoordinator = nullptr;
	}
#endif
}

bool FAngelscriptEngine::ReconfigureJIT(const FAngelscriptJITCoordinatorConfig& NewConfig)
{
#if AS_CAN_GENERATE_JIT
	if (Engine == nullptr)
	{
		return false;
	}
	if (JITCoordinator == nullptr)
	{
		if (!ShouldActivateJITCoordinator(NewConfig))
		{
			return true;
		}
		JITCoordinator = new FAngelscriptJITCoordinator(Engine, NewConfig);
		const int SetJITCompilerResult = Engine->SetJITCompiler(JITCoordinator);
		checkf(SetJITCompilerResult == asSUCCESS,
			TEXT("AngelScript failed to install its Engine-local JIT Coordinator."));
		(void)SetJITCompilerResult;
		JITCoordinator->ProcessRuntimeSafePoint(*this);
		return true;
	}
	return JITCoordinator->Reconfigure(NewConfig, *this);
#else
	(void)NewConfig;
	return false;
#endif
}

bool FAngelscriptEngine::ReconfigureJITFromCurrentCVars()
{
#if AS_CAN_GENERATE_JIT
	if (Engine == nullptr)
	{
		return false;
	}
	const FAngelscriptJITCoordinatorConfig Effective =
		FAngelscriptJITConfiguration::ResolveEffectiveConfig(RuntimeConfig);
	return ReconfigureJIT(Effective);
#else
	return false;
#endif
}

void FAngelscriptEngine::Tick(float DeltaTime)
{
	if (JITCoordinator != nullptr)
	{
		JITCoordinator->ProcessRuntimeSafePoint(*this);
	}
	if (bRuntimeContext)
	{
		return;
	}
	TickPackagedRuntimeReload();

#if AS_CAN_HOTRELOAD
	if (bScriptDevelopmentMode)
	{
		// In the scenario where the initial compile fails and the user press "Try Again" GEngine is nullptr.
		// Since the unit tests assumes an existing GEngine we need to skip the unit testing in that case.
		if (GEngine != nullptr
			&& ScriptTestHotReloadRunner != nullptr)
		{
			const bool bAllScriptTestsPass =
				ScriptTestHotReloadRunner->RunTests(this);
			if (!bAllScriptTestsPass)
			{
				EmitDiagnostics();
			}
		}

		// Only check for hot reloads periodically instead of every tick
		if (bUseHotReloadCheckerThread)
		{
			double CurrentTime = FPlatformTime::Seconds();
			if (NextHotReloadCheck > CurrentTime && !bWaitingForHotReloadResults)
				return;
			NextHotReloadCheck = CurrentTime + 0.1;
		}

		// If we're in PIE or cooked, only soft reloads are allowed,
		// otherwise we can do a full reload and reinstantiate all
		// editor objects using unreal's hot reload mechanisms.
		if (!GIsEditor || HasGameWorld())
		{
			CheckForHotReload(ECompileType::SoftReloadOnly);
		}
		else
		{
			CheckForHotReload(ECompileType::FullReload);
		}
	}
#endif

#if WITH_AS_DEBUGSERVER
	if(DebugServer != nullptr)
		DebugServer->Tick();
#endif

	// If this is ever not null during this tick, something changed
	// the world context without resetting it. Very bad
	UE_CLOG(GAmbientWorldContext != nullptr, Angelscript, Fatal, TEXT("Angelscript world context was improperly restored after use!"));
}

bool FAngelscriptEngine::ShouldTick() const
{
	return Engine != nullptr;
}

void FAngelscriptEngine::CheckForFileChanges()
{
	ensure(bUseHotReloadCheckerThread
		|| PackagedRuntimeReloadMode !=
			EAngelscriptPackagedRuntimeReloadMode::Disabled);

#if AS_PRINT_STATS
	double StartCompute = FPlatformTime::Seconds();
#endif

	// Clear any previous data we had
	FileChangesDetectedForReload.Empty();

	// Check all files in script directory for hot reload need
	auto& FileManager = IFileManager::Get();

	TArray<FFilenamePair> Filenames;
	FindAllScriptFilenames(Filenames);
	TSet<FString> SeenSourceStateKeys;
	SeenSourceStateKeys.Reserve(Filenames.Num());

	for (FFilenamePair& Filename : Filenames)
	{
		const FAngelscriptSource Source = AngelscriptEngineSourceProvider_Private::MakeSourceFromFilenamePair(Filename);

		FAngelscriptSourceState SourceState;
		const bool bHasSourceState = Dependencies.SourceProvider.IsValid()
			&& Dependencies.SourceProvider->QuerySourceState(Source, SourceState);
		const FString SourceStateKey = MakeSourceStateKey(Filename);
		SeenSourceStateKeys.Add(SourceStateKey);

		FHotReloadState* FileState = FileHotReloadState.Find(SourceStateKey);
		if (FileState == nullptr)
		{
			// File didn't exist before, so definitely hot reload it
			FileChangesDetectedForReload.Add(Filename);

			FHotReloadState NewState;
			if (bHasSourceState)
			{
				NewState.LastChange = SourceState.Timestamp;
				NewState.ContentHash = SourceState.ContentHash;
				NewState.bHasContentHash = SourceState.bHasContentHash;
			}
			else
			{
				NewState.LastChange = FileManager.GetTimeStamp(*Filename.AbsolutePath);
			}
			NewState.Filename = Filename;
			FileHotReloadState.Add(SourceStateKey, NewState);
		}
		else if (bHasSourceState)
		{
			const bool bHasComparableHash = FileState->bHasContentHash && SourceState.bHasContentHash;
			const bool bShouldReload = bHasComparableHash
				? FileState->ContentHash != SourceState.ContentHash
				: FileState->LastChange != SourceState.Timestamp;
			if (bShouldReload)
			{
				FileChangesDetectedForReload.Add(Filename);
			}

			FileState->LastChange = SourceState.Timestamp;
			FileState->ContentHash = SourceState.ContentHash;
			FileState->bHasContentHash = SourceState.bHasContentHash;
			FileState->Filename = Filename;
		}
		else
		{
			const FDateTime FileTime = FileManager.GetTimeStamp(*Filename.AbsolutePath);
			if (FileTime != FileState->LastChange)
			{
				// File on disk is newer, queue reload
				FileChangesDetectedForReload.Add(Filename);
				FileState->LastChange = FileTime;
			}
			FileState->Filename = Filename;
		}
	}

	TArray<FString> MissingSourceStateKeys;
	for (const TPair<FString, FHotReloadState>& Pair : FileHotReloadState)
	{
		if (!SeenSourceStateKeys.Contains(Pair.Key))
		{
			FileDeletionsDetectedForReload.AddUnique(Pair.Value.Filename);
			MissingSourceStateKeys.Add(Pair.Key);
		}
	}
	for (const FString& MissingKey : MissingSourceStateKeys)
	{
		FileHotReloadState.Remove(MissingKey);
	}

	if (!FileChangesDetectedForReload.IsEmpty()
		|| !FileDeletionsDetectedForReload.IsEmpty())
	{
		LastFileChangeDetectedTime = FPlatformTime::Seconds();
	}

#if AS_PRINT_STATS
	double EndCompute = FPlatformTime::Seconds();
	if (FileChangesDetectedForReload.Num() != 0
		|| FileDeletionsDetectedForReload.Num() != 0)
	{
		UE_LOG(Angelscript, Log, TEXT("scanning for changed files took %.3f ms"), (EndCompute - StartCompute) * 1000);
	}
#endif
}

void FAngelscriptEngine::SwapInModules(const TArray<TSharedRef<struct FAngelscriptModuleDesc>>& Modules, TArray<TSharedRef<FAngelscriptModuleDesc>>& DiscardedModules)
{
	FAngelscriptScopeTimer PostTimer(TEXT("new module swap-in"));

	for (auto Module : Modules)
	{
		// Mark old modules as outdated
		const FString InternalModuleName = MakeModuleName(Module->ModuleName);
		auto* OldModule = ActiveModules.Find(InternalModuleName);
		if (OldModule != nullptr)
		{
			DiscardedModules.Add(*OldModule);

			// Need to rename the angelscript module to something so
			// we don't look it up later.
			FString TrashName = FString::Printf(TEXT("%s_OLD_%d"), *InternalModuleName, TempNameIndex);
			TempNameIndex += 1;

			if ((*OldModule)->ScriptModule)
			{
				SetOutdated((*OldModule)->ScriptModule);
				(*OldModule)->ScriptModule->SetName(TCHAR_TO_ANSI(*TrashName));
			}
		}

		if (Module->ScriptModule != nullptr)
		{
			// Rename the new module to the right name
			Module->ScriptModule->SetName(TCHAR_TO_ANSI(*InternalModuleName));
		}

		ActiveModules.Add(InternalModuleName, Module);
	}

	// Update dependencies for discarded modules
	for (auto OldModule : DiscardedModules)
	{
		if (OldModule->ScriptModule)
			ModulesByScriptModule.Remove(OldModule->ScriptModule);
	}

#if AS_CAN_HOTRELOAD
	// Rebuild the full list of all active types
	ActiveClassesByName.Reset();
	ActiveDelegatesByName.Reset();
	ActiveEnumsByName.Reset();

	for (auto ModuleElem : ActiveModules)
	{
		auto Module = ModuleElem.Value;
		for (auto Class : Module->Classes)
		{
			ActiveClassesByName.Add(Class->ClassName,
				TPair<TSharedPtr<FAngelscriptModuleDesc>,TSharedPtr<FAngelscriptClassDesc>>{
					Module, Class
			});
		}

		for (auto Delegate : Module->Delegates)
		{
			ActiveDelegatesByName.Add(Delegate->DelegateName,
				TPair<TSharedPtr<FAngelscriptModuleDesc>,TSharedPtr<FAngelscriptDelegateDesc>>{
					Module, Delegate
			});
		}

		for (auto Enum : Module->Enums)
		{
			ActiveEnumsByName.Add(Enum->EnumName,
				TPair<TSharedPtr<FAngelscriptModuleDesc>,TSharedPtr<FAngelscriptEnumDesc>>{
					Module, Enum
			});
		}
	}

#endif
}

#if !UE_BUILD_SHIPPING
void FAngelscriptEngine::GetOnScreenMessages(TMultiMap<FCoreDelegates::EOnScreenMessageSeverity, FText>& OutMessages)
{
#if AS_CAN_HOTRELOAD
	// This shouldn't be translated so... :) FromString it is.
	const static FText CompileErrorText = FText::FromString(TEXT("ANGELSCRIPT HOT-RELOAD FAILED -- KEEPING OLD CODE"));

	// If the previous hot-reload failed, display a useful message bejbi
	if (PreviouslyFailedReloadFiles.Num())
		OutMessages.Add(FCoreDelegates::EOnScreenMessageSeverity::Error, CompileErrorText);
#endif
}
#endif

TSharedPtr<struct FAngelscriptModuleDesc> FAngelscriptEngine::GetModule(asIScriptModule* Module)
{
	TSharedPtr<struct FAngelscriptModuleDesc>* FoundModule = ModulesByScriptModule.Find(Module);
	if (FoundModule == nullptr)
		return nullptr;
	return *FoundModule;
}

TSharedPtr<FAngelscriptModuleDesc> FAngelscriptEngine::GetModuleForFunction(const asIScriptFunction* Function) const
{
	if (Function == nullptr || Function->GetEngine() != Engine)
		return nullptr;

	// Detached compiled functions need not have the legacy module field set.
	// Match exact published metadata identities, never a name in another owner.
	for (const auto& Entry : ActiveModules)
	{
		const auto& Module = Entry.Value;
		if (Module->ScriptModule != nullptr)
		{
			for (asUINT Index = 0; Index < Module->ScriptModule->GetFunctionCount(); ++Index)
			{
				if (Module->ScriptModule->GetFunctionByIndex(Index) == Function)
					return Module;
			}
		}
		for (const auto& Class : Module->Classes)
		{
			for (const auto& Method : Class->Methods)
			{
				if (Method->ScriptFunction == Function)
					return Module;
			}
		}
	}
	return nullptr;
}

TSharedPtr<FAngelscriptModuleDesc> FAngelscriptEngine::GetModuleByModuleName(const FString& ModuleName)
{
	auto ModulePtr = GetModule(ModuleName);
	if (ModulePtr.IsValid())
	{
		return ModulePtr;
	}

	return TSharedPtr<struct FAngelscriptModuleDesc>();
}

TSharedPtr<struct FAngelscriptModuleDesc> FAngelscriptEngine::GetModuleByFilenameOrModuleName(const FString& Filename, const FString& ModuleName)
{
	auto Module = GetModuleByFilename(Filename);
	if (Module.IsValid())
	{
		return Module;
	}

	return GetModuleByModuleName(ModuleName);
}

TSharedPtr<struct FAngelscriptModuleDesc> FAngelscriptEngine::GetModuleByFilename(const FString& Filename)
{
	for (const TPair<FString, TSharedRef<FAngelscriptModuleDesc>>& It : ActiveModules)
	{
		const TSharedRef<FAngelscriptModuleDesc>& Module = It.Value;
		for (const FAngelscriptModuleDesc::FCodeSection& Section : Module->Code)
		{
			if (Section.AbsoluteFilename.Equals(Filename, ESearchCase::IgnoreCase))
			{
				return Module;
			}
		}
	}

	for (auto RootDir : AllRootPaths)
	{
		RootDir += TEXT("/"); // Needed for MakePathRelativeTo to work

		FString ModuleName = Filename;
		MakePathRelativeTo_IgnoreCase(ModuleName, *RootDir);
		ModuleName = ModuleName.Replace(TEXT(".as"), TEXT("")).Replace(TEXT("/"), TEXT("."));

		auto ModulePtr = GetModule(ModuleName);
		if (ModulePtr.IsValid())
		{
			return ModulePtr;
		}
	}

	return TSharedPtr<struct FAngelscriptModuleDesc>();
}

bool FAngelscriptEngine::CompileTransientSnippetModule(
	const TSharedRef<FAngelscriptModuleDesc>& Module,
	FString& OutError)
{
	OutError.Reset();
	LLM_SCOPE_BYTAG(Angelscript);

	if (Engine == nullptr)
	{
		OutError = TEXT("Angelscript engine is not initialized.");
		return false;
	}

	if (Module->ModuleName.IsEmpty())
	{
		OutError = TEXT("Transient snippet module requires a non-empty ModuleName.");
		return false;
	}

	if (!Module->Classes.IsEmpty() || !Module->Enums.IsEmpty() || !Module->Delegates.IsEmpty())
	{
		OutError = TEXT("Transient snippet fast path does not allow UE type declarations.");
		return false;
	}

	FMemMark MemoryMark(FMemStack::Get());

	for (const FAngelscriptModuleDesc::FCodeSection& Section : Module->Code)
	{
		const FString DiagKey = !Section.AbsoluteFilename.IsEmpty()
			? Section.AbsoluteFilename
			: Section.VirtualPath;
		FDiagnostics& Diag = Diagnostics.FindOrAdd(DiagKey);
		Diag.Diagnostics.Reset();
		Diag.Filename = DiagKey;
		Diag.bHasEmittedAny = false;
		Diag.bIsCompiling = true;
	}

	FString HostDiagnostic;
	if (!FAngelscriptBind::EnsureSharedDefinitionsCollection(HostDiagnostic))
	{
		OutError = HostDiagnostic.IsEmpty()
			? TEXT("Process host capture failed.")
			: HostDiagnostic;
		Module->bCompileError = true;
		ScriptCompileError(Module, 1, OutError);
		return false;
	}

	const UE::Angelscript::Private::FAngelscriptBindCollection* Host =
		FAngelscriptBind::GetSharedDefinitionsCollection();
	const asCDefinitions* Graph = Host != nullptr ? Host->GetSharedDefinitions() : nullptr;
	if (Graph == nullptr || Graph->GetState() != asEDefinitionState::Frozen)
	{
		OutError = TEXT("HostProcess graph is not frozen.");
		Module->bCompileError = true;
		ScriptCompileError(Module, 1, OutError);
		return false;
	}

	if (FAngelscriptTypeDatabase* TypeDb = GetTypeDatabase())
	{
		if (!TypeDb->TypesByAngelscriptName.Contains(TEXT("int")))
		{
			FAngelscriptType::Register(*TypeDb, MakeShared<FIntType>());
		}
	}

	asCScriptEngine* ScriptEngine = static_cast<asCScriptEngine*>(Engine);

	TSet<FString> ExcludeModuleNames;
	ExcludeModuleNames.Add(Module->ModuleName);
	TArray<asCDefinitions*> AttachedScriptSets;
	AngelscriptEngineBuilderJoin_Private::CollectPublishedScriptSets(
		ScriptEngine,
		ExcludeModuleNames,
		AttachedScriptSets);

	const TSharedPtr<asCTypeContext, ESPMode::ThreadSafe> TypeContext =
		AngelscriptEngineBuilderJoin_Private::GetOrCreateEngineTypeContext(Graph, *ScriptEngine);
	const bool bIncludeJITInstructions =
		ScriptEngine->GetEngineProperty(asEP_INCLUDE_JIT_INSTRUCTIONS) != 0;

	ScriptEngine->BeginTemplateInstanceBuildTracking();
	ScriptEngine->deferValidationOfTemplateTypes = true;
	ScriptEngine->deferCalculatingTemplateSize = true;
	ScriptEngine->RequestBuild();
	ScriptEngine->PrepareEngine();

	ON_SCOPE_EXIT
	{
		ScriptEngine->deferValidationOfTemplateTypes = false;
		ScriptEngine->deferCalculatingTemplateSize = false;
		ScriptEngine->BuildCompleted();
		ScriptEngine->EndTemplateInstanceBuildTracking();
		bIgnoreCompileErrorDiagnostics = false;
	};

	const FAngelscriptPreprocessorContext PreprocessorContext =
		FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext();
	AngelscriptEngineBuilderJoin_Private::FBuiltModuleCandidate Candidate;
	AngelscriptEngineBuilderJoin_Private::BuildModuleCandidateThroughBuilder(
		*Module,
		Graph,
		TypeContext,
		AttachedScriptSets,
		/*InnerWorkerCount=*/ 1,
		bIncludeJITInstructions,
		Candidate,
		/*SharedSymbolIndex=*/ nullptr,
		&PreprocessorContext,
		this,
		/*bRejectUETypeDeclarations=*/ true);

	asCDefinitions* CompiledDefinitions = nullptr;
	FString CommitError;
	const bool bCommitted = AngelscriptEngineBuilderJoin_Private::CommitBuiltModuleCandidate(
		*ScriptEngine,
		*Module,
		Candidate,
		/*bReplaceExisting=*/ false,
		TempNameIndex,
		CommitError,
		CompiledDefinitions,
		{});

	if (!bCommitted || Module->ScriptModule == nullptr)
	{
		OutError = CommitError.IsEmpty()
			? TEXT("Transient snippet compilation failed.")
			: CommitError;
		Module->bCompileError = true;
		Module->ScriptModule = nullptr;

		bool bHasLocatedError = false;
		for (const FAngelscriptModuleDesc::FCodeSection& Section : Module->Code)
		{
			const FString DiagKey = !Section.AbsoluteFilename.IsEmpty()
				? Section.AbsoluteFilename
				: Section.VirtualPath;
			if (const FDiagnostics* FoundDiag = Diagnostics.Find(DiagKey))
			{
				bHasLocatedError |= FoundDiag->Diagnostics.ContainsByPredicate([](const FDiagnostic& Diagnostic)
				{
					return Diagnostic.bIsError && Diagnostic.Row > 0;
				});
			}
		}

		if (!bHasLocatedError)
		{
			ScriptCompileError(Module, 1, OutError);
		}
		return false;
	}

	const FString InternalModuleName = MakeModuleName(Module->ModuleName);
	Module->ScriptModule->SetName(TCHAR_TO_ANSI(*InternalModuleName));
	ActiveModules.Add(InternalModuleName, Module);
	ModulesByScriptModule.Add(Module->ScriptModule, Module);
	TransientSnippetModules.Add(InternalModuleName);

	return true;
}

ECompileResult FAngelscriptEngine::CompileModules(
	ECompileType CompileType,
	const TArray<TSharedRef<struct FAngelscriptModuleDesc>>& InModules,
	TArray<TSharedRef<FAngelscriptModuleDesc>>& OutCompiledModules,
	FAngelscriptCompileOptions CompileOptions)
{
	AS_PERF_SCOPE_COMPILE_MODULES();
	LLM_SCOPE_BYTAG(Angelscript);
	const bool bStaticJITGeneration = RuntimeConfig.Purpose
		== EAngelscriptEnginePurpose::StaticJITGeneration;
#if AS_CAN_GENERATE_JIT
	if (bStaticJITGeneration)
	{
		++StaticJITGenerationCompilePassCount;
	}
#endif
	if (CompileOptions.IsForcedClean())
	{
		for (const TSharedRef<FAngelscriptModuleDesc>& Module : InModules)
		{
			Module->bLoadedPrecompiledCode = false;
			Module->bLoadedIncrementalCache = false;
		}
	}
	FAngelscriptCompilationContext CompilationContext(
		CompileType,
		CompileOptions,
		InModules);

	if (!bStaticJITGeneration
		&& FAngelscriptCompilationEvents::HasListeners())
	{
		FAngelscriptCompilationEvent BeginEvent;
		BeginEvent.Type = EAngelscriptCompilationEventType::CompileBegin;
		BeginEvent.Phase = TEXT("Compile.Begin");
		BeginEvent.CompilationRunId = CompilationContext.GetRunId();
		BeginEvent.CompileType = CompilationContext.GetCompileType();
		CompilationContext.PopulateInputSummary(BeginEvent);
		FAngelscriptCompilationEvents::Broadcast(BeginEvent);
	}

	// We allocate from the memstack in the script compiler, so use a MemMark to deallocate everything at the end
	FMemMark MemoryMark(FMemStack::Get());

	if (!bStaticJITGeneration)
	{
		FAngelscriptCompilationDelegate& PreCompileDelegate = GetPreCompile();
		if (PreCompileDelegate.IsBound())
			PreCompileDelegate.Broadcast();
	}

	TUniquePtr<FAngelscriptReloadObjectState> ReloadObjectState;
	bool bObjectStateCanRestore = true;
	TMap<FString, asCDefinitions*> SavedPublishedScriptSets;
	bool bSdkReplacement=false;
	if(CompileType!=ECompileType::Initial)
	{
		SavedPublishedScriptSets = AngelscriptEngineBuilderJoin_Private::SnapshotPublishedScriptSets(static_cast<asCScriptEngine*>(Engine));
		FString ReplacementError;
		if(!static_cast<asCScriptEngine*>(Engine)->BeginDefinitionReplacement(ReplacementError))
		{for(const auto& Module:InModules)ScriptCompileError(Module,1,ReplacementError);return ECompileResult::Error;}
		bSdkReplacement=true;
	}
	ON_SCOPE_EXIT
	{
		if (bSdkReplacement)
		{
			PendingDependencyRequirements.Reset();
			AngelscriptEngineBuilderJoin_Private::RestorePublishedScriptSets(
				static_cast<asCScriptEngine*>(Engine), MoveTemp(SavedPublishedScriptSets));
			FString RestoreError;
			if (!static_cast<asCScriptEngine*>(Engine)->RollbackDefinitionReplacement(&RestoreError))
				for (const auto& Module : InModules) ScriptCompileError(Module, 1, RestoreError);
			if (ReloadObjectState && bObjectStateCanRestore && !ReloadObjectState->RestoreUnreconstructedObjects(RestoreError))
				for (const auto& Module : InModules) ScriptCompileError(Module, 1, RestoreError);
			for (const TPair<FName, TSharedRef<FAngelscriptModuleDesc>>& ActivePair : ActiveModules)
			{
				if (asCModule* ActiveScriptMod = static_cast<asCModule*>(ActivePair.Value->ScriptModule))
				{
					ActiveScriptMod->SetName(TCHAR_TO_ANSI(*ActivePair.Value->ModuleName));
				}
			}
			ReloadObjectState.Reset();
		}
	};

	if (bSdkReplacement && !bStaticJITGeneration)
	{
		FString SnapshotError;
		ReloadObjectState = FAngelscriptReloadObjectState::Capture(Engine, SnapshotError);
		if (!ReloadObjectState)
		{
			for (const auto& Module : InModules) ScriptCompileError(Module, 1, SnapshotError);
			return ECompileResult::Error;
		}
	}

	// Create progress indicator
	FScopedSlowTask SlowTask(3.f, FText::FromString(TEXT("Script Module Compilation")));
	if (CompileType == ECompileType::FullReload && bIsInitialCompileFinished)
		SlowTask.MakeDialogDelayed(0.5f);

	bool bWasFullyHandled = true;
	bool bHadCompileErrors = false;

	TMap<FString, TSharedRef<struct FAngelscriptModuleDesc>> CompilingModulesByName;
	TMap<FString, TSharedRef<struct FAngelscriptClassDesc>> CompilingClassesByName;

	TArray<TSharedRef<FAngelscriptModuleDesc>> CompiledModules;
	TSet<TSharedRef<FAngelscriptModuleDesc>> ModulesToUpdateReferences;
	asModuleReferenceUpdateMap ScriptUpdateMap;
	TSet<asCModule*> SuppressedActiveModules;
	auto CollectFailedScriptModules = [&CompiledModules]()
	{
		TSet<asCModule*> FailedModules;
		for (const TSharedRef<FAngelscriptModuleDesc>& Module : CompiledModules)
		{
			if (Module->bCompileError && Module->ScriptModule != nullptr)
			{
				FailedModules.Add(
					static_cast<asCModule*>(Module->ScriptModule));
			}
		}
		return FailedModules;
	};

	const bool bUseRecompileAvoidance = (GAngelscriptRecompileAvoidance != 0)
		&& bIsInitialCompileFinished;

	auto* ScriptEngine = (asCScriptEngine*)Engine;

	ScriptEngine->BeginTemplateInstanceBuildTracking();
	ScriptEngine->deferValidationOfTemplateTypes = true;
	ScriptEngine->deferCalculatingTemplateSize = true;
	ScriptEngine->RequestBuild();
	ScriptEngine->PrepareEngine();

	bool bCompiledThroughBuilder = false;
	if (CompileType == ECompileType::Initial
		|| CompileType == ECompileType::FullReload
		|| CompileType == ECompileType::SoftReloadOnly)
	{
		for (const TSharedRef<FAngelscriptModuleDesc>& Module : InModules)
		{
			for (const FAngelscriptModuleDesc::FCodeSection& Section : Module->Code)
			{
				auto& Diag = Diagnostics.FindOrAdd(Section.AbsoluteFilename);
				Diag.Diagnostics.Reset();
				Diag.Filename = Section.AbsoluteFilename;
				Diag.bIsCompiling = true;
			}
			ensureMsgf(
				!CompilingModulesByName.Contains(Module->ModuleName),
				TEXT("Duplicate module %s"),
				*Module->ModuleName);
			CompilingModulesByName.Add(Module->ModuleName, Module);
			CompiledModules.Add(Module);
		}

		TArray<asCDefinitions*> ExistingAttachedScriptSets;
		TSet<const asCDefinitions*> ExcludedReplacedScriptSets;
		if (CompileType != ECompileType::Initial)
		{
			PendingDependencyRequirements.Reset();
			TSet<FString> ReplacingModuleNames;
			TArray<asCDefinitions*> ReplaceSets;
			for (const TSharedRef<FAngelscriptModuleDesc>& Module : InModules)
			{
				ReplacingModuleNames.Add(Module->ModuleName);
				AngelscriptEngineBuilderJoin_Private::RemovePublishedScriptSet(ScriptEngine, Module->ModuleName);
				if (TSharedRef<FAngelscriptModuleDesc>* Old =
					ActiveModules.Find(MakeModuleName(Module->ModuleName)))
				{
					if (asCDefinitions* Set =
						AngelscriptEngineBuilderJoin_Private::ScriptSetFromHost(**Old))
					{
						ReplaceSets.AddUnique(Set);
						ExcludedReplacedScriptSets.Add(Set);
					}
				}
			}
			AngelscriptEngineBuilderJoin_Private::CollectPublishedScriptSets(
				ScriptEngine,
				ReplacingModuleNames,
				ExistingAttachedScriptSets);
			if (ReplaceSets.Num() > 0)
			{
				ScriptEngine->UnpublishDefinitionSets(ReplaceSets);
			}
		}

		auto CompileBuilderWave = [&](
			const TArray<TSharedRef<FAngelscriptModuleDesc>>& WaveModules,
			TArray<asCDefinitions*>& AttachedSets) -> bool
		{
			FString BuilderError;
			if (!AngelscriptEngineBuilderJoin_Private::CompileInitialModulesThroughBuilder(
				*ScriptEngine,
				WaveModules,
				CompileType != ECompileType::Initial,
				TempNameIndex,
				BuilderError,
				nullptr,
				[&](const TSharedRef<FAngelscriptModuleDesc>& Module, asEBuilderStage Stage, bool bSucceeded)
				{
					const auto Emit = [&](EAngelscriptCompilationEventType Type, const TCHAR* Phase)
					{
						AngelscriptEngineCompilationEvents_Private::BroadcastModuleEvent(Type, FName(Phase),
							CompilationContext.GetRunId(), CompileType, CompilationContext.GetCachePolicy(), Module, bSucceeded);
					};
					switch (Stage)
					{
					case asEBuilderStage::SourceReady:
						Emit(EAngelscriptCompilationEventType::CompileModuleAssembly, TEXT("Compile.ModuleAssembly")); break;
					case asEBuilderStage::DeclarationsCollected:
						Emit(EAngelscriptCompilationEventType::CompileModuleParse, TEXT("Compile.ModuleParse")); break;
					case asEBuilderStage::DefinitionsBuilt:
						Emit(EAngelscriptCompilationEventType::CompileModuleGenerateTypes, TEXT("Compile.ModuleGenerateTypes"));
						Emit(EAngelscriptCompilationEventType::CompileModuleGenerateFunctions, TEXT("Compile.ModuleGenerateFunctions")); break;
					case asEBuilderStage::LayoutsFinalized:
						Emit(EAngelscriptCompilationEventType::CompileModuleLayout, TEXT("Compile.ModuleLayout")); break;
					case asEBuilderStage::ByteCodeEmitted:
						Emit(EAngelscriptCompilationEventType::CompileModuleCompileCode, TEXT("Compile.ModuleCompileCode"));
						Emit(EAngelscriptCompilationEventType::CompileModuleGlobals, TEXT("Compile.ModuleGlobals")); break;
					default: break;
					}
				},
				AttachedSets,
				TFunction<void(const FAngelscriptModuleDesc&, const asCDefinitions&, AngelscriptEngineBuilderJoin_Private::FBuiltByteCodeCapture&&)>(
					[this](const FAngelscriptModuleDesc& CommittedDesc,
						const asCDefinitions&,
						AngelscriptEngineBuilderJoin_Private::FBuiltByteCodeCapture&& ByteCodeCapture)
					{
						auto DepEntry = MakeShared<FPendingDependencyRequirements>();
						DepEntry->Requirements = ByteCodeCapture.Requirements;
						PendingDependencyRequirements.Add(CommittedDesc.ModuleName, MoveTemp(DepEntry));
						if (bCaptureModuleCacheArtifactsDuringReload)
						{
							auto Cap = MakeShared<FReloadCapturedModuleArtifact>();
							UE::Angelscript::ModuleCache::FModuleDescCodec::Encode(CommittedDesc, Cap->EncodedModuleDesc);
							Cap->EncodedByteCode = MoveTemp(ByteCodeCapture.EncodedBytes);
							Cap->Requirements = MoveTemp(ByteCodeCapture.Requirements);
							PendingReloadCacheCaptures.Add(CommittedDesc.ModuleName, MoveTemp(Cap));
						}
					}),
				&AttachedSets,
				nullptr,
				false,
				bCaptureModuleCacheArtifactsDuringReload,
				ExcludedReplacedScriptSets.IsEmpty() ? nullptr : &ExcludedReplacedScriptSets))
			{
				bool bHasLocatedError = false;
				for (const auto& Pair : Diagnostics)
					bHasLocatedError |= Pair.Value.Diagnostics.ContainsByPredicate([](const FDiagnostic& Diagnostic)
					{ return Diagnostic.bIsError && Diagnostic.Row > 0; });
				for (const TSharedRef<FAngelscriptModuleDesc>& Module : WaveModules)
				{
					Module->bCompileError = true;
					Module->ScriptModule = nullptr;
					if (!bHasLocatedError) ScriptCompileError(Module, 1, BuilderError);
				}
				bHadCompileErrors = true;
				return false;
			}
			return true;
		};

		if (CompileBuilderWave(InModules, ExistingAttachedScriptSets)
			&& CompileType != ECompileType::Initial
			&& CompileOptions.ExpandDependentModules
			&& !ModuleDependencyIndex.IsEmpty())
		{
			using namespace UE::Angelscript::ModuleCache;

			TMap<FString, FModuleCacheHeader> RecompiledHeaders;
			TSet<FString> AccumulatedDeltaTopLevelNames;
			TArray<TSharedRef<FAngelscriptModuleDesc>> JustCompiledWave = InModules;

			// Build live definitions map (active untouched + freshly compiled candidates).
			TMap<FString, const asCDefinitions*> LiveDefsByName;
			TMap<const asCDefinitions*, FString> LiveDefsToName;
			for (const TPair<FName, TSharedRef<FAngelscriptModuleDesc>>& ActivePair : ActiveModules)
			{
				if (ActivePair.Value->RuntimeDefinitions.IsValid() && ActivePair.Value->RuntimeDefinitions->Get())
				{
					const asCDefinitions* Defs = ActivePair.Value->RuntimeDefinitions->Get();
					LiveDefsByName.Add(ActivePair.Value->ModuleName, Defs);
					LiveDefsToName.Add(Defs, ActivePair.Value->ModuleName);
				}
			}

			while (!JustCompiledWave.IsEmpty() && !bHadCompileErrors)
			{
				for (const TSharedRef<FAngelscriptModuleDesc>& Mod : JustCompiledWave)
				{
					if (Mod->RuntimeDefinitions.IsValid() && Mod->RuntimeDefinitions->Get())
					{
						const asCDefinitions* Defs = Mod->RuntimeDefinitions->Get();
						LiveDefsByName.Add(Mod->ModuleName, Defs);
						LiveDefsToName.Add(Defs, Mod->ModuleName);
					}
				}

				TMap<FString, FModuleCacheHeader> WorkingHeaders = ModuleDependencyIndex.GetAllHeaders();
				for (const TPair<FString, FModuleCacheHeader>& Pair : RecompiledHeaders)
				{
					WorkingHeaders.Add(Pair.Key, Pair.Value);
				}

				TSet<FString> NextWaveNames;
				TSet<FString> WaveLayoutChangedModules;
				TArray<FString> WaveModuleNames;
				WaveModuleNames.Reserve(JustCompiledWave.Num());

				for (const TSharedRef<FAngelscriptModuleDesc>& Mod : JustCompiledWave)
				{
					WaveModuleNames.Add(Mod->ModuleName);
					const asCDefinitions* Defs = (Mod->RuntimeDefinitions.IsValid() ? Mod->RuntimeDefinitions->Get() : nullptr);
					if (!Defs)
					{
						continue;
					}
					FModuleSourceGroup Group;
					Group.ModuleName = Mod->ModuleName;
					TConstArrayView<AS_NAMESPACE_QUALIFIER asSByteCodeRequirement> Reqs;
					if (const TSharedPtr<FPendingDependencyRequirements>* Captured = PendingDependencyRequirements.Find(Mod->ModuleName);
						Captured && Captured->IsValid())
					{
						Reqs = MakeArrayView((*Captured)->Requirements);
					}
					FModuleCacheHeader NewHeader;
					if (!FModuleCachePlanner::BuildModuleHeader(
						ActiveModuleCacheCompat, Group, *Mod, *Defs, Reqs, LiveDefsByName, WorkingHeaders, NewHeader))
					{
						continue;
					}

					const FModuleCacheHeader* OldHeader = ModuleDependencyIndex.FindHeader(Mod->ModuleName);
					const TArray<FString> EmptyNames;
					const TSet<FString> DeltaNames = FModuleCachePlanner::ComputeDeltaTopLevelNames(
						OldHeader ? OldHeader->TopLevelSymbolNames : EmptyNames,
						NewHeader.TopLevelSymbolNames);
					AccumulatedDeltaTopLevelNames.Append(DeltaNames);

					TSet<FString> LayoutDeps;
					TSet<AS_NAMESPACE_QUALIFIER asSStableKey> NewLayoutKeys;
					FAngelscriptModuleDependencyIndex::ExtractLayoutMetadata(*Defs, LiveDefsToName, LayoutDeps, NewLayoutKeys);
					if (ModuleDependencyIndex.HasLayoutContractChanged(Mod->ModuleName, NewHeader, NewLayoutKeys))
					{
						WaveLayoutChangedModules.Add(Mod->ModuleName);
					}

					WorkingHeaders.Add(Mod->ModuleName, NewHeader);
					RecompiledHeaders.Add(Mod->ModuleName, MoveTemp(NewHeader));
				}

				// 1. Direct consumers of this wave checked via fine-grained symbol early cutoff.
				for (const FString& ProviderName : WaveModuleNames)
				{
					if (const TSet<FString>* DirectConsumers = ModuleDependencyIndex.FindDirectConsumers(ProviderName))
					{
						for (const FString& ConsumerName : *DirectConsumers)
						{
							if (CompilingModulesByName.Contains(ConsumerName) || NextWaveNames.Contains(ConsumerName))
							{
								continue;
							}
							const FModuleCacheHeader* ConsumerHeader = ModuleDependencyIndex.FindHeader(ConsumerName);
							if (!ConsumerHeader
								|| !FModuleCachePlanner::CanModuleEarlyCutoff(
									*ConsumerHeader,
									RecompiledHeaders,
									CompileOptions.RemovedModuleNames,
									AccumulatedDeltaTopLevelNames))
							{
								NextWaveNames.Add(ConsumerName);
							}
						}
					}
				}

				// 2. Transitive layout/inheritance consumers when any struct/class layout changed.
				for (const FString& LayoutProvider : WaveLayoutChangedModules)
				{
					TSet<FString> LayoutConsumers;
					ModuleDependencyIndex.CollectTransitiveLayoutConsumers(LayoutProvider, LayoutConsumers);
					for (const FString& ConsumerName : LayoutConsumers)
					{
						if (!CompilingModulesByName.Contains(ConsumerName))
						{
							NextWaveNames.Add(ConsumerName);
						}
					}
				}

				// 3. Name-shadowing guard across all remaining active modules when top-level symbols changed.
				if (!AccumulatedDeltaTopLevelNames.IsEmpty())
				{
					for (const TPair<FString, FModuleCacheHeader>& Pair : ModuleDependencyIndex.GetAllHeaders())
					{
						if (CompilingModulesByName.Contains(Pair.Key) || NextWaveNames.Contains(Pair.Key))
						{
							continue;
						}
						if (FModuleCachePlanner::HasNameShadowingRisk(Pair.Value, AccumulatedDeltaTopLevelNames))
						{
							NextWaveNames.Add(Pair.Key);
						}
					}
				}

				if (NextWaveNames.IsEmpty())
				{
					break;
				}

				TArray<TSharedRef<FAngelscriptModuleDesc>> ExpandedModules;
				if (!CompileOptions.ExpandDependentModules(NextWaveNames, ExpandedModules))
				{
					bHadCompileErrors = true;
					break;
				}

				// Filter out any already-compiling modules and unpublish old sets for the new wave.
				TArray<TSharedRef<FAngelscriptModuleDesc>> WaveToBuild;
				TSet<FString> WaveExcludeNames;
				TArray<asCDefinitions*> WaveReplaceSets;
				for (const TSharedRef<FAngelscriptModuleDesc>& ExpMod : ExpandedModules)
				{
					if (CompilingModulesByName.Contains(ExpMod->ModuleName))
					{
						continue;
					}
					for (const FAngelscriptModuleDesc::FCodeSection& Section : ExpMod->Code)
					{
						auto& Diag = Diagnostics.FindOrAdd(Section.AbsoluteFilename);
						Diag.Diagnostics.Reset();
						Diag.Filename = Section.AbsoluteFilename;
						Diag.bIsCompiling = true;
					}
					CompilingModulesByName.Add(ExpMod->ModuleName, ExpMod);
					CompiledModules.Add(ExpMod);
					WaveToBuild.Add(ExpMod);
					WaveExcludeNames.Add(ExpMod->ModuleName);
					AngelscriptEngineBuilderJoin_Private::RemovePublishedScriptSet(ScriptEngine, ExpMod->ModuleName);
					if (TSharedRef<FAngelscriptModuleDesc>* Old = ActiveModules.Find(MakeModuleName(ExpMod->ModuleName)))
					{
						if (asCDefinitions* OldSet = AngelscriptEngineBuilderJoin_Private::ScriptSetFromHost(**Old))
						{
							WaveReplaceSets.AddUnique(OldSet);
							ExcludedReplacedScriptSets.Add(OldSet);
						}
					}
				}

				if (WaveToBuild.IsEmpty())
				{
					break;
				}
				if (WaveReplaceSets.Num() > 0)
				{
					ScriptEngine->UnpublishDefinitionSets(WaveReplaceSets);
				}

				// Rebuild attached sets from all currently published sets (includes Wave 1's new defs, excludes Wave 2's old defs).
				ExistingAttachedScriptSets.Reset();
				AngelscriptEngineBuilderJoin_Private::CollectPublishedScriptSets(
					ScriptEngine, WaveExcludeNames, ExistingAttachedScriptSets);

				if (!CompileBuilderWave(WaveToBuild, ExistingAttachedScriptSets))
				{
					break;
				}
				JustCompiledWave = MoveTemp(WaveToBuild);
			}
		}
		bCompiledThroughBuilder = true;
		ScriptEngine->deferValidationOfTemplateTypes = false;
		ScriptEngine->deferCalculatingTemplateSize = false;
	}

	// Always compile every module in the list
	if (!bCompiledThroughBuilder)
	{
		FAngelscriptScopeTimer Timer(TEXT("script compilation total"));
		int32 ProgressUpdateCounter = 0;
		int32 ProgressUpdatesDone = 0;

		TArray<TSharedRef<FAngelscriptModuleDesc>> CompilationQueue;
		bool bRecompiledAnyDependencies = false;

		// Queue up all changed modules for compilation
		CompilationQueue.Append(InModules);

		// Reset diagnostics for each module
		for (auto& Elem : Diagnostics)
			Elem.Value.bIsCompiling = false;

		// Recursively resolve all dependencies
		{
			FAngelscriptScopeTimer StageTimer(TEXT("script compilation stage1 and stage2"));
			while (CompilationQueue.Num() != 0)
			{
				TArray<TSharedRef<FAngelscriptModuleDesc>> CurrentCompileList = MoveTemp(CompilationQueue);
				CompilationQueue.Reset();

				// Initial setup for compilation
				for (int i = 0, Count = CurrentCompileList.Num(); i < Count; ++i)
				{
					auto Module = CurrentCompileList[i];

					// Setup diagnostic capture
					for (auto Section : Module->Code)
					{
						auto& Diag = Diagnostics.FindOrAdd(Section.AbsoluteFilename);
						Diag.Diagnostics.Reset();
						Diag.Filename = Section.AbsoluteFilename;
						Diag.bIsCompiling = true;
					}

					// Add it to a lookup table so imports can do fast lookups later
					ensureMsgf(!CompilingModulesByName.Contains(Module->ModuleName), TEXT("Duplicate module %s"), *Module->ModuleName);
					CompilingModulesByName.Add(Module->ModuleName, Module);
					CompiledModules.Add(Module);

					// Remove the old module so the script engine can no longer see it
					if (CompileType != ECompileType::Initial)
					{
						auto* OldModule = ActiveModules.Find(MakeModuleName(Module->ModuleName));
						if (OldModule != nullptr)
						{
							auto* OldScriptModule = (asCModule*)(*OldModule)->ScriptModule;
							if (OldScriptModule != nullptr)
							{
								OldScriptModule->RemoveTypesAndGlobalsFromEngineAvailability();
								SuppressedActiveModules.Add(OldScriptModule);
							}
						}
					}

					// Mark which classes we're compiling
					for (auto Class : Module->Classes)
						CompilingClassesByName.Add(Class->ClassName, Class);
				}


				// Stage 1
				for (int i = 0, Count = CurrentCompileList.Num(); i < Count; ++i)
				{
					auto Module = CurrentCompileList[i];

					// Update progress indicator
					if (--ProgressUpdateCounter <= 0 && ProgressUpdatesDone < 10)
					{
						SlowTask.EnterProgressFrame(0.025f);
						ProgressUpdateCounter = FMath::Max(CurrentCompileList.Num() / 10, 10);
						ProgressUpdatesDone += 1;
					}

					TArray<TSharedRef<FAngelscriptModuleDesc>> ImportedModules;
					CompileModule_Types_Stage1(
						CompileType,
						Module,
						ImportedModules,
						CompileOptions);

					AngelscriptEngineCompilationEvents_Private::BroadcastModuleEvent(
						EAngelscriptCompilationEventType::CompileModuleAssembly,
						TEXT("Compile.ModuleAssembly"),
						CompilationContext.GetRunId(),
						CompileType,
						CompilationContext.GetCachePolicy(),
						Module,
						!Module->bCompileError);
				}

				// In parallel, parse the script code
				int ModulesPerTask = 100;
				int TaskCount = 1 + CurrentCompileList.Num() / ModulesPerTask;
				ParallelFor(TaskCount, [&](int TaskIndex)
				{
					int StartIndex = (TaskIndex * ModulesPerTask);
					int EndIndex = FMath::Min(StartIndex + ModulesPerTask, CurrentCompileList.Num());
					for (int i = StartIndex; i < EndIndex; ++i)
					{
						auto Module = CurrentCompileList[i];
						asCModule* ScriptModule = Module->ScriptModule;
						if (ScriptModule == nullptr)
							continue;
						if (Module->bLoadedPrecompiledCode)
							continue;
						if (Module->bCompileError)
							continue;

						// Add types from the module into the engine
						int Result = asNOT_SUPPORTED;
						if (Result != asSUCCESS)
						{
							Module->bCompileError = true;
							bHadCompileErrors = true;
						}
					}
				});

				for (int i = 0, Count = CurrentCompileList.Num(); i < Count; ++i)
				{
					auto Module = CurrentCompileList[i];
					asCModule* ScriptModule = Module->ScriptModule;
					if (ScriptModule == nullptr)
						continue;
					if (Module->bLoadedPrecompiledCode)
						continue;

					AngelscriptEngineCompilationEvents_Private::BroadcastModuleEvent(
						EAngelscriptCompilationEventType::CompileModuleParse,
						TEXT("Compile.ModuleParse"),
						CompilationContext.GetRunId(),
						CompileType,
						CompilationContext.GetCachePolicy(),
						Module,
						!Module->bCompileError);
				}

				// Now that everything is parsed, generate the actual types
				for (auto Module : CompiledModules)
				{
					asCModule* ScriptModule = Module->ScriptModule;
					if (ScriptModule == nullptr)
						continue;
					if (Module->bLoadedPrecompiledCode)
						continue;
					if (Module->bCompileError)
						continue;

					// Add types from the module into the engine
					int Result = asNOT_SUPPORTED;
					if (Result != asSUCCESS)
					{
						Module->bCompileError = true;
						bHadCompileErrors = true;
					}

					AngelscriptEngineCompilationEvents_Private::BroadcastModuleEvent(
						EAngelscriptCompilationEventType::CompileModuleGenerateTypes,
						TEXT("Compile.ModuleGenerateTypes"),
						CompilationContext.GetRunId(),
						CompileType,
						CompilationContext.GetCachePolicy(),
						Module,
						!Module->bCompileError);
				}

				// If parsing failed on one of our modules during a hotreload,
				// we want to ignore any non-parsing-related errors afterward.
				// This is so we don't spam errors in dependencies.
				if (bHadCompileErrors && CompileType != ECompileType::Initial)
					bIgnoreCompileErrorDiagnostics = true;

				// Stage 2
				for (int i = 0, Count = CurrentCompileList.Num(); i < Count; ++i)
				{
					auto Module = CurrentCompileList[i];

					// Update progress indicator
					if (--ProgressUpdateCounter <= 0 && ProgressUpdatesDone < 10)
					{
						SlowTask.EnterProgressFrame(0.025f);
						ProgressUpdateCounter = FMath::Max(CurrentCompileList.Num() / 10, 10);
						ProgressUpdatesDone += 1;
					}

					// Perform stage 2 of compilation
					CompileModule_Functions_Stage2(CompileType, Module);

					AngelscriptEngineCompilationEvents_Private::BroadcastModuleEvent(
						EAngelscriptCompilationEventType::CompileModuleGenerateFunctions,
						TEXT("Compile.ModuleGenerateFunctions"),
						CompilationContext.GetRunId(),
						CompileType,
						CompilationContext.GetCachePolicy(),
						Module,
						!Module->bCompileError);

					// Cancel out on a compile error if we're
					// doing a hot-reload compile.
					if (Module->bCompileError)
						bHadCompileErrors = true;
				}

				if (bUseRecompileAvoidance)
				{
					// Collect which types are updated to which for each module we compiled
					for (int i = 0, Count = CurrentCompileList.Num(); i < Count; ++i)
					{
						auto Module = CurrentCompileList[i];
						
						asCModule* ScriptModule = Module->ScriptModule;
						if (ScriptModule == nullptr)
							continue;
						if (Module->bCompileError)
							continue;

						// Link up the old and new script modules
						auto OldModule = ActiveModules.Find(MakeModuleName(Module->ModuleName));
						if (OldModule != nullptr)
						{
							auto* OldScriptModule = (*OldModule)->ScriptModule;
							check(OldScriptModule != nullptr);

							ScriptModule->CollectUpdatedTypeReferences(
								OldScriptModule,
								OUT ScriptUpdateMap);

							ScriptModule->ReloadOldModule = OldScriptModule;
							OldScriptModule->ReloadNewModule = ScriptModule;
						}
					}

					// Each module we just compiled should check whether there were structural changes
					for (int i = 0, Count = CurrentCompileList.Num(); i < Count; ++i)
					{
						auto Module = CurrentCompileList[i];
						
						asCModule* ScriptModule = Module->ScriptModule;
						if (ScriptModule == nullptr)
							continue;
						if (Module->bCompileError)
							continue;

						bool bHasStructuralChanges = false;

						// Link up the old and new script modules
						if (ScriptModule->ReloadOldModule != nullptr)
						{
							ScriptModule->DiffForReferenceUpdate(
								ScriptModule->ReloadOldModule,
								OUT ScriptUpdateMap,
								OUT bHasStructuralChanges);
						}
						else
						{
							bHasStructuralChanges = true;
						}

						if (bHasStructuralChanges)
							ScriptModule->ReloadState = asCModule::EReloadState::RecompiledWithStructuralChanges;
						else
							ScriptModule->ReloadState = asCModule::EReloadState::RecompiledOnlyCodeChanges;

						// Link up the old and new script modules
						if (ScriptModule->ReloadOldModule != nullptr)
							ScriptModule->ReloadOldModule->ReloadState = ScriptModule->ReloadState;
					}

					// Go through all existing modules that we aren't already recompiling, and mark them
					// appropriately based on what the dependencies are doing.
					bool bMarkedNewStructuralChanges = true;
					while (bMarkedNewStructuralChanges)
					{
						bMarkedNewStructuralChanges = false;

						for (auto ModuleElem : ActiveModules)
						{
							auto OldModule = ModuleElem.Value;
							asCModule* OldScriptModule = OldModule->ScriptModule;
							if (OldScriptModule == nullptr)
								continue;
							if (OldScriptModule->ReloadState == asCModule::EReloadState::RecompiledWithStructuralChanges)
								continue;
							if (OldScriptModule->ReloadState == asCModule::EReloadState::QueuedForCompilation)
								continue;

							// Code changes only compiles can get upgraded to structural compiles if any of our structural dependencies changed
							if (OldScriptModule->ReloadState == asCModule::EReloadState::RecompiledOnlyCodeChanges)
							{
								for (const auto& DependencyElem : OldScriptModule->moduleDependencies)
								{
									if (DependencyElem.Value.bIsStructuralDependency)
									{
										if (DependencyElem.Key->ReloadState == asCModule::EReloadState::RecompiledWithStructuralChanges)
										{
											// One of our structural dependencies ended up with a structural change, so we
											// definitely need to have a structural change on our end as well!
											OldScriptModule->ReloadState = asCModule::EReloadState::RecompiledWithStructuralChanges;
											OldScriptModule->ReloadNewModule->ReloadState = asCModule::EReloadState::RecompiledWithStructuralChanges;

											// We need to re-check all moduls after upgrading something to a structural change
											bMarkedNewStructuralChanges = true;

											break;
										}
									}
								}

								continue;
							}

							// If we haven't decided to compile it yet, we might choose to do so now
							check(OldScriptModule->ReloadState == asCModule::EReloadState::None 
								|| OldScriptModule->ReloadState == asCModule::EReloadState::UpdateReferences);

							bool bWantUpdateReferences = false;
							bool bTriggeredCompile = false;

							for (const auto& DependencyElem : OldScriptModule->moduleDependencies)
							{
								if (DependencyElem.Key->ReloadState == asCModule::EReloadState::RecompiledOnlyCodeChanges)
								{
									// If this is a hard value dependency we need to recompile anyway, even if it was only a code change
									if (DependencyElem.Value.bIsHardValueDependency || DependencyElem.Value.bIsStructuralDependency)
									{
										bTriggeredCompile = true;
										break;
									}
									else
									{
										// Otherwise we only update references and don't recompile
										bWantUpdateReferences = true;
									}
								}
								else if (DependencyElem.Key->ReloadState == asCModule::EReloadState::RecompiledWithStructuralChanges)
								{
									bTriggeredCompile = true;
									break;
								}
							}

							if (bTriggeredCompile)
							{
								// We no longer want to update references in the old module
								ModulesToUpdateReferences.Remove(OldModule);

								// Create a copy of the old module's preprocessor data so we can re-compile it
								TSharedRef<FAngelscriptModuleDesc> NewModule = MakeShared<FAngelscriptModuleDesc>(*OldModule);
								NewModule->ScriptModule = nullptr;
								NewModule->bCompileError = false;
								NewModule->bLoadedPrecompiledCode = false;
								NewModule->bLoadedIncrementalCache = false;
								NewModule->Classes.Reset();
								for (int ClassIndex = 0, ClassCount = OldModule->Classes.Num(); ClassIndex < ClassCount; ++ClassIndex)
								{
									TSharedRef<FAngelscriptClassDesc> OldClass = OldModule->Classes[ClassIndex];
									TSharedRef<FAngelscriptClassDesc> NewClass = MakeShared<FAngelscriptClassDesc>(*OldClass);
									NewClass->ScriptType = nullptr;
									NewClass->Class = nullptr;
									NewClass->Struct = nullptr;

									// This can have changed! Make sure we look this up again using the descriptors we are currently recompiling!
									// We need to check the whole inheritance tree, not just one step, in case we haven't propagated stuff yet!
									TSharedPtr<FAngelscriptClassDesc> Supermost = NewClass;
									while (!Supermost->bSuperIsCodeClass)
									{
										TSharedPtr<FAngelscriptClassDesc> CheckSuper;
										auto* CompilingSuper = CompilingClassesByName.Find(Supermost->SuperClass);
										if (CompilingSuper != nullptr)
											CheckSuper = *CompilingSuper;

										if (!CheckSuper.IsValid())
											CheckSuper = FAngelscriptEngine::Get().GetClass(Supermost->SuperClass);
										if (!CheckSuper.IsValid())
											break;

										Supermost = CheckSuper;
									}
									NewClass->CodeSuperClass = Supermost->CodeSuperClass;

									NewClass->Properties.Reset();
									for (int PropertyIndex = 0, PropertyCount = OldClass->Properties.Num(); PropertyIndex < PropertyCount; ++PropertyIndex)
									{
										TSharedRef<FAngelscriptPropertyDesc> OldProperty = OldClass->Properties[PropertyIndex];
										TSharedRef<FAngelscriptPropertyDesc> NewProperty = MakeShared<FAngelscriptPropertyDesc>(*OldProperty);
										NewProperty->ScriptPropertyIndex = -1;
										NewProperty->ScriptPropertyOffset = 0;
										NewProperty->bIsPrivate = false;
										NewProperty->bIsProtected = false;
										NewProperty->PropertyType = FAngelscriptTypeUsage();

										NewClass->Properties.Add(NewProperty);
									}

									NewClass->Methods.Reset();
									for (int MethodIndex = 0, MethodCount = OldClass->Methods.Num(); MethodIndex < MethodCount; ++MethodIndex)
									{
										TSharedRef<FAngelscriptFunctionDesc> OldMethod = OldClass->Methods[MethodIndex];
										TSharedRef<FAngelscriptFunctionDesc> NewMethod = MakeShared<FAngelscriptFunctionDesc>(*OldMethod);
										NewMethod->ScriptFunction = nullptr;
										NewMethod->bIsNoOp = false;
										NewMethod->bIsConstMethod = false;
										if (!NewMethod->OriginalFunctionName.IsEmpty())
										{
											NewMethod->FunctionName = MoveTemp(NewMethod->OriginalFunctionName);
											NewMethod->OriginalFunctionName.Reset();
										}
										NewMethod->bIsPrivate = false;
										NewMethod->bIsProtected = false;
										NewMethod->Arguments.Reset();
										NewMethod->ReturnType = FAngelscriptTypeUsage();

										NewClass->Methods.Add(NewMethod);
									}

									NewModule->Classes.Add(NewClass);
								}

								NewModule->Enums.Reset();
								for (int EnumIndex = 0, EnumCount = OldModule->Enums.Num(); EnumIndex < EnumCount; ++EnumIndex)
								{
									TSharedRef<FAngelscriptEnumDesc> OldEnum = OldModule->Enums[EnumIndex];
									TSharedRef<FAngelscriptEnumDesc> NewEnum = MakeShared<FAngelscriptEnumDesc>(*OldEnum);
									NewEnum->Enum = nullptr;
									NewEnum->ScriptType = nullptr;
									NewEnum->ValueNames.Reset();
									NewEnum->EnumValues.Reset();

									NewModule->Enums.Add(NewEnum);
								}

								NewModule->Delegates.Reset();
								for (int DelegateIndex = 0, DelegateCount = OldModule->Delegates.Num(); DelegateIndex < DelegateCount; ++DelegateIndex)
								{
									TSharedRef<FAngelscriptDelegateDesc> OldDelegate = OldModule->Delegates[DelegateIndex];
									TSharedRef<FAngelscriptDelegateDesc> NewDelegate = MakeShared<FAngelscriptDelegateDesc>(*OldDelegate);
									NewDelegate->ScriptType = nullptr;
									NewDelegate->Signature = nullptr;
									NewDelegate->Function = nullptr;

									NewModule->Delegates.Add(NewDelegate);
								}

								bRecompiledAnyDependencies = true;
								CompilationQueue.Add(NewModule);

								OldScriptModule->ReloadState = asCModule::EReloadState::QueuedForCompilation;
							}
							else if (bWantUpdateReferences)
							{
								// Add the module to have its references updated. We don't need to recompile at this point.
								ModulesToUpdateReferences.Add(OldModule);
								OldScriptModule->ReloadState = asCModule::EReloadState::UpdateReferences;
							}
						}
					}
				}
			}
		}

		// If any dependencies were compiled _later_ than the original batch, we need to do type reference replacement
		// The modules that were compiled first could be referencing the *old* versions of the types declared in
		// the modules that were compiled later, so we just do a big pass on all the type data.
		if (bRecompiledAnyDependencies || ModulesToUpdateReferences.Num() != 0)
		{
			FAngelscriptScopeTimer StageTimer(TEXT("script reload reference replacement"));

			// For each class that was recompiled, we need to check which template instances it had,
			// and then add all the functions and properties to the replacement list
			struct FTemplateReplacementHelper
			{
				static asCTypeInfo* CreateReplacementTemplateType(
					asCScriptEngine* Engine,
					asModuleReferenceUpdateMap& ScriptUpdateMap,
					asCObjectType* OldInstance,
					asCModule* RequestingModule)
				{
					asCTypeInfo* ReplacedInstance = ScriptUpdateMap.Types.FindRef(OldInstance);
					if (ReplacedInstance != nullptr)
					{
						check(ReplacedInstance->module != nullptr && ReplacedInstance->module->ReloadNewModule == nullptr);
						Engine->TrackTemplateInstanceBuildRequest(
							static_cast<asCObjectType*>(ReplacedInstance),
							RequestingModule);
						return ReplacedInstance;
					}

					asCArray<asCDataType> subTypes = OldInstance->templateSubTypes;

					bool bRequiresReplacement = false;
					for (int i = 0, Count = subTypes.GetLength(); i < Count; ++i)
					{
						if (auto* TypeInfo = (asCTypeInfo*)subTypes[i].GetTypeInfo())
						{
							if (auto* Replacement = ScriptUpdateMap.Types.FindRef(TypeInfo))
							{
								subTypes[i].SetTypeInfo(Replacement);
								bRequiresReplacement = true;

								check(Replacement->module != nullptr && Replacement->module->ReloadNewModule == nullptr);
							}
							else if (TypeInfo->flags & asOBJ_TEMPLATE)
							{
								// Need to recursively create subtypes that are also templates, because we
								// might not actually have gotten to this type yet.
								asCTypeInfo* NewSubTemplateInstance = CreateReplacementTemplateType(
									Engine,
									ScriptUpdateMap,
									(asCObjectType*)TypeInfo,
									RequestingModule
								);

								if (NewSubTemplateInstance != nullptr)
								{
									bRequiresReplacement = true;
									subTypes[i].SetTypeInfo(NewSubTemplateInstance);

									check(NewSubTemplateInstance->module != nullptr && NewSubTemplateInstance->module->ReloadNewModule == nullptr);
								}
							}
							else
							{
								if (TypeInfo->module != nullptr && TypeInfo->module->ReloadNewModule != nullptr)
								{
									// This is an old type that no longer exists in the new module (compile errors?)
									// We should avoid replacement on this type entirely.
									return nullptr;
								}
							}
						}
					}

					if (!bRequiresReplacement)
						return nullptr;

					asCObjectType* NewInstance = Engine->GetTemplateInstanceType(
						OldInstance->templateBaseType,
						subTypes,
						RequestingModule);

					// Add the template type and all its functions and properties to the replacement map
					ScriptUpdateMap.Types.Add(OldInstance, NewInstance);

					// Keep the old instance alive, because we might want to replace it back if there's a compile error later
					OldInstance->AddRefInternal();
					ScriptUpdateMap.TemplateInstances.Add(OldInstance, NewInstance);

					check(OldInstance->properties.GetLength() == NewInstance->properties.GetLength());
					for (int i = 0, Count = OldInstance->properties.GetLength(); i < Count; ++i)
						ScriptUpdateMap.ObjectProperties.Add(OldInstance->properties[i], NewInstance->properties[i]);

					check(OldInstance->methods.GetLength() == NewInstance->methods.GetLength());
					for (int i = 0, Count = OldInstance->methods.GetLength(); i < Count; ++i)
					{
						asCScriptFunction* OldFunction = Engine->scriptFunctions[OldInstance->methods[i]];
						if (!OldFunction->traits.GetTrait(asTRAIT_GENERIC_TEMPLATE_FUNCTION))
						{
							asCScriptFunction* NewFunction = Engine->GenerateTemplateFunction(NewInstance, Engine->scriptFunctions[NewInstance->methods[i]]);
							ScriptUpdateMap.Functions.Add(OldFunction, NewFunction);
						}
					}

					check(OldInstance->beh.constructors.GetLength() == NewInstance->beh.constructors.GetLength());
					for (int i = 0, Count = OldInstance->beh.constructors.GetLength(); i < Count; ++i)
					{
						asCScriptFunction* OldFunction = Engine->scriptFunctions[OldInstance->beh.constructors[i]];
						if (!OldFunction->traits.GetTrait(asTRAIT_GENERIC_TEMPLATE_FUNCTION))
						{
							asCScriptFunction* NewFunction = Engine->GenerateTemplateFunction(NewInstance, Engine->scriptFunctions[NewInstance->beh.constructors[i]]);
							ScriptUpdateMap.Functions.Add(OldFunction, NewFunction);
						}
					}

					if (OldInstance->beh.destruct != 0)
					{
						asCScriptFunction* OldDestructor = Engine->scriptFunctions[OldInstance->beh.destruct];
						if (!OldDestructor->traits.GetTrait(asTRAIT_GENERIC_TEMPLATE_FUNCTION))
						{
							asCScriptFunction* NewDestructor = Engine->GenerateTemplateFunction(NewInstance, Engine->scriptFunctions[NewInstance->beh.destruct]);
							ScriptUpdateMap.Functions.Add(OldDestructor, NewDestructor);
						}
					}

					return NewInstance;
				};
			};

			// Generate new template instances
			for (auto Module : CompiledModules)
			{
				if (Module->bCompileError)
					continue;
				asCModule* ScriptModule = Module->ScriptModule;
				if (ScriptModule == nullptr)
					continue;
				if (ScriptModule->ReloadOldModule == nullptr)
					continue;

				for (int n = 0, Count = ScriptModule->ReloadOldModule->templateInstances.Num(); n < Count; ++n)
				{
					asCObjectType* OldInstance = ScriptModule->ReloadOldModule->templateInstances[n];
					FTemplateReplacementHelper::CreateReplacementTemplateType(
						Engine,
						ScriptUpdateMap,
						OldInstance,
						ScriptModule);
				}
			}

			// If we decided to do reference replacement on any modules that were previously compiled, do so
			for (auto Module : ModulesToUpdateReferences)
			{
				asCModule* ScriptModule = Module->ScriptModule;
				if (ScriptModule == nullptr)
					continue;

				ScriptModule->UpdateReferencesInReflectionDataOnly(ScriptUpdateMap);
				UpdateScriptReferencesInUnrealData(ScriptUpdateMap, Module);
			}

			if (bRecompiledAnyDependencies)
			{
				// Replace all the old pointers with the new pointers
				for (auto Module : CompiledModules)
				{
					if (Module->bCompileError)
						continue;
					asCModule* ScriptModule = Module->ScriptModule;
					if (ScriptModule == nullptr)
						continue;

					ScriptModule->UpdateReferencesInReflectionDataOnly(ScriptUpdateMap);
				}
			}
		}

		{
			FAngelscriptScopeTimer StageTimer(TEXT("script compilation class layouting"));

			// Now that we have properly stage1&stage2'd the modules, and all modules have references to the newly generated types,
			// we make sure anything we've actually recompiled is properly layouted
			for (auto Module : CompiledModules)
			{
				asCModule* ScriptModule = Module->ScriptModule;
				if (ScriptModule == nullptr)
					continue;
				if (Module->bLoadedPrecompiledCode)
					continue;
				if (Module->bCompileError)
					continue;

				int Result = asNOT_SUPPORTED;
				if (Result != asSUCCESS)
				{
					Module->bCompileError = true;
					bHadCompileErrors = true;
				}
			}

			// Now that class layouting is done, make sure all template types are layouted as well
			ScriptEngine->PartitionDeferredTemplateInstances(
				CollectFailedScriptModules());
			ScriptEngine->deferCalculatingTemplateSize = false;
			for (asCObjectType* tmpl : ScriptEngine->unvalidatedTemplateInstances)
				tmpl->CalculateTemplateSize();

			// Every freshly registered script global needs its final storage and
			// varAddressMap entry before either compiler publishes bytecode that
			// references it. Reference replacement is a hot-reload-only concern,
			// but allocation is also required by an initial source compile.
			for (auto Module : CompiledModules)
			{
				asCModule* ScriptModule = Module->ScriptModule;
				if (ScriptModule == nullptr)
					continue;
				if (Module->bLoadedPrecompiledCode)
					continue;
				if (Module->bCompileError)
					continue;

				Module->bCompileError = true;
				bHadCompileErrors = true;
			}

			if (ModulesToUpdateReferences.Num() != 0)
			{
				// Add the actual memory for the global variables to the replacement list
				for (const auto& GlobalPropertyElement : ScriptUpdateMap.GlobalProperties)
				{
					asCGlobalProperty* OldProperty = GlobalPropertyElement.Key;
					asCGlobalProperty* NewProperty = GlobalPropertyElement.Value;

					ScriptUpdateMap.GlobalVariablePointers.Add(
						OldProperty->GetAddressOfValue(),
						NewProperty->GetAddressOfValue()
					);
				}

				// Now that all classes are layouted (and global variables have been allocated),
				// we can update references in old modules. We do this before we layout the functions,
				// because that will initialize global variables and could call into old functions.
				for (auto Module : ModulesToUpdateReferences)
				{
					asCModule* ScriptModule = Module->ScriptModule;
					if (ScriptModule == nullptr)
						continue;

					ScriptModule->UpdateReferencesInScriptBytecode(ScriptUpdateMap);
				}
			}

			// Functions also need to be layouted
			for (auto Module : CompiledModules)
			{
				asCModule* ScriptModule = Module->ScriptModule;
				if (ScriptModule == nullptr)
					continue;
				if (Module->bLoadedPrecompiledCode)
					continue;
				if (Module->bCompileError)
					continue;

				int Result = asNOT_SUPPORTED;
				if (Result != asSUCCESS)
				{
					Module->bCompileError = true;
					bHadCompileErrors = true;
				}
			}

			for (auto Module : CompiledModules)
			{
				asCModule* ScriptModule = Module->ScriptModule;
				if (ScriptModule == nullptr)
					continue;
				if (Module->bLoadedPrecompiledCode)
					continue;

				AngelscriptEngineCompilationEvents_Private::BroadcastModuleEvent(
					EAngelscriptCompilationEventType::CompileModuleLayout,
					TEXT("Compile.ModuleLayout"),
					CompilationContext.GetRunId(),
					CompileType,
					CompilationContext.GetCachePolicy(),
					Module,
					!Module->bCompileError);
			}
		}

		// It should be visible which modules are compiling during a hotreload
		if (CompileType != ECompileType::Initial && bIsInitialCompileFinished)
		{
			for (auto Module : CompiledModules)
			{
				asCModule* ScriptModule = Module->ScriptModule;
				if (ScriptModule == nullptr)
					continue;
				if (ScriptModule->ReloadState == asCModule::EReloadState::RecompiledWithStructuralChanges)
				{
					UE_LOG(Angelscript, Log, TEXT("Compiling (structural): %s"), *Module->ModuleName);
				}
				else
				{
					UE_LOG(Angelscript, Log, TEXT("Compiling (code only): %s"), *Module->ModuleName);
				}
			}
		}

		{
			FAngelscriptScopeTimer StageTimer(TEXT("script compilation stage3"));

			for (auto Module : CompiledModules)
			{
				// Update progress indicator
				if (--ProgressUpdateCounter <= 0 && ProgressUpdatesDone < 10)
				{
					SlowTask.EnterProgressFrame(0.025f);
					ProgressUpdateCounter = FMath::Max(CompiledModules.Num() / 10, 10);
					ProgressUpdatesDone += 1;
				}

				const bool bJitAvailable = ScriptEngine != nullptr && ScriptEngine->GetJITCompiler() != nullptr;

				// Perform stage 3 of compilation
				CompileModule_Code_Stage3(CompileType, Module);

				AngelscriptEngineCompilationEvents_Private::BroadcastModuleEvent(
					EAngelscriptCompilationEventType::CompileModuleCompileCode,
					TEXT("Compile.ModuleCompileCode"),
					CompilationContext.GetRunId(),
					CompileType,
					CompilationContext.GetCachePolicy(),
					Module,
					!Module->bCompileError,
					bJitAvailable,
					bJitAvailable && !Module->bCompileError && !Module->bLoadedPrecompiledCode);

				// Cancel out on a compile error if we're
				// doing a hot-reload compile.
				if (Module->bCompileError)
					bHadCompileErrors = true;
			}
		}

		{
			FAngelscriptScopeTimer StageTimer(TEXT("script compilation stage4"));

			// Validate all template instances we've created
			ScriptEngine->PartitionDeferredTemplateInstances(
				CollectFailedScriptModules());
			ScriptEngine->deferValidationOfTemplateTypes = false;

			if (!bHadCompileErrors)
			{
				for (auto Module : CompiledModules)
				{
					// Update progress indicator
					if (--ProgressUpdateCounter <= 0 && ProgressUpdatesDone < 10)
					{
						SlowTask.EnterProgressFrame(0.025f);
						ProgressUpdateCounter = FMath::Max(CompiledModules.Num() / 10, 10);
						ProgressUpdatesDone += 1;
					}

					// Perform stage 4 of compilation
					CompileModule_Globals_Stage4(CompileType, Module);

					AngelscriptEngineCompilationEvents_Private::BroadcastModuleEvent(
						EAngelscriptCompilationEventType::CompileModuleGlobals,
						TEXT("Compile.ModuleGlobals"),
						CompilationContext.GetRunId(),
						CompileType,
						CompilationContext.GetCachePolicy(),
						Module,
						!Module->bCompileError);

					// Cancel out on a compile error if we're
					// doing a hot-reload compile.
					if (Module->bCompileError)
						bHadCompileErrors = true;
				}
			}
		}
	}

	ScriptEngine->BuildCompleted();
	bIgnoreCompileErrorDiagnostics = false;

	// Decide whether to swap in the new modules or not
	bool bShouldSwapInModules = true;
	bool bFullReloadRequired = false;

	// In script reloads, don't swap in anything unless
	// *everything* compiled without errors, so we don't
	// end up in inconsistent state.
	if (bHadCompileErrors)
	{
		UE_LOG(Angelscript, Error, TEXT("Hot reload failed due to script compile errors. Keeping all old script code."));
		bShouldSwapInModules = false;
	}

#if WITH_EDITOR
	// If any script modules specified usage restrictions we should check those now
	CheckUsageRestrictions(CompiledModules);
#endif

	TArray<TSharedRef<FAngelscriptModuleDesc>> DiscardedModules;

	if (bShouldSwapInModules)
	{
		// Keep this timer outside (and declared before) ClassGenerator so its
		// destructor is included. The inner setup/reload timers intentionally do
		// not cover destruction of the analyzed descriptor graph, which made a
		// long post-reload/pre-cache gap otherwise invisible in test engines.
		FAngelscriptScopeTimer ClassGeneratorLifecycleTimer(
			TEXT("class generator lifecycle"));
		FAngelscriptClassGenerator ClassGenerator;

		// Run the delegate that the game might hook to provide more errors/warnings
		AngelscriptEngineCompilationEvents_Private::BroadcastCompileEvent(
			EAngelscriptCompilationEventType::CompileClassGenerationHandoff,
			TEXT("Compile.ClassGenerationHandoff"),
			CompilationContext.GetRunId(),
			CompileType,
			CompilationContext.GetCachePolicy(),
			CompiledModules);
		if (!bStaticJITGeneration)
		{
			GetPreGenerateClasses().Broadcast(CompiledModules);
		}

		for (auto Module : CompiledModules)
		{
			if (Module->ScriptModule != nullptr)
			{
				// Generate classes for the module based on the preprocessed data and the compiled angelscript data
				ClassGenerator.AddModule(Module);
			}
		}

		// Update progress indicator
		SlowTask.EnterProgressFrame(0.5f, FText::FromString(TEXT("Class Generator Setup")));

		// Generation Engines perform semantic descriptor analysis only. Ordinary
		// Engines retain the established reload planning/materialization path.
		const bool bDescriptorAnalysisSucceeded = bStaticJITGeneration
			? ClassGenerator.SetupForStaticJITGeneration()
			: true;
		auto ReloadReq = bStaticJITGeneration
			? FAngelscriptClassGenerator::EReloadRequirement::SoftReload
			: ClassGenerator.Setup();

		bool bVerifiedProperties = true;
		if (GIsEditor || bScriptDevelopmentMode)
		{
			// Verify Unreal properties
			bVerifiedProperties = VerifyPropertySpecifiers(CompiledModules);
		}

		if (!bDescriptorAnalysisSucceeded || !bVerifiedProperties)
		{
			bShouldSwapInModules = false;
			bHadCompileErrors = true;
		}
		else
		{
			// Emit diagnostics before we go into potentially very slow unreal reload
			EmitDiagnostics();

			// Update progress indicator
			SlowTask.EnterProgressFrame(1.5f, FText::FromString(
				bStaticJITGeneration
					? TEXT("StaticJIT Descriptor Freeze")
					: TEXT("Class Generation")));

			const auto PreviousActiveModules = ActiveModules;
			const auto PreviousModuleIndex = ModulesByScriptModule;
#if AS_CAN_HOTRELOAD
			const auto PreviousClasses = ActiveClassesByName;
			const auto PreviousDelegates = ActiveDelegatesByName;
			const auto PreviousEnums = ActiveEnumsByName;
#endif
			auto RestoreFailedReload = [&]()
			{
				for (const auto& Module : CompiledModules)
				{
					if (Module->bCompileError || Module->bModuleSwapInError)
					{
						FString RestoreError;
						if (ReloadObjectState && ReloadObjectState->RestorePublicationState(RestoreError)
							&& ReloadObjectState->RestoreReflectionState(RestoreError))
							bObjectStateCanRestore = true;
						else if (ReloadObjectState)
							ScriptCompileError(Module, 1, RestoreError);
						ActiveModules = PreviousActiveModules;
						ModulesByScriptModule = PreviousModuleIndex;
#if AS_CAN_HOTRELOAD
						ActiveClassesByName = PreviousClasses;
						ActiveDelegatesByName = PreviousDelegates;
						ActiveEnumsByName = PreviousEnums;
#endif
						DiscardedModules.Reset();
						bShouldSwapInModules = false;
						bHadCompileErrors = true;
						return;
					}
				}
			};
			auto PublishReload = [&]()
			{
				bObjectStateCanRestore = false;
				SwapInModules(CompiledModules, DiscardedModules);
			};
			auto ApplySoftReload = [&]()
			{
				ClassGenerator.PerformSoftReload(PublishReload);
				RestoreFailedReload();
			};
			auto ApplyFullReload = [&]()
			{
				if (bRuntimeContext && CompileType != ECompileType::Initial)
					ClassGenerator.PerformFullReload(PublishReload);
				else
				{
					PublishReload();
					ClassGenerator.PerformFullReload();
				}
				RestoreFailedReload();
			};

			if (bStaticJITGeneration)
			{
				// Keep compiled AngelScript modules alive in this temporary Engine,
				// but do not create/link/finalize any script reflection UObject.
				bObjectStateCanRestore = false;
				SwapInModules(CompiledModules, DiscardedModules);
			}
			else switch (ReloadReq)
			{
				case FAngelscriptClassGenerator::EReloadRequirement::SoftReload:
					ApplySoftReload();
					break;
				case FAngelscriptClassGenerator::EReloadRequirement::FullReloadSuggested:
					if (CompileType == ECompileType::SoftReloadOnly)
					{
						if (CompileOptions.bRejectStructuralChanges)
						{
							const FString Msg =
								TEXT("Packaged Runtime reload rejected a structural UPROPERTY/UFUNCTION change. ")
								TEXT("Keeping the last good AngelScript module active until restart.");
							UE_LOG(Angelscript, Warning, TEXT("%s"), *Msg);
							for (const TSharedRef<FAngelscriptModuleDesc>& Module :
								CompiledModules)
							{
								if (ClassGenerator.WantsFullReload(Module))
								{
									TArray<int32> Lines;
									ClassGenerator.GetFullReloadLines(Module, Lines);
									for (const int32 ReloadLine : Lines)
									{
										ScriptCompileError(
											Module, ReloadLine, Msg, false);
									}
								}
							}
							bShouldSwapInModules = false;
							bFullReloadRequired = true;
							break;
						}
#if WITH_EDITOR
						FString Msg =
							TEXT("Performing a Soft Reload during PIE. New UPROPERTY()s and UFUNCTION()s won't show up")
								TEXT(" until full reload. A Full Reload will be queued for after PIE ends.");
						UE_LOG(Angelscript, Warning, TEXT("%s"), *Msg);

						for (auto Module : CompiledModules)
						{
							if (ClassGenerator.WantsFullReload(Module))
							{
								TArray<int32> Lines;
								ClassGenerator.GetFullReloadLines(Module, Lines);
								for (int32 ReloadLine : Lines)
									ScriptCompileError(Module, ReloadLine, Msg, false);
							}
						}
#endif
						bWasFullyHandled = false;
						ApplySoftReload();
					}
					else
					{
						ApplyFullReload();
					}
					break;
				case FAngelscriptClassGenerator::EReloadRequirement::FullReloadRequired:
					if (CompileType == ECompileType::SoftReloadOnly)
					{
						FString Msg =
							TEXT("Full Reload is required due to UPROPERTY() or UFUNCTION() changes, but cannot")
								TEXT(" perform a full reload right now. Keeping old angelscript code active.");
						UE_LOG(Angelscript, Error, TEXT("%s"), *Msg);

						for (auto Module : CompiledModules)
						{
							if (ClassGenerator.NeedsFullReload(Module))
							{
								TArray<int32> Lines;
								ClassGenerator.GetFullReloadLines(Module, Lines);
								for (int32 ReloadLine : Lines)
									ScriptCompileError(Module, ReloadLine, Msg, true);
							}
						}
						bShouldSwapInModules = false;
						bFullReloadRequired = true;
					}
					else
					{
						ApplyFullReload();
					}
					break;
				case FAngelscriptClassGenerator::EReloadRequirement::Error:
					UE_LOG(Angelscript, Error,
						TEXT("An error was encountered during angelscript hot reload. Keeping old angelscript code "
							 "active."));
					bShouldSwapInModules = false;
					bHadCompileErrors = true;
					break;
			}
		}
	}

	if (DiscardedModules.Num() > 0)
	{
		TArray<asCDefinitions*> RetiredSets;
		for (const TSharedRef<FAngelscriptModuleDesc>& OldModule : DiscardedModules)
		{
			if (asCDefinitions* Set =
				AngelscriptEngineBuilderJoin_Private::ScriptSetFromHost(*OldModule))
			{
				RetiredSets.AddUnique(Set);
			}
		}
		if (RetiredSets.Num() > 0)
		{
			ScriptEngine->RetireDefinitionSets(RetiredSets);
		}
	}

	TArray<FAngelscriptFunctionArtifactIdentity>
		ValidatedCompileFunctionIdentities;
	TArray<FAngelscriptFunctionArtifactReferenceSet>
		ValidatedCompileFunctionReferenceSets;

#if AS_CAN_GENERATE_JIT
	if (bStaticJITGeneration && !bHadCompileErrors && bShouldSwapInModules)
	{
		TMap<FString, TSharedRef<FAngelscriptModuleDesc>> CandidateByName;
		for (const TSharedRef<FAngelscriptModuleDesc>& Active :
			GetActiveModules())
		{
			CandidateByName.Add(Active->ModuleName, Active);
		}
		TArray<TSharedRef<FAngelscriptModuleDesc>> CaptureModules;
		CandidateByName.GenerateValueArray(CaptureModules);
		CaptureModules.Sort([](
			const TSharedRef<FAngelscriptModuleDesc>& Left,
			const TSharedRef<FAngelscriptModuleDesc>& Right)
		{
			return FAngelscriptArtifactCanonicalWriter::
				CompareCanonicalUtf8Strings(
					Left->ModuleName, Right->ModuleName) < 0;
		});

		FString SnapshotError;
		if (!BuildAngelscriptStaticJITGenerationSnapshot(
			*this,
			CaptureModules,
			FAngelscriptArtifactProfileKey{},
			StaticJITGenerationSnapshot,
			&SnapshotError))
		{
			bShouldSwapInModules = false;
			bHadCompileErrors = true;
			UE_LOG(Angelscript, Error,
				TEXT("[StaticJITGeneration] Snapshot freeze failed: %s"),
				*SnapshotError);
		}
		else
		{
			UE_LOG(Angelscript, Display,
				TEXT("[StaticJITGeneration] Frozen Modules=%d Functions=%d Types=%d Globals=%d Descriptors=%d"),
				StaticJITGenerationSnapshot->Modules.Num(),
				StaticJITGenerationSnapshot->Functions.Num(),
				StaticJITGenerationSnapshot->Types.Num(),
				StaticJITGenerationSnapshot->Globals.Num(),
				StaticJITGenerationSnapshot->Descriptors.Num());
		}
	}
#endif

	if (bShouldSwapInModules)
	{
		// Actually delete old modules
		{
			FAngelscriptScopeTimer PostTimer(TEXT("old module cleanup"));
			for (auto OldModule : DiscardedModules)
			{
				if (OldModule->ScriptModule != nullptr)
				{
					// Discard it from the engine as well
					OldModule->ScriptModule->Discard();
					OldModule->ScriptModule = nullptr;
				}
			}

			Engine->DeleteDiscardedModules();
		}
		
		// Remove all old template instances we are no longer using
		for (auto TemplateElem : ScriptUpdateMap.TemplateInstances)
		{
			// Key contains the old instance, which we discard
			Engine->DiscardTemplateInstance(TemplateElem.Key);
			// We've held a reference to the old instance just in case, which we drop now
			TemplateElem.Key->ReleaseInternal();
		}

		{
			FAngelscriptScopeTimer PostTimer(TEXT("update module cache"));
			for (auto Module : CompiledModules)
			{
				// Update the cache of script module to module desc
				if (Module->ScriptModule != nullptr)
				{
					ModulesByScriptModule.Add(Module->ScriptModule, Module);
				}

				// If the module has received any synthetic errors from the class generator,
				// make sure it gets recompiled until those go away
				if (Module->bModuleSwapInError)
				{
					for (auto& Section : Module->Code)
						PreviouslyFailedReloadFiles.Add(FFilenamePair{ Section.AbsoluteFilename, Section.RelativeFilename, Section.VirtualPath });
				}
			}
		}

		// Publish one immutable current-Engine StableFunctionKey route snapshot
		// only after the accepted modules and reverse module index agree.
		TArray<asIScriptModule*> RebuiltRouteModules;
		RebuiltRouteModules.Reserve(CompiledModules.Num());
		for (const TSharedRef<FAngelscriptModuleDesc>& Module : CompiledModules)
		{
			if (Module->ScriptModule != nullptr)
			{
				RebuiltRouteModules.AddUnique(Module->ScriptModule);
			}
		}
		TArray<asIScriptModule*> ArtifactInvalidatedRouteModules;
		ArtifactInvalidatedRouteModules.Reserve(
			ModulesToUpdateReferences.Num());
		for (const TSharedRef<FAngelscriptModuleDesc>& Module
			: ModulesToUpdateReferences)
		{
			if (Module->ScriptModule != nullptr)
			{
				ArtifactInvalidatedRouteModules.AddUnique(
					Module->ScriptModule);
			}
		}
		if (!bStaticJITGeneration)
		{
			RebuildFunctionRouteSnapshot(
				TConstArrayView<FAngelscriptFunctionRoute>(),
				ValidatedCompileFunctionIdentities,
				RebuiltRouteModules,
				ArtifactInvalidatedRouteModules,
				ValidatedCompileFunctionReferenceSets);
		}

		if (CompileType != ECompileType::Initial)
		{
			LastHotReloadCompiledModuleNames.Reset(CompiledModules.Num());
			for (const TSharedRef<FAngelscriptModuleDesc>& Module : CompiledModules)
			{
				LastHotReloadCompiledModuleNames.Add(Module->ModuleName);
			}
			LastHotReloadCompiledModuleNames.Sort();
		}
		if (!bRuntimeContext && !bStaticJITGeneration && bCompiledThroughBuilder)
		{
			UpdateModuleDependencyIndex(CompiledModules, CompileOptions.RemovedModuleNames.Array());
		}
	}
	else
	{
		// Any existing modules that we replaced references in,
		// well, we need to replace the references back again to the old ones, yay!
		if (ModulesToUpdateReferences.Num() != 0)
		{
			FAngelscriptScopeTimer PostTimer(TEXT("undo script reference update"));

			asModuleReferenceUpdateMap ReverseUpdateMap;
			ScriptUpdateMap.BuildReverseMap(OUT ReverseUpdateMap);

			for (auto Module : ModulesToUpdateReferences)
			{
				asCModule* ScriptModule = Module->ScriptModule;
				if (ScriptModule == nullptr)
					continue;

				ScriptModule->UpdateReferencesInReflectionDataOnly(ReverseUpdateMap);
				UpdateScriptReferencesInUnrealData(ReverseUpdateMap, Module);
				ScriptModule->UpdateReferencesInScriptBytecode(ReverseUpdateMap);
			}
		}

		// Remove all new template instances we won't actually be using
		for (auto TemplateElem : ScriptUpdateMap.TemplateInstances)
		{
			// Value contains the new instance, which we discard
			Engine->DiscardTemplateInstance(TemplateElem.Value);
			// We previously held a reference to the old instance (in Key), to make sure
			// it didn't get deleted. We drop that reference now, it's been replaced back into the old modules.
			TemplateElem.Key->ReleaseInternal();
		}

		// Discard script modules for stuff we haven't decided to swap in
		for (auto Module : CompiledModules)
		{
			if (Module->ScriptModule != nullptr)
			{
				auto* OldScriptModule = (asCModule*)Module->ScriptModule;
				OldScriptModule->RemoveTypesAndGlobalsFromEngineAvailability();
				OldScriptModule->InternalReset();
				OldScriptModule->Discard();

				Module->ScriptModule = nullptr;
			}
		}

		// Candidate reset must finish before the previous generation is made
		// visible again, otherwise old and new declarations can coexist in the
		// Engine lookup tables during rollback.
		for (asCModule* OldScriptModule : SuppressedActiveModules)
		{
			if (OldScriptModule != nullptr)
				OldScriptModule->RestoreTypesAndGlobalsToEngineAvailability();
		}
	}

	// Retire failed-only deferred template instances after candidate rollback.
	// Successful/shared instances have already been drained by Stage 4.
	ScriptEngine->EndTemplateInstanceBuildTracking();

	// If we have any new diagnostics, emit them again
	if (bDiagnosticsDirty)
		EmitDiagnostics();

	// Reset reload state on all modules
	for (int i = 0, Count = Engine->scriptModules.GetLength(); i < Count; ++i)
	{
		asCModule* ScriptModule = Engine->scriptModules[i];
		if (ScriptModule == nullptr)
			continue;

		ScriptModule->ReloadState = asCModule::EReloadState::None;
		ScriptModule->ReloadOldModule = nullptr;
		ScriptModule->ReloadNewModule = nullptr;
	}

	ECompileResult Result = ECompileResult::FullyHandled;
	if (!bShouldSwapInModules || bHadCompileErrors)
		Result = bFullReloadRequired ? ECompileResult::ErrorNeedFullReload : ECompileResult::Error;
	else if (!bWasFullyHandled)
		Result = ECompileResult::PartiallyHandled;

	if (bShouldSwapInModules && !bHadCompileErrors
		&& !bStaticJITGeneration)
	{
		FAngelscriptCompilationDelegate& PostCompileDelegate = GetPostCompile();
		if (PostCompileDelegate.IsBound())
			PostCompileDelegate.Broadcast();

	}

	if (CompileType != ECompileType::Initial
		&& Result != ECompileResult::FullyHandled)
	{
		TArray<FFilenamePair> AllCompiledFiles;
		for (auto Module : CompiledModules)
		{
			for (auto& Section : Module->Code)
				AllCompiledFiles.Add(FFilenamePair{ Section.AbsoluteFilename, Section.RelativeFilename, Section.VirtualPath });
		}

		if (Result == ECompileResult::ErrorNeedFullReload)
		{
			// An error was caused because we need a full reload, so queue that up
			for (const auto& RepeatFile : AllCompiledFiles)
				QueuedFullReloadFiles.Add(RepeatFile);

			PreviouslyFailedReloadFiles.Append(AllCompiledFiles);
		}
		else if (Result == ECompileResult::Error)
		{
			// Store failed files so we retry them next reload automatically
			PreviouslyFailedReloadFiles.Append(AllCompiledFiles);
		}
		else if (Result == ECompileResult::PartiallyHandled)
		{
			// If the compilation wasn't fully handled, queue up the files we soft reloaded
			// for a full reload later when it is possible.
			for (const auto& RepeatFile : AllCompiledFiles)
				QueuedFullReloadFiles.Add(RepeatFile);
		}
	}

	if(bSdkReplacement)
	{
		// A partial reload already activates compatible UE code and only defers
		// reflected additions. Keep the SDK on that same accepted generation.
		if (Result == ECompileResult::FullyHandled || Result == ECompileResult::PartiallyHandled)
		{
			// Snapshot value destruction still needs the retained previous SDK views.
			ReloadObjectState.Reset();
			ScriptEngine->CommitDefinitionReplacement();
		}
		else
		{
			PendingDependencyRequirements.Reset();
			AngelscriptEngineBuilderJoin_Private::RestorePublishedScriptSets(
				ScriptEngine, MoveTemp(SavedPublishedScriptSets));
			FString RestoreError;
			if (!ScriptEngine->RollbackDefinitionReplacement(&RestoreError))
				for (const auto& Module : InModules) ScriptCompileError(Module, 1, RestoreError);
			// Candidate cleanup may itself write existing object fields. Restore last.
			if (ReloadObjectState && bObjectStateCanRestore && !ReloadObjectState->RestoreUnreconstructedObjects(RestoreError))
				for (const auto& Module : InModules) ScriptCompileError(Module, 1, RestoreError);
			for (const TPair<FName, TSharedRef<FAngelscriptModuleDesc>>& ActivePair : ActiveModules)
			{
				if (asCModule* ActiveScriptMod = static_cast<asCModule*>(ActivePair.Value->ScriptModule))
				{
					ActiveScriptMod->SetName(TCHAR_TO_ANSI(*ActivePair.Value->ModuleName));
				}
			}
			ReloadObjectState.Reset();
		}
		bSdkReplacement=false;
	}

	CompilationContext.CaptureCompiledModules(CompiledModules);
	CompilationContext.SetResult(Result);
	OutCompiledModules = MoveTemp(CompiledModules);

	if (!bStaticJITGeneration
		&& FAngelscriptCompilationEvents::HasListeners())
	{
		FAngelscriptCompilationEvent EndEvent;
		EndEvent.Type = EAngelscriptCompilationEventType::CompileEnd;
		EndEvent.Phase = TEXT("Compile.End");
		CompilationContext.PopulateResult(EndEvent);
		CompilationContext.PopulateInputSummary(EndEvent);
		AngelscriptEngineCompilationEvents_Private::AddDiagnosticSummary(EndEvent, Diagnostics);

		FAngelscriptCompilationEvents::Broadcast(EndEvent);
	}

	return Result;
}

void FAngelscriptEngine::UpdateScriptReferencesInUnrealData(struct asModuleReferenceUpdateMap& UpdateMap, TSharedRef<FAngelscriptModuleDesc> Module)
{
	auto UpdateTypeUsage = [&](FAngelscriptTypeUsage& Type)
	{
		if (Type.ScriptClass != nullptr)
		{
			auto* NewTypeInfo = UpdateMap.Types.FindRef((asCTypeInfo*)Type.ScriptClass);
			if (NewTypeInfo != nullptr)
				Type.ScriptClass = NewTypeInfo;
		}
	};

	auto UpdateFunctionDesc = [&](FAngelscriptFunctionDesc& Function)
	{
		UpdateTypeUsage(Function.ReturnType);

		for (auto& Argument : Function.Arguments)
		{
			UpdateTypeUsage(Argument.Type);
		}
	};

	auto UpdateUnrealFunction = [&](UASFunction* Function)
	{
		UpdateTypeUsage(Function->ReturnArgument.Type);
		for (auto& Argument : Function->Arguments)
			UpdateTypeUsage(Argument.Type);
		for (auto& Argument : Function->DestroyArguments)
			UpdateTypeUsage(Argument.Type);
	};

	for (auto Class : Module->Classes)
	{
		for (auto Property : Class->Properties)
		{
			UpdateTypeUsage(Property->PropertyType);
		}

		for (auto Method : Class->Methods)
		{
			UpdateFunctionDesc(*Method);
			if (Method->Function != nullptr)
				UpdateUnrealFunction((UASFunction*)Method->Function);
		}
	}

	for (auto Delegate : Module->Delegates)
	{
		UpdateFunctionDesc(*Delegate->Signature);
	}
}

void FAngelscriptEngine::CompileModule_Types_Stage1(
	ECompileType CompileType,
	TSharedRef<struct FAngelscriptModuleDesc> Module,
	const TArray<TSharedRef<struct FAngelscriptModuleDesc>>& ImportedModules,
	const FAngelscriptCompileOptions& CompileOptions)
{
	// The reconstruction pipeline takes frozen Builder inputs. The legacy
	// module compiler has no creation path or configuration reactivation.
	Module->bCompileError = true;
	ScriptCompileError(Module, 1, TEXT("Legacy module compilation is unavailable; use frozen Builder inputs."));
}

void FAngelscriptEngine::CompileModule_Functions_Stage2(ECompileType CompileType, TSharedRef<struct FAngelscriptModuleDesc> Module)
{
	auto* ScriptModule = (asCModule*)Module->ScriptModule;
	if (Module->bCompileError)
		return;
	if (ScriptModule == nullptr)
		return;

	Module->bCompileError = true;
}

void FAngelscriptEngine::CompileModule_Code_Stage3(ECompileType CompileType, TSharedRef<struct FAngelscriptModuleDesc> Module)
{
	auto* ScriptModule = (asCModule*)Module->ScriptModule;
	if (ScriptModule == nullptr)
		return;
	if (Module->bCompileError)
	{
		// Stage 2 owns declaration-shell construction. A rejected candidate must
		// retain those shells only until the batch transaction rolls them back;
		// it must not layout, seal, emit bytecode, or reach JIT. Release the
		// Builder here so the failed CompileCode milestone observes deterministic
		// Parser/Sema/AST ownership cleanup instead of deferring it to module GC.
		if (ScriptModule->builder != nullptr)
		{
			asDELETE(ScriptModule->builder, asCBuilder);
			ScriptModule->builder = nullptr;
		}
		return;
	}

	Module->bCompileError = true;
	if (ScriptModule->builder != nullptr)
	{
		asDELETE(ScriptModule->builder, asCBuilder);
		ScriptModule->builder = nullptr;
	}
}

void FAngelscriptEngine::CompileModule_Globals_Stage4(ECompileType CompileType, TSharedRef<struct FAngelscriptModuleDesc> Module)
{
	auto* ScriptModule = (asCModule*)Module->ScriptModule;
	if (ScriptModule == nullptr)
		return;

	check(!Module->bCompileError);
	ScriptModule->ResetGlobalVars(0);

#if WITH_AS_COVERAGE
	if (FAngelscriptCodeCoverage* CodeCoverage = FAngelscriptCodeCoverageExtension::GetForEngine(*this))
	{
		CodeCoverage->MapExecutableLines(*Module);
	}
#endif
}

void FAngelscriptEngine::ImportIntoModule(class asIScriptModule* IntoModule, class asIScriptModule* FromModuleIntf)
{
	asCModule* FromModule = (asCModule*)FromModuleIntf;
	static_cast<asCModule*>(IntoModule)->ImportModule(FromModule);
}

void FAngelscriptEngine::ResolveAllDeclaredImports()
{
	for (auto& Elem : ActiveModules)
		ResolveDeclaredImports(Elem.Value->ScriptModule);
}

#if WITH_AS_DEBUGSERVER
bool FAngelscriptEngine::IsEvaluatingDebuggerWatch()
{
	if (DebugServer == nullptr)
		return false;
	if (DebugServer->bIsEvaluatingDebuggerWatch)
		return true;
	return false;
}
#endif

FString FAngelscriptEngine::FormatDiagnostics()
{
	FString Str;
	for (auto& FileDiagElem : Diagnostics)
	{
		if (FileDiagElem.Value.Diagnostics.Num() == 0)
			continue;
		Str += TEXT("\n");
		Str += FileDiagElem.Value.Filename;
		Str += TEXT(":\n");
		for (auto& Diag : FileDiagElem.Value.Diagnostics)
		{
			if (Diag.Row || Diag.Column)
				Str += FString::Printf(TEXT("(%d:%d) "), Diag.Row, Diag.Column);
			Str += Diag.Message;
			Str += TEXT("\n");
		}
	}
	return Str;
}

void FAngelscriptEngine::ResetDiagnostics()
{
	Diagnostics.Empty();
}

void FAngelscriptEngine::EmitDiagnostics(class FSocket* Client)
{
	if (bRuntimeContext) return;
	// Output captured diagnostic messages to debugger
	for (auto Iterator = Diagnostics.CreateIterator(); Iterator; ++Iterator)
	{
		if (Iterator->Value.Diagnostics.Num() == 0)
		{
			if (Iterator->Value.bHasEmittedAny || Iterator->Value.bIsCompiling)
				EmitDiagnostics(Iterator->Value, Client);

#if WITH_AS_DEBUGSERVER
			if (Client == nullptr && (DebugServer == nullptr || DebugServer->HasAnyClients()))
				Iterator.RemoveCurrent();
#else
			Iterator.RemoveCurrent();
#endif
		}
		else
		{
			EmitDiagnostics(Iterator->Value, Client);
			Iterator->Value.bHasEmittedAny = true;
		}
	}

	bDiagnosticsDirty = false;
}

void FAngelscriptEngine::EmitDiagnostics(FDiagnostics& Diag, class FSocket* Client)
{
#if WITH_AS_DEBUGSERVER
	if (DebugServer == nullptr)
		return;

	FAngelscriptDiagnostics Message;
	Message.Filename = Diag.Filename;
	for (auto& Ms : Diag.Diagnostics)
	{
		FAngelscriptDiagnostic New;
		New.Message = Ms.Message;
		New.Line = Ms.Row;
		New.Character = Ms.Column;
		New.bIsError = Ms.bIsError;
		New.bIsInfo = Ms.bIsInfo;
		Message.Diagnostics.Add(New);
	}

	if (Client == nullptr)
		DebugServer->SendMessageToAll(EDebugMessageType::Diagnostics, Message);
	else
		DebugServer->SendMessageToClient(Client, EDebugMessageType::Diagnostics, Message);
#endif
}

#if WITH_EDITOR
void FAngelscriptEngine::CheckUsageRestrictions(const TArray<TSharedRef<struct FAngelscriptModuleDesc>>& Modules)
{
	// Figure out which modules have restrictions
	// We do this for both modules that are compiling right now, and modules that were previously compiled
	TMap<asCModule*, TSharedRef<FAngelscriptModuleDesc>> ModulesWithRestrictions;
	for (auto Module : Modules)
	{
		auto* ScriptModule = (asCModule*)Module->ScriptModule;
		if (ScriptModule == nullptr)
			return;
		if (Module->Code.Num() == 0)
			return;

		if (Module->UsageRestrictions.Num() != 0)
			ModulesWithRestrictions.Add(ScriptModule, Module);
	}

	for (auto ModuleElem : ActiveModules)
	{
		auto Module = ModuleElem.Value;
		auto* ScriptModule = (asCModule*)Module->ScriptModule;
		if (ScriptModule == nullptr)
			return;
		if (Module->Code.Num() == 0)
			return;

		if (Module->UsageRestrictions.Num() != 0)
			ModulesWithRestrictions.Add(ScriptModule, Module);
	}

	// Early out if we don't have any restrictions at all
	if (ModulesWithRestrictions.Num() == 0)
		return;

	// Check each module we're compiling if it violates any restrictions
	for (auto Module : Modules)
	{
		auto* ScriptModule = (asCModule*)Module->ScriptModule;
		if (ScriptModule == nullptr)
			return;
		if (Module->Code.Num() == 0)
			return;

		for (const auto& DependencyElement : ScriptModule->moduleDependencies)
		{
			const auto& DependencyInfo = DependencyElement.Value;
			asCModule* Dependency = DependencyElement.Key;

			auto* DependencyModuleDescPtr = ModulesWithRestrictions.Find(Dependency);
			if (DependencyModuleDescPtr == nullptr)
				continue;

			auto DependencyModuleDesc = *DependencyModuleDescPtr;
			bool bMatchesAllow = false;
			bool bMatchesDisallow = false;
			bool bHasAnyDisallow = false;

			for (auto& Restriction : DependencyModuleDesc->UsageRestrictions)
			{
				if (Restriction.bIsAllow)
				{
					if (Module->ModuleName.MatchesWildcard(Restriction.Pattern))
						bMatchesAllow = true;
				}
				else
				{
					bHasAnyDisallow = true;
					if (Module->ModuleName.MatchesWildcard(Restriction.Pattern))
						bMatchesDisallow = true;
				}
			}

			if (!bMatchesAllow && (bMatchesDisallow || !bHasAnyDisallow))
			{
				ScriptCompileError(
					Module, DependencyInfo.FirstLineNumber,
					FString::Printf(
						TEXT("Restricted usage of module %s within module %s is disallowed."),
						*DependencyModuleDesc->ModuleName,
						*Module->ModuleName
					)
				);
			}
		}
	}
}
#endif

void FAngelscriptEngine::ResolveDeclaredImports(class asIScriptModule* ModuleInterface)
{
	asCModule* Module = static_cast<asCModule*>(ModuleInterface);
	if (Module == nullptr)
		return;

	int32 ImportCount = Module->GetImportedFunctionCount();
	if (ImportCount == 0)
		return;

	auto ToModuleDesc = GetModule(ANSI_TO_TCHAR(Module->GetName()));
	for (int32 ImportIndex = 0; ImportIndex < ImportCount; ++ImportIndex)
	{
		const char* Decl = Module->GetImportedFunctionDeclaration(ImportIndex);

		FString FromModuleName = ANSI_TO_TCHAR(Module->GetImportedFunctionSourceModule(ImportIndex));
		auto FromModule = GetModule(FromModuleName);
		if (!FromModule.IsValid() || FromModule->ScriptModule == nullptr)
		{
			// Errors already presented by CheckFunctionImportsForNewModules
			Module->UnbindImportedFunction(ImportIndex);
			continue;
		}

		asIScriptFunction* Function = FromModule->ScriptModule->GetFunctionByDecl(Decl);
		if (Function == nullptr)
		{
			// Errors already presented by CheckFunctionImportsForNewModules
			Module->UnbindImportedFunction(ImportIndex);
			continue;
		}

		Module->BindImportedFunction(ImportIndex, Function);
	}
}

bool FAngelscriptEngine::CheckFunctionImportsForNewModules(const TArray<TSharedRef<struct FAngelscriptModuleDesc>>& Modules)
{
	bool bValid = true;

	TMap<FString, TSharedRef<struct FAngelscriptModuleDesc>> SwappingModules;
	for (auto Module : Modules)
		SwappingModules.Add(Module->ModuleName, Module);

	auto FindModule = [&](const FString& Name) -> TSharedPtr<FAngelscriptModuleDesc>
	{
		auto* SwapModule = SwappingModules.Find(Name);
		if (SwapModule != nullptr)
			return *SwapModule;
		return GetModule(Name);
	};

	auto CheckModule = [&](TSharedRef<struct FAngelscriptModuleDesc> Module)
	{	
		auto* ScriptModule = Module->ScriptModule;
		bool bModuleValid = ScriptModule != nullptr;

		if (bModuleValid)
		{
			for (int32 ImportIndex = 0, ImportCount = ScriptModule->GetImportedFunctionCount(); ImportIndex < ImportCount; ++ImportIndex)
			{
				const char* Decl = ScriptModule->GetImportedFunctionDeclaration(ImportIndex);

				FString FromModuleName = ANSI_TO_TCHAR(ScriptModule->GetImportedFunctionSourceModule(ImportIndex));
				auto FromModule = FindModule(FromModuleName);
				if (!FromModule.IsValid() || FromModule->ScriptModule == nullptr)
				{
					// Don't show error if we had a compile error in that module, we need
					// to fix that first so this error isn't helpful.
					if (!FromModule.IsValid() || !FromModule->bCompileError)
					{
						ScriptCompileError(Module, 1, FString::Printf(
							TEXT("Error resolving import in module %s of function %s: could not find module %s to import from."),
							ANSI_TO_TCHAR(ScriptModule->GetName()), ANSI_TO_TCHAR(Decl), *FromModuleName));
					}
					bModuleValid = false;
					continue;
				}

				asIScriptFunction* Function = FromModule->ScriptModule->GetFunctionByDecl(Decl);
				if (Function == nullptr)
				{
					ScriptCompileError(Module, 1, FString::Printf(
						TEXT("Error resolving import in module %s of function %s: could not find function with this signature in module %s."),
						ANSI_TO_TCHAR(ScriptModule->GetName()), ANSI_TO_TCHAR(Decl), *FromModuleName));
					bModuleValid = false;
					continue;
				}
			}
		}
	
		if (!bModuleValid)
		{
			bValid = false;

			// Make sure this module is added to the next reload
			for (auto& Section : Module->Code)
				PreviouslyFailedReloadFiles.Add(FFilenamePair{ Section.AbsoluteFilename, Section.RelativeFilename, Section.VirtualPath });
		}
	};

	// Check new modules
	for (auto Module : Modules)
		CheckModule(Module);

	// Check any old modules we aren't swapping in
	for (auto OldElem : ActiveModules)
	{
		if (SwappingModules.Contains(OldElem.Value->ModuleName))
			continue;
		CheckModule(OldElem.Value);
	}

	return bValid;
}

void* FAngelscriptEngine::GetCurrentFunctionUserDataPtr()
{
	if (void* Auxiliary = asCThreadManager::GetLocalData()->activeNativeCallAuxiliary) return Auxiliary;
	auto* Function = (asCScriptFunction*)asGetActiveFunction();
	return Function ? Function->userData : nullptr;
}

asITypeInfo* FAngelscriptEngine::GetCurrentFunctionObjectType()
{
	auto* Function = (asCScriptFunction*)asGetActiveFunction();
	if (Function == nullptr)
		return nullptr;
	return Function->GetObjectType();
}

asCContext* FAngelscriptEngine::GetCurrentScriptContext()
{
	return (asCContext*)asGetActiveContext();
}

asCContext* FAngelscriptEngine::GetPreviousScriptContext()
{
	auto* tld = asCThreadManager::GetLocalData();
	if (tld->activeContext != nullptr)
		return tld->activeContext;

	auto* Execution = tld->activeExecution;
	while (Execution != nullptr)
	{
		if (Execution->prevContext != nullptr)
			return Execution->prevContext;
		Execution = Execution->prevExecution;
	}

	return nullptr;
}

bool FAngelscriptEngine::IsOutdated(asIScriptFunction* Function)
{
	// Outdated functions will have a null module set,
	// since the module has been discarded.
	return static_cast<asCScriptFunction*>(Function)->module == nullptr;
}

void FAngelscriptEngine::SetOutdated(asIScriptModule* OldModule)
{
}

TSharedPtr<FAngelscriptClassDesc> FAngelscriptEngine::GetClass(const FString& ClassName, TSharedPtr<FAngelscriptModuleDesc>* FoundInModule)
{
#if AS_CAN_HOTRELOAD
	if (ActiveClassesByName.Num() != 0)
	{
		auto* FoundEntry = ActiveClassesByName.Find(ClassName);
		if (FoundEntry != nullptr)
		{
			if (FoundInModule != nullptr)
				*FoundInModule = FoundEntry->Key;
			return FoundEntry->Value;
		}
		else
		{
			return nullptr;
		}
	}
#endif

	for (auto ModulePair : ActiveModules)
	{
		auto Module = ModulePair.Value;
		for (auto Class : Module->Classes)
		{
			if(Class->ClassName == ClassName)
			{
				if (FoundInModule != nullptr)
					*FoundInModule = Module;
				return Class;
			}
		}
	}

	if (FoundInModule != nullptr)
		*FoundInModule = nullptr;
	return nullptr;
}

TSharedPtr<FAngelscriptEnumDesc> FAngelscriptEngine::GetEnum(const FString& EnumName, TSharedPtr<FAngelscriptModuleDesc>* FoundInModule)
{
#if AS_CAN_HOTRELOAD
	if (ActiveEnumsByName.Num() != 0)
	{
		auto* FoundEntry = ActiveEnumsByName.Find(EnumName);
		if (FoundEntry != nullptr)
		{
			if (FoundInModule != nullptr)
				*FoundInModule = FoundEntry->Key;
			return FoundEntry->Value;
		}
		else
		{
			return nullptr;
		}
	}
#endif

	for (auto ModulePair : ActiveModules)
	{
		auto Module = ModulePair.Value;
		for (auto EnumDesc : Module->Enums)
		{
			if(EnumDesc->EnumName == EnumName)
			{
				if (FoundInModule != nullptr)
					*FoundInModule = Module;
				return EnumDesc;
			}
		}
	}

	if (FoundInModule != nullptr)
		*FoundInModule = nullptr;
	return nullptr;
}

TSharedPtr<FAngelscriptDelegateDesc> FAngelscriptEngine::GetDelegate(const FString& DelegateName, TSharedPtr<FAngelscriptModuleDesc>* FoundInModule)
{
#if AS_CAN_HOTRELOAD
	if (ActiveDelegatesByName.Num() != 0)
	{
		auto* FoundEntry = ActiveDelegatesByName.Find(DelegateName);
		if (FoundEntry != nullptr)
		{
			if (FoundInModule != nullptr)
				*FoundInModule = FoundEntry->Key;
			return FoundEntry->Value;
		}
		else
		{
			return nullptr;
		}
	}
#endif

	for (auto ModulePair : ActiveModules)
	{
		auto Module = ModulePair.Value;
		for (auto DelegateDesc : Module->Delegates)
		{
			if(DelegateDesc->DelegateName == DelegateName)
			{
				if (FoundInModule != nullptr)
					*FoundInModule = Module;
				return DelegateDesc;
			}
		}
	}

	if (FoundInModule != nullptr)
		*FoundInModule = nullptr;
	return nullptr;
}

bool FAngelscriptFunctionDesc::SignatureMatches(TSharedPtr<FAngelscriptFunctionDesc> OtherFunction, bool bCheckNames) const
{
	if (ReturnType != OtherFunction->ReturnType)
		return false;
	
	return ParametersMatches(OtherFunction, bCheckNames);
}
bool FAngelscriptFunctionDesc::ParametersMatches(TSharedPtr<FAngelscriptFunctionDesc> OtherFunction, bool bCheckNames) const
{
	if (Arguments.Num() != OtherFunction->Arguments.Num())
		return false;

	for (int32 i = 0, ArgCount = Arguments.Num(); i < ArgCount; ++i)
	{
		if (!Arguments[i].IsDefinitionEquivalent(OtherFunction->Arguments[i]))
			return false;
		if (bCheckNames && Arguments[i].ArgumentName != OtherFunction->Arguments[i].ArgumentName)
			return false;
	}

	return true;
}

void FAngelscriptEngine::Throw(const ANSICHAR* Exception)
{
	auto* tld = asCThreadManager::GetLocalData();
	if (tld->activeExecution != nullptr)
	{
		FStaticJITFunction::SetExternalException(
			*tld->activeExecution, Exception);
	}
	else if (tld->activeContext != nullptr)
	{
		tld->activeContext->SetException(Exception);
	}
}

void FAngelscriptEngine::ScriptCompileError(const FString& AbsoluteFilename, const FDiagnostic& Diagnostic)
{
	bDiagnosticsDirty = true;

	auto& FileDiagnostics = Diagnostics.FindOrAdd(AbsoluteFilename);
	FileDiagnostics.Filename = AbsoluteFilename;
	FileDiagnostics.Diagnostics.Add(Diagnostic);
	if (bRuntimeContext) return; // Candidate callers receive structured diagnostics before deciding how to display them.

	if (Diagnostic.bIsError)
	{
		UE_LOG(Angelscript, Error, TEXT("%s"), *Diagnostic.Message);
	}
	else
	{
		UE_LOG(Angelscript, Warning, TEXT("%s"), *Diagnostic.Message);
	}
}

void FAngelscriptEngine::ScriptCompileError(TSharedPtr<FAngelscriptModuleDesc> Module, int32 LineNumber, const FString& Message, bool bIsError)
{
	FAngelscriptEngine::FDiagnostic Diagnostic;
	Diagnostic.Message = Message;
	Diagnostic.Row = LineNumber;
	Diagnostic.Column = 1;
	Diagnostic.bIsError = bIsError;
	Diagnostic.bIsInfo = false;

	if (Module->Code.Num() != 0)
		ScriptCompileError(Module->Code[0].AbsoluteFilename, Diagnostic);
	else
		ScriptCompileError(Module->ModuleName, Diagnostic);
}

void FAngelscriptEngine::ScriptCompileError(UClass* InsideClass, const FString& FunctionName, const FString& Message, bool bIsError)
{
	UASClass* asClass = Cast<UASClass>(InsideClass);
	if (asClass == nullptr)
	{
		//UE_LOG(Angelscript, Warning, TEXT("Failed Cast to UASClass"))
		GLog->Log(TEXT("Failed Cast to UASClass"));
		return;
	}
	//auto* ScriptTypePtr = (asITypeInfo*)InsideClass->ScriptTypePtr;
	auto* ScriptTypePtr = (asITypeInfo*)asClass->ScriptTypePtr;
	if (ScriptTypePtr == nullptr)
	{
		ensureMsgf(false, TEXT("Not a script class."));
		return;
	}

	//auto* ScriptModule = static_cast<asCTypeInfo*>(ScriptTypePtr)->module;
	asIScriptModule* ScriptModule = static_cast<asCTypeInfo*>(ScriptTypePtr)->module;
	TSharedPtr<FAngelscriptModuleDesc> ModuleDesc;
	for (auto Elem : ActiveModules)
	{
		if (Elem.Value->ScriptModule == ScriptModule)
		{
			ModuleDesc = Elem.Value;
			break;
		}
	}
	if (!ModuleDesc.IsValid())
	{
		ensureMsgf(false, TEXT("Could not find compiled module."));
		return;
	}

	int32 LineNumber = 1;
	auto ClassDesc = ModuleDesc->GetClass(ScriptTypePtr);
	if (ClassDesc.IsValid())
	{
		LineNumber = ClassDesc->LineNumber;

		if (FunctionName.Len() != 0)
		{
			auto MethodDesc = ClassDesc->GetMethod(FunctionName);
			if (!MethodDesc.IsValid())
				MethodDesc = ClassDesc->GetMethodByScriptName(FunctionName);
			if (MethodDesc.IsValid())
				LineNumber = MethodDesc->LineNumber;
		}
	}

	ScriptCompileError(ModuleDesc, LineNumber, Message, bIsError);
}

void LogAngelscriptError(asSMessageInfo* Message, void* DataPtr)
{
	static FString PreviousSection;
	static int32 PreviousType;

	auto& Manager = FAngelscriptEngine::Get();
	if (Manager.bIgnoreCompileErrorDiagnostics)
		return;

	// Some compilation steps can happen on different threads, so we need to lock sending messages
	FScopeLock MessageLock(&Manager.CompilationLock);

	const FString Section = ANSI_TO_TCHAR(Message->section);
	const bool bHasSection = !Section.IsEmpty();

	bool bPrintSection = false;
	if (bHasSection)
	{
		if (PreviousSection != Section || PreviousType != Message->type)
		{
			PreviousSection = Section;
			PreviousType = Message->type;

			bPrintSection = true;
		}
	}

	FString ErrorMessage;
	if (Message->col || Message->row)
	{
		ErrorMessage = FString::Printf(TEXT("(%d:%d): %s"),
			Message->row, Message->col,
			ANSI_TO_TCHAR(Message->message)
		);
	}
	else
	{
		ErrorMessage = Message->message;
	}

	if (Message->type == asMSGTYPE_INFORMATION)
	{
		if (bPrintSection)
		{
			UE_LOG(Angelscript, Log, TEXT("%s:"), *Section);
		}
		UE_LOG(Angelscript, Log, TEXT(" %s"), *ErrorMessage);
	}
	else if (Message->type == asMSGTYPE_ERROR)
	{
		if (bPrintSection)
		{
			UE_LOG(Angelscript, Error, TEXT("%s:"), *Section);
		}
		UE_LOG(Angelscript, Error, TEXT(" %s"), *ErrorMessage);
	}
	else
	{
		if (bPrintSection)
		{
			UE_LOG(Angelscript, Warning, TEXT("%s:"), *Section);
		}
		UE_LOG(Angelscript, Warning, TEXT(" %s"), *ErrorMessage);
	}

	// Check if this message should be captured as a diagnostic
	auto* FileDiagnostics = Manager.Diagnostics.Find(Section);
	if (FileDiagnostics != nullptr)
	{
		FileDiagnostics->Diagnostics.Add({ ANSI_TO_TCHAR(Message->message), Message->row, Message->col,
			Message->type == asMSGTYPE_ERROR, Message->type == asMSGTYPE_INFORMATION });
		Manager.bDiagnosticsDirty = true;
	}
}

void GetStackTrace(
	TArray<FString>& OutTrace,
	const asSJITFailureRecord* CapturedFailureOverride = nullptr)
{
	auto* tld = asCThreadManager::GetLocalData();

	// A temporary nested VM/JIT context can unwind before the public caller
	// invokes its one-shot exception callback.  When the live active function
	// no longer matches the first throwing function, use the pointer-free stack
	// snapshot captured with that first failure instead of reporting only the
	// surviving outer frame.
	const asSJITFailureRecord* CapturedFailure =
		CapturedFailureOverride != nullptr
		&& CapturedFailureOverride->bHasFailure
		&& CapturedFailureOverride->CapturedStackFrames.GetLength() != 0
			? CapturedFailureOverride : nullptr;
	if (CapturedFailure == nullptr
		&& tld->activeExecution != nullptr
		&& tld->activeExecution->FailureRecord != nullptr)
	{
		const asSJITFailureRecord* const Candidate =
			tld->activeExecution->FailureRecord;
		// FunctionId < 0 means the first-failure record did not capture a
		// real engine-owned function. Do not call GetId() on TLD sentinels.
		const bool bLiveFunctionMatchesFailure =
			Candidate->FunctionId >= 0
			&& tld->activeFunction != nullptr
			&& tld->activeFunction->GetId() == Candidate->FunctionId;
		if (Candidate->bHasFailure
			&& Candidate->CapturedStackFrames.GetLength() != 0
			&& !bLiveFunctionMatchesFailure)
		{
			CapturedFailure = Candidate;
		}
	}
	if (CapturedFailure != nullptr)
	{
		if (CapturedFailure->CapturedStackModule.GetLength() != 0)
		{
			OutTrace.Add(ANSI_TO_TCHAR(
				CapturedFailure->CapturedStackModule.AddressOf()));
		}
		for (asUINT FrameIndex = 0;
			FrameIndex < CapturedFailure->CapturedStackFrames.GetLength();
			++FrameIndex)
		{
			OutTrace.Add(ANSI_TO_TCHAR(
				CapturedFailure->CapturedStackFrames[FrameIndex].AddressOf()));
		}
		return;
	}

	struct FStackFrameDescription
	{
		FString Frame;
		FString Module;
		UObject* ThisObject;
	};

	TArray<FStackFrameDescription, TInlineAllocator<16>> Stack;

	auto AppendExecution = [&Stack](FScriptExecution* Execution)
	{
		if (Execution == nullptr)
		{
			return;
		}

#if AS_JIT_DEBUG_CALLSTACKS
		auto* DebugStack = (FScopeJITDebugCallstack*)Execution->debugCallStack;
		while (DebugStack != nullptr)
		{
			auto* ThisObject = (UObject*)DebugStack->ThisObject;

			Stack.Add({
				FString::Printf(TEXT("  %s | Line %d"),
								ANSI_TO_TCHAR(DebugStack->FunctionName),
								DebugStack->LineNumber),
				ANSI_TO_TCHAR(DebugStack->Filename),
				ThisObject
			});

			DebugStack = DebugStack->PrevFrame;
		}
#endif
	};

	auto AppendContext = [&Stack](asCContext* Context)
	{
		if (Context == nullptr)
		{
			return;
		}

		int32 FrameCount = FMath::Min((int32)Context->GetCallstackSize(), 64);
		for (int32 i = 0; i < FrameCount; ++i)
		{
			asIScriptFunction* ScriptFunction = Context->GetFunction(i);
			if (ScriptFunction != nullptr)
			{
				int32 Line, Column;
				Line = Context->GetLineNumber(i, &Column, nullptr);

				FStackFrameDescription& Desc = Stack.Emplace_GetRef();
				Desc.Frame = FString::Printf(TEXT("  %s | Line %d | Col %d"),
					ANSI_TO_TCHAR(ScriptFunction->GetDeclaration(true, false, false, true)),
					Line, Column);
				Desc.Module = ANSI_TO_TCHAR((static_cast<asCScriptFunction*>(ScriptFunction)->module ? static_cast<asCScriptFunction*>(ScriptFunction)->module->GetName() : ""));
				Desc.ThisObject = nullptr;

				int ThisTypeId = Context->GetThisTypeId(i);
				if (ThisTypeId != 0)
				{
					auto* ThisType = Context->GetEngine()->GetTypeInfoById(ThisTypeId);
					if (ThisType != nullptr && (ThisType->GetFlags() & asOBJ_REF) != 0)
					{
						// All ref objects are UObjects
						UObject* ThisPtr = (UObject*)Context->GetThisPointer(i);
						Desc.ThisObject = ThisPtr;
					};
				}
			}
		}
	};

	if (tld->activeActivation != nullptr)
	{
		for (FScriptActivation* Activation = tld->activeActivation;
			Activation != nullptr;
			Activation = Activation->Previous)
		{
			if (Activation->Execution != nullptr)
			{
				AppendExecution(Activation->Execution);
			}
			else
			{
				AppendContext(Activation->Context);
			}
		}
	}
	else if (tld->activeExecution != nullptr)
	{
		asCContext* PreviousContext = nullptr;
		for (FScriptExecution* Execution = tld->activeExecution;
			Execution != nullptr;
			Execution = Execution->prevExecution)
		{
			AppendExecution(Execution);
			PreviousContext = Execution->prevContext;
		}
		AppendContext(PreviousContext);
	}
	else if (tld->activeContext != nullptr)
	{
		AppendContext(tld->activeContext);
	}
	else
	{
		OutTrace.Add(TEXT("No Angelscript Context"));
		return;
	}

	AActor* PreviousThisActor = nullptr;
	OutTrace.Reserve(Stack.Num());

	for (int32 i = Stack.Num() - 1; i >= 0; --i)
	{
		// All ref objects are UObjects
		UObject* ThisPtr = Stack[i].ThisObject;
		AActor* ThisActor = nullptr;

		// Find the actor that contains the object we're in
		while (ThisPtr != nullptr)
		{
			if (Cast<UPackage>(ThisPtr) != nullptr)
			{
				break;
			}
			if (Cast<AActor>(ThisPtr) != nullptr)
			{
				ThisActor = CastChecked<AActor>(ThisPtr);
				break;
			}

			ThisPtr = ThisPtr->GetOuter();
		}

		// Display the found actor unless we already displayed it earlier
		if (ThisActor != nullptr && ThisActor != PreviousThisActor)
		{
			FString OuterStr;
			if (auto* InLevel = ThisActor->GetLevel())
			{
				if (auto* LevelWorld = InLevel->GetOuter())
				{
					OuterStr = FString::Printf(TEXT(" in %s"), *LevelWorld->GetName());
				}
			}

#if WITH_EDITOR
			OutTrace.Insert(FString::Printf(TEXT("    (Actor: %s (Label: %s)%s)"),
				*ThisActor->GetName(), *ThisActor->GetActorLabel(), *OuterStr), 0);
#else
			OutTrace.Insert(FString::Printf(TEXT("    (Actor: %s%s)"),
				*ThisActor->GetName(), *OuterStr), 0);
#endif
			PreviousThisActor = ThisActor;
		}

		OutTrace.Insert(MoveTemp(Stack[i].Frame), 0);

		// Show the module name on top of the stack
		if (i == 0)
			OutTrace.Insert(MoveTemp(Stack[i].Module), 0);
	}
}

void LogScriptStack()
{
	TArray<FString> Trace;
	GetStackTrace(Trace);

	for (FString& Line : Trace)
		UE_LOG(Angelscript, Warning, TEXT("%s"),*Line);
}

FString GetScriptStack()
{
	TArray<FString> Trace;
	GetStackTrace(Trace);
	return FString::Join(Trace, TEXT("\n"));
}

void LogAngelscriptExceptionWithCapturedStack(
	const ANSICHAR* ExceptionString,
	const asSJITFailureRecord* CapturedFailure)
{
	if (FAngelscriptScriptTestRunner::IsControlledException(ExceptionString)
		|| FAngelscriptScriptTestRunner::
			ShouldSuppressScriptExceptionLogging())
	{
		return;
	}

#if WITH_AS_DEBUGSERVER
	if (FAngelscriptEngine::Get().IsEvaluatingDebuggerWatch())
		return;
#endif

	TGuardValue<bool> LineReentry(GAngelscriptLineReentry, true);

	if (ExceptionString == nullptr)
		ExceptionString = "NO EXCEPTION";

	UE_LOG(Angelscript, Error, TEXT("%s"), ANSI_TO_TCHAR(ExceptionString));

	TArray<FString> Trace;
	GetStackTrace(Trace, CapturedFailure);

	for (FString& Line : Trace)
		UE_LOG(Angelscript, Error, TEXT("%s"),*Line);

	// Print angelscript exceptions on screen
	if (GEngine != nullptr)
	{
		UKismetSystemLibrary::PrintString(
			GAmbientWorldContext,
			FString::Printf(
				TEXT("Angelscript Exception: %s\n%s"),
				ANSI_TO_TCHAR(ExceptionString),
				Trace.Num() >= 2 ? *Trace[1] : TEXT("")),
			true, false,
			FLinearColor::Red, 30.f);
	}

}

void LogAngelscriptException(const ANSICHAR* ExceptionString)
{
	LogAngelscriptExceptionWithCapturedStack(ExceptionString, nullptr);
}

void LogAngelscriptException(asIScriptContext* Context)
{
	const ANSICHAR* ExceptionString = Context->GetExceptionString();
	if (FAngelscriptScriptTestRunner::IsControlledException(ExceptionString)
		|| FAngelscriptScriptTestRunner::
			ShouldSuppressScriptExceptionLogging())
	{
		return;
	}
	const asSJITFailureRecord& JITFailure =
		static_cast<asCContext*>(Context)->m_jitFailureRecord;
	LogAngelscriptExceptionWithCapturedStack(
		ExceptionString,
		JITFailure.bHasFailure ? &JITFailure : nullptr);

#if WITH_AS_DEBUGSERVER
	if (IsInGameThread())
	{
		if (FAngelscriptEngine* AngelscriptManager = FAngelscriptEngine::TryGetByScriptEngine(Context->GetEngine()))
		{
			if (auto* DebugServer = AngelscriptManager->DebugServer)
				DebugServer->ProcessException(Context);
		}
	}
#endif
}

void FAngelscriptEngine::HandleExceptionFromJIT(const ANSICHAR* ExceptionString)
{
	LogAngelscriptException(ExceptionString);
}

void FAngelscriptEngine::TraceError(const ANSICHAR* Error)
{
	UE_LOG(Angelscript, Error, TEXT("%s"), ANSI_TO_TCHAR(Error));

	TArray<FString> Trace;
	GetStackTrace(Trace);

	for (FString& Line : Trace)
		UE_LOG(Angelscript, Error, TEXT("%s"),*Line);
}

FAngelscriptEngine::FAngelscriptDebugStack& GetStack(asIScriptContext* Context)
{
	asCContext* Ctx = (asCContext*)Context;
	if (Ctx->DebugFramePtr == nullptr)
	{
		Ctx->DebugFramePtr = new FAngelscriptEngine::FAngelscriptDebugStack;
	}
	return *(FAngelscriptEngine::FAngelscriptDebugStack*)Ctx->DebugFramePtr;
}

FDebugValuePrototype* GetDebugPrototype(asIScriptFunction* Function)
{
	asCScriptFunction* Func = (asCScriptFunction*)Function;
	if (Func->DebugPrototypePtr != nullptr)
		return (FDebugValuePrototype*)Func->DebugPrototypePtr;
	if (Func->scriptData == nullptr)
		return nullptr;

	FDebugValuePrototype* Proto = new FDebugValuePrototype;

	int32 VarCount = Function->GetVarCount();
	for (int32 i = 0; i < VarCount; ++i)
	{
		const char* VarName;
		int VarTypeId;

		Function->GetVar(i, &VarName, &VarTypeId);

		FAngelscriptTypeUsage Type = FAngelscriptTypeUsage::FromTypeId(VarTypeId);
		if (!Type.IsValid())
			continue;

		int32 Offset = Func->scriptData->variables[i]->stackOffset;
		if( (Func->scriptData->variables[i]->type.IsObject() && !Func->scriptData->variables[i]->type.IsObjectHandle()) || (Offset <= 0) )
		{
			// Determine if the object is really on the heap
			bool onHeap = false;
			if( Func->scriptData->variables[i]->type.IsObject() &&
				!Func->scriptData->variables[i]->type.IsObjectHandle() )
			{
				onHeap = true;
				if( Func->scriptData->variables[i]->type.GetTypeInfo()->GetFlags() & asOBJ_VALUE )
				{
					for( asUINT n = 0; n < Func->scriptData->objVariablePos.GetLength(); n++ )
					{
						if( Func->scriptData->objVariablePos[n] == Offset )
						{
							onHeap = n < Func->scriptData->objVariablesOnHeap;
							break;
						}
					}
				}
			}

			// If it wasn't an object on the heap, then check if it is a reference parameter
			if( !onHeap && Offset <= 0 )
			{
				// Determine what function argument this position matches
				int stackPos = 0;
				if( Func->objectType )
					stackPos -= AS_PTR_SIZE;

				if( Func->DoesReturnOnStack() )
					stackPos -= AS_PTR_SIZE;

				for( asUINT n = 0; n < Func->parameterTypes.GetLength(); n++ )
				{
					if( stackPos == Offset )
					{
						// The right argument was found. Is this a reference parameter?
						if( Func->inOutFlags[n] != asTM_NONE )
							onHeap = true;
						break;
					}

					stackPos -= Func->parameterTypes[n].GetSizeOnStackDWords();
				}
			}

			// Heap variables are references on the stack
			if (onHeap)
				Type.bIsReference = true;
		}

		FASDebugValue* DebugValue = Type.CreateDebugValue(*Proto, -Offset * 4);
		if (DebugValue != nullptr)
			DebugValue->Name = FName(ANSI_TO_TCHAR(VarName));
	}

	Func->DebugPrototypePtr = Proto;
	return Proto;
}

FAngelscriptEngine::FAngelscriptDebugFrame::~FAngelscriptDebugFrame()
{
#if WITH_AS_DEBUGVALUES
	if (Variables != nullptr)
		Prototype->Free(Variables);
#endif
}

void FAngelscriptEngine::UpdateLineCallbackState()
{
	bool bEverRunLineCallback = false;
	bool bAlwaysRunLineCallback = false;

#if WITH_AS_DEBUGSERVER
	if (DebugServer != nullptr)
	{
		if (DebugServer->bIsDebugging)
			bEverRunLineCallback = true;
		if (DebugServer->DataBreakpoints.Num() != 0)
			bEverRunLineCallback = true;
		if (DebugServer->bBreakNextScriptLine)
			bAlwaysRunLineCallback = true;
	}
#endif

#if WITH_AS_COVERAGE
	if (const FAngelscriptCodeCoverage* const Coverage =
		FAngelscriptCodeCoverageExtension::GetForEngine(*this);
		Coverage != nullptr && Coverage->IsRecording())
	{
		bEverRunLineCallback = true;
		bAlwaysRunLineCallback = true;
	}
#endif

#if WITH_AS_DEBUGVALUES
	bEverRunLineCallback = true;
	bAlwaysRunLineCallback = true;
#endif

	asCContext::CanEverRunLineCallback = bEverRunLineCallback;
	asCContext::ShouldAlwaysRunLineCallback = bAlwaysRunLineCallback;
}

EAngelscriptJITExecutionCapability
FAngelscriptEngine::CaptureCurrentJITExecutionRequirements()
{
	EAngelscriptJITExecutionCapability Required =
		EAngelscriptJITExecutionCapability::None;
	if (RuntimeConfig.bIsEditor || RuntimeConfig.bDevelopmentMode)
	{
		Required |= EAngelscriptJITExecutionCapability::FramePosition;
	}

#if WITH_AS_DEBUGSERVER
	if (DebugServer != nullptr)
	{
		if (DebugServer->bIsDebugging)
		{
			Required |= EAngelscriptJITExecutionCapability::LineCallback;
			Required |= EAngelscriptJITExecutionCapability::DebuggerStep;
			Required |= EAngelscriptJITExecutionCapability::DebuggerLocals;
		}
		if (DebugServer->bBreakNextScriptLine)
		{
			Required |= EAngelscriptJITExecutionCapability::LineCallback;
			Required |= EAngelscriptJITExecutionCapability::DebuggerStep;
		}
		if (!DebugServer->DataBreakpoints.IsEmpty())
		{
			Required |= EAngelscriptJITExecutionCapability::LineCallback;
			Required |= EAngelscriptJITExecutionCapability::DebuggerLocals;
		}
	}
#endif

#if WITH_AS_COVERAGE
	if (const FAngelscriptCodeCoverage* const Coverage =
		FAngelscriptCodeCoverageExtension::GetForEngine(
			*this);
		Coverage != nullptr && Coverage->IsRecording())
	{
		Required |= EAngelscriptJITExecutionCapability::LineCallback;
		Required |= EAngelscriptJITExecutionCapability::Coverage;
	}
#endif
	return Required;
}

bool FAngelscriptEngine::AllowsJITBindingExecution(
	asIScriptEngine* const ScriptEngine,
	const asSJITFunctionBinding& Binding)
{
	const FAngelscriptJITBindingContext* const BindingContext =
		FAngelscriptJITBindingContext::FromBindingUserData(Binding.UserData);
	if (BindingContext == nullptr
		|| !BindingContext->HasExecutionCapabilityProfile())
	{
		return true;
	}

	FAngelscriptEngine* const CurrentEngine = TryGetCurrentEngine();
	if (CurrentEngine == nullptr
		|| CurrentEngine->GetScriptEngine() != ScriptEngine)
	{
		return false;
	}
	EAngelscriptJITExecutionCapability Required =
		CurrentEngine->CaptureCurrentJITExecutionRequirements();
	const EAngelscriptJITExecutionCapability RuntimeTriggers =
		BindingContext->GetRuntimeExecutionRequirementTriggers();
	if (EnumHasAnyFlags(
			RuntimeTriggers,
			EAngelscriptJITExecutionCapability::LoopTimeout)
		&& UAngelscriptSettings::Get().EditorMaximumScriptExecutionTime > 0.0f)
	{
		Required |= EAngelscriptJITExecutionCapability::LoopTimeout;
	}
	return BindingContext->AllowsExecutionCapabilities(Required);
}

void AngelscriptLineCallback(asCContext* Context)
{
	// Only do this for things running on the game thread
	if (!IsInGameThread())
		return;

	// Guard for reentry on this function. Script called
	// inside of a line callback is not considered for line callbacks.
	if (GAngelscriptLineReentry)
		return;
	GAngelscriptLineReentry = true;

	FAngelscriptEngine* const AngelscriptManager =
		FAngelscriptEngine::TryGetByScriptEngine(Context->GetEngine());
	if (AngelscriptManager == nullptr)
	{
		GAngelscriptLineReentry = false;
		return;
	}

#if WITH_AS_DEBUGVALUES
	auto& Stack = GetStack(Context);
	GAngelscriptStack = &Stack;

	int32 StackSize = Context->GetCallstackSize();
	if (StackSize != Stack.Frames.Num()
		|| (StackSize != 0 && Stack.Frames[0].ScriptFunction != Context->GetFunction(0)))
	{
		Stack.Frames.SetNum(StackSize, false);

		for (int32 i = 0; i < StackSize; ++i)
		{
			auto& Frame = Stack.Frames[i];
			auto* ScriptFunction = Context->GetFunction(i);
			if (ScriptFunction == Frame.ScriptFunction)
				continue;

			Frame.ScriptFunction = Context->GetFunction(i);
			Frame.LineNumber = Context->GetLineNumber(i, nullptr, &Frame.File);

			if (Frame.Prototype && Frame.Variables)
			{
				Frame.Prototype->Free(Frame.Variables);
				Frame.Variables = nullptr;
			}

			if (Frame.ScriptFunction != nullptr)
			{
				Frame.Function = Frame.ScriptFunction->GetName();
				auto* ScriptClass = Frame.ScriptFunction->GetObjectType();
				Frame.Class = ScriptClass ? ScriptClass->GetName() : nullptr;

				Frame.Prototype = GetDebugPrototype(Frame.ScriptFunction);
				if (Frame.Prototype != nullptr)
				{
					Frame.Variables = (FDebugValues*)Frame.Prototype->Instantiate(
						((asCContext*)Context)->GetStackFrame(i)
					);
				}
			}
			else
			{
				Frame.Function = nullptr;
				Frame.Class = nullptr;
				Frame.Prototype = nullptr;
			}

			Frame.This = (UObject*)Context->GetThisPointer(i);
		}
	}
	else if(StackSize != 0)
	{
		auto& Frame = Stack.Frames[0];
		Frame.LineNumber = Context->GetLineNumber(0, nullptr, nullptr);
	}
#endif

#if WITH_AS_DEBUGSERVER
	if (auto* DebugServer = AngelscriptManager->DebugServer)
		DebugServer->ProcessScriptLine(Context);
#endif

#if WITH_AS_COVERAGE
	if (FAngelscriptCodeCoverage* CodeCoverage =
		FAngelscriptCodeCoverageExtension::GetForEngine(*AngelscriptManager))
	{
		int Column;
		int Line = Context->GetLineNumber(0, &Column, nullptr);
		asIScriptFunction* CurrentFunction = Context->GetFunction(0);
		FString ModuleName = ANSI_TO_TCHAR((static_cast<asCScriptFunction*>(CurrentFunction)->module ? static_cast<asCScriptFunction*>(CurrentFunction)->module->GetName() : ""));
		TSharedPtr<struct FAngelscriptModuleDesc> Module =
			AngelscriptManager->GetModule(ModuleName);
		if (Module != nullptr)
		{
			CodeCoverage->HitLine(*Module, Line);
		}
	}
#endif

	GAngelscriptLineReentry = false;
}

void AngelscriptStackPopCallback(asCContext* Context, void* OldStackFrameStart, void* OldStackFrameEnd)
{
#if WITH_AS_DEBUGSERVER
	FAngelscriptEngine* const AngelscriptManager =
		FAngelscriptEngine::TryGetByScriptEngine(Context->GetEngine());
	if (AngelscriptManager != nullptr)
	{
		if (auto* DebugServer = AngelscriptManager->DebugServer)
		{
			DebugServer->ProcessScriptStackPop(
				Context, OldStackFrameStart, OldStackFrameEnd);
		}
	}
#endif
}

void AngelscriptLoopDetectionCallback(asCContext* Context)
{
	float MaximumScriptExecutionTime = UAngelscriptSettings::Get().EditorMaximumScriptExecutionTime;
	if (MaximumScriptExecutionTime > 0)
	{
		if (Context->m_loopDetectionExclusionCounter != 0)
			return;

		// Loop detection triggers every 100,000 executed lines of script code or so,
		// and should kill script functions that run for too long.
		// Note that loop detection won't happen in release builds.
		double CurrentTime = FPlatformTime::Seconds();
		if (Context->m_loopDetectionTimer == -1.0)
		{
			// No time has been established for this context yet, so set it and see if we time out later
			Context->m_loopDetectionTimer = CurrentTime;
			return;
		}

		if (Context->m_loopDetectionTimer < CurrentTime - MaximumScriptExecutionTime)
		{
			Context->SetException("Script function took too long to execute. Potentially an infinite loop? (timeout controlled by EditorMaximumScriptExecutionTime setting)");
			return;
		}
	}
}

#if WITH_EDITOR
FAngelscriptExcludeScopeFromLoopTimeout::FAngelscriptExcludeScopeFromLoopTimeout()
{
	Context = (asCContext*)asGetActiveContext();
	if (Context != nullptr)
	{
		Context->m_loopDetectionExclusionCounter += 1;
		StartTime = FPlatformTime::Seconds();
	}
}

FAngelscriptExcludeScopeFromLoopTimeout::~FAngelscriptExcludeScopeFromLoopTimeout()
{
	if (Context != nullptr)
	{
		Context->m_loopDetectionExclusionCounter -= 1;

		// If the scope took 1 second we remove 1 second from the timeout
		if (Context->m_loopDetectionExclusionCounter == 0 && Context->m_loopDetectionTimer != -1.0)
		{
			double NowTime = FPlatformTime::Seconds();
			Context->m_loopDetectionTimer = FMath::Min(Context->m_loopDetectionTimer + (NowTime - StartTime), NowTime);
		}
	}
}
#endif

TArray<FString> FAngelscriptEngine::GetAngelscriptCallstack()
{
	TArray<FString> Trace;
	GetStackTrace(Trace);
	return Trace;
}

FString FAngelscriptEngine::FormatAngelscriptCallstack()
{
	return GetScriptStack();
}

FString FAngelscriptEngine::GetAngelscriptExecutionPosition()
{
	auto* tld = asCThreadManager::GetLocalData();
	if (tld->activeExecution != nullptr)
	{
#if AS_JIT_DEBUG_CALLSTACKS
		auto* DebugStack = (FScopeJITDebugCallstack*)tld->activeExecution->debugCallStack;
		if (DebugStack == nullptr)
			return TEXT("");

		return FString::Printf(TEXT("%s::%d"),
			ANSI_TO_TCHAR(DebugStack->Filename),
			DebugStack->LineNumber);
#else
		return TEXT("");
#endif
	}
	else
	{
		auto* Context = asGetActiveContext();
		if (Context == nullptr)
			return TEXT("");

		if (Context->GetCallstackSize() == 0)
			return TEXT("");

		const char* Filename;
		int32 LineNumber = Context->GetLineNumber(0, nullptr, &Filename);

		return FString::Printf(TEXT("%s::%d"), ANSI_TO_TCHAR(Filename), LineNumber);
	}
}

void FAngelscriptEngine::GetAngelscriptExecutionFileAndLine(FString& OutFilename, int& OutLineNumber)
{
	auto* tld = asCThreadManager::GetLocalData();
	if (tld->activeExecution != nullptr)
	{
#if AS_JIT_DEBUG_CALLSTACKS
		auto* DebugStack = (FScopeJITDebugCallstack*)tld->activeExecution->debugCallStack;
		if (DebugStack != nullptr)
		{
			OutFilename = ANSI_TO_TCHAR(DebugStack->Filename);
			OutLineNumber = DebugStack->LineNumber;
			return;
		}
#endif

		OutFilename = TEXT("");
		OutLineNumber = -1;
	}
	else
	{
		auto* Context = asGetActiveContext();
		if (Context == nullptr)
			return;

		if (Context->GetCallstackSize() == 0)
			return;

		const char* Filename;
		int32 LineNumber = Context->GetLineNumber(0, nullptr, &Filename);

		OutFilename = ANSI_TO_TCHAR(Filename);
		OutLineNumber = LineNumber;
	}
}

UObject* FAngelscriptEngine::GetAngelscriptExecutionThisObject(int32 StackFrame)
{
	if (StackFrame < 0)
		return nullptr;

	auto* tld = asCThreadManager::GetLocalData();
	auto TryResolveExecutionFrame = [&StackFrame](
		FScriptExecution* Execution,
		UObject*& OutThisObject) -> bool
	{
		if (Execution == nullptr)
		{
			return false;
		}

#if AS_JIT_DEBUG_CALLSTACKS
		auto* DebugStack = (FScopeJITDebugCallstack*)Execution->debugCallStack;
		while (DebugStack != nullptr)
		{
			if (StackFrame == 0)
			{
				OutThisObject = (UObject*)DebugStack->ThisObject;
				return true;
			}

			--StackFrame;
			DebugStack = DebugStack->PrevFrame;
		}
#endif
		return false;
	};

	auto TryResolveContextFrame = [&StackFrame](
		asCContext* Context,
		UObject*& OutThisObject) -> bool
	{
		if (Context == nullptr)
		{
			return false;
		}

		const int32 FrameCount = (int32)Context->GetCallstackSize();
		if (StackFrame >= FrameCount)
		{
			StackFrame -= FrameCount;
			return false;
		}

		void* ThisPtr = Context->GetThisPointer(StackFrame);
		if (ThisPtr != nullptr)
		{
			asITypeInfo* ThisType = Context->GetEngine()->GetTypeInfoById(
				Context->GetThisTypeId(StackFrame));
			if (ThisType != nullptr && (ThisType->GetFlags() & asOBJ_REF) != 0)
			{
				OutThisObject = (UObject*)ThisPtr;
			}
		}
		return true;
	};

	UObject* ThisObject = nullptr;
	if (tld->activeActivation != nullptr)
	{
		for (FScriptActivation* Activation = tld->activeActivation;
			Activation != nullptr;
			Activation = Activation->Previous)
		{
			const bool bResolved = Activation->Execution != nullptr
				? TryResolveExecutionFrame(Activation->Execution, ThisObject)
				: TryResolveContextFrame(Activation->Context, ThisObject);
			if (bResolved)
			{
				return ThisObject;
			}
		}
		return nullptr;
	}

	asCContext* PreviousContext = nullptr;
	for (FScriptExecution* Execution = tld->activeExecution;
		Execution != nullptr;
		Execution = Execution->prevExecution)
	{
		if (TryResolveExecutionFrame(Execution, ThisObject))
		{
			return ThisObject;
		}
		PreviousContext = Execution->prevContext;
	}
	if (PreviousContext == nullptr)
	{
		PreviousContext = tld->activeContext;
	}
	if (TryResolveContextFrame(PreviousContext, ThisObject))
	{
		return ThisObject;
	}
	return nullptr;
}

bool FAngelscriptEngine::TryBreakpointAngelscriptDebugging(const TCHAR* Message)
{
#if WITH_AS_DEBUGSERVER
	auto& Manager = FAngelscriptEngine::Get();
	if (Manager.DebugServer == nullptr)
		return false;
	if (!Manager.DebugServer->bIsDebugging)
		return false;
	if (Manager.DebugServer->bIsPaused)
		return false;

	auto* Context = asGetActiveContext();
	if (Context == nullptr)
		return false;

	FStoppedMessage StopMessage;
	if (Message != nullptr)
	{
		StopMessage.Reason = TEXT("exception");
		StopMessage.Text = Message;
	}
	else
	{
		StopMessage.Reason = TEXT("breakpoint");
	}

	Manager.DebugServer->PauseExecution(&StopMessage);
	return true;
#else
	return false;
#endif
}


UStruct* FAngelscriptEngine::GetUnrealStructFromAngelscriptTypeId(int TypeId)
{
	auto* TypeInfo = (asCTypeInfo*)Engine->GetTypeInfoById(TypeId);
	if (TypeInfo == nullptr)
		return nullptr;
	if (TypeInfo->GetSubTypeCount() != 0)
		return nullptr;
	void* UserData = (void*)TypeInfo->plainUserData;
	if (UserData == FAngelscriptType::TAG_UserData_Delegate)
		return nullptr;
	if (UserData == FAngelscriptType::TAG_UserData_Multicast_Delegate)
		return nullptr;
	if (UserData != nullptr && Cast<UDelegateFunction>((UObject*)UserData) != nullptr)
		return nullptr;
	if ((TypeInfo->flags & asOBJ_ENUM) != 0)
		return nullptr;
	return (UStruct*)UserData;
}

#if AS_PRINT_STATS
FAngelscriptScopeTimer::FAngelscriptScopeTimer(const TCHAR* InName)
	: StartTime(FPlatformTime::Seconds())
	, Name(InName)
{
}

FAngelscriptScopeTimer::~FAngelscriptScopeTimer()
{
	double EndTime = FPlatformTime::Seconds();
	OutputTime(*Name, EndTime - StartTime);
}

void FAngelscriptScopeTimer::OutputTime(const TCHAR* Name, double Time)
{
	UE_LOG(Angelscript, Log, TEXT("%s took %.3f ms"), Name, Time * 1000);
}
#endif
#if AS_PRINT_STATS && AS_PRECOMPILED_STATS
FAngelscriptScopeTotalTimer::FAngelscriptScopeTotalTimer(double& TotalTime)
	: Timer(&TotalTime)
	, StartTime(FPlatformTime::Seconds())
{
}

FAngelscriptScopeTotalTimer::~FAngelscriptScopeTotalTimer()
{
	double EndTime = FPlatformTime::Seconds();
	*Timer += (EndTime - StartTime);
}
#endif

// Copied from FPaths::MakePathRelativeTo, but with a case-insensitive equals
bool MakePathRelativeTo_IgnoreCase( FString& InPath, const TCHAR* InRelativeTo )
{
	FString Target = FPaths::ConvertRelativePathToFull(InPath);
	FString Source = FPaths::ConvertRelativePathToFull(InRelativeTo);
	
	Source = FPaths::GetPath(Source);
	Source.ReplaceInline(TEXT("\\"), TEXT("/"), ESearchCase::CaseSensitive);
	Target.ReplaceInline(TEXT("\\"), TEXT("/"), ESearchCase::CaseSensitive);

	TArray<FString> TargetArray;
	Target.ParseIntoArray(TargetArray, TEXT("/"), true);
	TArray<FString> SourceArray;
	Source.ParseIntoArray(SourceArray, TEXT("/"), true);

	if (TargetArray.Num() && SourceArray.Num())
	{
		// Check for being on different drives
		if ((TargetArray[0][1] == TEXT(':')) && (SourceArray[0][1] == TEXT(':')))
		{
			if (FChar::ToUpper(TargetArray[0][0]) != FChar::ToUpper(SourceArray[0][0]))
			{
				// The Target and Source are on different drives... No relative path available.
				return false;
			}
		}
	}

	while (TargetArray.Num() && SourceArray.Num() && TargetArray[0].Equals(SourceArray[0], ESearchCase::IgnoreCase))
	{
		TargetArray.RemoveAt(0);
		SourceArray.RemoveAt(0);
	}
	FString Result;
	for (int32 Index = 0; Index < SourceArray.Num(); Index++)
	{
		Result += TEXT("../");
	}
	for (int32 Index = 0; Index < TargetArray.Num(); Index++)
	{
		Result += TargetArray[Index];
		if (Index + 1 < TargetArray.Num())
		{
			Result += TEXT("/");
		}
	}
	
	InPath = Result;
	return true;
}

ANGELSCRIPTRUNTIME_API double asStringScanDouble(const char *string)
{
	return FCStringAnsi::Atod(string);
}

ANGELSCRIPTRUNTIME_API float asStringScanFloat(const char *string)
{
	return FCStringAnsi::Atof(string);
}

static bool asStringEquals(const asCString& ASString, const FString& UnrealString)
{
	int32 Length = UnrealString.Len();
	if (Length != ASString.GetLength())
		return false;

	const auto* APtr = ASString.AddressOf();
	const auto* BPtr = *UnrealString;

	for (int32 i = 0; i < Length; ++i)
	{
		if (APtr[i] != BPtr[i])
			return false;
	}

	return true;
}

TSharedPtr<FAngelscriptPropertyDesc> FAngelscriptClassDesc::GetProperty(asCString& PropName)
{
	int32 Length = PropName.GetLength();
	for (auto PropDesc : Properties)
	{
		if (asStringEquals(PropName, PropDesc->PropertyName))
			return PropDesc;
	}

	return nullptr;
}
