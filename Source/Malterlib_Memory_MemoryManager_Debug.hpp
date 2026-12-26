// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

#if defined(DCompiler_clang) && !defined(DPlatformFamily_Emscripten)
#	define DEnableVector
#endif

#ifdef DEnableVector
using CVec16Uint8 = uint8 __attribute__((ext_vector_type(16)));
using CVec16Bool = char __attribute__((ext_vector_type(16)));
using CVec2Uint64 = uint64 __attribute__((ext_vector_type(2)));
#endif

#ifdef DMibSanitizerEnabled_Address
#	include <sanitizer/asan_interface.h>
#endif

namespace NMib::NMemory
{
#ifdef DEnableVector
	inline_never static bool fg_CheckMemory(uint8 *_pMemory, uint8 _Value, umint _nBytes)
	{
		uint8 *pMemory = _pMemory;
		uint8 *pEnd = fg_AlignUp(pMemory, 16);
		while (pMemory < pEnd)
		{
			if (*pMemory != _Value)
				return true;
			++pMemory;
		}
		pMemory = pEnd;
		pEnd = fg_AlignDown(_pMemory + _nBytes, 16);

		CVec16Uint8 VecFill = {_Value, _Value, _Value, _Value, _Value, _Value, _Value, _Value, _Value, _Value, _Value, _Value, _Value, _Value, _Value, _Value};
		CVec16Uint8 *pVecStart = (CVec16Uint8 *)pMemory;
		CVec16Uint8 *pVecEnd = (CVec16Uint8 *)pEnd;

		CVec16Bool Differs = {0};

#	if 0
		CVec16Uint8 *pVecEnd4 = (CVec16Uint8 *)pEnd - 3;
		while (pVecStart < pVecEnd4)
		{
			Differs = Differs || (pVecStart[0] != VecFill);
			Differs = Differs || (pVecStart[1] != VecFill);
			Differs = Differs || (pVecStart[2] != VecFill);
			Differs = Differs || (pVecStart[3] != VecFill);
			pVecStart += 4;
		}
#	endif
		while (pVecStart < pVecEnd)
		{
			Differs = Differs || (*pVecStart != VecFill);
			++pVecStart;
		}

		if ((*((CVec2Uint64 *)&Differs))[0] || (*((CVec2Uint64 *)&Differs))[1])
			return true;

		pMemory = pEnd;
		pEnd = _pMemory + _nBytes;

		while (pMemory < pEnd)
		{
			if (*pMemory != _Value)
				return true;
			++pMemory;
		}
		return false;
	}
#else
	static bool fg_CheckMemory(uint8 *_pMemory, uint8 _Value, umint _nBytes)
	{
		return fg_MemCmpOne(_pMemory, _Value, _nBytes) != 0;
	}
#endif

	///
	/// Debug
	/// =====

	template <typename t_CParams, bool t_bException, typename t_COptions>
	template <typename ...tfp_CAllocator>
	TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::TCMemoryManagerDebug(tfp_CAllocator && ...p_Params)
		: CSuper(fg_Forward<tfp_CAllocator>(p_Params)...)
		, mp_ReportingLeaks
		(
			[this]() -> NThread::CThreadLocalInterface::CSafeAllocMemory
			{
				return {mp_ReportingLeaksPool.f_GetBlock(), sizeof(zbool)};
			}
			, [this](NThread::CThreadLocalInterface::CSafeAllocMemory const &_Memory) -> void
			{
				return mp_ReportingLeaksPool.f_ReturnBlock(_Memory.m_pMemory);
			}
			, [](zbool *_pParent, void *_pMemory, bool _bMove) -> zbool *
			{
				if (_pParent)
					return new(_pMemory) zbool(*_pParent);
				else
					return new(_pMemory) zbool();
			}
			, [this](zbool *_pParent)
			{
				mp_ReportingLeaksPool.f_Delete(_pParent);
			}
		)
	{
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::~TCMemoryManagerDebug()
	{
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_PrepareFork()
	{
		CSuper::f_PrepareFork();
		mp_ReportingLeaksPool.f_Lock();
		mp_ReportingLeaksPool.f_PrepareFork();
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_ForkedChild()
	{
		mp_ReportingLeaksPool.f_ForkedChild();
		mp_ReportingLeaksPool.f_Unlock();
		CSuper::f_ForkedChild();
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_ForkedParent()
	{
		mp_ReportingLeaksPool.f_ForkedParent();
		mp_ReportingLeaksPool.f_Unlock();
		CSuper::f_ForkedParent();
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_DestroyThreadLocals()
	{
		mp_ReportingLeaks.f_Destroy();
		CSuper::f_DestroyThreadLocals();
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::fp_EnumAllocations
		(
			NFunction::TCFunctionNoAlloc<void (uint8 *_pMemory, CPreBlock *_pPreAlloc, typename CParams::CNotifier::CAllocInfo &_AllocInfo)> const &_fFunctor
		)
	{
		if constexpr (!t_COptions::mc_bEnumeration)
			return;

		auto fReportAlloc = [&](typename CParams::CNotifier::CAllocInfo &_AllocInfo)
			{
				uint8 *pAddress = _AllocInfo.f_GetAddress();
				if
				(
					(t_COptions::mc_nPreGuardBytes + t_COptions::mc_nPostGuardBytes) != 0
					&& _AllocInfo.m_Size > sizeof(CPreBlock)
					&& ((CPreBlock *)pAddress)->m_Magic == 0x12b30ce0658a1ceaULL
				)
				{
					CPreBlock *pPreBlock = (CPreBlock *)(pAddress + ((CPreBlock *)pAddress)->m_Offset);
					_fFunctor(pAddress, pPreBlock, _AllocInfo);
				}
			}
		;
		CSuper::f_EnumArenas
			(
				[&](typename CParams::CNotifier::CArena *_pArena)
				{
					for (auto iAlloc = _pArena->m_Allocations.f_GetIterator(); iAlloc; ++iAlloc)
						fReportAlloc(*iAlloc);
				}
			)
		;
		CSuper::f_EnumHeaps
			(
				[&](typename CParams::CNotifier::CHeap *_pHeap)
				{
					for (auto iAlloc = _pHeap->m_Allocations.f_GetIterator(); iAlloc; ++iAlloc)
						fReportAlloc(*iAlloc);
				}
			)
		;
		CSuper::f_EnumGlobal
			(
				[&](typename CParams::CNotifier::CGlobal *_pGlobal)
				{
					for (auto iAlloc = _pGlobal->m_Allocations.f_GetIterator(); iAlloc; ++iAlloc)
						fReportAlloc(*iAlloc);
				}
			)
		;
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	bool TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_CheckAll(EMemoryManagerCheckFlag _Flags)
	{
		bool bError = false;
		fp_EnumAllocations
			(
				[&](uint8 *_pMemory, CPreBlock *_pPreBlock, CParams::CNotifier::CAllocInfo &_AllocInfo)
				{
					auto pAddress = (uint8 *)(_pPreBlock + 1);
					if (fsp_CheckGuard((uint8 *)pAddress, _Flags))
						bError = true;
				}
			)
		;

		if (this->f_CheckFree(_Flags))
			bError = true;

		return !bError;
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_EnumAllocations
		(
			DMibRunsGivenFunctionInPlace NFunction::TCFunctionNoAlloc
			<
				void
				(
					uint8 *_pMemory
					, umint _Size
					, CMibCodeAddress *_pStackTrace
					, umint _nStackTrace
					, DMibStaticStorage ch8 const *_pFile
					, uint32 _Line
					, EHeapDebugFlag _Flags
					, umint _ThreadID
					, umint _AllocID
				)
			>
			const &_fFunctor
		)
	{
		fp_EnumAllocations
			(
				[&](uint8 *_pMemory, CPreBlock *_pPreBlock, CParams::CNotifier::CAllocInfo &_AllocInfo)
				{
					auto pAddress = (uint8 *)(_pPreBlock + 1);
					_fFunctor
						(
							pAddress
							, _pPreBlock->m_Size
							, _AllocInfo.m_CallStack
							, _AllocInfo.m_nCallStack
							, _pPreBlock->m_pFile
							, _pPreBlock->m_Line
							, _pPreBlock->m_Flags
							, _pPreBlock->m_ThreadID
							, _AllocInfo.m_AllocID
						)
					;
				}
			)
		;
	}

	namespace NPrivate
	{
		auto fg_ReportLeak
			(
				uint8 *_pMemory
				, umint _Size
				, CMibCodeAddress *_pStackTrace
				, umint _nStackTrace
				, DMibStaticStorage ch8 const *_pFile
				, uint32 _Line
				, EHeapDebugFlag _Flags
				, umint _ThreadID
				, bool _bCanAllocateNonTracked
			)
			-> bool
		;
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void *TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_AllocWithSizeInline(umint &_Size)
	{
		return f_AllocWithSize(_Size);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void *TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_AllocWithSize(umint &_Size)
	{
		return f_AllocWithSizeDebug(_Size, nullptr, 0, EHeapDebugFlag_None);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void *TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_Alloc(umint _Size)
	{
		return f_AllocWithSizeDebug(_Size, nullptr, 0, EHeapDebugFlag_None);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	bool TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_ReportingLeaks()
	{
		auto *pReportingLeaks = mp_ReportingLeaks.f_TryGet();
		if (!pReportingLeaks)
		{
			if (!fg_GetSys()->f_InitDone() || fg_GetSys()->f_ThreadDestroyed())
				return false;
			return *mp_ReportingLeaks;
		}
		return *pReportingLeaks;
	};

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_ReportLeaks()
	{
		if constexpr (!t_COptions::mc_bTraceLeaks)
			return;

		this->f_GarbageCollect(true);

		struct CLocalAllocInfo
		{
			uint8 *m_pMemory;
			umint m_Size;
			CMibCodeAddress *m_pStackTrace;
			umint m_nStackTrace;
			DMibStaticStorage ch8 const *m_pFile = nullptr;
			uint32 m_Line;
			EHeapDebugFlag m_Flags;
			umint m_ThreadID;
		};

		NContainer::TCMapWithPool<umint, CLocalAllocInfo, NMib::CSort_Default, NMib::NMemory::CAllocator_VirtualNoTracking> Allocations;

		{
			*mp_ReportingLeaks = true;
			auto Cleanup = fg_OnScopeExit
				(
					[&]()
					{
						*mp_ReportingLeaks = false;
					}
				)
			;

			fp_EnumAllocations
				(
					[&](uint8 *_pMemory, CPreBlock *_pPreBlock, CParams::CNotifier::CAllocInfo &_AllocInfo)
					{
						[[maybe_unused]] bool bWasCreated = Allocations
							(
								_AllocInfo.m_AllocID
								, CLocalAllocInfo
								{
									(uint8 *)(_pPreBlock + 1)
									, _pPreBlock->m_Size
									, _AllocInfo.m_CallStack
									, _AllocInfo.m_nCallStack
									, _pPreBlock->m_pFile
									, _pPreBlock->m_Line
									, _pPreBlock->m_Flags
									, _pPreBlock->m_ThreadID
								}
							)
							.f_WasCreated()
						;
						DMibFastCheck(bWasCreated);
					}
				)
			;
		}

		[[maybe_unused]] bool bFoundLeak = false;

		for (auto &LeakInfo : Allocations)
		{
			[[maybe_unused]] bool bReported = NPrivate::fg_ReportLeak
				(
					LeakInfo.m_pMemory
					, LeakInfo.m_Size
					, LeakInfo.m_pStackTrace
					, LeakInfo.m_nStackTrace
					, LeakInfo.m_pFile
					, LeakInfo.m_Line
					, LeakInfo.m_Flags
					, LeakInfo.m_ThreadID
					, t_COptions::mc_bCanAllocateNonTracked
				)
			;

			if (!bReported)
				continue;

			bFoundLeak = true;

#if DMibConfig_RefCountDebugging && DMibConfig_RefCountLeakDebugging

			if (fg_AlignUp(LeakInfo.m_pMemory, alignof(umint)) != LeakInfo.m_pMemory)
				continue;

			auto const *pRefcountDebugCandidateEnd = (umint const *)fg_AlignDown(LeakInfo.m_pMemory + LeakInfo.m_Size, alignof(umint));

			for (auto const *pRefcountDebugCandidate = (umint const *)LeakInfo.m_pMemory; pRefcountDebugCandidate < pRefcountDebugCandidateEnd; ++pRefcountDebugCandidate)
			{
				if (*pRefcountDebugCandidate == NStorage::TCIntrusiveRefCount<NStorage::ESharedPointerOption_SupportWeakPointer>::ms_Magic)
				{
					auto *pRefCount = (NStorage::TCIntrusiveRefCount<NStorage::ESharedPointerOption_SupportWeakPointer> const *)
						((uint8 const *)pRefcountDebugCandidate - DMibPOffsetOf(NStorage::TCIntrusiveRefCount<NStorage::ESharedPointerOption_SupportWeakPointer>, m_Magic))
					;
					NSys::fg_DebugOutput(NMib::NStr::fg_Format<NMib::NStr::CStrNonTracked>("        Refcount: {}   Weak: {}\n\n", pRefCount->f_Get(), pRefCount->f_WeakGet()));
					continue;
				}

				if (*pRefcountDebugCandidate == NStorage::TCIntrusiveRefCount<NStorage::ESharedPointerOption_None>::ms_Magic)
				{
					auto *pRefCount = (NStorage::TCIntrusiveRefCount<NStorage::ESharedPointerOption_None> const *)
						((uint8 const *)pRefcountDebugCandidate - DMibPOffsetOf(NStorage::TCIntrusiveRefCount<NStorage::ESharedPointerOption_None>, m_Magic))
					;
					NSys::fg_DebugOutput(NMib::NStr::fg_Format<NMib::NStr::CStrNonTracked>("        Refcount: {}\n\n", pRefCount->f_Get()));
					continue;
				}

				if (*pRefcountDebugCandidate != NStorage::CRefCountDebug::ms_Magic)
					continue;

				auto *pRefcountDebug = (NStorage::CRefCountDebug const *)pRefcountDebugCandidate;
				umint iCallstack = 0;
				NSys::fg_DebugOutput(NMib::NStr::fg_Format<NMib::NStr::CStrNonTracked>("        Destroy location: 0b{nfb,sf0,sj64}\n\n", pRefcountDebug->m_DestroyLocation.f_Load()));

				if (pRefcountDebug->m_Callstacks.f_IsEmpty() && pRefcountDebug->m_WeakCallstacks.f_IsEmpty())
				{
					NSys::fg_DebugOutput(NMib::NStr::CStrNonTracked("        No reference callstacks\n\n"));
					continue;
				}

				for (auto &Callstack : pRefcountDebug->m_Callstacks)
				{
					NSys::fg_DebugOutput(NMib::NStr::fg_Format<NMib::NStr::CStrNonTracked>("        Reference callstack {}\n", iCallstack));
					Callstack.f_Trace(12);
					++iCallstack;
				}
				iCallstack = 0;
				for (auto &Callstack : pRefcountDebug->m_WeakCallstacks)
				{
					NSys::fg_DebugOutput(NMib::NStr::fg_Format<NMib::NStr::CStrNonTracked>("        Weak reference callstack {}\n", iCallstack));
					Callstack.f_Trace(12);
					++iCallstack;
				}
				NSys::fg_DebugOutput(NMib::NStr::CStrNonTracked("\n"));
			}
#endif
		}

		if constexpr (t_COptions::mc_bAssertOnMemoryLeak)
		{
			if (bFoundLeak)
				DMibPDebugBreak;
		}
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	inline_never void *TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_AllocWithSizeDebug(umint &_Size, DMibStaticStorage ch8 const *_pFile, uint32 _Line, EHeapDebugFlag _Flags)
	{
		DMibFastCheck(!f_ReportingLeaks());
		if constexpr ((t_COptions::mc_nPreGuardBytes + t_COptions::mc_nPostGuardBytes) != 0)
		{
			umint PreBytes = sizeof(CPreBlock);
			umint PostBytes = t_COptions::mc_nPostGuardBytes;
			umint GuardBytes = NPrivate::fg_AddAllocationSizeOrThrow(PreBytes, PostBytes);
			umint Size = NPrivate::fg_AlignAllocationSizeWithExtraOrThrow(_Size, GuardBytes, mcp_PreBlockAlignment);
			uint8 *pMemory = (uint8 *)CSuper::f_AllocAlignedWithSize(Size, mcp_PreBlockAlignment);

			umint RequestedSize = _Size;

			CPreBlock *pPreBlock = (CPreBlock *)(pMemory + PreBytes - sizeof(CPreBlock));

			pPreBlock->m_PreCheck = PreBytes;
			pPreBlock->m_PostCheck = PostBytes;
			pPreBlock->m_RequestedSize = RequestedSize;
			pPreBlock->m_Size = _Size;
			pPreBlock->m_Offset = PreBytes - sizeof(CPreBlock);
			pPreBlock->m_pFile = _pFile;
			pPreBlock->m_Line = _Line;
			pPreBlock->m_Flags = _Flags;
			pPreBlock->m_ThreadID = NSys::fg_Thread_GetCurrentUID();
			pPreBlock->m_Magic = 0x12b30ce0658a1ceaULL;
			DMibFastCheck(pPreBlock->m_Offset == 0 || pPreBlock->m_Offset >= (sizeof(pPreBlock->m_Magic) + sizeof(pPreBlock->m_Offset)));
			((CPreBlock *)pMemory)->m_Offset = pPreBlock->m_Offset;
			((CPreBlock *)pMemory)->m_Magic = pPreBlock->m_Magic;

			if constexpr (t_COptions::mc_nPreGuardBytes != 0)
				CParams::fs_FillGuard(pPreBlock->f_GetPreGuard(), t_COptions::mc_nPreGuardBytes);
			if constexpr (t_COptions::mc_bFillAllocated)
				CParams::fs_FillAllocated(pMemory + PreBytes, _Size);
			if (PostBytes)
				CParams::fs_FillGuard(pMemory + PreBytes + _Size, t_COptions::mc_nPostGuardBytes);

			return pMemory + PreBytes;
		}
		uint8 *pMemory = (uint8 *)CSuper::f_AllocWithSize(_Size);
		if constexpr (t_COptions::mc_bFillAllocated)
			CParams::fs_FillAllocated(pMemory, _Size);
		return pMemory;
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void *TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_AllocAlignedWithSize(umint &_Size, umint _Alignment)
	{
		return f_AllocAlignedWithSizeDebug(_Size, _Alignment, nullptr, 0, EHeapDebugFlag_None);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void *TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_AllocAligned(umint _Size, umint _Alignment)
	{
		return f_AllocAlignedWithSizeDebug(_Size, _Alignment, nullptr, 0, EHeapDebugFlag_None);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void *TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_AllocAlignedWithSizeInline(umint &_Size, umint _Alignment)
	{
		return f_AllocAlignedWithSizeDebug(_Size, _Alignment, nullptr, 0, EHeapDebugFlag_None);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_AllocBatch
		(
			umint _Size
			, umint _Alignment
			, DMibRunsGivenFunctionInPlace NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const &_fFunctor
		)
	{
		return f_AllocBatchDebug(_Size, _Alignment, _fFunctor, nullptr, 0, EHeapDebugFlag_None);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_AllocBatchDebug
		(
			umint _Size
			, umint _Alignment
			, DMibRunsGivenFunctionInPlace NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const &_fFunctor
			, DMibStaticStorage ch8 const *_pFile
			, uint32 _Line
			, EHeapDebugFlag _Flags
		)
	{
		DMibFastCheck(!f_ReportingLeaks());
		if constexpr ((t_COptions::mc_nPreGuardBytes + t_COptions::mc_nPostGuardBytes) != 0)
		{
			struct CFunctorOptions
			{
				DMibStaticStorage ch8 const *m_pFile = nullptr;
				uint32 m_Line;
				EHeapDebugFlag m_Flags;
				umint m_Alignment;
				umint m_RequestedSize;
				NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const *m_pFunctor;
			};

			CFunctorOptions Options;
			_Alignment = fg_Max(_Alignment, mcp_PreBlockAlignment);

			Options.m_pFile = _pFile;
			Options.m_Line = _Line;
			Options.m_Flags = _Flags;
			Options.m_pFunctor = &_fFunctor;
			Options.m_Alignment = _Alignment;
			Options.m_RequestedSize = _Size;

			umint PreBytes = NPrivate::fg_AlignAllocationSizeOrThrow(sizeof(CPreBlock) + (sizeof(((CPreBlock *)nullptr)->m_Magic) + sizeof(((CPreBlock *)nullptr)->m_Offset)), _Alignment);
			umint PostBytes = NPrivate::fg_AlignAllocationSizeOrThrow(t_COptions::mc_nPostGuardBytes, _Alignment);
			umint Size = NPrivate::fg_AlignAllocationSizeWithExtraOrThrow(_Size, NPrivate::fg_AddAllocationSizeOrThrow(PreBytes, PostBytes), _Alignment);

			CSuper::f_AllocBatch
				(
					Size
					, _Alignment
					, [&Options](void *_pAlloc, umint _Size)
					{
						umint PreBytes = NPrivate::fg_AlignAllocationSizeOrThrow
							(
								sizeof(CPreBlock) + (sizeof(((CPreBlock *)nullptr)->m_Magic) + sizeof(((CPreBlock *)nullptr)->m_Offset))
								, Options.m_Alignment
							)
						;
						umint PostBytes = NPrivate::fg_AlignAllocationSizeOrThrow(t_COptions::mc_nPostGuardBytes, Options.m_Alignment);
						uint8 *pMemory = (uint8 *)_pAlloc;

						umint RetSize = Options.m_RequestedSize;

						CPreBlock *pPreBlock = (CPreBlock *)(pMemory + PreBytes - sizeof(CPreBlock));

						pPreBlock->m_PreCheck = PreBytes;
						pPreBlock->m_PostCheck = PostBytes;
						pPreBlock->m_RequestedSize = Options.m_RequestedSize;
						pPreBlock->m_Size = Options.m_RequestedSize;
						pPreBlock->m_Offset = PreBytes - sizeof(CPreBlock);
						pPreBlock->m_pFile = Options.m_pFile;
						pPreBlock->m_Line = Options.m_Line;
						pPreBlock->m_Flags = Options.m_Flags;
						pPreBlock->m_ThreadID = NSys::fg_Thread_GetCurrentUID();
						pPreBlock->m_Magic = 0x12b30ce0658a1ceaULL;
						DMibFastCheck(pPreBlock->m_Offset == 0 || pPreBlock->m_Offset >= (sizeof(pPreBlock->m_Magic) + sizeof(pPreBlock->m_Offset)));
						((CPreBlock *)pMemory)->m_Offset = pPreBlock->m_Offset;
						((CPreBlock *)pMemory)->m_Magic = pPreBlock->m_Magic;

						if constexpr (t_COptions::mc_nPreGuardBytes != 0)
							CParams::fs_FillGuard(pPreBlock->f_GetPreGuard(), t_COptions::mc_nPreGuardBytes);
						if constexpr (t_COptions::mc_bFillAllocated != 0)
							CParams::fs_FillAllocated(pMemory + PreBytes, RetSize);
						if (PostBytes)
							CParams::fs_FillGuard(pMemory + PreBytes + RetSize, t_COptions::mc_nPostGuardBytes);

						return (*Options.m_pFunctor)(pMemory + PreBytes, RetSize);
					}
				)
			;

			return;
		}

		if constexpr (t_COptions::mc_bFillAllocated)
		{
			struct CFunctorOptions
			{
				NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const *m_pFunctor;
			};

			CFunctorOptions Options;

			Options.m_pFunctor = &_fFunctor;

			CSuper::f_AllocBatch
				(
					_Size
					, _Alignment
					, [&Options](void *_pAlloc, umint _Size)
					{
						uint8 *pMemory = (uint8 *)_pAlloc;
						CParams::fs_FillAllocated(pMemory, _Size);
						return (*Options.m_pFunctor)(pMemory, _Size);
					}
				)
			;

			return;
		}
		return CSuper::f_AllocBatch(_Size, _Alignment, _fFunctor);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	inline_never auto TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_AllocAlignedWithSizeDebug
		(
			umint &_Size
			, umint _Alignment
			, DMibStaticStorage ch8 const *_pFile
			, uint32 _Line
			, EHeapDebugFlag _Flags
		)
		-> void *
	{
		DMibFastCheck(!f_ReportingLeaks());
		if constexpr ((t_COptions::mc_nPreGuardBytes + t_COptions::mc_nPostGuardBytes) != 0)
		{
			umint Alignment = fg_Max(_Alignment, mcp_PreBlockAlignment);
			umint PreBytes = NPrivate::fg_AlignAllocationSizeOrThrow(sizeof(CPreBlock) + (sizeof(((CPreBlock *)nullptr)->m_Magic) + sizeof(((CPreBlock *)nullptr)->m_Offset)), Alignment);
			umint PostBytes = NPrivate::fg_AlignAllocationSizeOrThrow(t_COptions::mc_nPostGuardBytes, Alignment);
			umint Size = NPrivate::fg_AlignAllocationSizeWithExtraOrThrow(_Size, NPrivate::fg_AddAllocationSizeOrThrow(PreBytes, PostBytes), mcp_PreBlockAlignment);
			uint8 *pMemory = (uint8 *)CSuper::f_AllocAlignedWithSize(Size, Alignment);

			umint RequestedSize = NPrivate::fg_AlignAllocationSizeOrThrow(_Size, _Alignment);

			CPreBlock *pPreBlock = (CPreBlock *)(pMemory + PreBytes - sizeof(CPreBlock));

			pPreBlock->m_PreCheck = PreBytes;
			pPreBlock->m_PostCheck = PostBytes;
			pPreBlock->m_RequestedSize = RequestedSize;
			pPreBlock->m_Size = _Size;
			pPreBlock->m_Offset = PreBytes - sizeof(CPreBlock);
			pPreBlock->m_pFile = _pFile;
			pPreBlock->m_Line = _Line;
			pPreBlock->m_Flags = _Flags;
			pPreBlock->m_ThreadID = NSys::fg_Thread_GetCurrentUID();
			pPreBlock->m_Magic = 0x12b30ce0658a1ceaULL;
			DMibFastCheck(pPreBlock->m_Offset == 0 || pPreBlock->m_Offset >= (sizeof(pPreBlock->m_Magic) + sizeof(pPreBlock->m_Offset)));
			((CPreBlock *)pMemory)->m_Offset = pPreBlock->m_Offset;
			((CPreBlock *)pMemory)->m_Magic = pPreBlock->m_Magic;

			if constexpr (t_COptions::mc_nPreGuardBytes != 0)
				CParams::fs_FillGuard(pPreBlock->f_GetPreGuard(), t_COptions::mc_nPreGuardBytes);
			if constexpr (t_COptions::mc_bFillAllocated)
				CParams::fs_FillAllocated(pMemory + PreBytes, _Size);
			if (PostBytes)
				CParams::fs_FillGuard(pMemory + PreBytes + _Size, t_COptions::mc_nPostGuardBytes);

			return pMemory + PreBytes;
		}
		uint8 *pMemory = (uint8 *)CSuper::f_AllocAlignedWithSize(_Size, _Alignment);
		if constexpr (t_COptions::mc_bFillAllocated)
			CParams::fs_FillAllocated(pMemory, _Size);
		return pMemory;
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	uint8 *TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::CPreBlockNormal::f_GetPreGuard()
	{
		return (uint8 *)(this + 1) - t_COptions::mc_nPreGuardBytes;
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	uint8 *TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::CPreBlockPadded::f_GetPreGuard()
	{
		return (uint8 *)(this + 1) - t_COptions::mc_nPreGuardBytes;
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	bool TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::fsp_CheckGuard(uint8 *_pMemory, EMemoryManagerCheckFlag _Flags)
	{
		CPreBlock *pPreBlock = ((CPreBlock *)_pMemory) - 1;

		bool bError = false;
		bool bBreak = _Flags & EMemoryManagerCheckFlag_Break;

		if constexpr (t_COptions::mc_nPreGuardBytes != 0)
		{
			if ((_Flags & EMemoryManagerCheckFlag_Unprotect) && t_COptions::mc_bAsanPoisioning)
				DMibSanitizerAnnotate_UnpoisonMemoryRegion(pPreBlock->f_GetPreGuard(), t_COptions::mc_nPreGuardBytes);

			if (CParams::fs_CheckGuard("Memory overwritten before allocated block", pPreBlock->f_GetPreGuard(), t_COptions::mc_nPreGuardBytes, bBreak))
				bError = true;
		}
		if constexpr (t_COptions::mc_nPostGuardBytes != 0)
		{
			if ((_Flags & EMemoryManagerCheckFlag_Unprotect) && t_COptions::mc_bAsanPoisioning)
				DMibSanitizerAnnotate_UnpoisonMemoryRegion(_pMemory + pPreBlock->m_Size, t_COptions::mc_nPostGuardBytes);

			if (CParams::fs_CheckGuard("Memory overwritten after allocated block", _pMemory + pPreBlock->m_Size, t_COptions::mc_nPostGuardBytes, bBreak))
				bError = true;
		}
		return bError;
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	uint8 *TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::fsp_GetRealMemory(uint8 *_pMemory)
	{
		if constexpr ((t_COptions::mc_nPreGuardBytes + t_COptions::mc_nPostGuardBytes) != 0)
		{
			CPreBlock *pOldPreBlock = ((CPreBlock *)_pMemory) - 1;
			uint8 *pOldMemory = (uint8 *)_pMemory - pOldPreBlock->m_PreCheck;
			return pOldMemory;
		}
		return _pMemory;
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void *TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_Realloc(void *_pMemory, umint &_Size, umint _OldSize)
	{
		DMibFastCheck(!f_ReportingLeaks());
		return f_ReallocDebug(_pMemory, _Size, _OldSize, nullptr, 0, EHeapDebugFlag_None);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void *TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_ReallocInline(void *_pMemory, umint &_Size, umint _OldSize)
	{
		DMibFastCheck(!f_ReportingLeaks());
		return f_ReallocDebug(_pMemory, _Size, _OldSize, nullptr, 0, EHeapDebugFlag_None);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	inline_never auto TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_ReallocDebug
		(
			void *_pMemory
			, umint &_Size
			, umint _OldSize
			, DMibStaticStorage ch8 const *_pFile
			, uint32 _Line
			, EHeapDebugFlag _Flags
		)
		-> void *
	{
		if (!_pMemory)
			return f_AllocWithSizeDebug(_Size, _pFile, _Line, _Flags);
		DMibFastCheck(!f_ReportingLeaks());
		if constexpr ((t_COptions::mc_nPreGuardBytes + t_COptions::mc_nPostGuardBytes) != 0)
		{
			fsp_CheckGuard((uint8 *)_pMemory, EMemoryManagerCheckFlag_Default);

			CPreBlock *pOldPreBlock = ((CPreBlock *)_pMemory) - 1;
			uint8 *pOldMemory = (uint8 *)_pMemory - pOldPreBlock->m_PreCheck;

			umint PreBytes = pOldPreBlock->m_PreCheck;
			umint PostBytes = t_COptions::mc_nPostGuardBytes;
			umint GuardBytes = NPrivate::fg_AddAllocationSizeOrThrow(PreBytes, PostBytes);
			umint Size = NPrivate::fg_AlignAllocationSizeWithExtraOrThrow(_Size, GuardBytes, mcp_PreBlockAlignment);

			umint OldPaddedSize = 0;
			if (_OldSize)
			{
				DMibFastCheck(_OldSize == pOldPreBlock->m_Size || _OldSize == pOldPreBlock->m_RequestedSize);
				OldPaddedSize = NPrivate::fg_AlignAllocationSizeWithExtraOrThrow(_OldSize, GuardBytes, mcp_PreBlockAlignment);
			}

			uint8 *pMemory = (uint8 *)CSuper::f_Realloc(pOldMemory, Size, OldPaddedSize);

			umint RequestedSize = _Size;

			CPreBlock *pPreBlock = (CPreBlock *)(pMemory + PreBytes - sizeof(CPreBlock));

			pPreBlock->m_PreCheck = PreBytes;
			pPreBlock->m_PostCheck = PostBytes;
			pPreBlock->m_RequestedSize = RequestedSize;
			pPreBlock->m_Size = _Size;
			pPreBlock->m_Offset = PreBytes - sizeof(CPreBlock);
			pPreBlock->m_pFile = _pFile;
			pPreBlock->m_Line = _Line;
			pPreBlock->m_Flags = _Flags;
			pPreBlock->m_ThreadID = NSys::fg_Thread_GetCurrentUID();
			pPreBlock->m_Magic = 0x12b30ce0658a1ceaULL;
			DMibFastCheck(pPreBlock->m_Offset == 0 || pPreBlock->m_Offset >= (sizeof(pPreBlock->m_Magic) + sizeof(pPreBlock->m_Offset)));
			((CPreBlock *)pMemory)->m_Offset = pPreBlock->m_Offset;
			((CPreBlock *)pMemory)->m_Magic = pPreBlock->m_Magic;

			if constexpr (t_COptions::mc_nPreGuardBytes != 0)
				CParams::fs_FillGuard(pPreBlock->f_GetPreGuard(), t_COptions::mc_nPreGuardBytes);
			if constexpr (t_COptions::mc_bFillAllocated)
				CParams::fs_FillAllocated(pMemory + PreBytes, _Size);
			if (PostBytes)
				CParams::fs_FillGuard(pMemory + PreBytes + _Size, t_COptions::mc_nPostGuardBytes);

			return pMemory + PreBytes;
		}

		uint8 *pMemory = (uint8 *)CSuper::f_Realloc(_pMemory, _Size, _OldSize);
		if constexpr (t_COptions::mc_bFillAllocated)
			CParams::fs_FillAllocated(pMemory, _Size);
		return pMemory;
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void *TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_Resize(void *_pMemory, umint &_Size, umint _OldSize)
	{
		return f_ResizeDebug(_pMemory, _Size, _OldSize, nullptr, 0, EHeapDebugFlag_None);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void *TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_ResizeInline(void *_pMemory, umint &_Size, umint _OldSize)
	{
		return f_ResizeDebug(_pMemory, _Size, _OldSize, nullptr, 0, EHeapDebugFlag_None);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	inline_never auto TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_ResizeDebug
		(
			void *_pMemory
			, umint &_Size
			, umint _OldSize
			, DMibStaticStorage ch8 const *_pFile
			, uint32 _Line
			, EHeapDebugFlag _Flags
		)
		-> void *
	{
		if (!_pMemory)
			return f_AllocWithSizeDebug(_Size, _pFile, _Line, _Flags);
		DMibFastCheck(!f_ReportingLeaks());
		if constexpr ((t_COptions::mc_nPreGuardBytes + t_COptions::mc_nPostGuardBytes) != 0)
		{
			fsp_CheckGuard((uint8 *)_pMemory, EMemoryManagerCheckFlag_Default);

			CPreBlock *pOldPreBlock = ((CPreBlock *)_pMemory) - 1;
			umint OldSize = pOldPreBlock->m_Size;
			uint8 *pOldMemory = (uint8 *)_pMemory - pOldPreBlock->m_PreCheck;

			umint PreBytes = pOldPreBlock->m_PreCheck;
			umint PostBytes = t_COptions::mc_nPostGuardBytes;
			umint GuardBytes = NPrivate::fg_AddAllocationSizeOrThrow(PreBytes, PostBytes);
			umint Size = NPrivate::fg_AlignAllocationSizeWithExtraOrThrow(_Size, GuardBytes, mcp_PreBlockAlignment);

			umint OldPaddedSize = 0;
			if (_OldSize)
			{
				DMibFastCheck(_OldSize == pOldPreBlock->m_Size || _OldSize == pOldPreBlock->m_RequestedSize);
				OldPaddedSize = NPrivate::fg_AlignAllocationSizeWithExtraOrThrow(_OldSize, GuardBytes, mcp_PreBlockAlignment);
			}

			uint8 *pMemory = (uint8 *)CSuper::f_Resize(pOldMemory, Size, OldPaddedSize);

			umint RequestedSize = _Size;

			CPreBlock *pPreBlock = (CPreBlock *)(pMemory + PreBytes - sizeof(CPreBlock));

			pPreBlock->m_PreCheck = PreBytes;
			pPreBlock->m_PostCheck = PostBytes;
			pPreBlock->m_RequestedSize = RequestedSize;
			pPreBlock->m_Size = _Size;
			pPreBlock->m_Offset = PreBytes - sizeof(CPreBlock);
			pPreBlock->m_pFile = _pFile;
			pPreBlock->m_Line = _Line;
			pPreBlock->m_Flags = _Flags;
			pPreBlock->m_ThreadID = NSys::fg_Thread_GetCurrentUID();
			pPreBlock->m_Magic = 0x12b30ce0658a1ceaULL;
			DMibFastCheck(pPreBlock->m_Offset == 0 || pPreBlock->m_Offset >= (sizeof(pPreBlock->m_Magic) + sizeof(pPreBlock->m_Offset)));
			((CPreBlock *)pMemory)->m_Offset = pPreBlock->m_Offset;
			((CPreBlock *)pMemory)->m_Magic = pPreBlock->m_Magic;

			if constexpr (t_COptions::mc_nPreGuardBytes != 0)
				CParams::fs_FillGuard(pPreBlock->f_GetPreGuard(), t_COptions::mc_nPreGuardBytes);
			if (OldSize < _Size)
			{
				if constexpr (t_COptions::mc_bFillAllocated)
					CParams::fs_FillAllocated(pMemory + PreBytes + OldSize, _Size - OldSize);
			}
			if (PostBytes)
				CParams::fs_FillGuard(pMemory + PreBytes + _Size, t_COptions::mc_nPostGuardBytes);

			return pMemory + PreBytes;
		}
		return CSuper::f_Resize(_pMemory, _Size, _OldSize);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	umint TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_SizeInline(void const *_pMemory) const
	{
		return f_Size(_pMemory);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	umint TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_Size(void const *_pMemory) const
	{
		if constexpr ((t_COptions::mc_nPreGuardBytes + t_COptions::mc_nPostGuardBytes) != 0)
		{
			CPreBlock const *pOldPreBlock = ((CPreBlock const *)_pMemory) - 1;
			uint8 const *pOldMemory = (uint8 const *)_pMemory - pOldPreBlock->m_PreCheck;

			umint AllocatorSize = CSuper::f_Size(pOldMemory);

			if (AllocatorSize - (pOldPreBlock->m_PostCheck + pOldPreBlock->m_PreCheck) < pOldPreBlock->m_Size)
			{
#ifdef DMibNeedDebugException
				if constexpr (t_bException)
					DMibErrorMemoryManagerDebug("Corruption in pre block");
				else
#endif
					DMibPDebugBreak;
			}

			return pOldPreBlock->m_Size;
		}
		return CSuper::f_Size(_pMemory);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	umint TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_TrySize(void const *_pMemory) const
	{
		if constexpr ((t_COptions::mc_nPreGuardBytes + t_COptions::mc_nPostGuardBytes) != 0)
		{
			CPreBlock const *pOldPreBlock = ((CPreBlock const *)_pMemory) - 1;
			uint8 const *pOldMemory = (uint8 const *)_pMemory - pOldPreBlock->m_PreCheck;

			umint AllocatorSize = CSuper::f_TrySize(pOldMemory);
			if (!AllocatorSize)
				return 0;

			if (AllocatorSize - (pOldPreBlock->m_PostCheck + pOldPreBlock->m_PreCheck) < pOldPreBlock->m_Size)
			{
#ifdef DMibNeedDebugException
				if constexpr (t_bException)
					DMibErrorMemoryManagerDebug("Corruption in pre block");
				else
#endif
					DMibPDebugBreak;
			}

			return pOldPreBlock->m_Size;
		}
		return CSuper::f_TrySize(_pMemory);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	fp32 TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_Overhead(void const *_pMemory)
	{
		if constexpr ((t_COptions::mc_nPreGuardBytes + t_COptions::mc_nPostGuardBytes) != 0)
		{
			CPreBlock const *pOldPreBlock = ((CPreBlock const *)_pMemory) - 1;
			uint8 const *pOldMemory = (uint8 const *)_pMemory - pOldPreBlock->m_PreCheck;
			return CSuper::f_Overhead(pOldMemory) + pOldPreBlock->m_PostCheck + pOldPreBlock->m_PreCheck;
		}

		uint8 *pOldMemory = fsp_GetRealMemory((uint8 *)_pMemory);
		return CSuper::f_Overhead(pOldMemory);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	bool TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_ContainsBlock(void const *_pMemory)
	{
		uint8 *pOldMemory = fsp_GetRealMemory((uint8 *)_pMemory);

		return CSuper::f_ContainsBlock(pOldMemory);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	auto TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_GetMemoryManager(void const *_pMemory) -> TCMemoryManagerDebug *
	{
		auto *pMemoryManager = CSuper::f_GetMemoryManager(_pMemory);
		return fg_AutoStaticCast(pMemoryManager);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_FreeInline(void *_pMemory, umint _Size)
	{
		return f_Free(_pMemory, _Size);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	inline_never void TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_Free(void *_pMemory, umint _Size)
	{
		if (!_pMemory)
			return;

		TCMemoryManagerCheckout<CParams> MemoryManagerCheckout;
		if (!CSuper::f_IsCheckedOut())
			MemoryManagerCheckout = CSuper::f_CheckoutForce();

		DMibFastCheck(!f_ReportingLeaks());
		fsp_CheckGuard((uint8 *)_pMemory, EMemoryManagerCheckFlag_Default);

		if constexpr ((t_COptions::mc_nPreGuardBytes + t_COptions::mc_nPostGuardBytes) != 0)
		{
			CPreBlock *pPreBlock = ((CPreBlock *)_pMemory) - 1;
			uint8 *pOldMemory = (uint8 *)_pMemory - pPreBlock->m_PreCheck;

			pPreBlock->m_Flags |= EHeapDebugFlag_Freed;

			umint PreBytes = pPreBlock->m_PreCheck;
			umint PostBytes = t_COptions::mc_nPostGuardBytes;
			umint Size = NPrivate::fg_AlignAllocationSizeWithExtraOrThrow(_Size, NPrivate::fg_AddAllocationSizeOrThrow(PreBytes, PostBytes), mcp_PreBlockAlignment);

			DMibFastCheck(_Size == pPreBlock->m_Size || _Size == pPreBlock->m_RequestedSize);
			CSuper::f_Free(pOldMemory, Size);

			if (MemoryManagerCheckout.f_IsValid() && t_COptions::mc_bAsanPoisioning)
				CSuper::f_GarbageCollectLocalArena(false);
		}
		else
		{
			uint8 *pOldMemory = fsp_GetRealMemory((uint8 *)_pMemory);
			return CSuper::f_Free(pOldMemory, _Size);
		}
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	inline_never void TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_FreeNoSize(void *_pMemory)
	{
		if (!_pMemory)
			return;

		TCMemoryManagerCheckout<CParams> MemoryManagerCheckout;
		if (!CSuper::f_IsCheckedOut())
			MemoryManagerCheckout = CSuper::f_CheckoutForce();

		DMibFastCheck(!f_ReportingLeaks());
		fsp_CheckGuard((uint8 *)_pMemory, EMemoryManagerCheckFlag_Default);

		uint8 *pOldMemory = fsp_GetRealMemory((uint8 *)_pMemory);
		CSuper::f_FreeNoSize(pOldMemory);

		if (MemoryManagerCheckout.f_IsValid() && t_COptions::mc_bAsanPoisioning)
			CSuper::f_GarbageCollectLocalArena(false);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	inline_never void TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_FreeNoSizeInline(void *_pMemory)
	{
		return f_FreeNoSize(_pMemory);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	umint TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::f_SizePadded(umint _Size)
	{
		if constexpr ((t_COptions::mc_nPreGuardBytes + t_COptions::mc_nPostGuardBytes) != 0)
		{
			umint PreBytes = sizeof(CPreBlock);
			umint PostBytes = t_COptions::mc_nPostGuardBytes;

			umint GuardBytes = NPrivate::fg_AddAllocationSizeOrThrow(PreBytes, PostBytes);
			umint Size = CSuper::f_SizePadded(NPrivate::fg_AddAllocationSizeOrThrow(_Size, GuardBytes));

			return Size - GuardBytes;
		}
		return CSuper::f_SizePadded(_Size);
	}

	///
	/// Params
	/// ======

	template <typename t_CParams, bool t_bException, typename t_COptions>
	uint8 *TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::CNotifier::CAllocInfo::f_GetAddress() const
	{
		return NContainer::TCMapWithPool<uint8 *, CAllocInfo>::fs_GetKey(*this);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::fs_FillFree(uint8 *_pMemory, umint _nBytes)
	{
		fg_ObjectSet(_pMemory, t_COptions::mc_Fill_Free, _nBytes);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::fs_FillAllocated(uint8 *_pMemory, umint _nBytes)
	{
		fg_ObjectSet(_pMemory, t_COptions::mc_Fill_Allocated, _nBytes);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::fs_FillGuard(uint8 *_pMemory, umint _nBytes)
	{
		fg_ObjectSet(_pMemory, t_COptions::mc_Fill_Guard, _nBytes);
		if constexpr (t_COptions::mc_bAsanPoisioning)
			DMibSanitizerAnnotate_PoisonMemoryRegion(_pMemory, _nBytes);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	bool TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::fs_CheckFree(uint8 *_pMemory, umint _Size, bool _bBreak)
	{
		bool bError = false;

		if (fg_CheckMemory(_pMemory, t_COptions::mc_Fill_Free, _Size))
		{
			// We have a heap overwrite

			uint8 *pFirst = _pMemory;
			uint8 *pFirstEnd = pFirst + _Size;

			while (pFirst < pFirstEnd)
			{
				if ((*pFirst) != t_COptions::mc_Fill_Free)
				{
					if (fs_ReportDamage("Memory overwritten after being freed", pFirst, t_COptions::mc_Fill_Free, _bBreak))
						bError = true;
					if constexpr (!t_bException)
						(*pFirst) = t_COptions::mc_Fill_Free;
				}
				++pFirst;
			}
		}
		return bError;
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	bool TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::fs_CheckGuard(ch8 const *_pMessage, uint8 *_pMemory, umint _Size, bool _bBreak)
	{
		bool bError = false;
		// "Memory overwritten before allocated block"
		// "Memory overwritten after allocated block"
		if (fg_CheckMemory(_pMemory, t_COptions::mc_Fill_Guard, _Size))
		{
			// We have a heap overwrite

			uint8 *pFirst = _pMemory;
			uint8 *pFirstEnd = pFirst + _Size;

			while (pFirst < pFirstEnd)
			{
				if ((*pFirst) != t_COptions::mc_Fill_Guard)
				{
					if (fs_ReportDamage(_pMessage, pFirst, t_COptions::mc_Fill_Guard, _bBreak))
						bError = true;
					if constexpr (!t_bException)
						(*pFirst) = t_COptions::mc_Fill_Guard;
				}
				++pFirst;
			}
		}

		return bError;
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	inline_never bool TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::fs_ReportDamage(ch8 const *_pMessage, uint8 *_pMemory, uint8 _Fill, bool _bBreak)
	{
		if constexpr (!t_bException)
			DMibTraceSafe("DAMAGE: {} at 0x{nfh,sf0,sj*}: 0x{nfh,sf0,sj2} resetting to 0x{nfh,sf0,sj2}{\n}", _pMessage, (umint)_pMemory, (sizeof(umint) * 2), *_pMemory, _Fill);

		if (_bBreak)
		{
#ifdef DMibNeedDebugException
			if constexpr (t_bException)
				DMibErrorMemoryManagerDebug(_pMessage);
			else
#endif
			{
				static bool s_bBreak = true;
				if (s_bBreak)
					DMibPDebugBreak; // Memory damaged
			}
		}
		return true;
	}

	///
	/// Global
	///	======

	template <typename t_CParams, bool t_bException, typename t_COptions>
	TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::CNotifier::CGlobal::CGlobal(TCMemoryManager<TCMemoryManagerDebugParams> &_MemoryManager)
	{
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	inline_never void TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::CNotifier::CGlobal::f_OnAlloc(uint8 *_pMemory, umint _nBytes)
	{
		if constexpr (!t_COptions::mc_bFreeValidation && !t_COptions::mc_bEnumeration && t_COptions::mc_StackTraceDepth == 0)
			return;

		DMibLock(m_Lock);

		auto Mapped = m_Allocations(_pMemory);

		if (!Mapped.f_WasCreated())
		{
			// Double alloc (internal error)
#ifdef DMibNeedDebugException
			if constexpr (t_bException)
				DMibErrorMemoryManagerDebug("Double alloc (internal error)");
			else
#endif
				DMibPDebugBreak;
		}

		auto &AllocInfo = *Mapped;

		AllocInfo.m_Size = _nBytes;
		AllocInfo.m_AllocID = ++m_AllocIDCounter;

		if constexpr (t_COptions::mc_StackTraceDepth != 0)
			AllocInfo.m_nCallStack = NMib::NSys::fg_System_GetStackTrace(AllocInfo.m_CallStack, t_COptions::mc_StackTraceDepth);
		else
			AllocInfo.m_nCallStack = 0;
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	inline_never void TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::CNotifier::CGlobal::f_OnFree(uint8 *_pMemory)
	{
		if constexpr (!t_COptions::mc_bFreeValidation && !t_COptions::mc_bEnumeration && t_COptions::mc_StackTraceDepth == 0)
			return;

		{
			DMibLock(m_Lock);
			auto pOldAlloc = m_Allocations.f_FindEqual(_pMemory);

			if (!pOldAlloc)
			{
				// Double free
#ifdef DMibNeedDebugException
				if constexpr (t_bException)
					DMibErrorMemoryManagerDebug("Double free");
				else
#endif
					DMibPDebugBreak;
			}

			m_Allocations.f_Remove(pOldAlloc);
		}
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::CNotifier::CGlobal::f_OnCommit(uint8 *_pMemory, umint _nBytes)
	{
		if constexpr (t_COptions::mc_bAsanPoisioning)
			DMibSanitizerAnnotate_UnpoisonMemoryRegion(_pMemory, _nBytes);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	void TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::CNotifier::CGlobal::f_OnDecommit(uint8 *_pMemory, umint _nBytes)
	{
		if constexpr (t_COptions::mc_bAsanPoisioning)
			DMibSanitizerAnnotate_PoisonMemoryRegion(_pMemory, _nBytes);
	}

	///
	/// Arena
	/// =====

	template <typename t_CParams, bool t_bException, typename t_COptions>
	TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::CNotifier::CArena::CArena(CGlobal *_pGlobal)
		: m_pGlobal(_pGlobal)
	{
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	inline_never void TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::CNotifier::CArena::f_OnAlloc(uint8 *_pMemory, umint _nBytes)
	{
		if constexpr (t_COptions::mc_bAsanPoisioning)
			DMibSanitizerAnnotate_UnpoisonMemoryRegion(_pMemory, _nBytes);

		if constexpr (!t_COptions::mc_bFreeValidation && !t_COptions::mc_bEnumeration && t_COptions::mc_StackTraceDepth == 0)
			return;

		auto Mapped = m_Allocations(_pMemory);

		if (!Mapped.f_WasCreated())
		{
			// Double alloc (internal error)
#ifdef DMibNeedDebugException
			if constexpr (t_bException)
				DMibErrorMemoryManagerDebug("Double alloc (internal error)");
			else
#endif
				DMibPDebugBreak;
		}

		auto &AllocInfo = *Mapped;

		AllocInfo.m_Size = _nBytes;
		AllocInfo.m_AllocID = ++m_pGlobal->m_AllocIDCounter;

		if constexpr (t_COptions::mc_StackTraceDepth != 0)
			AllocInfo.m_nCallStack = NMib::NSys::fg_System_GetStackTrace(AllocInfo.m_CallStack, t_COptions::mc_StackTraceDepth);
		else
			AllocInfo.m_nCallStack = 0;
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	inline_never void TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::CNotifier::CArena::f_OnFreeOtherThread(uint8 *_pMemory)
	{
		using CPreBlock = typename TCMemoryManagerDebug<t_CParams, t_bException, t_COptions>::CPreBlock;

		if constexpr ((t_COptions::mc_nPreGuardBytes + t_COptions::mc_nPostGuardBytes) == 0)
			return;

		auto *pPreBlock = (CPreBlock *)_pMemory;
		if (pPreBlock->m_Magic != 0x12b30ce0658a1ceaULL)
			return;

		pPreBlock = (CPreBlock *)(_pMemory + pPreBlock->m_Offset);

		pPreBlock->m_Flags |= EHeapDebugFlag_FreedOnOtherThread;
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	inline_never void TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::CNotifier::CArena::f_OnFree(uint8 *_pMemory)
	{
		if constexpr (!t_COptions::mc_bFreeValidation && !t_COptions::mc_bEnumeration && t_COptions::mc_StackTraceDepth == 0)
			return;

		auto pOldAlloc = m_Allocations.f_FindEqual(_pMemory);

		if (!pOldAlloc)
		{
			// Double free
#ifdef DMibNeedDebugException
			if constexpr (t_bException)
				DMibErrorMemoryManagerDebug("Double free");
			else
#endif
				DMibPDebugBreak;
		}

		m_Allocations.f_Remove(pOldAlloc);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	inline_never void TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::CNotifier::CArena::f_OnFillFree(uint8 *_pMemory, umint _nBytes, EMemoryManagerCheckFlag _Flags)
	{
		if ((_Flags & EMemoryManagerCheckFlag_Protect) && t_COptions::mc_bAsanPoisioning)
			DMibSanitizerAnnotate_UnpoisonMemoryRegion(_pMemory, _nBytes); // We need to do this to remove array cookies for example

		if constexpr (t_COptions::mc_bCheckModifyAfterFree)
			fs_FillFree(_pMemory, _nBytes);

		if ((_Flags & EMemoryManagerCheckFlag_Protect) && t_COptions::mc_bAsanPoisioning)
			DMibSanitizerAnnotate_PoisonMemoryRegion(_pMemory, _nBytes);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	inline_never auto TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::CNotifier::CArena::f_OnCheckFree
		(
			uint8 *_pUntouchedMemory
			, umint _nUntouchedBytes
			, EMemoryManagerCheckFlag _Flags
		)
		-> bool
	{
		if ((_Flags & EMemoryManagerCheckFlag_Unprotect) && t_COptions::mc_bAsanPoisioning)
			DMibSanitizerAnnotate_UnpoisonMemoryRegion(_pUntouchedMemory, _nUntouchedBytes);

		bool bError = false;
		if constexpr (t_COptions::mc_bCheckModifyAfterFree)
		{
			if (fs_CheckFree(_pUntouchedMemory, _nUntouchedBytes, _Flags & EMemoryManagerCheckFlag_Break))
				bError = true;
		}

		return bError;
	}

	///
	/// Heap
	/// ====

	template <typename t_CParams, bool t_bException, typename t_COptions>
	TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::CNotifier::CHeap::CHeap(CGlobal *_pGlobal)
		: m_pGlobal(_pGlobal)
	{
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	inline_never void TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::CNotifier::CHeap::f_OnAlloc(uint8 *_pMemory, umint _nBytes)
	{
		if constexpr (!t_COptions::mc_bFreeValidation && !t_COptions::mc_bEnumeration && t_COptions::mc_StackTraceDepth == 0)
			return;

		auto Mapped = m_Allocations(_pMemory);

		if (!Mapped.f_WasCreated())
		{
			// Double alloc (internal error)
#ifdef DMibNeedDebugException
			if constexpr (t_bException)
				DMibErrorMemoryManagerDebug("Double alloc (internal error)");
			else
#endif
				DMibPDebugBreak;
		}

		auto &AllocInfo = *Mapped;

		AllocInfo.m_Size = _nBytes;
		AllocInfo.m_AllocID = m_pGlobal->m_AllocIDCounter++;

		if constexpr (t_COptions::mc_StackTraceDepth != 0)
			AllocInfo.m_nCallStack = NMib::NSys::fg_System_GetStackTrace(AllocInfo.m_CallStack, t_COptions::mc_StackTraceDepth);
		else
			AllocInfo.m_nCallStack = 0;
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	inline_never void TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::CNotifier::CHeap::f_OnFree(uint8 *_pMemory)
	{
		if constexpr (!t_COptions::mc_bFreeValidation && !t_COptions::mc_bEnumeration && t_COptions::mc_StackTraceDepth == 0)
			return;

		auto pOldAlloc = m_Allocations.f_FindEqual(_pMemory);

		if (!pOldAlloc)
		{
			// Double free
#ifdef DMibNeedDebugException
			if constexpr (t_bException)
				DMibErrorMemoryManagerDebug("Double free");
			else
#endif
				DMibPDebugBreak;
		}

		m_Allocations.f_Remove(pOldAlloc);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	inline_never void TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::CNotifier::CHeap::f_OnFillFree(uint8 *_pMemory, umint _nBytes, EMemoryManagerCheckFlag _Flags)
	{
		if constexpr (t_COptions::mc_bCheckModifyAfterFree)
			fs_FillFree(_pMemory, _nBytes);

		if ((_Flags & EMemoryManagerCheckFlag_Protect) && t_COptions::mc_bAsanPoisioning)
			DMibSanitizerAnnotate_PoisonMemoryRegion(_pMemory, _nBytes);
	}

	template <typename t_CParams, bool t_bException, typename t_COptions>
	inline_never auto TCMemoryManagerDebugParams<t_CParams, t_bException, t_COptions>::CNotifier::CHeap::f_OnCheckFree
		(
			uint8 *_pUntouchedMemory
			, umint _nUntouchedBytes
			, EMemoryManagerCheckFlag _Flags
		)
		-> bool
	{
		if ((_Flags & EMemoryManagerCheckFlag_Unprotect) && t_COptions::mc_bAsanPoisioning)
			DMibSanitizerAnnotate_UnpoisonMemoryRegion(_pUntouchedMemory, _nUntouchedBytes);

		bool bError = false;
		if constexpr (t_COptions::mc_bCheckModifyAfterFree)
		{
			if (fs_CheckFree(_pUntouchedMemory, _nUntouchedBytes, _Flags & EMemoryManagerCheckFlag_Break))
				bError = true;
		}
		return bError;
	}
}
