// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <Mib/Memory/Allocators/Default>

namespace
{
	using namespace NMib;
	using namespace NMib::NMemory;

	class CAllocator_Static_Tests : public NTest::CTest
	{
	public:
		void f_DoTests();
	};

	void CAllocator_Static_Tests::f_DoTests()
	{
		DMibTestSuite("Resize")
		{
			static constexpr umint c_StaticSize = 64;

			auto fTestResize = [](bool _bDebug)
				{
					TCAllocator_Static<c_StaticSize> Allocator;

					auto fResize = [&](void *_pMemory, umint &_Size, umint _OldSize) -> void *
						{
							if (_bDebug)
								return Allocator.f_ResizeDebug(_pMemory, _Size, _OldSize, DMibPFile, DMibPLine);

							return Allocator.f_Resize(_pMemory, _Size, _OldSize);
						}
					;

					umint StaticSize = c_StaticSize;
					uint8 *pStatic = (uint8 *)Allocator.f_AllocWithSize(StaticSize);
					DMibAssertTrue(Allocator.f_IsStatic(pStatic));
					for (umint i = 0; i < c_StaticSize; ++i)
						pStatic[i] = uint8(i + 1);

					// Growing beyond the storage inside the allocator moves the content to a new block
					umint LargeSize = c_StaticSize * 4;
					uint8 *pLarge = (uint8 *)fResize(pStatic, LargeSize, StaticSize);
					DMibAssertTrue(pLarge != nullptr);
					DMibExpectFalse(Allocator.f_IsStatic(pLarge));
					DMibExpect(LargeSize, >=, c_StaticSize * 4);

					umint nEqualLarge = 0;
					for (umint i = 0; i < c_StaticSize; ++i)
						nEqualLarge += pLarge[i] == uint8(i + 1) ? 1 : 0;
					DMibExpect(nEqualLarge, ==, c_StaticSize);

					// Shrinking moves it back
					umint SmallSize = c_StaticSize;
					uint8 *pSmall = (uint8 *)fResize(pLarge, SmallSize, LargeSize);
					DMibExpectTrue(Allocator.f_IsStatic(pSmall));

					umint nEqualSmall = 0;
					for (umint i = 0; i < c_StaticSize; ++i)
						nEqualSmall += pSmall[i] == uint8(i + 1) ? 1 : 0;
					DMibExpect(nEqualSmall, ==, c_StaticSize);
				}
			;

			DMibTestCategory("Normal")
			{
				fTestResize(false);
			};

			DMibTestCategory("Debug")
			{
				fTestResize(true);
			};
		};
	}

	DMibTestRegister(CAllocator_Static_Tests, Malterlib::Memory);
}
