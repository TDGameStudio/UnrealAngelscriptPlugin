#include "as_engine_compile_registration.h"
#include "as_bytecode_linker.h"
#include "as_bytecode_verifier.h"
#include "as_execution_snapshot.h"
#include "as_module.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"
#include "as_typeinfo.h"
#include "as_property.h"
#include "Containers/Set.h"
#include "Logging/LogMacros.h"

BEGIN_AS_NAMESPACE

namespace
{
	FString SubmittedTypeDisplayName(const asCTypeInfo& Type)
	{
		TArray<FString> Owners;
		for (const asCTypeInfo* Owner = Type.GetDeclarationOwner(); Owner; Owner = Owner->GetDeclarationOwner())
		{
			Owners.Insert(UTF8_TO_TCHAR(Owner->GetName()), 0);
		}
		FString Scope = UTF8_TO_TCHAR(Type.GetNamespace());
		if (!Owners.IsEmpty())
		{
			if (!Scope.IsEmpty()) Scope += TEXT("::");
			Scope += FString::Join(Owners, TEXT("::"));
		}
		return Scope + TEXT("::") + UTF8_TO_TCHAR(Type.GetName());
	}

	void AttachRegisteredType(asCModule& Shell, asCTypeInfo* Type)
	{
		if (!Type || Type->module) return;
		if (!Type->GetDefinitions())
		{
			Type->AddRefInternal();
		}
		Type->module = &Shell;
		if (asCObjectType* Object = CastToObjectType(Type))
		{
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
			return;
		}
		if (asCTypedefType* Typedef = CastToTypedefType(Type))
		{
			Shell.AddTypeDef(Typedef);
		}
	}

	void AttachDeclaredType(asCScriptEngine& Engine, asCModule& Shell, const asSStableKey& Key)
	{
		if (Key.IsZero()) return;
		AttachRegisteredType(Shell, Engine.FindType(Key));
	}

	asERegistrationResult AttachCompileOutputModules(asCScriptEngine& Engine, const asCCompileOutput& Output)
	{
		const TConstArrayView<TSharedRef<FAngelscriptModuleDesc>> Modules = Output.GetDefinitionOutput().GetModules();
		if (Modules.IsEmpty()) return asERegistrationResult::Succeeded;
		for (const TSharedRef<FAngelscriptModuleDesc>& ModuleDesc : Modules)
		{
			if (ModuleDesc->ModuleName.IsEmpty()) continue;
			const FTCHARToUTF8 NameUtf8(*ModuleDesc->ModuleName);
			asCModule* Shell = asNEW(asCModule)(NameUtf8.Get(), &Engine);
			if (!Shell) return asERegistrationResult::InvalidState;
			Engine.scriptModules.PushLast(Shell);
			Engine.scriptModulesByName.Add(Shell);
			ModuleDesc->ScriptModule = Shell;
			for (const TSharedRef<FAngelscriptClassDesc>& ClassDesc : ModuleDesc->Classes)
			{
				AttachDeclaredType(Engine, *Shell, ClassDesc->Semantic.StableDeclarationKey);
			}
			for (const TSharedRef<FAngelscriptEnumDesc>& EnumDesc : ModuleDesc->Enums)
			{
				AttachDeclaredType(Engine, *Shell, EnumDesc->Semantic.StableDeclarationKey);
			}
			for (const TSharedRef<FAngelscriptDelegateDesc>& DelegateDesc : ModuleDesc->Delegates)
			{
				AttachDeclaredType(Engine, *Shell, DelegateDesc->Semantic.StableDeclarationKey);
			}
			for (const TSharedRef<FAngelscriptFunctionDesc>& FunctionDesc : ModuleDesc->GlobalFunctions)
			{
				asCScriptFunction* Function = Engine.FindFunction(FunctionDesc->Semantic.StableDeclarationKey);
				if (Shell->AttachDeclaredGlobalFunction(Function) < 0) return asERegistrationResult::InvalidState;
				FunctionDesc->ScriptFunction = Function;
			}
		}
		return asERegistrationResult::Succeeded;
	}

	asERegistrationResult ValidateCompileOutputModuleNames(asCScriptEngine& Engine, const asCCompileOutput& Output)
	{
		TSet<FString> ModuleNames;
		for (const TSharedRef<FAngelscriptModuleDesc>& ModuleDesc : Output.GetDefinitionOutput().GetModules())
		{
			if (ModuleDesc->ModuleName.IsEmpty()) continue;
			if (ModuleNames.Contains(ModuleDesc->ModuleName)) return asERegistrationResult::NameConflict;
			ModuleNames.Add(ModuleDesc->ModuleName);
			const FTCHARToUTF8 NameUtf8(*ModuleDesc->ModuleName);
			if (Engine.GetModule(NameUtf8.Get())) return asERegistrationResult::NameConflict;
		}
		return asERegistrationResult::Succeeded;
	}
}

asERegistrationResult asCEngineCompileRegistration::Register(TArray<TUniquePtr<asCDefinitions>> Sets)
{
	const TMap<const asCTypeInfo*, int> TypeIds;
	const TMap<const asCScriptFunction*, int> FunctionIds;
	return Register(MoveTemp(Sets), TypeIds, FunctionIds);
}

asERegistrationResult asCEngineCompileRegistration::Register(
	TArray<TUniquePtr<asCDefinitions>> Sets,
	const asCCompileOutput& Output)
{
	const asERegistrationResult Validated = ValidateCompileOutputModuleNames(Engine, Output);
	if (Validated != asERegistrationResult::Succeeded) return Validated;
	const asERegistrationResult Installed = Register(MoveTemp(Sets));
	if (Installed != asERegistrationResult::Succeeded) return Installed;
	return AttachCompileOutputModules(Engine, Output);
}

asERegistrationResult asCEngineCompileRegistration::Register(
	TArray<TUniquePtr<asCDefinitions>> Sets,
	const TMap<const asCTypeInfo*, int>& PublishedTypeIds,
	const TMap<const asCScriptFunction*, int>& PublishedFunctionIds)
{
	if (Sets.IsEmpty()) return asERegistrationResult::InvalidArgument;
	TSet<FString> SubmittedNames;
	TSet<asSStableKey> SubmittedGlobals;
	for (const TUniquePtr<asCDefinitions>& Set : Sets)
	{
		if (!Set || !Set->IsImmutable()) return asERegistrationResult::InvalidArgument;
		for (const asCGlobalProperty* Global : Set->GetGlobals()) SubmittedGlobals.Add(Global->GetStableKey());
		for (asCTypeInfo* Type : Set->GetTypes())
		{
			if (!Type) continue;
			const asCObjectType* Object = CastToObjectType(Type);
			if (Object && Object->GetTemplateDefinition()) continue;
			const FString Name = SubmittedTypeDisplayName(*Type);
			if (Name == TEXT("::")) continue;
			if (SubmittedNames.Contains(Name))
			{
				return asERegistrationResult::NameConflict;
			}
			SubmittedNames.Add(Name);
		}
	}
	for (const auto& Binding : OwnedGlobalStorage)
		if (!Binding.Value || !SubmittedGlobals.Contains(Binding.Key)) return asERegistrationResult::InvalidArgument;
	const TMap<const asCTypeInfo*, int> EmptyTypeIds;
	const TMap<const asCScriptFunction*, int> EmptyFunctionIds;
	for (int32 Index = 0; Index < Sets.Num(); ++Index)
	{
		TUniquePtr<asCDefinitions>& Set = Sets[Index];
		// Native template specializations are shared frozen Host graphs, just like their root binding graph.
		for (asCDefinitions* Dependency : Set->GetDependencies())
		{
			if (!Dependency || Dependency->GetOptions().Kind != asETypeInfoKind::HostProcess) continue;
			const auto Admitted = Engine.InjectDefinitions(*Dependency);
			if (Admitted != asERegistrationResult::Succeeded && Admitted != asERegistrationResult::AlreadyRegistered) return Admitted;
		}
		TArray<asCScriptFunction*> Functions;
		for (asCScriptFunction* Function : Set->GetFunctions()) Functions.Add(Function);
		TMap<asSStableKey, std::shared_ptr<void>> SuppliedStorage;
		for (const asCGlobalProperty* Global : Set->GetGlobals())
		{
			const asSStableKey& Key = Global->GetStableKey();
			if (const auto* Storage = OwnedGlobalStorage.Find(Key)) SuppliedStorage.Add(Key, *Storage);
		}
		TUniquePtr<asCByteCodeImage> ByteCode = Set->TakeEmittedByteCode();
		const bool LastSet = Index + 1 == Sets.Num();
		const asERegistrationResult Installed = Engine.RegisterExternalDefinitions(MoveTemp(Set),
			LastSet ? PublishedTypeIds : EmptyTypeIds, LastSet ? PublishedFunctionIds : EmptyFunctionIds, SuppliedStorage);
		if (Installed != asERegistrationResult::Succeeded) return Installed;
		if (ByteCode)
		{
			asCExecutableSnapshot* Snapshot = nullptr;
			const asEByteCodeLinkStatus Linked = asLinkByteCodeImage(Engine, *ByteCode, Snapshot);
			if (Linked != asEByteCodeLinkStatus::Succeeded)
			{
				const asSByteCodeVerifyFault Fault = asCByteCodeVerifier::VerifyWithFault(*ByteCode);
				FString Message = FString::Printf(TEXT("Bytecode link failed (status=%d, verification=%d, instruction=%d, operand=%d)."),
					int32(Linked), int32(Fault.Status), Fault.InstructionIndex, Fault.OperandIndex);
				for (const asSByteCodeFunctionBody& Body : ByteCode->GetFunctions())
				{
					if (Body.FunctionKey != Fault.FunctionKey || !Body.Instructions.IsValidIndex(Fault.InstructionIndex)) continue;
					for (const asCScriptFunction* Function : Functions)
						if (Function && Function->GetStableKey() == Body.FunctionKey)
							Message += FString::Printf(TEXT("\nFunction: %s"), UTF8_TO_TCHAR(Function->GetName()));
					for (int32 InstructionIndex = FMath::Max(0, Fault.InstructionIndex - 8); InstructionIndex <= Fault.InstructionIndex; ++InstructionIndex)
					{
						const asSByteCodeInstruction& Instruction = Body.Instructions[InstructionIndex];
						const char* OpcodeName = Instruction.Opcode < asBC_MAXBYTECODE ? asBCInfo[Instruction.Opcode].name : "unknown";
						Message += FString::Printf(TEXT("\n  %d: %s"), InstructionIndex, UTF8_TO_TCHAR(OpcodeName));
						for (const asSByteCodeOperand& Operand : Instruction.Operands)
						{
							if (Operand.Kind == asEByteCodeOperandKind::FunctionSlot && ByteCode->Requirements.IsValidIndex(Operand.Slot))
								Message += TEXT(" ") + ByteCode->Requirements[Operand.Slot].Name;
							else Message += FString::Printf(TEXT(" [%d]=%lld"), int32(Operand.Kind), static_cast<long long>(Operand.Immediate));
						}
					}
					break;
				}
				Engine.WriteMessage("bytecode-link", 0, 0, asMSGTYPE_ERROR, TCHAR_TO_UTF8(*Message));
				return asERegistrationResult::InvalidLayout;
			}
			if (Snapshot) Snapshot->Release();
		}
		for (asCScriptFunction* Function : Functions)
		{
			if (!Function || Function->funcType != asFUNC_SCRIPT) continue;
			asCExecutableFunction* Executable = Engine.FindPublishedExecutable(Function->GetStableKey());
			if (!Executable || !Executable->scriptData) continue;
			Function->AllocateScriptFunctionData();
			Function->scriptData->byteCode = Executable->scriptData->byteCode;
			// The compatibility bytecode copy needs its matching source locations.
			Function->scriptData->lineNumbers = Executable->scriptData->lineNumbers;
			Function->scriptData->scriptSectionIdx = Executable->scriptData->scriptSectionIdx;
            Function->scriptData->IndirectCallSignatures = Executable->IndirectCallSignatures;
			Function->scriptData->stackNeeded = Executable->scriptData->stackNeeded;
			Function->scriptData->variableSpace = Executable->scriptData->variableSpace;
            for (asUINT LocalIndex = 0; LocalIndex < Function->scriptData->variables.GetLength(); ++LocalIndex)
                asDELETE(Function->scriptData->variables[LocalIndex], asSScriptVariable);
            Function->scriptData->variables.SetLength(0);
            for (asUINT LocalIndex = 0; LocalIndex < Executable->scriptData->variables.GetLength(); ++LocalIndex)
            {
                auto* Variable = asNEW(asSScriptVariable)(*Executable->scriptData->variables[LocalIndex]);
                if (!Variable) return asERegistrationResult::InvalidState;
                Function->scriptData->variables.PushLast(Variable);
            }
			Function->scriptData->objVariablePos = Executable->scriptData->objVariablePos;
			Function->scriptData->objVariableTypes = Executable->scriptData->objVariableTypes;
			Function->scriptData->objVariableInfo = Executable->scriptData->objVariableInfo;
			Function->scriptData->objVariablesOnHeap = Executable->scriptData->objVariablesOnHeap;
		}
	}
	return asERegistrationResult::Succeeded;
}

END_AS_NAMESPACE
