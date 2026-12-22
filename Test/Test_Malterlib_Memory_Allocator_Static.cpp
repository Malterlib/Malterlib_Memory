// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <Mib/Memory/Allocators/Default>
#include <Mib/Memory/Allocators/Secure>

namespace
{
	struct CTestDeleter
	{
	};
}

// Every member function is compiled, also those that nothing calls, so that the compiler's warnings see them
template struct NMib::NMemory::TCAllocator_Placement<8>;
template struct NMib::NMemory::TCAllocator_Static<64>;
template struct NMib::NMemory::TCAllocator_Secure<NMib::NMemory::CAllocator_Heap>;
template struct NMib::NMemory::TCAllocator_Secure<NMib::NMemory::CAllocator_Heap, false>;
template struct NMib::NMemory::TCAllocator_FunctorDeleter<CTestDeleter>;
template struct NMib::NMemory::TCAllocator_AutoDestroy<NMib::NMemory::TCAllocator_Static<64>>;
template struct NMib::NMemory::TCAllocator_AutoDestroyStatic<NMib::NMemory::CAllocator_Heap>;

namespace
{
	using namespace NMib;
	using namespace NMib::NMemory;

	constexpr umint gc_StorageSize = 64;

	struct CRecordingAllocator : public CAllocator_Heap
	{
		DMibNamedAsMemberFunction static void f_Free(void *_pBlock, umint _Size);
		DMibNamedAsMemberFunction static void f_FreeNoSize(void *_pBlock);

		static constexpr bool mc_bIsDefault = false;

		static umint ms_nFreed;
	};

	void CRecordingAllocator::f_Free(void *_pBlock, umint _Size)
	{
		++ms_nFreed;
		CAllocator_Heap::f_Free(_pBlock, _Size);
	}

	void CRecordingAllocator::f_FreeNoSize(void *_pBlock)
	{
		++ms_nFreed;
		CAllocator_Heap::f_FreeNoSize(_pBlock);
	}

	umint CRecordingAllocator::ms_nFreed = 0;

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
					TCAllocator_Static<gc_StorageSize> Allocator;

					auto fResize = [&](void *_pMemory, umint &_Size, umint _OldSize) -> void *
						{
							if (_bDebug)
								return Allocator.f_ResizeDebug(_pMemory, _Size, _OldSize, DMibPFile, DMibPLine);

							return Allocator.f_Resize(_pMemory, _Size, _OldSize);
						}
					;

					umint StaticSize = gc_StorageSize;
					uint8 *pStatic = (uint8 *)Allocator.f_AllocWithSize(StaticSize);
					DMibAssertTrue(Allocator.f_IsStatic(pStatic));
					for (umint iByte = 0; iByte < gc_StorageSize; ++iByte)
						pStatic[iByte] = uint8(iByte + 1);

					// Growing beyond the storage inside the allocator moves the content to a new block
					umint LargeSize = gc_StorageSize * 4;
					uint8 *pLarge = (uint8 *)fResize(pStatic, LargeSize, StaticSize);
					DMibAssertTrue(pLarge != nullptr);
					DMibExpectFalse(Allocator.f_IsStatic(pLarge));
					DMibExpect(LargeSize, >=, gc_StorageSize * 4);

					umint nEqualLarge = 0;
					for (umint iByte = 0; iByte < gc_StorageSize; ++iByte)
						nEqualLarge += pLarge[iByte] == uint8(iByte + 1) ? 1 : 0;
					DMibExpect(nEqualLarge, ==, gc_StorageSize);

					// Shrinking moves it back
					umint SmallSize = gc_StorageSize;
					uint8 *pSmall = (uint8 *)fResize(pLarge, SmallSize, LargeSize);
					DMibExpectTrue(Allocator.f_IsStatic(pSmall));

					umint nEqualSmall = 0;
					for (umint iByte = 0; iByte < gc_StorageSize; ++iByte)
						nEqualSmall += pSmall[iByte] == uint8(iByte + 1) ? 1 : 0;
					DMibExpect(nEqualSmall, ==, gc_StorageSize);

					// The storage is taken again, so it can be freed, and given out once more after that
					Allocator.f_Free(pSmall, SmallSize);
					umint AgainSize = gc_StorageSize;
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
					TCAllocator_Static<gc_StorageSize> Allocator;

					auto fRealloc = [&](void *_pMemory, umint &_Size, umint _OldSize) -> void *
						{
							if (_bDebug)
								return Allocator.f_ReallocDebug(_pMemory, _Size, _OldSize, DMibPFile, DMibPLine);

							return Allocator.f_Realloc(_pMemory, _Size, _OldSize);
						}
					;

					umint StaticSize = gc_StorageSize;
					void *pStatic = Allocator.f_AllocWithSize(StaticSize);

					umint LargeSize = gc_StorageSize * 4;
					void *pLarge = fRealloc(pStatic, LargeSize, StaticSize);
					DMibAssertTrue(pLarge != nullptr);
					DMibExpectFalse(Allocator.f_IsStatic(pLarge));

					umint SmallSize = gc_StorageSize;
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

		DMibTestSuite("NoOldSize")
		{
			// The way back finds the size of the block itself, and the block is freed without one
			auto fTestNoOldSize = [](auto &&_fChangeSize)
				{
					TCAllocator_Static<gc_StorageSize> Allocator;

					umint LargeSize = gc_StorageSize * 4;
					void *pLarge = Allocator.f_AllocWithSize(LargeSize);

					umint SmallSize = gc_StorageSize;
					void *pSmall = _fChangeSize(Allocator, pLarge, SmallSize);
					DMibExpectTrue(Allocator.f_IsStatic(pSmall));
					Allocator.f_FreeNoSize(pSmall);
				}
			;

			DMibTestCategory("Resize")
			{
				fTestNoOldSize
					(
						[](TCAllocator_Static<gc_StorageSize> &_Allocator, void *_pMemory, umint &_Size)
						{
							return _Allocator.f_Resize(_pMemory, _Size, 0, EAllocationFlag_SizeNotNeeded);
						}
					)
				;
			};

			DMibTestCategory("Realloc")
			{
				fTestNoOldSize
					(
						[](TCAllocator_Static<gc_StorageSize> &_Allocator, void *_pMemory, umint &_Size)
						{
							return _Allocator.f_Realloc(_pMemory, _Size, 0, EAllocationFlag_SizeNotNeeded);
						}
					)
				;
			};
		};

		DMibTestSuite("Size")
		{
			TCAllocator_Static<gc_StorageSize> Allocator;

			// The storage inside the allocator isn't taken while the size of a fallback block is asked for
			umint Size = gc_StorageSize * 4;
			void *pMemory = Allocator.f_AllocWithSize(Size);
			DMibExpect(Allocator.f_Size(pMemory), >=, gc_StorageSize * 4);
			DMibExpect(Allocator.f_TrySize(pMemory), >=, gc_StorageSize * 4);
			Allocator.f_Free(pMemory, Size);

			umint StaticSize = gc_StorageSize;
			void *pStatic = Allocator.f_AllocWithSize(StaticSize);
			DMibExpect(Allocator.f_Size(pStatic), ==, StaticSize);
			DMibExpect(Allocator.f_TrySize(pStatic), ==, StaticSize);
			Allocator.f_Free(pStatic, StaticSize);
		};

		DMibTestSuite("FreeFallback")
		{
			// A block that doesn't fit in the storage is freed by the allocator that gave it
			CRecordingAllocator::ms_nFreed = 0;

			TCAllocator_Static<gc_StorageSize, 16, CRecordingAllocator> Allocator;

			umint Size = gc_StorageSize * 4;
			void *pMemory = Allocator.f_AllocWithSize(Size);
			Allocator.f_Free(pMemory, Size);
			DMibExpect(CRecordingAllocator::ms_nFreed, ==, 1);

			void *pMemoryNoSize = Allocator.f_Alloc(gc_StorageSize * 4);
			Allocator.f_FreeNoSize(pMemoryNoSize);
			DMibExpect(CRecordingAllocator::ms_nFreed, ==, 2);

			{
				DMibTestPath("AutoDestroy");
				{
					auto AutoDestroy = Allocator.f_AllocSafe(gc_StorageSize * 4, 16);
					DMibExpectFalse(Allocator.f_IsStatic(AutoDestroy.f_Get()));
				}
				DMibExpect(CRecordingAllocator::ms_nFreed, ==, 3);
			}
		};
	}

	DMibTestRegister(CAllocator_Static_Tests, Malterlib::Memory);
}
