#pragma once

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "UObject/Class.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

namespace AngelscriptBindTests
{
	/** Owns initialized UE parameter storage and invokes a reflected UFunction via ProcessEvent */
	struct FReflectedContainerCall
	{
		FAutomationTestBase& Test;
		UObject* Target = nullptr;
		UFunction* Function = nullptr;
		TUniquePtr<FStructOnScope> Parameters;
		TArray<FProperty*> Inputs;
		int32 NextInput = 0;
		bool Valid = false;

		FReflectedContainerCall(FAutomationTestBase& InTest, UObject* InTarget, FName Name) : Test(InTest), Target(InTarget)
		{
			if (!Test.TestNotNull(TEXT("Reflected call requires a UObject"), Target))
			{
				return;
			}

			Function = Target->FindFunction(Name);
			if (!Test.TestNotNull(*FString::Printf(TEXT("Missing reflected function %s"), *Name.ToString()), Function))
			{
				return;
			}

			if (Function->ParmsSize > 0)
			{
				Parameters = MakeUnique<FStructOnScope>(Function);
				if (!Test.TestNotNull(TEXT("Reflected call requires initialized parameter storage"), Parameters->GetStructMemory()))
				{
					return;
				}
			}

			for (TFieldIterator<FProperty> It(Function); It; ++It)
			{
				if (It->HasAnyPropertyFlags(CPF_Parm) && !It->HasAnyPropertyFlags(CPF_ReturnParm))
				{
					Inputs.Add(*It);
				}
			}

			Inputs.Sort(
				[](const FProperty& A, const FProperty& B)
				{
					return A.GetOffset_ForUFunction() < B.GetOffset_ForUFunction();
				});
			Valid = true;
		}

		bool IsValid() const { return Valid; }
		void* GetParamsMemory() const { return Parameters ? Parameters->GetStructMemory() : nullptr; }

		bool AddParamSlot(FProperty*& Property, void*& Slot)
		{
			Property = nullptr;
			Slot = nullptr;
			if (!Valid || !Test.TestTrue(TEXT("Reflected input slot must exist"), Inputs.IsValidIndex(NextInput)))
			{
				return false;
			}

			Property = Inputs[NextInput++];
			Slot = Property->ContainerPtrToValuePtr<void>(GetParamsMemory());
			return Test.TestNotNull(TEXT("Reflected input storage must exist"), Slot);
		}

		bool Call()
		{
			if (!Valid || !Test.TestEqual(TEXT("Every reflected input must have a slot"), NextInput, Inputs.Num()))
			{
				return false;
			}

			Target->ProcessEvent(Function, GetParamsMemory());
			return true;
		}

		template <typename ReturnType>
		ReturnType CallAndReturn(ReturnType Fallback = ReturnType{})
		{
			if (!Call())
			{
				return Fallback;
			}

			const FIntProperty* Return = CastField<FIntProperty>(Function->GetReturnProperty());
			if (!Test.TestNotNull(TEXT("Reflected int return property must exist"), Return))
			{
				return Fallback;
			}

			return ReturnType(Return->GetPropertyValue_InContainer(GetParamsMemory()));
		}
	};

	inline UFunction* FindFunctionForTest(UClass* Class, FName Name)
	{
		return Class ? Class->FindFunctionByName(Name) : nullptr;
	}

	inline FProperty* FindParameterForTest(UFunction* Function, FName Name)
	{
		return Function ? FindFProperty<FProperty>(Function, Name) : nullptr;
	}
}
