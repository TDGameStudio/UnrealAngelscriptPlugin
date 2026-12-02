#pragma once

#include "RuntimePreprocessorTestUtils.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptBoundValueTest
{
	using namespace AngelscriptPreprocessorTestUtils;

	template<typename T> struct TBoundValueType;
	template<> struct TBoundValueType<int32> { using Property = FIntProperty; static constexpr auto Name = TEXT("int"); };
	template<> struct TBoundValueType<FString> { using Property = FStrProperty; static constexpr auto Name = TEXT("FString"); };
	template<> struct TBoundValueType<FName> { using Property = FNameProperty; static constexpr auto Name = TEXT("FName"); };
	template<> struct TBoundValueType<FText> { using Property = FTextProperty; static constexpr auto Name = TEXT("FText"); };
	template<> struct TBoundValueType<FVector> { using Property = FStructProperty; static constexpr auto Name = TEXT("FVector"); };
	template<> struct TBoundValueType<FRotator> { using Property = FStructProperty; static constexpr auto Name = TEXT("FRotator"); };
	template<> struct TBoundValueType<FTransform> { using Property = FStructProperty; static constexpr auto Name = TEXT("FTransform"); };
	template<> struct TBoundValueType<FQuat> { using Property = FStructProperty; static constexpr auto Name = TEXT("FQuat"); };
	template<> struct TBoundValueType<FLinearColor> { using Property = FStructProperty; static constexpr auto Name = TEXT("FLinearColor"); };
	template<> struct TBoundValueType<FColor> { using Property = FStructProperty; static constexpr auto Name = TEXT("FColor"); };
	template<typename T> struct TBoundValueType<TArray<T>> { using Property = FArrayProperty; };
	template<> struct TBoundValueType<FVector2D> { using Property = FStructProperty; static constexpr auto Name = TEXT("FVector2D"); };
	template<> struct TBoundValueType<double> { using Property = FDoubleProperty; static constexpr auto Name = TEXT("float64"); };
	template<> struct TBoundValueType<FBox> { using Property = FStructProperty; static constexpr auto Name = TEXT("FBox"); };
	template<> struct TBoundValueType<FPlane> { using Property = FStructProperty; static constexpr auto Name = TEXT("FPlane"); };
	template<> struct TBoundValueType<FVector4> { using Property = FStructProperty; static constexpr auto Name = TEXT("FVector4"); };
	template<> struct TBoundValueType<FIntPoint> { using Property = FStructProperty; static constexpr auto Name = TEXT("FIntPoint"); };
	template<> struct TBoundValueType<FIntVector> { using Property = FStructProperty; static constexpr auto Name = TEXT("FIntVector"); };

	template<typename T> struct TBoundCppTypeName
	{
		static FString Get() { return TBoundValueType<std::remove_cv_t<T>>::Name; }
	};
	template<typename T> struct TBoundCppTypeName<TArray<T>>
	{
		static FString Get() { return TEXT("TArray<") + TBoundCppTypeName<std::remove_cv_t<T>>::Get() + TEXT(">"); }
	};
	template<typename K, typename V> struct TBoundCppTypeName<TMap<K, V>>
	{
		static FString Get() { return TEXT("TMap<") + TBoundCppTypeName<std::remove_cv_t<K>>::Get() + TEXT(",")
			+ TBoundCppTypeName<std::remove_cv_t<V>>::Get() + TEXT(">"); }
	};

	inline FString FormatType(asIScriptEngine& Engine, int32 Id, int32 Depth = 0)
	{
		if (Depth > 16) return FString();
		if (Id == asTYPEID_VOID) return TEXT("void");
		if (Id == asTYPEID_BOOL) return TEXT("bool");
		if (Id == asTYPEID_INT32) return TEXT("int");
		if (Id == asTYPEID_UINT32) return TEXT("uint");
		if (Id == asTYPEID_FLOAT) return TEXT("float32");
		if (Id == asTYPEID_DOUBLE) return TEXT("float64");
		const auto* Type = Engine.GetTypeInfoById(Id);
		if (!Type || (Id & asTYPEID_OBJHANDLE)) return FString();
		FString Name(UTF8_TO_TCHAR(Type->GetName()));
		if (*Type->GetNamespace()) Name = FString(UTF8_TO_TCHAR(Type->GetNamespace())) + TEXT("::") + Name;
		if (Type->GetSubTypeCount() && !Name.Contains(TEXT("<")))
		{
			Name += TEXT("<");
			for (asUINT Index = 0; Index < Type->GetSubTypeCount(); ++Index)
			{
				if (Index) Name += TEXT(",");
				const FString Argument = FormatType(Engine, Type->GetSubTypeId(Index), Depth + 1);
				if (Argument.IsEmpty()) return FString();
				Name += Argument;
			}
			Name += TEXT(">");
		}
		Name.ReplaceInline(TEXT(" "), TEXT(""));
		return Name;
	}

	inline bool BorrowsAuthoredValue(const asIScriptFunction& Function, asUINT Index)
	{
		const auto& Borrows = static_cast<const asCScriptFunction&>(Function).sourceValueParameterBorrows;
		return Index < Borrows.GetLength() && Borrows[Index];
	}

	inline asIScriptFunction* FindOriginalGlobal(asIScriptModule& Module, const TCHAR* Declaration)
	{
		const FString Signature(Declaration);
		int32 Open = INDEX_NONE;
		FString ReturnType, Name;
		if (!Signature.FindChar(TEXT('('), Open) || !Signature.EndsWith(TEXT(")"))) return nullptr;
		const FString Prefix = Signature.Left(Open).TrimStartAndEnd();
		int32 Separator = INDEX_NONE;
		if (!Prefix.FindLastChar(TEXT(' '), Separator)) return nullptr;
		ReturnType = Prefix.Left(Separator).TrimStartAndEnd();
		ReturnType.ReplaceInline(TEXT(" "), TEXT(""));
		Name = Prefix.Mid(Separator + 1);

		TArray<FString> Params;
		const FString Parameters = Signature.Mid(Open + 1, Signature.Len() - Open - 2);
		int32 Depth = 0, Begin = 0;
		for (int32 Index = 0; Index < Parameters.Len(); ++Index)
		{
			if (Parameters[Index] == TEXT('<')) ++Depth;
			else if (Parameters[Index] == TEXT('>')) { if (--Depth < 0) return nullptr; }
			else if (Parameters[Index] == TEXT(',') && Depth == 0)
			{
				const FString Parameter = Parameters.Mid(Begin, Index - Begin).TrimStartAndEnd();
				if (Parameter.IsEmpty()) return nullptr;
				Params.Add(Parameter); Begin = Index + 1;
			}
		}
		if (Depth != 0) return nullptr;
		const FString Last = Parameters.Mid(Begin).TrimStartAndEnd();
		if (!Last.IsEmpty()) Params.Add(Last);
		else if (!Params.IsEmpty()) return nullptr;
		asIScriptEngine& Engine = *Module.GetEngine();
		const TCHAR* FloatType = Engine.GetEngineProperty(asEP_FLOAT_IS_FLOAT64) ? TEXT("float64") : TEXT("float32");
		for (FString& Param : Params)
		{
			Param.ReplaceInline(TEXT(" "), TEXT(""));
			if (Param == TEXT("float")) Param = FloatType;
			if (Param == TEXT("double")) Param = TEXT("float64");
			if (Param == TEXT("int32")) Param = TEXT("int");
		}
		if (ReturnType == TEXT("float")) ReturnType = FloatType;
		if (ReturnType == TEXT("double")) ReturnType = TEXT("float64");
		if (ReturnType == TEXT("int32")) ReturnType = TEXT("int");
		asIScriptFunction* Match = nullptr;
		for (asUINT Index = 0; Index < Module.GetFunctionCount(); ++Index)
		{
			auto* Function = Module.GetFunctionByIndex(Index);
			if (!Function || Function->GetObjectType() || *Function->GetNamespace() ||
				Name != UTF8_TO_TCHAR(Function->GetName()) || Function->GetParamCount() != asUINT(Params.Num()) ||
				ReturnType != FormatType(Engine, Function->GetReturnTypeId())) continue;

			bool bMatches = true;
			for (int32 ParamIndex = 0; ParamIndex < Params.Num(); ++ParamIndex)
			{
				int32 TypeId = 0;
				asDWORD Flags = 0;
				if (Function->GetParam(ParamIndex, &TypeId, &Flags) < 0) { bMatches = false; break; }
				FString Param = FormatType(Engine, TypeId);
				// The callable metadata preserves which references were authored as values.
				const asDWORD Reference = BorrowsAuthoredValue(*Function, ParamIndex) ? 0 : Flags & asTM_INOUTREF;
				if (Reference && (Flags & asTM_CONST)) Param = TEXT("const") + Param;
				switch (Reference)
				{
				case asTM_INREF: Param += TEXT("&in"); break;
				case asTM_OUTREF: Param += TEXT("&out"); break;
				case asTM_INOUTREF: Param += TEXT("&inout"); break;
				default: break;
				}
				if (Param != Params[ParamIndex]) { bMatches = false; break; }
			}
			if (!bMatches) continue;
			if (Match) return nullptr;
			Match = Function;
		}
		return Match;
	}

	class FBoundValueVmInvoker
	{
	public:
		FBoundValueVmInvoker(FAutomationTestBase& InTest, asIScriptModule& Module, const TCHAR* Declaration)
			: Test(InTest), SDK(*Module.GetEngine()), Owner(FAngelscriptEngine::TryGetByScriptEngine(&SDK))
		{
			Function = FindOriginalGlobal(Module, Declaration);
			if (!Test.TestNotNull(Declaration, Function) ||
				!Test.TestNotNull(TEXT("Find the owning Runtime SDK"), Owner)) return;
			FAngelscriptEngineScope Scope(*Owner);
			Context = SDK.CreateContext();
			if (Test.TestNotNull(TEXT("Create original VM context"), Context))
				bPrepared = Test.TestEqual(TEXT("Prepare original VM function"), Context->Prepare(Function), int32(asSUCCESS));
		}

		~FBoundValueVmInvoker()
		{
			if (Context)
			{
				FAngelscriptEngineScope Scope(*Owner);
				Context->Release();
			}
		}

		bool IsValid() const { return bPrepared && bArgumentsValid; }

		FBoundValueVmInvoker(const FBoundValueVmInvoker&) = delete;
		FBoundValueVmInvoker& operator=(const FBoundValueVmInvoker&) = delete;

		template<typename T> FBoundValueVmInvoker& AddArgStruct(T& Value)
		{
			SetArgument(Value, false);
			return *this;
		}
		template<typename T> FBoundValueVmInvoker& AddArgRef(T& Value)
		{
			SetArgument(Value, true);
			return *this;
		}

		FBoundValueVmInvoker& AddArg(double Value)
		{
			if (!IsValid()) return *this;
			int32 TypeId = 0;
			asDWORD Flags = 0;
			bArgumentsValid = Test.TestTrue(TEXT("Original scalar argument is float64 by value"),
				Function->GetParam(NextArg, &TypeId, &Flags) >= 0 && TypeId == asTYPEID_DOUBLE && !(Flags & asTM_INOUTREF));
			if (!bArgumentsValid) return *this;
			FAngelscriptEngineScope Scope(*Owner);
			bArgumentsValid = Test.TestEqual(TEXT("Store original scalar argument"), Context->SetArgDouble(NextArg++, Value), int32(asSUCCESS));
			return *this;
		}
		FBoundValueVmInvoker& AddArg(int32 Value)
		{
			if (!IsValid()) return *this;
			int32 TypeId = 0; asDWORD Flags = 0;
			bArgumentsValid = Test.TestTrue(TEXT("Original scalar argument is int32 by value"),
				Function->GetParam(NextArg, &TypeId, &Flags) >= 0 && TypeId == asTYPEID_INT32 && !(Flags & asTM_INOUTREF));
			if (!bArgumentsValid) return *this;
			FAngelscriptEngineScope Scope(*Owner);
			bArgumentsValid = Test.TestEqual(TEXT("Store original int32 argument"), Context->SetArgDWord(NextArg++, static_cast<asDWORD>(Value)), int32(asSUCCESS));
			return *this;
		}

		bool Execute()
		{
			if (!IsValid() || !Test.TestEqual(TEXT("Supply every original SDK argument"), asUINT(NextArg), Function->GetParamCount())) return false;
			FAngelscriptEngineScope Scope(*Owner);
			const bool bComplete = Test.TestEqual(TEXT("Execute original SDK function"), Context->Execute(), int32(asEXECUTION_FINISHED));
			if (bComplete) Test.AddInfo(FString::Printf(TEXT("BoundValueVmCall %s"), UTF8_TO_TCHAR(Function->GetName())));
			return bComplete;
		}

		template<typename T> T CallAndReturn(T Fallback)
		{
			static_assert(std::is_same_v<T, int32> || std::is_same_v<T, uint32> || std::is_same_v<T, bool> || std::is_same_v<T, double>);
			constexpr int32 TypeId = std::is_same_v<T, bool> ? asTYPEID_BOOL : std::is_same_v<T, double> ? asTYPEID_DOUBLE : std::is_same_v<T, uint32> ? asTYPEID_UINT32 : asTYPEID_INT32;
			if (!IsValid() || !Test.TestEqual(TEXT("Original SDK scalar return"), Function->GetReturnTypeId(), TypeId) ||
				!Execute()) return Fallback;
			if constexpr (std::is_same_v<T, bool>) return Context->GetReturnByte() != 0;
			else if constexpr (std::is_same_v<T, double>) return Context->GetReturnDouble();
			else return static_cast<T>(Context->GetReturnDWord());
		}

		template<typename T> bool ExecuteAndExtractStruct(T& Result)
		{
			if (!IsValid() || !Test.TestEqual(TEXT("Original SDK return type"), FormatType(SDK, Function->GetReturnTypeId()),
				FString(TBoundValueType<T>::Name)) || !Execute()) return false;
			const auto* Returned = static_cast<const T*>(Context->GetReturnObject());
			if (!Test.TestNotNull(TEXT("Original SDK returns a value"), Returned)) return false;
			Result = *Returned;
			return true;
		}

	private:
		template<typename T> void SetArgument(T& Value, bool bByReference)
		{
			if (!IsValid()) return;
			int32 TypeId = 0;
			asDWORD Flags = 0;
			const bool bParameterExists = Function->GetParam(NextArg, &TypeId, &Flags) >= 0;
			const bool bStorageReference = (Flags & asTM_INOUTREF) != 0;
			const bool bBorrowedValue = BorrowsAuthoredValue(*Function, NextArg);
			const bool bSourceReference = bStorageReference && !bBorrowedValue;
			bArgumentsValid = Test.TestTrue(TEXT("Match the original SDK argument type and reference mode"),
				bParameterExists && FormatType(SDK, TypeId) == TBoundCppTypeName<std::remove_cv_t<T>>::Get() &&
				bSourceReference == bByReference &&
				(!std::is_const_v<T> || !bSourceReference || (Flags & asTM_CONST)) &&
				(!bBorrowedValue || ((Flags & asTM_INOUTREF) == asTM_INREF && (Flags & asTM_CONST))));
			if (!bArgumentsValid) return;
			FAngelscriptEngineScope Scope(*Owner);
			void* Address = const_cast<std::remove_const_t<T>*>(&Value);
			const int32 Status = bStorageReference ? Context->SetArgAddress(NextArg, Address) : Context->SetArgObject(NextArg, Address);
			bArgumentsValid = Test.TestEqual(TEXT("Store original SDK argument"), Status, int32(asSUCCESS));
			++NextArg;
		}

		FAutomationTestBase& Test;
		asIScriptEngine& SDK;
		FAngelscriptEngine* Owner;
		asIScriptFunction* Function = nullptr;
		asIScriptContext* Context = nullptr;
		int32 NextArg = 0;
		bool bPrepared = false;
		bool bArgumentsValid = true;
	};

	inline UFunction* FindOwnBoundFunction(UClass* Class, const TCHAR* Name)
	{
		return Class->FindFunctionByName(FName(Name), EIncludeSuperFlag::ExcludeSuper);
	}

	template<typename T> const typename TBoundValueType<T>::Property* FindTypedBoundProperty(const FProperty* Field)
	{
		using Property = typename TBoundValueType<T>::Property;
		const auto* Typed = CastField<Property>(Field);
		if constexpr (std::is_same_v<Property, FStructProperty>)
			return Typed && Typed->Struct == TBaseStructure<T>::Get() ? Typed : nullptr;
		else if constexpr (std::is_same_v<Property, FArrayProperty>)
			return Typed && FindTypedBoundProperty<typename T::ElementType>(Typed->Inner) ? Typed : nullptr;
		else
			return Typed;
	}

	template<typename T> void ReadBoundProperty(const typename TBoundValueType<T>::Property& Field, const void* Memory, T& Value)
	{
		using Property = typename TBoundValueType<T>::Property;
		if constexpr (std::is_same_v<Property, FStructProperty> || std::is_same_v<Property, FArrayProperty>)
			Field.CopyCompleteValue(&Value, Field.template ContainerPtrToValuePtr<void>(Memory));
		else
			Value = Field.GetPropertyValue_InContainer(Memory);
	}

	class FBoundValueUFunctionInvoker
	{
	public:
		FBoundValueUFunctionInvoker(FAutomationTestBase& InTest, UObject* InActor, const TCHAR* Name)
			: FBoundValueUFunctionInvoker(InTest, InActor, Name, FindOwnBoundFunction(InActor->GetClass(), Name))
		{
		}

		FBoundValueUFunctionInvoker(FAutomationTestBase& InTest, UObject* InActor, const TCHAR* Name, UFunction* InFunction)
			: Test(InTest), Actor(InActor), Function(InFunction), Parameters(Function)
		{
			if (!Test.TestNotNull(Name, Function)) return;
			for (TFieldIterator<FProperty> It(Function, EFieldIteratorFlags::ExcludeSuper); It; ++It)
				if (It->HasAnyPropertyFlags(CPF_Parm) && !It->HasAnyPropertyFlags(CPF_ReturnParm)) Inputs.Add(*It);
		}

		bool IsValid() const { return Function && Parameters.GetStructMemory() && bArgumentsValid; }

		void* GetParamsMemory() { return Parameters.GetStructMemory(); }

		bool AddParamSlot(FProperty*& OutProperty, void*& OutStorage)
		{
			OutProperty = nullptr;
			OutStorage = nullptr;
			if (!IsValid()) return false;
			if (!Test.TestTrue(TEXT("Supply a reflected parameter slot in declaration order"), Inputs.IsValidIndex(NextArg)))
			{
				bArgumentsValid = false;
				return false;
			}
			OutProperty = Inputs[NextArg++];
			OutStorage = OutProperty->ContainerPtrToValuePtr<void>(Parameters.GetStructMemory());
			return true;
		}

		template<typename T> void AddParam(const T& Value)
		{
			if (!IsValid()) return;
			using Property = typename TBoundValueType<T>::Property;
			const auto* Param = Inputs.IsValidIndex(NextArg) ? FindTypedBoundProperty<T>(Inputs[NextArg]) : nullptr;
			bArgumentsValid = Test.TestNotNull(TEXT("Match original reflected argument type"), Param);
			if (!bArgumentsValid) return;
			if constexpr (std::is_same_v<Property, FStructProperty> || std::is_same_v<Property, FArrayProperty>)
				Param->CopyCompleteValue(Param->template ContainerPtrToValuePtr<void>(Parameters.GetStructMemory()), &Value);
			else
				Param->SetPropertyValue_InContainer(Parameters.GetStructMemory(), Value);
			++NextArg;
		}

		bool Call()
		{
			if (!IsValid() || !Test.TestEqual(TEXT("Supply every original reflected argument"), NextArg, Inputs.Num())) return false;
			Actor->ProcessEvent(Function, Parameters.GetStructMemory());
			Test.AddInfo(TEXT("BoundValueProcessEvent ") + Function->GetName());
			bCalled = true;
			return true;
		}

		template<typename T> T CallAndReturn(T Fallback = T())
		{
			if (!IsValid()) return Fallback;
			const auto* Return = FindTypedBoundProperty<T>(Function->GetReturnProperty());
			if (!Test.TestNotNull(TEXT("Match original reflected return type"), Return) || !Call()) return Fallback;
			ReadBoundProperty(*Return, Parameters.GetStructMemory(), Fallback);
			return Fallback;
		}

		template<typename T> bool ReadParamAfterCall(int32 Index, T& Value)
		{
			const auto* Param = Inputs.IsValidIndex(Index) ? FindTypedBoundProperty<T>(Inputs[Index]) : nullptr;
			if (!Test.TestNotNull(TEXT("Match original reflected out argument type"), Param) ||
				!Test.TestTrue(TEXT("Read actual reflected out argument"), bCalled && Param->HasAnyPropertyFlags(CPF_OutParm))) return false;
			ReadBoundProperty(*Param, Parameters.GetStructMemory(), Value);
			return true;
		}

	private:
		FAutomationTestBase& Test;
		UObject* Actor;
		UFunction* Function;
		FStructOnScope Parameters;
		TArray<FProperty*> Inputs;
		int32 NextArg = 0;
		bool bArgumentsValid = true;
		bool bCalled = false;
	};
}

#endif
