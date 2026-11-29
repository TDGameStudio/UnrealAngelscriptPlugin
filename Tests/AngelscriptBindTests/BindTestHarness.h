#pragma once

#include "TestHarness.h"
#include "AssetRegistry/AssetData.h"
#include "ClassGenerator/ASClass.h"
#include "Containers/UnrealString.h"
#include "Containers/Utf8String.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformMath.h"
#include "Math/UnrealMathUtility.h"
#include "Misc/AutomationTest.h"
#include "Templates/SharedPointer.h"
#include "Templates/UniquePtr.h"
#include "UObject/NameTypes.h"
#include "UObject/ObjectPtr.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "UObject/WeakObjectPtr.h"

#include <cmath>
#include <string>
#include <type_traits>

namespace AngelscriptBindTest
{
	struct FAssertOutcome
	{
		bool bPassed = true;
		FString Message;
	};

	inline FString FormatOptionalMessage(const TCHAR* DefaultMsg, const TCHAR* CustomMsg = nullptr)
	{
		if (CustomMsg && *CustomMsg)
		{
			return FString::Printf(TEXT("%s (%s)"), DefaultMsg, CustomMsg);
		}
		return FString(DefaultMsg);
	}

	inline FString FormatOptionalMessage(const TCHAR* DefaultMsg, const FString& CustomMsg)
	{
		return FormatOptionalMessage(DefaultMsg, CustomMsg.IsEmpty() ? nullptr : *CustomMsg);
	}

	inline FAssertOutcome IsTrue(bool bCondition, const TCHAR* Msg = nullptr)
	{
		return { bCondition, bCondition ? FString() : FormatOptionalMessage(TEXT("Expected condition to be true"), Msg) };
	}

	inline FAssertOutcome IsTrue(bool bCondition, const FString& Msg)
	{
		return IsTrue(bCondition, *Msg);
	}

	inline FAssertOutcome IsFalse(bool bCondition, const TCHAR* Msg = nullptr)
	{
		return { !bCondition, !bCondition ? FString() : FormatOptionalMessage(TEXT("Expected condition to be false"), Msg) };
	}

	inline FAssertOutcome IsFalse(bool bCondition, const FString& Msg)
	{
		return IsFalse(bCondition, *Msg);
	}

	template <typename T>
	inline bool IsNullPointerLike(const T& Value)
	{
		if constexpr (std::is_pointer_v<std::decay_t<T>>)
		{
			return Value == nullptr;
		}
		else if constexpr (std::is_same_v<std::decay_t<T>, std::nullptr_t>)
		{
			return true;
		}
		else
		{
			return !static_cast<bool>(Value);
		}
	}

	template <typename T>
	inline FAssertOutcome IsNull(const T& Value, const TCHAR* Msg = nullptr)
	{
		const bool bOk = IsNullPointerLike(Value);
		return { bOk, bOk ? FString() : FormatOptionalMessage(TEXT("Expected value to be null"), Msg) };
	}

	template <typename T>
	inline FAssertOutcome IsNull(const T& Value, const FString& Msg)
	{
		return IsNull(Value, *Msg);
	}

	template <typename T>
	inline FAssertOutcome IsNotNull(const T& Value, const TCHAR* Msg = nullptr)
	{
		const bool bOk = !IsNullPointerLike(Value);
		return { bOk, bOk ? FString() : FormatOptionalMessage(TEXT("Expected value to be non-null"), Msg) };
	}

	template <typename T>
	inline FAssertOutcome IsNotNull(const T& Value, const FString& Msg)
	{
		return IsNotNull(Value, *Msg);
	}

	template <typename TLeft, typename TRight>
	inline bool ValuesEqual(const TLeft& Expected, const TRight& Actual)
	{
		using DLeft = std::decay_t<TLeft>;
		using DRight = std::decay_t<TRight>;
		if constexpr (std::is_integral_v<DLeft> && std::is_integral_v<DRight>
			&& !std::is_same_v<DLeft, bool> && !std::is_same_v<DRight, bool>)
		{
			if constexpr (std::is_signed_v<DLeft> == std::is_signed_v<DRight>)
			{
				return Expected == Actual;
			}
			else if constexpr (std::is_signed_v<DLeft>)
			{
				return Expected >= 0 && static_cast<std::make_unsigned_t<DLeft>>(Expected) == Actual;
			}
			else
			{
				return Actual >= 0 && Expected == static_cast<std::make_unsigned_t<DRight>>(Actual);
			}
		}
		else if constexpr (std::is_same_v<DLeft, FString> && (std::is_same_v<DRight, const TCHAR*> || std::is_same_v<DRight, TCHAR*>))
		{
			return Actual != nullptr && Expected.Equals(Actual, ESearchCase::CaseSensitive);
		}
		else if constexpr ((std::is_same_v<DLeft, const TCHAR*> || std::is_same_v<DLeft, TCHAR*>) && std::is_same_v<DRight, FString>)
		{
			return Expected != nullptr && Actual.Equals(Expected, ESearchCase::CaseSensitive);
		}
		else if constexpr ((std::is_same_v<DLeft, const TCHAR*> || std::is_same_v<DLeft, TCHAR*>)
			&& (std::is_same_v<DRight, const TCHAR*> || std::is_same_v<DRight, TCHAR*>))
		{
			return (Expected == nullptr && Actual == nullptr)
				|| (Expected != nullptr && Actual != nullptr && FCString::Strcmp(Expected, Actual) == 0);
		}
		else if constexpr ((std::is_same_v<DLeft, const char*> || std::is_same_v<DLeft, char*>)
			&& (std::is_same_v<DRight, const char*> || std::is_same_v<DRight, char*>))
		{
			return (Expected == nullptr && Actual == nullptr)
				|| (Expected != nullptr && Actual != nullptr && FCStringAnsi::Strcmp(Expected, Actual) == 0);
		}
		else if constexpr (std::is_same_v<DLeft, FString> && std::is_same_v<DRight, FString>)
		{
			return Expected.Equals(Actual, ESearchCase::CaseSensitive);
		}
		else
		{
			return Expected == Actual;
		}
	}

	template <typename TLeft, typename TRight>
	inline FAssertOutcome AreEqual(const TLeft& Expected, const TRight& Actual, const TCHAR* Msg = nullptr)
	{
		const bool bOk = ValuesEqual(Expected, Actual);
		return { bOk, bOk ? FString() : FormatOptionalMessage(TEXT("Expected values to be equal"), Msg) };
	}

	template <typename TLeft, typename TRight>
	inline FAssertOutcome AreEqual(const TLeft& Expected, const TRight& Actual, const FString& Msg)
	{
		return AreEqual(Expected, Actual, *Msg);
	}

	template <typename TLeft, typename TRight>
	inline FAssertOutcome AreNotEqual(const TLeft& Expected, const TRight& Actual, const TCHAR* Msg = nullptr)
	{
		const bool bOk = !ValuesEqual(Expected, Actual);
		return { bOk, bOk ? FString() : FormatOptionalMessage(TEXT("Expected values to differ"), Msg) };
	}

	template <typename TLeft, typename TRight>
	inline FAssertOutcome AreNotEqual(const TLeft& Expected, const TRight& Actual, const FString& Msg)
	{
		return AreNotEqual(Expected, Actual, *Msg);
	}

	template <typename TLeft, typename TRight, typename TTol>
	inline FAssertOutcome IsNear(const TLeft& Expected, const TRight& Actual, const TTol& Tolerance, const TCHAR* Msg = nullptr)
	{
		const double Diff = std::fabs(static_cast<double>(Expected) - static_cast<double>(Actual));
		const bool bOk = Diff <= static_cast<double>(Tolerance);
		return { bOk, bOk ? FString() : FormatOptionalMessage(TEXT("Expected floating-point values to be near"), Msg) };
	}

	template <typename TLeft, typename TRight, typename TTol>
	inline FAssertOutcome IsNear(const TLeft& Expected, const TRight& Actual, const TTol& Tolerance, const FString& Msg)
	{
		return IsNear(Expected, Actual, Tolerance, *Msg);
	}

	class FBindAutomationTestShim final : public FAutomationTestBase
	{
	public:
		explicit FBindAutomationTestShim(const FString& InName)
			: FAutomationTestBase(InName, false)
		{
		}

		virtual EAutomationTestFlags GetTestFlags() const override { return EAutomationTestFlags::ProductFilter; }
		virtual uint32 GetRequiredDeviceNum() const override { return 1; }
		virtual FString GetTestSourceFileName() const override { return TEXT("AngelscriptBindTests"); }
		virtual int32 GetTestSourceFileLine() const override { return 1; }
		virtual void GetTests(TArray<FString>& OutBeautifiedNames, TArray<FString>& OutTestCommands) const override {}
		virtual bool RunTest(const FString& Parameters) override { return true; }
		virtual FString GetBeautifiedTestName() const override { return TestName; }
	};

	struct FBindAsserter
	{
		FAutomationTestBase& Test;
		explicit FBindAsserter(FAutomationTestBase& InTest) : Test(InTest) {}

		template <typename... TArgs>
		bool IsTrue(TArgs&&... Args) const
		{
			const FAssertOutcome O = ::AngelscriptBindTest::IsTrue(Forward<TArgs>(Args)...);
			if (!O.bPassed) { FAIL_CHECK(TCHAR_TO_UTF8(*O.Message)); } else { SUCCEED(); }
			return O.bPassed;
		}
		template <typename... TArgs>
		bool IsFalse(TArgs&&... Args) const
		{
			const FAssertOutcome O = ::AngelscriptBindTest::IsFalse(Forward<TArgs>(Args)...);
			if (!O.bPassed) { FAIL_CHECK(TCHAR_TO_UTF8(*O.Message)); } else { SUCCEED(); }
			return O.bPassed;
		}
		template <typename... TArgs>
		bool IsNull(TArgs&&... Args) const
		{
			const FAssertOutcome O = ::AngelscriptBindTest::IsNull(Forward<TArgs>(Args)...);
			if (!O.bPassed) { FAIL_CHECK(TCHAR_TO_UTF8(*O.Message)); } else { SUCCEED(); }
			return O.bPassed;
		}
		template <typename... TArgs>
		bool IsNotNull(TArgs&&... Args) const
		{
			const FAssertOutcome O = ::AngelscriptBindTest::IsNotNull(Forward<TArgs>(Args)...);
			if (!O.bPassed) { FAIL_CHECK(TCHAR_TO_UTF8(*O.Message)); } else { SUCCEED(); }
			return O.bPassed;
		}
		template <typename... TArgs>
		bool AreEqual(TArgs&&... Args) const
		{
			const FAssertOutcome O = ::AngelscriptBindTest::AreEqual(Forward<TArgs>(Args)...);
			if (!O.bPassed) { FAIL_CHECK(TCHAR_TO_UTF8(*O.Message)); } else { SUCCEED(); }
			return O.bPassed;
		}
		template <typename... TArgs>
		bool AreNotEqual(TArgs&&... Args) const
		{
			const FAssertOutcome O = ::AngelscriptBindTest::AreNotEqual(Forward<TArgs>(Args)...);
			if (!O.bPassed) { FAIL_CHECK(TCHAR_TO_UTF8(*O.Message)); } else { SUCCEED(); }
			return O.bPassed;
		}
		template <typename... TArgs>
		bool IsNear(TArgs&&... Args) const
		{
			const FAssertOutcome O = ::AngelscriptBindTest::IsNear(Forward<TArgs>(Args)...);
			if (!O.bPassed) { FAIL_CHECK(TCHAR_TO_UTF8(*O.Message)); } else { SUCCEED(); }
			return O.bPassed;
		}
	};

	struct FBindTestFixtureBase
	{
		FBindAutomationTestShim TestRunnerStorage{ TEXT("AngelscriptBindTest") };
		FAutomationTestBase* TestRunner = &TestRunnerStorage;
		FBindAsserter Assert{ TestRunnerStorage };

		~FBindTestFixtureBase()
		{
			if (TestRunnerStorage.HasAnyErrors())
			{
				FAutomationTestExecutionInfo Info;
				TestRunnerStorage.GetExecutionInfo(Info);
				FString Combined;
				for (const FAutomationExecutionEntry& Entry : Info.GetEntries())
				{
					if (Entry.Event.Type == EAutomationEventType::Error)
					{
						if (!Combined.IsEmpty()) { Combined += TEXT(" | "); }
						Combined += Entry.Event.Message;
					}
				}
				FAIL_CHECK(TCHAR_TO_UTF8(*(Combined.IsEmpty() ? FString(TEXT("FAutomationTestBase recorded error")) : Combined)));
			}
			else
			{
				SUCCEED();
			}
		}
	};
}

using FNoDiscardAsserter = AngelscriptBindTest::FBindAsserter;

using AngelscriptBindTest::AreEqual;
using AngelscriptBindTest::AreNotEqual;
using AngelscriptBindTest::IsFalse;
using AngelscriptBindTest::IsNear;
using AngelscriptBindTest::IsNotNull;
using AngelscriptBindTest::IsNull;
using AngelscriptBindTest::IsTrue;

#ifndef ASSERT_THAT
#define ASSERT_THAT(OutcomeExpr) \
	do \
	{ \
		const ::AngelscriptBindTest::FAssertOutcome _AsBindOutcome = (OutcomeExpr); \
		if (!_AsBindOutcome.bPassed) \
		{ \
			FAIL(TCHAR_TO_UTF8(*_AsBindOutcome.Message)); \
		} \
		else \
		{ \
			SUCCEED(); \
		} \
	} while (false)
#endif
