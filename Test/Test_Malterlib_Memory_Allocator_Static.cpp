// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <Mib/Memory/Allocators/Default>
#include <Mib/Memory/Allocators/Secure>

// Every member function is compiled, also those that nothing calls, so that the compiler's warnings see them
template struct NMib::NMemory::TCAllocator_Placement<8>;
template struct NMib::NMemory::TCAllocator_Static<64>;
template struct NMib::NMemory::TCAllocator_Secure<NMib::NMemory::CAllocator_Heap>;
template struct NMib::NMemory::TCAllocator_AutoDestroy<NMib::NMemory::TCAllocator_Static<64>>;
template struct NMib::NMemory::TCAllocator_AutoDestroyStatic<NMib::NMemory::CAllocator_Heap>;

namespace
{
	using namespace NMib;
	using namespace NMib::NMemory;

	constexpr umint c_StorageSize = 64;

	struct CAllocator_Static_Tests : public NTest::CTest
	{
		void f_DoTests();
	};

	void CAllocator_Static_Tests::f_DoTests()
	{
		DMibTestSuite("Resize")
		{
			auto fTestResize = [](bool _bDebug)
				{
					TCAllocator_Static<c_StorageSize> Allocator;

					auto fResize = [&](void *_pMemory, umint &_Size, umint _OldSize) -> void *
						{
							if (_bDebug)
								return Allocator.f_ResizeDebug(_pMemory, _Size, _OldSize, DMibPFile, DMibPLine);

							return Allocator.f_Resize(_pMemory, _Size, _OldSize);
						}
					;

					umint StaticSize = c_StorageSize;
					uint8 *pStatic = (uint8 *)Allocator.f_AllocWithSize(StaticSize);
					DMibAssertTrue(Allocator.f_IsStatic(pStatic));
					for (umint iByte = 0; iByte < c_StorageSize; ++iByte)
						pStatic[iByte] = uint8(iByte + 1);

					// Growing beyond the storage inside the allocator moves the content to a new block
					umint LargeSize = c_StorageSize * 4;
					uint8 *pLarge = (uint8 *)fResize(pStatic, LargeSize, StaticSize);
					DMibAssertTrue(pLarge != nullptr);
					DMibExpectFalse(Allocator.f_IsStatic(pLarge));
					DMibExpect(LargeSize, >=, c_StorageSize * 4);

					umint nEqualLarge = 0;
					for (umint iByte = 0; iByte < c_StorageSize; ++iByte)
						nEqualLarge += pLarge[iByte] == uint8(iByte + 1) ? 1 : 0;
					DMibExpect(nEqualLarge, ==, c_StorageSize);

					// Shrinking moves it back
					umint SmallSize = c_StorageSize;
					uint8 *pSmall = (uint8 *)fResize(pLarge, SmallSize, LargeSize);
					DMibExpectTrue(Allocator.f_IsStatic(pSmall));

					umint nEqualSmall = 0;
					for (umint iByte = 0; iByte < c_StorageSize; ++iByte)
						nEqualSmall += pSmall[iByte] == uint8(iByte + 1) ? 1 : 0;
					DMibExpect(nEqualSmall, ==, c_StorageSize);

					// The storage is taken again, so it can be freed, and given out once more after that
					Allocator.f_Free(pSmall, SmallSize);
					umint AgainSize = c_StorageSize;
					void *pAgain = Allocator.f_AllocWithSize(AgainSize);
					DMibExpectTrue(Allocator.f_IsStatic(pAgain));
					Allocator.f_Free(pAgain, AgainSize);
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

		DMibTestSuite("Realloc")
		{
			auto fTestRealloc = [](bool _bDebug)
				{
					TCAllocator_Static<c_StorageSize> Allocator;

					auto fRealloc = [&](void *_pMemory, umint &_Size, umint _OldSize) -> void *
						{
							if (_bDebug)
								return Allocator.f_ReallocDebug(_pMemory, _Size, _OldSize, DMibPFile, DMibPLine);

							return Allocator.f_Realloc(_pMemory, _Size, _OldSize);
						}
					;

					umint StaticSize = c_StorageSize;
					void *pStatic = Allocator.f_AllocWithSize(StaticSize);

					umint LargeSize = c_StorageSize * 4;
					void *pLarge = fRealloc(pStatic, LargeSize, StaticSize);
					DMibAssertTrue(pLarge != nullptr);
					DMibExpectFalse(Allocator.f_IsStatic(pLarge));

					umint SmallSize = c_StorageSize;
					void *pSmall = fRealloc(pLarge, SmallSize, LargeSize);
					DMibExpectTrue(Allocator.f_IsStatic(pSmall));
					Allocator.f_Free(pSmall, SmallSize);
				}
			;

			DMibTestCategory("Normal")
			{
				fTestRealloc(false);
			};

			DMibTestCategory("Debug")
			{
				fTestRealloc(true);
			};
		};
	}

	DMibTestRegister(CAllocator_Static_Tests, Malterlib::Memory);
}
