#pragma once

namespace AngelscriptNetworkTestUtils
{
	struct FScopedInactiveWorldCleanup
	{
		void Begin() {}
		void Cleanup() {}
		FScopedInactiveWorldCleanup() = default;
		FScopedInactiveWorldCleanup(const FScopedInactiveWorldCleanup&) = delete;
		FScopedInactiveWorldCleanup& operator=(const FScopedInactiveWorldCleanup&) = delete;
	};
}
