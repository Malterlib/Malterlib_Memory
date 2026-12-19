// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <Mib/Core/Core>

namespace NMib::NMemory
{
	///
	/// CAllocator_Virtual
	///

	constexpr bool CAllocator_Virtual::operator == (CAllocator_Virtual const &_Right) const noexcept
	{
		return true;
	}

	constexpr auto CAllocator_Virtual::operator <=> (CAllocator_Virtual const &_Right) const noexcept
	{
		return COrdering_Strong::equal;
	}

	inline_small bool CAllocator_Virtual::f_OnlyOneAlloc()
	{
		return false;
	}

	inline_small bool CAllocator_Virtual::f_IsStatic(void const *_pBlock)
	{
		return false;
	}

	inline_small umint CAllocator_Virtual::f_StaticAddresses()
	{
		return 1;
	}

	inline_small umint CAllocator_Virtual::f_GranularityAlloc(bool _bLargePages)
	{
		return NSys::fg_Mem_VirtualGranularityAlloc(_bLargePages);
	}

	inline_small umint CAllocator_Virtual::f_GranularityCommit(bool _bLargePages)
	{
		return NSys::fg_Mem_VirtualGranularityCommit(_bLargePages);
	}

	inline_small umint CAllocator_Virtual::f_GranularityProtect(bool _bLargePages)
	{
		return NSys::fg_Mem_VirtualGranularityProtect(_bLargePages);
	}

	constexpr inline_small bool CAllocator_Virtual::f_CanCommit()
	{
		return NSys::fg_Mem_VirtualCanCommit();
	}

	inline_small bool CAllocator_Virtual::f_CanProtect()
	{
		return NSys::fg_Mem_VirtualCanProtect();
	}

	inline_small bool CAllocator_Virtual::f_DeterministicSize()
	{
		return true;
	}

	inline_small void CAllocator_Virtual::f_Protect(void *_pMem, umint _Size, uaint _Protect)
	{
		DMibMemoryGoingToReportScope(ms_HeapName, true);
		NSys::fg_Mem_VirtualProtect(_pMem, _Size, _Protect);
		DMibMemoryReportProtect(ms_HeapName, ms_HeapName, _pMem, _Size, _Protect);
	}

	inline_small void *CAllocator_Virtual::f_AllocWithSize(umint &_Size, EAllocationFlag _AllocFlags, ENumaNode _NumaNode)
	{
		DMibMemoryGoingToReportScope(ms_HeapName, true);
		DMibMemoryReportSaveVar(RequestedSize, _Size);
		void *pRet = NSys::fg_Mem_VirtualAlloc(_Size, _AllocFlags, _NumaNode);
		DMibMemoryReportAlloc(ms_HeapName, ms_HeapName, pRet, 0, RequestedSize, _Size, f_Overhead(pRet), nullptr);
		return pRet;
	}

	inline_small void *CAllocator_Virtual::f_AllocAlignedWithSize(umint &_Size, umint _Alignment, EAllocationFlag _AllocFlags, ENumaNode _NumaNode)
	{
		DMibMemoryGoingToReportScope(ms_HeapName, true);
		DMibMemoryReportSaveVar(RequestedSize, _Size);
		void *pRet = NSys::fg_Mem_VirtualAlloc(_Size, _AllocFlags, _NumaNode, _Alignment);
		DMibMemoryReportAlloc(ms_HeapName, ms_HeapName, pRet, 0, RequestedSize, _Size, f_Overhead(pRet), nullptr);
		return pRet;
	}

	inline_small void *CAllocator_Virtual::f_Alloc(umint _Size, EAllocationFlag _AllocFlags, ENumaNode _NumaNode)
	{
		return f_AllocWithSize(_Size, _AllocFlags, _NumaNode);
	}

	inline_small void *CAllocator_Virtual::f_AllocAligned(umint _Size, umint _Alignment, EAllocationFlag _AllocFlags, ENumaNode _NumaNode)
	{
		return f_AllocAlignedWithSize(_Size, _Alignment, _AllocFlags, _NumaNode);
	}

	inline_small void CAllocator_Virtual::f_AllocBatch
		(
			umint _Size
			, umint _Alignment
			, DMibRunsGivenFunctionInPlace NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const &_fFunctor
			, EAllocationFlag _AllocFlags
			, ENumaNode _NumaNode
		)
	{
		while (true)
		{
			umint Size = _Size;
			void *pMem = f_AllocAlignedWithSize(Size, _Alignment);
			if (!_fFunctor(pMem, Size))
				break;
		}
	}

	inline_small void CAllocator_Virtual::f_AllocBatchDebug
		(
			umint _Size
			, umint _Alignment
			, DMibRunsGivenFunctionInPlace NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const &_fFunctor
			, ch8 const *_pFile
			, aint _Line
			, EHeapDebugFlag _Flags
			, EAllocationFlag _AllocFlags
			, ENumaNode _NumaNode
		)
	{
		return f_AllocBatch(_Size, _Alignment, _fFunctor, _AllocFlags, _NumaNode);
	}

	inline_small void *CAllocator_Virtual::f_AllocWithSizeDebug(umint &_Size, ch8 const *_pFile, aint _Line, EHeapDebugFlag _Flags, EAllocationFlag _AllocFlags, ENumaNode _NumaNode)
	{
		DMibMemoryGoingToReportScope(ms_HeapName, true);
		DMibMemoryReportSaveVar(RequestedSize, _Size);
		void *pRet = NSys::fg_Mem_VirtualAlloc(_Size, _AllocFlags, _NumaNode);
		DMibMemoryReportAlloc(ms_HeapName, ms_HeapName, pRet, 0, RequestedSize, _Size, f_Overhead(pRet), nullptr);
		return pRet;
	}

	inline_small auto CAllocator_Virtual::f_AllocAlignedWithSizeDebug
		(
			umint &_Size
			, umint _Alignment
			, ch8 const *_pFile
			, aint _Line
			, EHeapDebugFlag _Flags
			, EAllocationFlag _AllocFlags
			, ENumaNode _NumaNode
		)
		-> void *
	{
		DMibMemoryGoingToReportScope(ms_HeapName, true);
		DMibMemoryReportSaveVar(RequestedSize, _Size);
		void *pRet = NSys::fg_Mem_VirtualAlloc(_Size, _AllocFlags, _NumaNode, _Alignment);
		DMibMemoryReportAlloc(ms_HeapName, ms_HeapName, pRet, 0, RequestedSize, _Size, f_Overhead(pRet), nullptr);
		return pRet;
	}

	inline_small void *CAllocator_Virtual::f_AllocDebug(umint _Size, ch8 const *_pFile, aint _Line, EHeapDebugFlag _Flags, EAllocationFlag _AllocFlags, ENumaNode _NumaNode)
	{
		return f_AllocWithSizeDebug(_Size, _pFile, _Line, _Flags, _AllocFlags, _NumaNode);
	}

	inline_small auto CAllocator_Virtual::f_AllocAlignedDebug
		(
			umint _Size
			, umint _Alignment
			, ch8 const *_pFile
			, aint _Line
			, EHeapDebugFlag _Flags
			, EAllocationFlag _AllocFlags
			, ENumaNode _NumaNode
		)
		-> void *
	{
		return f_AllocAlignedWithSizeDebug(_Size, _Alignment, _pFile, _Line, _Flags, _AllocFlags, _NumaNode);
	}

	inline_small void *CAllocator_Virtual::f_Realloc(void *_pMem, umint &_Size, umint _OldSize, EAllocationFlag _AllocFlags, ENumaNode _NumaNode)
	{
		DMibMemoryGoingToReportScope(ms_HeapName, true);
		DMibMemoryReportSaveVar(RequestedSize, _Size);
		void *pRet = NSys::fg_Mem_VirtualRealloc(_pMem, _Size, _OldSize, _AllocFlags, _NumaNode);
		DMibMemoryReportRealloc(ms_HeapName, ms_HeapName, _pMem, _OldSize, nullptr, pRet, 0, RequestedSize, _Size, f_Overhead(pRet), nullptr);
		return pRet;
	}

	inline_small auto CAllocator_Virtual::f_ReallocDebug
		(
			void *_pMem
			, umint &_Size
			, umint _OldSize
			, ch8 const *_pFile
			, aint _Line
			, EHeapDebugFlag _Flags
			, EAllocationFlag _AllocFlags
			, ENumaNode _NumaNode
		)
		-> void *
	{
		DMibMemoryGoingToReportScope(ms_HeapName, true);
		DMibMemoryReportSaveVar(RequestedSize, _Size);
		void *pRet = NSys::fg_Mem_VirtualRealloc(_pMem, _Size, _OldSize, _AllocFlags, _NumaNode);
		DMibMemoryReportRealloc(ms_HeapName, ms_HeapName, _pMem, _OldSize, nullptr, pRet, 0, RequestedSize, _Size, f_Overhead(pRet), nullptr);
		return pRet;
	}

	inline_small void *CAllocator_Virtual::f_Resize(void *_pMem, umint &_Size, umint _OldSize, EAllocationFlag _AllocFlags, ENumaNode _NumaNode)
	{
		DMibMemoryGoingToReportScope(ms_HeapName, true);
		DMibMemoryReportSaveVar(RequestedSize, _Size);
		void *pRet = NSys::fg_Mem_VirtualResize(_pMem, _Size, _OldSize, _AllocFlags, _NumaNode);
		DMibMemoryReportResize(ms_HeapName, ms_HeapName, _pMem, _OldSize, nullptr, pRet, 0, RequestedSize, _Size, f_Overhead(pRet), nullptr);
		return pRet;
	}

	inline_small auto CAllocator_Virtual::f_ResizeDebug
		(
			void *_pMem
			, umint &_Size
			, umint _OldSize
			, ch8 const *_pFile
			, aint _Line
			, EHeapDebugFlag _Flags
			, EAllocationFlag _AllocFlags
			, ENumaNode _NumaNode
		)
		-> void *
	{
		DMibMemoryGoingToReportScope(ms_HeapName, true);
		DMibMemoryReportSaveVar(RequestedSize, _Size);
		void *pRet = NSys::fg_Mem_VirtualResize(_pMem, _Size, _OldSize, _AllocFlags, _NumaNode);
		DMibMemoryReportResize(ms_HeapName, ms_HeapName, _pMem, _OldSize, nullptr, pRet, 0, RequestedSize, _Size, f_Overhead(pRet), nullptr);
		return pRet;
	}

	inline_small void CAllocator_Virtual::f_Commit(void *_pMem, umint _Size)
	{
		DMibMemoryGoingToReportScope(ms_HeapName, true);
		NSys::fg_Mem_VirtualCommit(_pMem, _Size);
		DMibMemoryReportCommit(ms_HeapName, ms_HeapName, _pMem, _Size);
	}

	inline_small void CAllocator_Virtual::f_Decommit(void *_pMem, umint _Size)
	{
		DMibMemoryGoingToReportScope(ms_HeapName, true);
		NSys::fg_Mem_VirtualDecommit(_pMem, _Size);
		DMibMemoryReportDecommit(ms_HeapName, ms_HeapName, _pMem, _Size);
	}

	inline_small void CAllocator_Virtual::f_Free(void *_pBlock, umint _Size)
	{
		DMibFastCheck(_Size != 0);
		DMibMemoryGoingToReportScope(ms_HeapName, true);
		NSys::fg_Mem_VirtualFree(_pBlock, _Size);
		DMibMemoryReportFree(ms_HeapName, ms_HeapName, _pBlock, _Size, nullptr);
	}

	inline_small void CAllocator_Virtual::f_FreeNoSize(void *_pBlock)
	{
		DMibMemoryGoingToReportScope(ms_HeapName, true);
		DMibMemoryReportSaveVar(Size, f_Size(_pBlock));
		NSys::fg_Mem_VirtualFree(_pBlock, 0);
		DMibMemoryReportFree(ms_HeapName, ms_HeapName, _pBlock, Size, nullptr);
	}

	inline_small umint CAllocator_Virtual::f_Size(void const *_pBlock)
	{
		DMibMemoryGoingToReportScope(ms_HeapName, true);
		umint Ret = NSys::fg_Mem_VirtualSize(_pBlock);
		DMibMemoryReportGetSize(ms_HeapName, ms_HeapName, _pBlock, Ret, nullptr);
		return Ret;
	}

	inline_small umint CAllocator_Virtual::f_TrySize(void const *_pBlock)
	{
		DMibMemoryGoingToReportScope(ms_HeapName, true);
		umint Ret = NSys::fg_Mem_VirtualTrySize(_pBlock);
		DMibMemoryReportGetSize(ms_HeapName, ms_HeapName, _pBlock, Ret, nullptr);
		return Ret;
	}

	inline_small umint CAllocator_Virtual::f_SizePadded(umint _Size)
	{
		return fg_AlignUp(_Size, f_GranularityAlloc());
	}

	inline_small fp32 CAllocator_Virtual::f_Overhead(void const *_pBlock) // Number of bytes overhead for block
	{
		return NSys::fg_Mem_VirtualOverhead(_pBlock);
	}

	inline_small only_parameters_aliased auto CAllocator_Virtual::f_AllocSafeWithSize(umint &_Size, umint _Alignment, EAllocationFlag _AllocFlags, ENumaNode _NumaNode) -> CAutoDestroy
	{
		CAutoDestroy AutoDestroy;
		AutoDestroy.m_pMemory = f_AllocAlignedWithSize(_Size, _Alignment, _AllocFlags, _NumaNode);
		AutoDestroy.m_Size = _Size;

		return fg_Move(AutoDestroy);
	}

	inline_small only_parameters_aliased auto CAllocator_Virtual::f_AllocSafe(umint _Size, umint _Alignment, EAllocationFlag _AllocFlags, ENumaNode _NumaNode) -> CAutoDestroy
	{
		CAutoDestroy AutoDestroy;
		AutoDestroy.m_pMemory = f_AllocAligned(_Size, _Alignment, _AllocFlags, _NumaNode);
		AutoDestroy.m_Size = _Size;

		return fg_Move(AutoDestroy);
	}

	inline_small auto CAllocator_Virtual::f_MakeSafe(void *_pMemory, umint _Size) -> CAutoDestroy
	{
		return CAutoDestroy{_pMemory, _Size};
	}

	///
	/// CAllocator_VirtualNoCommit
	///

	constexpr inline_small bool CAllocator_VirtualNoCommit::f_CanCommit()
	{
		return 0;
	}

	inline_small bool CAllocator_VirtualNoCommit::f_CanProtect()
	{
		return 0;
	}

	inline_small void CAllocator_VirtualNoCommit::f_Commit(void *_pMem, umint _Size)
	{
		DMibFastCheck(false);
	}

	inline_small void CAllocator_VirtualNoCommit::f_Decommit(void *_pMem, umint _Size)
	{
		DMibFastCheck(false);
	}

	///
	/// CAllocator_VirtualNoTracking
	///
	constexpr auto CAllocator_VirtualNoTracking::operator <=> (CAllocator_VirtualNoTracking const &_Right) const noexcept
	{
		return COrdering_Strong::equal;
	}

	inline_small bool CAllocator_VirtualNoTracking::f_OnlyOneAlloc()
	{
		return false;
	}

	inline_small bool CAllocator_VirtualNoTracking::f_IsStatic(void const *_pBlock)
	{
		return false;
	}

	inline_small umint CAllocator_VirtualNoTracking::f_StaticAddresses()
	{
		return 1;
	}

	inline_small umint CAllocator_VirtualNoTracking::f_GranularityAlloc(bool _bLargePages)
	{
		return NSys::fg_Mem_VirtualGranularityAlloc(_bLargePages);
	}

	inline_small umint CAllocator_VirtualNoTracking::f_GranularityCommit(bool _bLargePages)
	{
		return NSys::fg_Mem_VirtualGranularityCommit(_bLargePages);
	}

	inline_small umint CAllocator_VirtualNoTracking::f_GranularityProtect(bool _bLargePages)
	{
		return NSys::fg_Mem_VirtualGranularityProtect(_bLargePages);
	}

	constexpr inline_small bool CAllocator_VirtualNoTracking::f_CanCommit()
	{
		return NSys::fg_Mem_VirtualCanCommit();
	}

	inline_small bool CAllocator_VirtualNoTracking::f_CanProtect()
	{
		return NSys::fg_Mem_VirtualCanProtect();
	}

	inline_small bool CAllocator_VirtualNoTracking::f_DeterministicSize()
	{
		return true;
	}

	inline_small void CAllocator_VirtualNoTracking::f_Protect(void *_pMem, umint _Size, uaint _Protect)
	{
		return NSys::fg_Mem_VirtualProtect(_pMem, _Size, _Protect);
	}

	inline_small void *CAllocator_VirtualNoTracking::f_AllocWithSize(umint &_Size, EAllocationFlag _AllocFlags, ENumaNode _NumaNode)
	{
		return NSys::fg_Mem_VirtualAlloc(_Size, _AllocFlags, _NumaNode);
	}

	inline_small void *CAllocator_VirtualNoTracking::f_AllocAlignedWithSize(umint &_Size, umint _Alignment, EAllocationFlag _AllocFlags, ENumaNode _NumaNode)
	{
		return NSys::fg_Mem_VirtualAlloc(_Size, _AllocFlags, _NumaNode, _Alignment);
	}

	inline_small void *CAllocator_VirtualNoTracking::f_Alloc(umint _Size, EAllocationFlag _AllocFlags, ENumaNode _NumaNode)
	{
		return NSys::fg_Mem_VirtualAlloc(_Size, _AllocFlags, _NumaNode);
	}

	inline_small void *CAllocator_VirtualNoTracking::f_AllocAligned(umint _Size, umint _Alignment, EAllocationFlag _AllocFlags, ENumaNode _NumaNode)
	{
		return NSys::fg_Mem_VirtualAlloc(_Size, _AllocFlags, _NumaNode, _Alignment);
	}

	inline_small void CAllocator_VirtualNoTracking::f_AllocBatch
		(
			umint _Size
			, umint _Alignment
			, DMibRunsGivenFunctionInPlace NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const &_fFunctor
			, EAllocationFlag _AllocFlags
			, ENumaNode _NumaNode
		)
	{
		while (true)
		{
			umint Size = _Size;
			void *pMem = f_AllocAlignedWithSize(Size, _Alignment);
			if (!_fFunctor(pMem, Size))
				break;
		}
	}

	inline_small void CAllocator_VirtualNoTracking::f_AllocBatchDebug
		(
			umint _Size
			, umint _Alignment
			, DMibRunsGivenFunctionInPlace NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const &_fFunctor
			, ch8 const *_pFile
			, aint _Line
			, EHeapDebugFlag _Flags
			, EAllocationFlag _AllocFlags
			, ENumaNode _NumaNode
		)
	{
		return f_AllocBatch(_Size, _Alignment, _fFunctor, _AllocFlags, _NumaNode);
	}

	inline_small auto CAllocator_VirtualNoTracking::f_AllocWithSizeDebug(umint &_Size, ch8 const *_pFile, aint _Line, EHeapDebugFlag _Flags, EAllocationFlag _AllocFlags, ENumaNode _NumaNode)
		-> void *
	{
		return NSys::fg_Mem_VirtualAlloc(_Size, _AllocFlags, _NumaNode);
	}

	inline_small auto CAllocator_VirtualNoTracking::f_AllocAlignedWithSizeDebug
		(
			umint &_Size
			, umint _Alignment
			, ch8 const *_pFile
			, aint _Line
			, EHeapDebugFlag _Flags
			, EAllocationFlag _AllocFlags
			, ENumaNode _NumaNode
		)
		-> void *
	{
		return NSys::fg_Mem_VirtualAlloc(_Size, _AllocFlags, _NumaNode, _Alignment);
	}

	inline_small void *CAllocator_VirtualNoTracking::f_AllocDebug(umint _Size, ch8 const *_pFile, aint _Line, EHeapDebugFlag _Flags, EAllocationFlag _AllocFlags, ENumaNode _NumaNode)
	{
		return NSys::fg_Mem_VirtualAlloc(_Size, _AllocFlags, _NumaNode);
	}

	inline_small auto CAllocator_VirtualNoTracking::f_AllocAlignedDebug
		(
			umint _Size
			, umint _Alignment
			, ch8 const *_pFile
			, aint _Line
			, EHeapDebugFlag _Flags
			, EAllocationFlag _AllocFlags
			, ENumaNode _NumaNode
		)
		-> void *
	{
		return NSys::fg_Mem_VirtualAlloc(_Size, _AllocFlags, _NumaNode, _Alignment);
	}

	inline_small void *CAllocator_VirtualNoTracking::f_Realloc(void *_pMem, umint &_Size, umint _OldSize, EAllocationFlag _AllocFlags, ENumaNode _NumaNode)
	{
		return NSys::fg_Mem_VirtualRealloc(_pMem, _Size, _OldSize, _AllocFlags, _NumaNode);
	}

	inline_small auto CAllocator_VirtualNoTracking::f_ReallocDebug
		(
			void *_pMem
			, umint &_Size
			, umint _OldSize
			, ch8 const *_pFile
			, aint _Line
			, EHeapDebugFlag _Flags
			, EAllocationFlag _AllocFlags
			, ENumaNode _NumaNode
		)
		-> void *
	{
		return NSys::fg_Mem_VirtualRealloc(_pMem, _Size, _OldSize, _AllocFlags, _NumaNode);
	}

	inline_small void *CAllocator_VirtualNoTracking::f_Resize(void *_pMem, umint &_Size, umint _OldSize, EAllocationFlag _AllocFlags, ENumaNode _NumaNode)
	{
		return NSys::fg_Mem_VirtualResize(_pMem, _Size, _OldSize, _AllocFlags, _NumaNode);
	}

	inline_small auto CAllocator_VirtualNoTracking::f_ResizeDebug
		(
			void *_pMem
			, umint &_Size
			, umint _OldSize
			, ch8 const *_pFile
			, aint _Line
			, EHeapDebugFlag _Flags
			, EAllocationFlag _AllocFlags
			, ENumaNode _NumaNode
		)
		-> void *
	{
		return NSys::fg_Mem_VirtualResize(_pMem, _Size, _OldSize, _AllocFlags, _NumaNode);
	}

	inline_small void CAllocator_VirtualNoTracking::f_Commit(void *_pMem, umint _Size)
	{
		NSys::fg_Mem_VirtualCommit(_pMem, _Size);
	}

	inline_small void CAllocator_VirtualNoTracking::f_Decommit(void *_pMem, umint _Size)
	{
		NSys::fg_Mem_VirtualDecommit(_pMem, _Size);
	}

	inline_small void CAllocator_VirtualNoTracking::f_Free(void *_pBlock, umint _Size)
	{
		DMibFastCheck(_Size != 0);
		NSys::fg_Mem_VirtualFree(_pBlock, _Size);
	}

	inline_small void CAllocator_VirtualNoTracking::f_FreeNoSize(void *_pBlock)
	{
		NSys::fg_Mem_VirtualFree(_pBlock, 0);
	}

	inline_small umint CAllocator_VirtualNoTracking::f_Size(void const *_pBlock)
	{
		return NSys::fg_Mem_VirtualSize(_pBlock);
	}

	inline_small umint CAllocator_VirtualNoTracking::f_TrySize(void const *_pBlock)
	{
		return NSys::fg_Mem_VirtualTrySize(_pBlock);
	}

	inline_small umint CAllocator_VirtualNoTracking::f_SizePadded(umint _Size)
	{
		return fg_AlignUp(_Size, f_GranularityAlloc());
	}

	inline_small fp32 CAllocator_VirtualNoTracking::f_Overhead(void const *_pBlock) // Number of bytes overhead for block
	{
		return NSys::fg_Mem_VirtualOverhead(_pBlock);
	}

	inline_small only_parameters_aliased auto CAllocator_VirtualNoTracking::f_AllocSafeWithSize(umint &_Size, umint _Alignment, EAllocationFlag _AllocFlags, ENumaNode _NumaNode)
		-> CAutoDestroy
	{
		CAutoDestroy AutoDestroy;
		AutoDestroy.m_pMemory = f_AllocAlignedWithSize(_Size, _Alignment, _AllocFlags, _NumaNode);
		AutoDestroy.m_Size = _Size;

		return fg_Move(AutoDestroy);
	}

	inline_small only_parameters_aliased auto CAllocator_VirtualNoTracking::f_AllocSafe(umint _Size, umint _Alignment, EAllocationFlag _AllocFlags, ENumaNode _NumaNode) -> CAutoDestroy
	{
		CAutoDestroy AutoDestroy;
		AutoDestroy.m_pMemory = f_AllocAligned(_Size, _Alignment, _AllocFlags, _NumaNode);
		AutoDestroy.m_Size = _Size;

		return fg_Move(AutoDestroy);
	}

	inline_small auto CAllocator_VirtualNoTracking::f_MakeSafe(void *_pMemory, umint _Size) -> CAutoDestroy
	{
		return CAutoDestroy{_pMemory, _Size};
	}

	///
	/// CAllocator_VirtualNoTrackingNoCommit
	///

	constexpr inline_small bool CAllocator_VirtualNoTrackingNoCommit::f_CanCommit()
	{
		return 0;
	}

	inline_small bool CAllocator_VirtualNoTrackingNoCommit::f_CanProtect()
	{
		return 0;
	}

	inline_small void CAllocator_VirtualNoTrackingNoCommit::f_Commit(void *_pMem, umint _Size)
	{
		DMibFastCheck(false);
	}

	inline_small void CAllocator_VirtualNoTrackingNoCommit::f_Decommit(void *_pMem, umint _Size)
	{
		DMibFastCheck(false);
	}
}
