// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

#include <Mib/Core/Core>
#include "Malterlib_Memory_Allocator_New.h"
#include "Malterlib_Memory_CaptureDefaultDelete.h"

namespace NMib::NMemory
{
	/************************************************************************************************\
	||¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯||
	|| Heap alloc functions
	||______________________________________________________________________________________________||
	\************************************************************************************************/

	DMibFreshStorage DMibMemory_MemoryManagerExport only_parameters_aliased malloc_like void *fg_AllocWithSize(umint &_Size);
	DMibFreshStorage DMibMemory_MemoryManagerExport only_parameters_aliased malloc_like void *fg_AllocInitZeroWithSize(umint &_Size);
	DMibFreshStorage DMibMemory_MemoryManagerExport only_parameters_aliased malloc_like void *fg_AllocInitZero(umint _Size);
	DMibFreshStorage DMibMemory_MemoryManagerExport only_parameters_aliased malloc_like void *fg_AllocAlignedWithSize(umint &_Size, umint _Align);
	DMibUnverified DMibMemory_MemoryManagerExport only_parameters_aliased void fg_AllocBatch
		(
			umint _Size
			, umint _Alignment
			, DMibRunsGivenFunctionInPlace NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const &_fFunctor
		)
	;
	DMibMemory_MemoryManagerExport only_parameters_aliased malloc_like void *fg_Realloc(void *_pMemory, umint &_Size, umint _OldSize, EAllocationFlag _AllocFlags = EAllocationFlag_None);
	DMibMemory_MemoryManagerExport only_parameters_aliased void *fg_Resize(void *_pMemory, umint &_Size, umint _OldSize, EAllocationFlag _AllocFlags = EAllocationFlag_None);
	DMibMemory_MemoryManagerExport only_parameters_aliased umint fg_Size(void const *_pMemory);
	DMibMemory_MemoryManagerExport only_parameters_aliased umint fg_TrySize(void const *_pMemory);
	DMibMemory_MemoryManagerExport only_parameters_aliased umint fg_SizePadded(umint _Size);
	DMibMemory_MemoryManagerExport only_parameters_aliased fp32 fg_Overhead(void const *_pMemory);
	DMibMemory_MemoryManagerExport only_parameters_aliased umint fg_Granularity();
	DMibMemory_MemoryManagerExport bool fg_AllocHasDeterministicSize();
	DMibMemory_MemoryManagerExport EMemoryManagerFeatureFlag fg_MemoryManagerFeatures();

#if DMibConfig_MalterlibMemoryManager_Debug
	DMibFreshStorage DMibMemory_MemoryManagerExport only_parameters_aliased malloc_like void *fg_AllocWithSizeDebug
		(
			umint &_Size
			, DMibKeepsArgument ch8 const *_pFile
			, aint _Line
			, EHeapDebugFlag _Flags = EHeapDebugFlag_None
		)
	;
	DMibFreshStorage DMibMemory_MemoryManagerExport only_parameters_aliased malloc_like void *fg_AllocAlignedWithSizeDebug
		(
			umint &_Size
			, umint _Align
			, DMibKeepsArgument ch8 const *_pFile
			, aint _Line
			, EHeapDebugFlag _Flags = EHeapDebugFlag_None
		)
	;
	DMibUnverified DMibMemory_MemoryManagerExport only_parameters_aliased void fg_AllocBatchDebug
		(
			umint _Size
			, umint _Alignment
			, DMibRunsGivenFunctionInPlace NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const &_fFunctor
			, DMibKeepsArgument ch8 const *_pFile
			, aint _Line
			, EHeapDebugFlag _Flags = EHeapDebugFlag_None
		)
	;
	DMibMemory_MemoryManagerExport only_parameters_aliased malloc_like void *fg_ReallocDebug
		(
			void *_pMemory
			, umint &_Size
			, umint _OldSize
			, DMibKeepsArgument ch8 const *_pFile
			, aint _Line
			, EHeapDebugFlag _Flags = EHeapDebugFlag_None
			, EAllocationFlag _AllocFlags = EAllocationFlag_None
		)
	;
	DMibMemory_MemoryManagerExport only_parameters_aliased void *fg_ResizeDebug
		(
			void *_pMemory
			, umint &_Size
			, umint _OldSize
			, DMibKeepsArgument ch8 const *_pFile
			, aint _Line
			, EHeapDebugFlag _Flags = EHeapDebugFlag_None
			, EAllocationFlag _AllocFlags = EAllocationFlag_None
		)
	;
#else
	DMibFreshStorage only_parameters_aliased malloc_like static inline_small auto fg_AllocWithSizeDebug
		(
			umint &_Size
			, DMibKeepsArgument ch8 const *_pFile
			, aint _Line
			, EHeapDebugFlag _Flags = EHeapDebugFlag_None
		)
		-> void *
	;
	DMibFreshStorage only_parameters_aliased malloc_like static inline_small auto fg_AllocAlignedWithSizeDebug
		(
			umint &_Size
			, umint _Align
			, DMibKeepsArgument ch8 const *_pFile
			, aint _Line
			, EHeapDebugFlag _Flags = EHeapDebugFlag_None
		)
		-> void *
	;
	only_parameters_aliased malloc_like static inline_small auto fg_ReallocDebug
		(
			void *_pMemory
			, umint &_Size
			, umint _OldSize
			, DMibKeepsArgument ch8 const *_pFile
			, aint _Line
			, EHeapDebugFlag _Flags = EHeapDebugFlag_None
			, EAllocationFlag _AllocFlags = EAllocationFlag_None
		)
		-> void *
	;
	only_parameters_aliased static inline_small auto fg_ResizeDebug
		(
			void *_pMemory
			, umint &_Size
			, umint _OldSize
			, DMibKeepsArgument ch8 const *_pFile
			, aint _Line
			, EHeapDebugFlag _Flags = EHeapDebugFlag_None
			, EAllocationFlag _AllocFlags = EAllocationFlag_None
		)
		-> void *
	;
#endif

	struct CAllocator_Heap : public CAllocator_Base
	{
		using CAutoDestroy = TCAllocator_AutoDestroyStatic<CAllocator_Heap>;

		constexpr bool operator == (CAllocator_Heap const &_Right) const noexcept;
		constexpr auto operator <=> (CAllocator_Heap const &_Right) const noexcept;

		DMibNamedAsMemberFunction static bool f_IsStatic(void const *_pBlock);
		DMibNamedAsMemberFunction static bool f_OnlyOneAlloc();
		DMibNamedAsMemberFunction static umint f_StaticAddresses();

		DMibNamedAsMemberFunction static umint f_GranularityAlloc(bool _bLargePages = false);
		DMibNamedAsMemberFunction static umint f_GranularityCommit(bool _bLargePages = false);
		DMibNamedAsMemberFunction static umint f_GranularityProtect(bool _bLargePages = false);
		DMibNamedAsMemberFunction only_parameters_aliased static umint f_Size(void *_pBlock);
		DMibNamedAsMemberFunction only_parameters_aliased static umint f_TrySize(void *_pBlock);
		DMibNamedAsMemberFunction static umint f_SizePadded(umint _Size);
		DMibNamedAsMemberFunction static fp32 f_Overhead(void const *_pBlock); // Number of bytes overhead for block
		DMibNamedAsMemberFunction static constexpr bool f_CanCommit();
		DMibNamedAsMemberFunction static bool f_CanProtect();
		DMibNamedAsMemberFunction static bool f_DeterministicSize();
		DMibNamedAsMemberFunction only_parameters_aliased static void f_Protect(void *_pMem, umint _Size, uaint _Protect);
		DMibFreshStorage DMibNamedAsMemberFunction only_parameters_aliased malloc_like static auto f_AllocWithSizeDebug
			(
				umint &_Size
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibFreshStorage DMibNamedAsMemberFunction only_parameters_aliased malloc_like static auto f_AllocDebug
			(
				umint _Size
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibFreshStorage DMibNamedAsMemberFunction only_parameters_aliased malloc_like static auto f_AllocAlignedWithSizeDebug
			(
				umint &_Size
				, umint _Alignment
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibFreshStorage DMibNamedAsMemberFunction only_parameters_aliased malloc_like static auto f_AllocAlignedDebug
			(
				umint _Size
				, umint _Alignment
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibFreshStorage DMibNamedAsMemberFunction only_parameters_aliased malloc_like static void *f_AllocWithSize
			(
				umint &_Size
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		DMibFreshStorage DMibNamedAsMemberFunction only_parameters_aliased malloc_like static void *f_Alloc
			(
				umint _Size
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		DMibNamedAsMemberFunction only_parameters_aliased DMibFreshStorage static auto f_AllocSafeWithSize
			(
				umint &_Size
				, umint _Alignment
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> CAutoDestroy
		;
		DMibNamedAsMemberFunction only_parameters_aliased DMibFreshStorage static CAutoDestroy f_AllocSafe
			(
				umint _Size
				, umint _Alignment
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		DMibNamedAsMemberFunction static CAutoDestroy f_MakeSafe(void *_pMemory, umint _Size);
		DMibFreshStorage DMibNamedAsMemberFunction only_parameters_aliased malloc_like static auto f_AllocAlignedWithSize
			(
				umint &_Size
				, umint _Alignment
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibFreshStorage DMibNamedAsMemberFunction only_parameters_aliased malloc_like static auto f_AllocAligned
			(
				umint _Size
				, umint _Alignment
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibNamedAsMemberFunction only_parameters_aliased static void f_AllocBatch
			(
				umint _Size
				, umint _Alignment
				, DMibRunsGivenFunctionInPlace NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const &_fFunctor
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		DMibNamedAsMemberFunction only_parameters_aliased static void f_AllocBatchDebug
			(
				umint _Size
				, umint _Alignment
				, DMibRunsGivenFunctionInPlace NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const &_fFunctor
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		DMibNamedAsMemberFunction only_parameters_aliased malloc_like static auto f_Realloc
			(
				void *_pMem
				, umint &_Size
				, umint _OldSize
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibNamedAsMemberFunction only_parameters_aliased malloc_like static auto f_ReallocDebug
			(
				void *_pMem
				, umint &_Size
				, umint _OldSize
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibNamedAsMemberFunction only_parameters_aliased static void *f_Resize
			(
				void *_pMem
				, umint &_Size
				, umint _OldSize
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		DMibNamedAsMemberFunction only_parameters_aliased static auto f_ResizeDebug
			(
				void *_pMem
				, umint &_Size
				, umint _OldSize
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibNamedAsMemberFunction only_parameters_aliased static void f_Commit(void *_pMem, umint _Size);
		DMibNamedAsMemberFunction only_parameters_aliased static void f_Decommit(void *_pMem, umint _Size);
		DMibNamedAsMemberFunction only_parameters_aliased static void f_Free(void *_pBlock, umint _Size);
		DMibNamedAsMemberFunction only_parameters_aliased static void f_FreeNoSize(void *_pBlock);

		static constexpr bool mc_bIsDefault = true;
		static constexpr aint mc_Reporting = true;
		static constexpr aint mc_CanBeStatic = false;
		static constexpr bool mc_bMethodsStatic = true;
	};

	struct CAllocator_NonTrackedHeap : public CAllocator_Base
	{
		using CAutoDestroy = TCAllocator_AutoDestroyStatic<CAllocator_NonTrackedHeap>;

		constexpr bool operator == (CAllocator_NonTrackedHeap const &_Right) const noexcept;
		constexpr auto operator <=> (CAllocator_NonTrackedHeap const &_Right) const noexcept;

		DMibNamedAsMemberFunction static bool f_IsStatic(void const *_pBlock);
		DMibNamedAsMemberFunction static bool f_OnlyOneAlloc();
		DMibNamedAsMemberFunction static umint f_StaticAddresses();
		DMibNamedAsMemberFunction static umint f_GranularityAlloc(bool _bLargePages = false);
		DMibNamedAsMemberFunction static umint f_GranularityCommit(bool _bLargePages = false);
		DMibNamedAsMemberFunction static umint f_GranularityProtect(bool _bLargePages = false);
		DMibNamedAsMemberFunction only_parameters_aliased static umint f_Size(void *_pBlock);
		DMibNamedAsMemberFunction only_parameters_aliased static umint f_TrySize(void *_pBlock);
		DMibNamedAsMemberFunction static umint f_SizePadded(umint _Size);
		DMibNamedAsMemberFunction static fp32 f_Overhead(void const *_pBlock);
		DMibNamedAsMemberFunction static constexpr bool f_CanCommit();
		DMibNamedAsMemberFunction static bool f_CanProtect();
		DMibNamedAsMemberFunction static bool f_DeterministicSize();
		DMibNamedAsMemberFunction only_parameters_aliased static void f_Protect(void *_pMem, umint _Size, uaint _Protect);
		DMibFreshStorage DMibNamedAsMemberFunction only_parameters_aliased malloc_like static auto f_AllocWithSizeDebug
			(
				umint &_Size
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibFreshStorage DMibNamedAsMemberFunction only_parameters_aliased malloc_like static auto f_AllocDebug
			(
				umint _Size
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibFreshStorage DMibNamedAsMemberFunction only_parameters_aliased malloc_like static auto f_AllocAlignedWithSizeDebug
			(
				umint &_Size
				, umint _Alignment
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibFreshStorage DMibNamedAsMemberFunction only_parameters_aliased malloc_like static auto f_AllocAlignedDebug
			(
				umint _Size
				, umint _Alignment
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibFreshStorage DMibNamedAsMemberFunction only_parameters_aliased malloc_like static void *f_AllocWithSize
			(
				umint &_Size
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		DMibFreshStorage DMibNamedAsMemberFunction only_parameters_aliased malloc_like static void *f_Alloc
			(
				umint _Size
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		DMibFreshStorage DMibNamedAsMemberFunction only_parameters_aliased malloc_like static auto f_AllocAlignedWithSize
			(
				umint &_Size
				, umint _Alignment
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibFreshStorage DMibNamedAsMemberFunction only_parameters_aliased malloc_like static auto f_AllocAligned
			(
				umint _Size
				, umint _Alignment
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibNamedAsMemberFunction only_parameters_aliased DMibFreshStorage static auto f_AllocSafeWithSize
			(
				umint &_Size
				, umint _Alignment
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> CAutoDestroy
		;
		DMibNamedAsMemberFunction only_parameters_aliased DMibFreshStorage static CAutoDestroy f_AllocSafe
			(
				umint _Size
				, umint _Alignment
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		DMibNamedAsMemberFunction static CAutoDestroy f_MakeSafe(void *_pMemory, umint _Size);
		DMibNamedAsMemberFunction DMibUnverified only_parameters_aliased static void f_AllocBatch
			(
				umint _Size
				, umint _Alignment
				, DMibRunsGivenFunctionInPlace NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const &_fFunctor
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		DMibNamedAsMemberFunction DMibUnverified only_parameters_aliased static void f_AllocBatchDebug
			(
				umint _Size
				, umint _Alignment
				, DMibRunsGivenFunctionInPlace NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const &_fFunctor
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		DMibNamedAsMemberFunction only_parameters_aliased malloc_like static auto f_Realloc
			(
				void *_pMem
				, umint &_Size
				, umint _OldSize
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibNamedAsMemberFunction only_parameters_aliased malloc_like static auto f_ReallocDebug
			(
				void *_pMem
				, umint &_Size
				, umint _OldSize
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibNamedAsMemberFunction only_parameters_aliased static void *f_Resize
			(
				void *_pMem
				, umint &_Size
				, umint _OldSize
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		DMibNamedAsMemberFunction only_parameters_aliased static auto f_ResizeDebug
			(
				void *_pMem
				, umint &_Size
				, umint _OldSize
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibNamedAsMemberFunction only_parameters_aliased static void f_Commit(void *_pMem, umint _Size);
		DMibNamedAsMemberFunction only_parameters_aliased static void f_Decommit(void *_pMem, umint _Size);
		DMibNamedAsMemberFunction only_parameters_aliased static void f_Free(void *_pBlock, umint _Size);
		DMibNamedAsMemberFunction only_parameters_aliased static void f_FreeNoSize(void *_pBlock);

		static constexpr aint mc_Reporting = false;
		static constexpr aint mc_CanBeStatic = false;
		static constexpr bool mc_bMethodsStatic = true;
	};

	struct CAllocator_HeapNoDelete : public CAllocator_Heap
	{
		static constexpr bool mc_bIsDefault = false;
	};

	template <umint t_AllocSize>
	struct TCAllocator_Placement : public CAllocator_Base
	{
		using CAutoDestroy = TCAllocator_AutoDestroyStatic<TCAllocator_Placement>;

		TCAllocator_Placement(void *_pPointer);
		TCAllocator_Placement(TCAllocator_Placement const &_Other) = delete;
		TCAllocator_Placement(TCAllocator_Placement &&_Other) noexcept;
		TCAllocator_Placement &operator = (TCAllocator_Placement const &_Other) = delete;
		TCAllocator_Placement &operator = (TCAllocator_Placement &&_Other) noexcept;
		constexpr bool operator == (TCAllocator_Placement const &_Right) const noexcept;
		constexpr auto operator <=> (TCAllocator_Placement const &_Right) const noexcept;

		DMibNamedAsMemberFunction static bool f_IsStatic(void const *_pBlock);
		DMibNamedAsMemberFunction static bool f_OnlyOneAlloc();
		DMibNamedAsMemberFunction static umint f_StaticAddresses();
		DMibNamedAsMemberFunction static umint f_GranularityAlloc(bool _bLargePages = false);
		DMibNamedAsMemberFunction static umint f_GranularityCommit(bool _bLargePages = false);
		DMibNamedAsMemberFunction static umint f_GranularityProtect(bool _bLargePages = false);
		DMibNamedAsMemberFunction only_parameters_aliased static umint f_Size(void *_pBlock);
		DMibNamedAsMemberFunction only_parameters_aliased static umint f_TrySize(void *_pBlock);
		DMibNamedAsMemberFunction static umint f_SizePadded(umint _Size);
		DMibNamedAsMemberFunction static fp32 f_Overhead(void const *_pBlock);
		DMibNamedAsMemberFunction static constexpr bool f_CanCommit();
		DMibNamedAsMemberFunction static bool f_CanProtect();
		DMibNamedAsMemberFunction static bool f_DeterministicSize();
		DMibNamedAsMemberFunction only_parameters_aliased static void f_Protect(void *_pMem, umint _Size, uaint _Protect);
		DMibFreshStorage only_parameters_aliased malloc_like auto f_AllocWithSizeDebug
			(
				umint &_Size
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibFreshStorage only_parameters_aliased malloc_like auto f_AllocDebug
			(
				umint _Size
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibFreshStorage only_parameters_aliased malloc_like void *f_AllocWithSize(umint &_Size, EAllocationFlag _AllocFlags = EAllocationFlag_None, ENumaNode _NumaNode = ENumaNode_Default);
		DMibFreshStorage only_parameters_aliased malloc_like void *f_Alloc(umint _Size, EAllocationFlag _AllocFlags = EAllocationFlag_None, ENumaNode _NumaNode = ENumaNode_Default);
		DMibFreshStorage only_parameters_aliased malloc_like auto f_AllocAlignedWithSize
			(
				umint &_Size
				, umint _Alignment
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibFreshStorage only_parameters_aliased malloc_like void *f_AllocAligned
			(
				umint _Size
				, umint _Alignment
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		only_parameters_aliased DMibFreshStorage CAutoDestroy f_AllocSafeWithSize
			(
				umint &_Size
				, umint _Alignment
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		only_parameters_aliased DMibFreshStorage CAutoDestroy f_AllocSafe
			(
				umint _Size
				, umint _Alignment
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		CAutoDestroy f_MakeSafe(void *_pMemory, umint _Size);
		only_parameters_aliased void f_AllocBatch
			(
				umint _Size
				, umint _Alignment
				, DMibRunsGivenFunctionInPlace NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const &_fFunctor
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		only_parameters_aliased void f_AllocBatchDebug
			(
				umint _Size
				, umint _Alignment
				, DMibRunsGivenFunctionInPlace NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const &_fFunctor
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		DMibNamedAsMemberFunction only_parameters_aliased malloc_like static auto f_Realloc
			(
				void *_pMem
				, umint &_Size
				, umint _OldSize
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibNamedAsMemberFunction only_parameters_aliased malloc_like static auto f_ReallocDebug
			(
				void *_pMem
				, umint &_Size
				, umint _OldSize
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibNamedAsMemberFunction only_parameters_aliased static void *f_Resize
			(
				void *_pMem
				, umint &_Size
				, umint _OldSize
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		DMibNamedAsMemberFunction only_parameters_aliased static auto f_ResizeDebug
			(
				void *_pMem
				, umint &_Size
				, umint _OldSize
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibNamedAsMemberFunction only_parameters_aliased static void f_Commit(void *_pMem, umint _Size);
		DMibNamedAsMemberFunction only_parameters_aliased static void f_Decommit(void *_pMem, umint _Size);
		DMibNamedAsMemberFunction only_parameters_aliased static void f_Free(void *_pBlock, umint _Size);
		DMibNamedAsMemberFunction only_parameters_aliased static void f_FreeNoSize(void *_pBlock);

		static constexpr aint mc_Reporting = false;
		static constexpr aint mc_CanBeStatic = false;
		static constexpr bool mc_bMethodsStatic = false;

	private:
		void fp_DoCheck(umint _Size);

		void *mp_pPointer;
#ifdef DMibDebug
		bool mp_bPointerTaken;
#endif
	};
}

namespace NMib
{
	template <typename tf_CObjectType>
	static void fg_DeleteObject(NMemory::CAllocator_HeapNoDelete &_Allocator, DMibEndsArgument tf_CObjectType *_pObject);

	template <typename tf_CObjectType, typename tf_CAllocator>
	static void fg_DeleteObjectDefiniteType(NMemory::CAllocator_HeapNoDelete &_Allocator, DMibEndsArgument tf_CObjectType *_pObject);

	template <typename tf_CObjectType, typename tf_CAllocator>
	static void fg_DeleteObjectDefiniteType(NMemory::CAllocator_HeapNoDelete &_Allocator, DMibEndsArgument tf_CObjectType *_pObject, umint _Alignment);
}

namespace NMib::NMemory
{
	// Only support allocating one object
	template <umint t_StaticStorage, umint t_Alignment = gc_ConstantMax<umint, sizeof(void *), alignof(fp64)>, typename t_CFallbackAllocator = CAllocator_Heap>
	struct TCAllocator_Static : public t_CFallbackAllocator
	{
		using CAutoDestroy = TCAllocator_AutoDestroy<TCAllocator_Static>;

		TCAllocator_Static();
		TCAllocator_Static(TCAllocator_Static &&_Other);
		TCAllocator_Static(TCAllocator_Static const &_Other);
		TCAllocator_Static &operator = (TCAllocator_Static &&_Other);
		TCAllocator_Static &operator = (TCAllocator_Static const &_Other);
		constexpr bool operator == (TCAllocator_Static const &_Right) const noexcept;
		constexpr auto operator <=> (TCAllocator_Static const &_Right) const noexcept;

		bool f_IsStatic(void const *_pBlock) const;
		DMibNamedAsMemberFunction static bool f_OnlyOneAlloc();
		umint f_StaticAddresses();
		umint f_GranularityAlloc(bool _bLargePages = false);
		umint f_GranularityCommit(bool _bLargePages = false);
		umint f_GranularityProtect(bool _bLargePages = false);
		only_parameters_aliased umint f_Size(void *_pBlock);
		only_parameters_aliased umint f_TrySize(void *_pBlock);
		umint f_SizePadded(umint _Size);
		fp32 f_Overhead(void const *_pBlock); // Number of bytes overhead for block
		constexpr bool f_CanCommit();
		bool f_CanProtect();
		bool f_DeterministicSize();
		only_parameters_aliased void f_Protect(void *_pMem, umint _Size, uaint _Protect);
		DMibFreshStorage only_parameters_aliased malloc_like auto f_AllocWithSizeDebug
			(
				umint &_Size
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibFreshStorage only_parameters_aliased malloc_like auto f_AllocDebug
			(
				umint _Size
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibFreshStorage only_parameters_aliased malloc_like void *f_AllocWithSize(umint &_Size, EAllocationFlag _AllocFlags = EAllocationFlag_None, ENumaNode _NumaNode = ENumaNode_Default);
		DMibFreshStorage only_parameters_aliased malloc_like void *f_Alloc(umint _Size, EAllocationFlag _AllocFlags = EAllocationFlag_None, ENumaNode _NumaNode = ENumaNode_Default);
		DMibFreshStorage only_parameters_aliased malloc_like auto f_AllocAlignedWithSize
			(
				umint &_Size
				, umint _Alignment
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibFreshStorage only_parameters_aliased malloc_like void *f_AllocAligned
			(
				umint _Size
				, umint _Alignment
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		only_parameters_aliased void f_AllocBatch
			(
				umint _Size
				, umint _Alignment
				, DMibRunsGivenFunctionInPlace NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const &_fFunctor
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		only_parameters_aliased void f_AllocBatchDebug
			(
				umint _Size
				, umint _Alignment
				, DMibRunsGivenFunctionInPlace NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const &_fFunctor
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		only_parameters_aliased malloc_like auto f_Realloc
			(
				void *_pMem
				, umint &_Size
				, umint _OldSize
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		only_parameters_aliased malloc_like auto f_ReallocDebug
			(
				void *_pMem
				, umint &_Size
				, umint _OldSize
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		only_parameters_aliased void *f_Resize(void *_pMem, umint &_Size, umint _OldSize, EAllocationFlag _AllocFlags = EAllocationFlag_None, ENumaNode _NumaNode = ENumaNode_Default);
		only_parameters_aliased auto f_ResizeDebug
			(
				void *_pMem
				, umint &_Size
				, umint _OldSize
				, DMibKeepsArgument ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		only_parameters_aliased void f_Commit(void *_pMem, umint _Size);
		only_parameters_aliased void f_Decommit(void *_pMem, umint _Size);
		only_parameters_aliased void f_Free(void *_pBlock, umint _Size);
		only_parameters_aliased void f_FreeNoSize(void *_pBlock);
		only_parameters_aliased DMibFreshStorage CAutoDestroy f_AllocSafeWithSize
			(
				umint &_Size
				, umint _Alignment
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		only_parameters_aliased DMibFreshStorage CAutoDestroy f_AllocSafe
			(
				umint _Size
				, umint _Alignment
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		CAutoDestroy f_MakeSafe(void *_pMemory, umint _Size);

		static constexpr aint mc_CanBeStatic = true;
		static constexpr bool mc_bMethodsStatic = false;

	private:
		bool fp_IsStatic(void const *_pBlock) const;
		malloc_like void *fp_GetStatic();

		static constexpr umint mcp_StorageSize = (t_StaticStorage + t_Alignment - 1) & ~umint(t_Alignment - 1);

		alignas(t_Alignment) uint8 mp_Storage[mcp_StorageSize];
#if DMibEnableSafeCheck > 0
		bool mp_bAllocated = false;
#endif
	};

	template <typename t_CDeleterType, typename t_CFallbackAllocator = CAllocator_Heap>
	struct TCAllocator_FunctorDeleter : public t_CFallbackAllocator
	{
		TCAllocator_FunctorDeleter();
		TCAllocator_FunctorDeleter(TCAllocator_FunctorDeleter const &_Other);
		TCAllocator_FunctorDeleter(TCAllocator_FunctorDeleter &&_Other);
		template <typename tf_CParam0>
		TCAllocator_FunctorDeleter(tf_CParam0 &&_Param0);
		TCAllocator_FunctorDeleter &operator = (TCAllocator_FunctorDeleter const &_Other);
		TCAllocator_FunctorDeleter &operator = (TCAllocator_FunctorDeleter &&_Other);
		t_CDeleterType &f_GetDeleter();
		t_CDeleterType const &f_GetDeleter() const;

	private:
		t_CDeleterType mp_Deleter;
	};
}

namespace NMib
{
	template <typename tf_CObjectType, typename tf_CDeleterType, typename tf_CFallbackAllocator>
	static void fg_DeleteObject(NMemory::TCAllocator_FunctorDeleter<tf_CDeleterType, tf_CFallbackAllocator> &_Allocator, DMibEndsArgument tf_CObjectType *_pObject);

	template <typename tf_CObjectType, typename tf_CDeleterType, typename tf_CFallbackAllocator>
	static void fg_DeleteObjectDefiniteType(NMemory::TCAllocator_FunctorDeleter<tf_CDeleterType, tf_CFallbackAllocator> &_Allocator, DMibEndsArgument tf_CObjectType *_pObject);

	template <typename tf_CObjectType, typename tf_CDeleterType, typename tf_CFallbackAllocator>
	static void fg_DeleteObjectDefiniteType
		(
			NMemory::TCAllocator_FunctorDeleter<tf_CDeleterType, tf_CFallbackAllocator> &_Allocator
			, DMibEndsArgument tf_CObjectType *_pObject
			, umint _Alignment
		)
	;
}
