// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

namespace NMib::NMemory
{
	inline CLocalNumaNode::CLocalNumaNode(ENumaNode _Node)
		: m_Node(_Node)
	{
	}

	inline CLocalNumaNode::CLocalNumaNode()
		: m_Node(ENumaNode_Default)
	{
	}

	template <typename t_CParams>
	template <typename ...tfp_CAllocator>
	TCMemoryManager<t_CParams>::TCMemoryManager(CMemoryManagerConfig const &_Config, tfp_CAllocator && ...p_Params)
		: t_CParams::CNotifier::CGlobal(*this)
		, mp_Magic(_Config.m_Magic)
		, mp_nMaxArenas(fg_Min(fg_RoundPowerOfTwoUp(_Config.m_nMaxArenas), t_CParams::mc_MaxArenas))
		, mp_HeapChunks(CAllocatorConstructTag(), this)
		, mp_Allocator(fg_Forward<tfp_CAllocator>(p_Params)...)
		, mp_LocalArena
		(
			[this]() -> NThread::CThreadLocalInterface::CSafeAllocMemory
			{
				ENumaNode NumaNode = ENumaNode_Default;
				if (mp_LocalNumaNode.f_IsValid()) // Don't init if we don't need to
					NumaNode = (*mp_LocalNumaNode).m_Node;

				TCMemoryManagerNumaArena<t_CParams> *pNumaArena;
				{
					DMibLock(mp_NumaArenasLock);
					pNumaArena = mp_NumaArenas.f_FindEqual(NumaNode);
					if (!pNumaArena)
					{
						pNumaArena = new(mp_Allocator.f_Alloc(sizeof(TCMemoryManagerNumaArena<t_CParams>), EAllocationFlag_WillFreeWithSize | t_CParams::mc_AllocationFlags, NumaNode))
							TCMemoryManagerNumaArena<t_CParams>(NumaNode, this, mp_Magic, mp_nMaxArenas != 0)
						;
						mp_NumaArenas.f_Insert(pNumaArena);
					}
				}

				return {pNumaArena->mp_PoolThreadLocal.f_GetBlock(), sizeof(TCMemoryManagerThreadLocal<t_CParams>)};
			}
			, [this](NThread::CThreadLocalInterface::CSafeAllocMemory const &_Memory) -> void
			{
				ENumaNode NumaNode = ENumaNode_Default;
				if (mp_LocalNumaNode.f_IsValid()) // Don't init if we don't need to
					NumaNode = (*mp_LocalNumaNode).m_Node;

				TCMemoryManagerNumaArena<t_CParams> *pNumaArena;
				{
					DMibLock(mp_NumaArenasLock);
					pNumaArena = mp_NumaArenas.f_FindEqual(NumaNode);
				}

				DMibFastCheck(pNumaArena);

				pNumaArena->mp_PoolThreadLocal.f_ReturnBlock(_Memory.m_pMemory);
			}
			, [this](TCMemoryManagerThreadLocal<t_CParams> *_pParentArena, void *_pMemory, bool _bMove) -> TCMemoryManagerThreadLocal<t_CParams> *
			{
				ENumaNode NumaNode = ENumaNode_Default;
				if (mp_LocalNumaNode.f_IsValid()) // Don't init if we don't need to
					NumaNode = (*mp_LocalNumaNode).m_Node;

				TCMemoryManagerNumaArena<t_CParams> *pNumaArena;
				{
					DMibLock(mp_NumaArenasLock);
					pNumaArena = mp_NumaArenas.f_FindEqual(NumaNode);
				}

				DMibFastCheck(pNumaArena);

				if (_bMove)
					return new(_pMemory) TCMemoryManagerThreadLocal<t_CParams>(fg_Move(*_pParentArena), pNumaArena);
				else
					return new(_pMemory) TCMemoryManagerThreadLocal<t_CParams>(pNumaArena);
			}
			, [](TCMemoryManagerThreadLocal<t_CParams> *_pArena)
			{
				TCMemoryManagerNumaArena<t_CParams> *pNumaArena = _pArena->m_pNumaArena;
				pNumaArena->mp_PoolThreadLocal.f_Delete(_pArena);
			}
		)
		, mp_LocalNumaNode
		(
			[this]() -> NThread::CThreadLocalInterface::CSafeAllocMemory
			{
				return {this->mp_LocalNumaNodePool.f_GetBlock(), sizeof(CLocalNumaNode)};
			}
			, [this](NThread::CThreadLocalInterface::CSafeAllocMemory const &_Memory) -> void
			{
				return this->mp_LocalNumaNodePool.f_ReturnBlock(_Memory.m_pMemory);
			}
			, [](CLocalNumaNode *_pParent, void *_pMemory, bool _bMove) -> CLocalNumaNode *
			{
				if (_pParent)
					return new(_pMemory) CLocalNumaNode(*_pParent);
				else
					return new(_pMemory) CLocalNumaNode();
			}
			, [this](CLocalNumaNode *_pData)
			{
				this->mp_LocalNumaNodePool.f_Delete(_pData);
			}
		)
	{
		static_assert(fg_RoundPowerOfTwoUp(t_CParams::mc_MaxArenas) == t_CParams::mc_MaxArenas);
		ICMemoryManagerReturnCheckout::m_Version = gc_CMemoryManagerReturnCheckoutVersion;
	}

#if DMibConfig_Memory_Shims_Lightweight
	template <typename t_CParams>
	CReportMemoryLightweight *TCMemoryManager<t_CParams>::f_ReportMemoryTo(CReportMemoryLightweight *_pMemoryReporter)
	{
		if (mp_bThreadLocalsDestroyed)
			return nullptr;
		auto &ThreadLocal = *mp_LocalArena;
		auto pOld = ThreadLocal.m_pLightweightReporter;
		ThreadLocal.m_pLightweightReporter = _pMemoryReporter;
		return pOld;
	}

	template <typename t_CParams>
	EMemoryReportLightweightScopeFlag TCMemoryManager<t_CParams>::f_GetLightweightScopeFlags()
	{
		if (mp_bThreadLocalsDestroyed || fg_GetSys()->f_ThreadDestroyed())
			return EMemoryReportLightweightScopeFlag_None;
		auto &ThreadLocal = *mp_LocalArena;
		return ThreadLocal.m_LightweightScopeFlags;
	}

	template <typename t_CParams>
	EMemoryReportLightweightScopeFlag TCMemoryManager<t_CParams>::f_SetLightweightScopeFlags(EMemoryReportLightweightScopeFlag _Flags)
	{
		if (mp_bThreadLocalsDestroyed || fg_GetSys()->f_ThreadDestroyed())
			return EMemoryReportLightweightScopeFlag_None;
		auto &ThreadLocal = *mp_LocalArena;
		auto Old = ThreadLocal.m_LightweightScopeFlags;
		ThreadLocal.m_LightweightScopeFlags = _Flags;
		return Old;
	}

	template <typename t_CParams>
	EMemoryReportLightweightScopeFlag TCMemoryManager<t_CParams>::f_AddLightweightScopeFlags(EMemoryReportLightweightScopeFlag _Flags)
	{
		if (mp_bThreadLocalsDestroyed || fg_GetSys()->f_ThreadDestroyed())
			return EMemoryReportLightweightScopeFlag_None;
		auto &ThreadLocal = *mp_LocalArena;
		auto Old = ThreadLocal.m_LightweightScopeFlags;
		ThreadLocal.m_LightweightScopeFlags |= _Flags;
		return Old;
	}

	template <typename t_CParams>
	inline_always void TCMemoryManager<t_CParams>::fp_TrackAlloc(umint _Size)
	{
		auto *pLocalArena = mp_LocalArena.f_TryGet();
		if (fsp_ShouldTrackAlloc(pLocalArena))
			pLocalArena->f_TrackAlloc(_Size);
	}

	template <typename t_CParams>
	inline_always bool TCMemoryManager<t_CParams>::fsp_ShouldTrackAlloc(TCMemoryManagerThreadLocal<t_CParams> *_pLocalArena)
	{
		if (_pLocalArena && _pLocalArena->m_pLightweightReporter)
			return true;
		return false;
	}
#endif

#if DMibConfig_Memory_CustomThreadLocal
	template <typename t_CParams>
	void *TCMemoryManager<t_CParams>::f_GetCustomThreadLocal(umint _Index)
	{
		auto *pLocalArena = mp_LocalArena.f_TryGet();
		if (pLocalArena)
			return pLocalArena->m_Custom[_Index];
		return nullptr;
	}

	template <typename t_CParams>
	void *TCMemoryManager<t_CParams>::f_SetCustomThreadLocal(umint _Index, void *_pCustom)
	{
		auto *pLocalArena = mp_LocalArena.f_TryGet();
		if (pLocalArena)
		{
			void *pOld = pLocalArena->m_Custom[_Index];
			pLocalArena->m_Custom[_Index] = _pCustom;
			return pOld;
		}
		else
			return nullptr;
	}
#endif

	template <typename t_CParams>
	TCMemoryManager<t_CParams>::~TCMemoryManager()
	{
		f_DestroyCleanupThreads();

		// Remove all big blocks
		{
			DMibMemLightweightTrackDisableScope;

			mp_HeapChunks.f_Clear();

			for (auto &Arena : mp_NumaArenas)
				Arena.mp_Heap.f_Destroy();
		}

		bool bDoneSomething = true;
		while (bDoneSomething)
		{
			bDoneSomething = false;

			for (auto iNumaArena = mp_NumaArenas.f_GetIterator(); iNumaArena; ++iNumaArena)
			{
				for (auto iArena = iNumaArena->mp_Arenas.f_GetIterator(); iArena; ++iArena)
				{
					if (iArena->f_ProcessMessages())
						bDoneSomething = true;
				}
			}
		}

		mp_bThreadLocalsDestroyed = true;
		mp_LocalArena.f_Destroy();
		mp_LocalNumaNode.f_Destroy();

		while (auto pArena = mp_NumaArenas.f_GetRoot())
		{
			mp_NumaArenas.f_Remove(pArena);
			pArena->~TCMemoryManagerNumaArena<t_CParams>();
			mp_Allocator.f_Free(pArena, sizeof(TCMemoryManagerNumaArena<t_CParams>));
		}
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_DestroyThreadLocals()
	{
		mp_bThreadLocalsDestroyed = true;
		mp_LocalArena.f_Destroy();
		mp_LocalNumaNode.f_Destroy();
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::fp_ProcessArenaMessages()
	{
		auto &ThreadLocal = *mp_LocalArena;
		auto ReentrantScope = ThreadLocal.f_Reentrant();

		bool bProcessed = true;
		while (bProcessed)
		{
			bProcessed = false;
			for (auto iNumaArena = mp_NumaArenas.f_GetIterator(); iNumaArena; ++iNumaArena)
			{
				DMibUnlock(mp_NumaArenasLock); // Arenas should only be added to mp_NumaArenas, so this should be safe

				bool bDeferred = false;
				if (iNumaArena->f_ProcessArenaMessages(false, bDeferred))
					bProcessed = true;
			}
		}
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::fp_EnumArenas(NFunction::TCFunctionNoAlloc<void (TCMemoryManagerArena<t_CParams> *_pArena)> const &_fFunctor, bool _bCleanup)
	{
		auto &ThreadLocal = *mp_LocalArena;
		auto ReentrantScope = ThreadLocal.f_Reentrant();

		DMibLock(mp_NumaArenasLock);
		if (_bCleanup)
			fp_ProcessArenaMessages();
		for (auto iNumaArena = mp_NumaArenas.f_GetIterator(); iNumaArena; ++iNumaArena)
		{
			DMibUnlock(mp_NumaArenasLock); // Arenas should only be added to mp_NumaArenas, so this should be safe
			DMibLock(iNumaArena->mp_ArenasLock);
			for (auto iArena = iNumaArena->mp_Arenas.f_GetIterator(); iArena;)
			{
				auto pArena = &*iArena;
				++iArena;
				DMibUnlock(iNumaArena->mp_ArenasLock);
				if (pArena != ThreadLocal.m_pArena)
					pArena->mp_LockState.m_Lock.f_LockNoSanitize();

				_fFunctor(pArena);

				if (pArena != ThreadLocal.m_pArena)
					pArena->mp_LockState.m_Lock.f_UnlockNoSanitize();
			}
		}
	}

	template <typename t_CParams>
	umint TCMemoryManager<t_CParams>::f_GetNumUsedSlabs()
	{
		TCMemoryManagerLimitedTemporaryReturn<t_CParams> Unlock(*this);

		umint nSlabs = 0;
		DMibLock(mp_NumaArenasLock);
		for (auto iNumaArena = mp_NumaArenas.f_GetIterator(); iNumaArena; ++iNumaArena)
		{
			DMibUnlock(mp_NumaArenasLock); // Arenas should only be added to mp_NumaArenas, so this should be safe
			DMibLock(iNumaArena->mp_ArenasLock);
			for (auto iArena = iNumaArena->mp_Arenas.f_GetIterator(); iArena; ++iArena)
				nSlabs += iArena->f_GetNumUsedSlabs();
		}

		{
			DMibLockRead(mp_HeapChunksLock);
			nSlabs += mp_HeapChunks.f_GetLen();
		}

		return nSlabs;
	}

	template <typename t_CParams>
	umint TCMemoryManager<t_CParams>::f_GetNumFreeSlabs()
	{
		umint nSlabs = 0;
		DMibLock(mp_NumaArenasLock);
		for (auto iNumaArena = mp_NumaArenas.f_GetIterator(); iNumaArena; ++iNumaArena)
		{
			DMibUnlock(mp_NumaArenasLock); // Arenas should only be added to mp_NumaArenas, so this should be safe
			{
				DMibLock(iNumaArena->mp_FreeSlabsLock);
				nSlabs += iNumaArena->mp_FreeSlabs.f_GetLen();
			}

			{
				DMibLock(iNumaArena->mp_ArenasLock);
				for (auto iArena = iNumaArena->mp_Arenas.f_GetIterator(); iArena; ++iArena)
					nSlabs += iArena->f_GetNumFreeSlabs();
			}
		}

		return nSlabs;
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_GarbageCollect(bool _bDecommit)
	{
		TCMemoryManagerLimitedTemporaryReturn<t_CParams> Unlock(*this);

		// We need to garbage collect the heaps first as they generate frees to arenas
		DMibLock(mp_NumaArenasLock);
		for (auto iNumaArena = mp_NumaArenas.f_GetIterator(); iNumaArena; ++iNumaArena)
		{
			DMibUnlock(mp_NumaArenasLock); // Arenas should only be added to mp_NumaArenas, so this should be safe
			while (iNumaArena->f_GarbageCollect({TCLimitsInt<int64>::mc_Max - 1, TCLimitsInt<int64>::mc_Max - 1}, _bDecommit, true) != TCLimitsInt<int64>::mc_Max)
				;
		}
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_WaitForBackgroundCleanup()
	{
		while (true)
		{
			bool bDone = true;
			{
				DMibLock(mp_NumaArenasLock);
				for (auto iNumaArena = mp_NumaArenas.f_GetIterator(); iNumaArena; ++iNumaArena)
				{
					if (!iNumaArena->mp_BackgroundCleanup.f_IsWaiting())
					{
						bDone = false;
						break;
					}
				}
			}

			if (bDone)
				break;

			NSys::fg_Thread_SmallestSleep();
		}
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_DestroyCleanupThreads()
	{
		{
			DMibLock(mp_NumaArenasLock);
			for (auto iNumaArena = mp_NumaArenas.f_GetIterator(); iNumaArena; ++iNumaArena)
			{
				DMibUnlock(mp_NumaArenasLock);
				iNumaArena->mp_BackgroundCleanup.f_StopThread();
			}
		}
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_CanStartThreads()
	{
		{
			DMibLock(mp_NumaArenasLock);
			for (auto iNumaArena = mp_NumaArenas.f_GetIterator(); iNumaArena; ++iNumaArena)
			{
				DMibUnlock(mp_NumaArenasLock); // Arenas should only be added to mp_NumaArenas, so this should be safe
				iNumaArena->f_CanStartThreads();
			}
		}
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_ForceStartCleanupThreads()
	{
		{
			DMibLock(mp_NumaArenasLock);
			for (auto iNumaArena = mp_NumaArenas.f_GetIterator(); iNumaArena; ++iNumaArena)
			{
				DMibUnlock(mp_NumaArenasLock); // Arenas should only be added to mp_NumaArenas, so this should be safe
				iNumaArena->f_ForceStartCleanupThread();
			}
		}
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::fp_EnumHeaps(NFunction::TCFunctionNoAlloc<void (TCMemoryManagerArenaHeap<t_CParams> *_pHeap)> const &_fFunctor)
	{
		TCMemoryManagerLimitedTemporaryReturn<t_CParams> Unlock(*this);
		DMibLock(mp_NumaArenasLock);
		for (auto iNumaArena = mp_NumaArenas.f_GetIterator(); iNumaArena; ++iNumaArena)
		{
			DMibUnlock(mp_NumaArenasLock); // Arenas should only be added to mp_NumaArenas, so this should be safe
			DMibLock(iNumaArena->mp_Heap);
			_fFunctor(&(iNumaArena->mp_Heap));
		}
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_EnumArenas(NFunction::TCFunctionNoAlloc<void (typename t_CParams::CNotifier::CArena *_pArena)> const &_fFunctor)
	{
		fp_EnumArenas
			(
				[&](typename t_CParams::CNotifier::CArena *_pArena)
				{
					_fFunctor(_pArena);
				}
				, true
			)
		;
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_EnumGlobal(NFunction::TCFunctionNoAlloc<void (typename t_CParams::CNotifier::CGlobal *_pGlobal)> const &_fFunctor)
	{
		_fFunctor(this);
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_EnumHeaps(NFunction::TCFunctionNoAlloc<void (typename t_CParams::CNotifier::CHeap *_pHeap)> const &_fFunctor)
	{
		TCMemoryManagerLimitedTemporaryReturn<t_CParams> Unlock(*this);
		DMibLock(mp_NumaArenasLock);
		for (auto iNumaArena = mp_NumaArenas.f_GetIterator(); iNumaArena; ++iNumaArena)
		{
			DMibUnlock(mp_NumaArenasLock); // Arenas should only be added to mp_NumaArenas, so this should be safe
			DMibLock(iNumaArena->mp_Heap);
			_fFunctor(&(iNumaArena->mp_Heap));
		}
	}

	template <typename t_CParams>
	bool TCMemoryManager<t_CParams>::f_CheckFree(EMemoryManagerCheckFlag _Flags)
	{
		bool bError = false;
		fp_EnumArenas
			(
				[&](TCMemoryManagerArena<t_CParams> *_pArena)
				{
					if (_pArena->f_CheckFree(_Flags))
						bError = true;
				}
				, false
			)
		;

		fp_EnumHeaps
			(
				[&](TCMemoryManagerArenaHeap<t_CParams> *_pHeap)
				{
					if (_pHeap->f_CheckFree(_Flags))
						bError = true;
				}
			)
		;

		return bError;
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_SetNumaNode(ENumaNode _NumaNode)
	{
		(*mp_LocalNumaNode).m_Node = _NumaNode;

		if (mp_bCanDoLazyCheckout)
			f_LazyReturnCheckout();

		mp_LocalArena.f_ReinitForThread();
	}

	template <typename t_CParams>
	inline_never void *TCMemoryManager<t_CParams>::fp_AllocWithCheckout(umint &_Size, TCMemoryManagerThreadLocal<t_CParams> &_LocalArena)
	{
		if (mp_bCanDoLazyCheckout && !_LocalArena.m_TemporaryReturnCheckoutCount) [[unlikely]]
		{
			fp_CheckoutHelper(_LocalArena)->mp_LockState.m_CheckoutCount.f_FetchAdd(1, NAtomic::gc_MemoryOrder_Relaxed);
			DMibFastCheck(fg_GetSys()->f_ThreadCreated());
			_LocalArena.m_bLazyCheckout = true;
			return f_AllocAlignedWithSize(_Size, 1);
		}
		auto Checkout = fp_Checkout(_LocalArena);
		return f_AllocAlignedWithSize(_Size, 1);
	}

	template <typename t_CParams>
	inline_never void *TCMemoryManager<t_CParams>::fp_AllocWithTempCheckout(umint &_Size)
	{
		TCMemoryManagerThreadLocal<t_CParams> TempArena{fp_GetAnyNumaArena()};
		fp_CheckoutHelper(TempArena);
		auto Cleanup = g_OnScopeExit / [&]
			{
				DMibFastCheck(!TempArena.m_bLazyCheckout);
				TempArena.f_ReturnCheckoutLight();
			}
		;
		return TempArena.m_pArena->f_AllocWithSize(_Size);
	}

	template <typename t_CParams>
	inline_never void TCMemoryManager<t_CParams>::fp_AllocBatchWithCheckout
		(
			umint _Size
			, TCMemoryManagerThreadLocal<t_CParams> &_LocalArena
			, NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const &_fFunctor
		)
	{
		if (mp_bCanDoLazyCheckout && !_LocalArena.m_TemporaryReturnCheckoutCount) [[unlikely]]
		{
			fp_CheckoutHelper(_LocalArena)->mp_LockState.m_CheckoutCount.f_FetchAdd(1, NAtomic::gc_MemoryOrder_Relaxed);
			DMibFastCheck(fg_GetSys()->f_ThreadCreated());
			_LocalArena.m_bLazyCheckout = true;
			return f_AllocBatch(_Size, 1, _fFunctor);
		}
		auto Checkout = fp_Checkout(_LocalArena);
		return f_AllocBatch(_Size, 1, _fFunctor);
	}

	template <typename t_CParams>
	inline_never void TCMemoryManager<t_CParams>::fp_AllocBatchWithTempCheckout(umint _Size, NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const &_fFunctor)
	{
		TCMemoryManagerThreadLocal<t_CParams> TempArena{fp_GetAnyNumaArena()};
		fp_CheckoutHelper(TempArena);
		auto Cleanup = g_OnScopeExit / [&]
			{
				DMibFastCheck(!TempArena.m_bLazyCheckout);
				TempArena.f_ReturnCheckoutLight();
			}
		;
		TempArena.m_pArena->f_AllocBatch(_Size, _fFunctor);
	}

	template <typename t_CParams>
	inline_never void *TCMemoryManager<t_CParams>::f_Realloc(void *_pMemory, umint &_Size, umint _OldSize)
	{
		return f_ReallocInline(_pMemory, _Size, _OldSize);
	}

	template <typename t_CParams>
	inline_always void *TCMemoryManager<t_CParams>::f_ReallocInline(void *_pMemory, umint &_Size, umint _OldSize)
	{
		if (_pMemory)
		{
			umint NewSize = f_SizePadded(_Size);
			umint Size = _OldSize ? _OldSize : f_Size(_pMemory);

			if (NewSize == f_SizePadded(Size))
				return _pMemory;

			void *pMemory = f_AllocAlignedWithSize(_Size, 1);
			f_Free(_pMemory, Size);
			return pMemory;
		}
		return f_AllocAlignedWithSize(_Size, 1);
	}

	template <typename t_CParams>
	inline_never void *TCMemoryManager<t_CParams>::f_Resize(void *_pMemory, umint &_Size, umint _OldSize)
	{
		return f_ResizeInline(_pMemory, _Size, _OldSize);
	}

	template <typename t_CParams>
	inline_always void *TCMemoryManager<t_CParams>::f_ResizeInline(void *_pMemory, umint &_Size, umint _OldSize)
	{
		if (_pMemory)
		{
			umint Size = _OldSize ? _OldSize : f_Size(_pMemory);
			umint NewSize = f_SizePadded(_Size);
			if (NewSize == f_SizePadded(Size))
				return _pMemory;

			void *pMemory = f_AllocAlignedWithSize(_Size, 1);

			fg_MemCopy(pMemory, _pMemory, fg_Min(_Size, Size));

			if (_pMemory)
				f_Free(_pMemory, Size);

			return pMemory;
		}
		return f_AllocAlignedWithSize(_Size, 1);
	}

	template <typename t_CParams>
	inline_never umint TCMemoryManager<t_CParams>::f_Size(void const *_pMemory) const
	{
		return f_SizeInline(_pMemory);
	}

	template <typename t_CParams>
	inline_always umint TCMemoryManager<t_CParams>::f_SizeInline(void const *_pMemory) const
	{
		uint8 *pEndOfSlab = fg_AlignUp((uint8 *)_pMemory + 1, t_CParams::mc_SlabSize);
		CMemoryManagerSlabSharedPostfixHeader *pHeader = (CMemoryManagerSlabSharedPostfixHeader *)(pEndOfSlab - sizeof(CMemoryManagerSlabSharedPostfixHeader));

		if (pHeader->f_GetMagic() == NPrivate::fg_CalcMagic(pEndOfSlab, mp_Magic))
		{
			TCMemoryManagerSlabShared<t_CParams> *pSlab = (TCMemoryManagerSlabShared<t_CParams> *)(pEndOfSlab - pHeader->m_SlabStartOffset);
			return pSlab->m_pArena->f_Size(_pMemory, pSlab);
		}

		{
			TCMemoryManagerLimitedTemporaryReturn<t_CParams> Unlock(fg_RemoveQualifiers(*this));

			TCMemoryManagerArenaHeapChunk<t_CParams> const *pChunk;
			bool bIsChunk;
			{
				DMibLockRead(mp_HeapChunksLock);
				pChunk = mp_HeapChunks.f_FindLargestLessThanEqual(_pMemory);
				bIsChunk = pChunk && (uint8 *)_pMemory < pChunk->f_GetEndAddress();
			}
			if (bIsChunk)
				return pChunk->f_GetHeap()->f_Size(_pMemory, pChunk);
		}

		return mp_Allocator.f_Size(_pMemory);
	}

	template <typename t_CParams>
	uint64 TCMemoryManager<t_CParams>::f_GetMagic() const
	{
		return mp_Magic;
	}

	template <typename t_CParams>
	TCMemoryManager<t_CParams> *TCMemoryManager<t_CParams>::f_GetMemoryManager(void const *_pMemory)
	{
		uint8 *pEndOfSlab = fg_AlignUp((uint8 *)_pMemory + 1, t_CParams::mc_SlabSize);
		CMemoryManagerSlabSharedPostfixHeader *pHeader = (CMemoryManagerSlabSharedPostfixHeader *)(pEndOfSlab - sizeof(CMemoryManagerSlabSharedPostfixHeader));

		if (pHeader->f_GetMagic() == NPrivate::fg_CalcMagic(pEndOfSlab, mp_Magic))
		{
			TCMemoryManagerSlabShared<t_CParams> *pSlab = (TCMemoryManagerSlabShared<t_CParams> *)(pEndOfSlab - pHeader->m_SlabStartOffset);
			return pSlab->m_pMemoryManager;
		}

		{
			TCMemoryManagerLimitedTemporaryReturn<t_CParams> Unlock(*this);

			TCMemoryManagerArenaHeapChunk<t_CParams> const *pChunk;
			{
				DMibLockRead(mp_HeapChunksLock);
				pChunk = mp_HeapChunks.f_FindLargestLessThanEqual(_pMemory);
				if (pChunk && (uint8 *)_pMemory < pChunk->f_GetEndAddress())
					return this;
			}
		}
		if (mp_Allocator.f_TrySize(_pMemory))
			return this;
		return nullptr;
	}

	template <typename t_CParams>
	inline_always umint TCMemoryManager<t_CParams>::f_TrySize(void const *_pMemory) const
	{
		uint8 *pEndOfSlab = fg_AlignUp((uint8 *)_pMemory + 1, t_CParams::mc_SlabSize);
		CMemoryManagerSlabSharedPostfixHeader *pHeader = (CMemoryManagerSlabSharedPostfixHeader *)(pEndOfSlab - sizeof(CMemoryManagerSlabSharedPostfixHeader));

		if (pHeader->f_GetMagic() == NPrivate::fg_CalcMagic(pEndOfSlab, mp_Magic))
		{
			TCMemoryManagerSlabShared<t_CParams> *pSlab = (TCMemoryManagerSlabShared<t_CParams> *)(pEndOfSlab - pHeader->m_SlabStartOffset);
			return pSlab->m_pArena->f_TrySize(_pMemory, pSlab);
		}

		{
			TCMemoryManagerLimitedTemporaryReturn<t_CParams> Unlock(fg_RemoveQualifiers(*this));
			TCMemoryManagerArenaHeapChunk<t_CParams> const *pChunk;
			bool bIsChunk;
			{
				DMibLockRead(mp_HeapChunksLock);
				pChunk = mp_HeapChunks.f_FindLargestLessThanEqual(_pMemory);
				bIsChunk = pChunk && (uint8 *)_pMemory < pChunk->f_GetEndAddress();
			}
			if (bIsChunk)
				return pChunk->f_GetHeap()->f_Size(_pMemory, pChunk);
		}

		return mp_Allocator.f_TrySize(_pMemory);
	}

	template <typename t_CParams>
	fp32 TCMemoryManager<t_CParams>::f_Overhead(void const *_pMemory)
	{
		uint8 *pEndOfSlab = fg_AlignUp((uint8 *)_pMemory + 1, t_CParams::mc_SlabSize);
		CMemoryManagerSlabSharedPostfixHeader *pHeader = (CMemoryManagerSlabSharedPostfixHeader *)(pEndOfSlab - sizeof(CMemoryManagerSlabSharedPostfixHeader));

		if (pHeader->f_GetMagic() == NPrivate::fg_CalcMagic(pEndOfSlab, mp_Magic))
		{
			TCMemoryManagerSlabShared<t_CParams> *pSlab = (TCMemoryManagerSlabShared<t_CParams> *)(pEndOfSlab - pHeader->m_SlabStartOffset);
			return pSlab->m_pArena->f_Overhead(_pMemory, pSlab);
		}

		{
			TCMemoryManagerLimitedTemporaryReturn<t_CParams> Unlock(*this);
			TCMemoryManagerArenaHeapChunk<t_CParams> const *pChunk;
			bool bIsChunk;
			{
				DMibLockRead(mp_HeapChunksLock);
				pChunk = mp_HeapChunks.f_FindLargestLessThanEqual(_pMemory);
				bIsChunk = pChunk && (uint8 *)_pMemory < pChunk->f_GetEndAddress();
			}
			if (bIsChunk)
				return pChunk->f_GetHeap()->f_Overhead(_pMemory, pChunk);
		}

		return mp_Allocator.f_Overhead(_pMemory);
	}

	template <typename t_CParams>
	bool TCMemoryManager<t_CParams>::f_ContainsBlock(void const *_pMemory)
	{
		DMibPDebugBreak; // Not implemented

		return false;
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_PrepareFork()
	{
		mp_HeapChunksLock.f_PrepareFork();
		for (auto &Arena : mp_NumaArenas)
			Arena.mp_BackgroundCleanup.f_PrepareFork();
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_ForkedChild()
	{
		auto &ThreadLocal = *mp_LocalArena;
		DMibFastCheck(ThreadLocal.m_pArena);
		ThreadLocal.f_ForkedChild();

		for (auto &Arena : mp_NumaArenas)
		{
			Arena.mp_PoolThreadLocal.f_ForkedChildLocked();
			Arena.mp_Pool.f_ForkedChildLocked();
			Arena.mp_FreeSlabsLock.f_ForkedChildLocked();
			Arena.mp_ArenasLock.f_ForkedChildLocked();
			Arena.mp_FreeArenasLock.f_ForkedChildLocked();
			Arena.mp_ArenasNeedCleanupLock.f_ForkedChildLocked();
			Arena.f_ForkedChildLimitedArenas(ThreadLocal.m_pArena);
			Arena.mp_LimitedArenasCreateLock.f_ForkedChildLocked();
		}
		mp_NumaArenasLock.f_ForkedChildLocked();
		mp_HeapChunksLock.f_ForkedChild();
		for (auto &Arena : mp_NumaArenas)
			Arena.mp_Heap.f_ForkedChild();

		for (auto &Arena : mp_NumaArenas)
			Arena.mp_BackgroundCleanup.f_ForkedChild();
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_ForkedParent()
	{
		for (auto &Arena : mp_NumaArenas)
			Arena.mp_BackgroundCleanup.f_ForkedParent();
		mp_HeapChunksLock.f_ForkedParent();
	}

	// Ordered so that no thread holding a later lock waits for an earlier one
	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_Lock()
	{
		mp_NumaArenasLock.f_Lock();
		for (auto &Arena : mp_NumaArenas)
			Arena.mp_BackgroundCleanup.f_Lock();

		for (auto &Arena : mp_NumaArenas)
			Arena.mp_Heap.f_Lock();

		mp_HeapChunksLock.f_Lock();
		f_CheckoutManual();
		auto *pCheckedOut = mp_LocalArena->m_pArena;
		for (auto &Arena : mp_NumaArenas)
		{
			Arena.mp_LimitedArenasCreateLock.f_Lock();
			Arena.f_LockLimitedArenas(pCheckedOut);
			Arena.mp_ArenasNeedCleanupLock.f_Lock();
			Arena.mp_FreeArenasLock.f_Lock();
			Arena.mp_ArenasLock.f_Lock();
			Arena.mp_FreeSlabsLock.f_Lock();
			Arena.mp_Pool.f_Lock();
			Arena.mp_PoolThreadLocal.f_Lock();
		}
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_Unlock()
	{
		auto *pCheckedOut = mp_LocalArena->m_pArena;
		for (auto &Arena : mp_NumaArenas)
		{
			Arena.mp_PoolThreadLocal.f_Unlock();
			Arena.mp_Pool.f_Unlock();
			Arena.mp_FreeSlabsLock.f_Unlock();
			Arena.mp_ArenasLock.f_Unlock();
			Arena.mp_FreeArenasLock.f_Unlock();
			Arena.mp_ArenasNeedCleanupLock.f_Unlock();
			Arena.f_UnlockLimitedArenas(pCheckedOut);
			Arena.mp_LimitedArenasCreateLock.f_Unlock();
		}
		mp_HeapChunksLock.f_Unlock();
		for (auto &Arena : mp_NumaArenas)
			Arena.mp_Heap.f_Unlock();

		for (auto &Arena : mp_NumaArenas)
			Arena.mp_BackgroundCleanup.f_Unlock();
		mp_NumaArenasLock.f_Unlock();
		f_CheckinManual();
	}

	template <typename t_CParams>
	inline_always void *TCMemoryManager<t_CParams>::f_AllocWithSize(umint &_Size)
	{
		return f_AllocAlignedWithSize(_Size, 1);
	}

	template <typename t_CParams>
	inline_never void *TCMemoryManager<t_CParams>::f_Alloc(umint _Size)
	{
		return f_AllocAlignedInline(_Size, 1);
	}

	template <typename t_CParams>
	inline_always void *TCMemoryManager<t_CParams>::f_AllocInline(umint _Size)
	{
		return f_AllocAlignedInline(_Size, 1);
	}

	template <typename t_CParams>
	TCMemoryManagerNumaArena<t_CParams> *TCMemoryManager<t_CParams>::fp_GetAnyNumaArena()
	{
		DMibLock(mp_NumaArenasLock);
		return mp_NumaArenas.f_FindSmallest();
	}

	template <typename t_CParams>
	inline_always void *TCMemoryManager<t_CParams>::f_AllocWithSizeInline(umint &_Size)
	{
		return f_AllocAlignedWithSize(_Size, 1);
	}

	template <typename t_CParams>
	inline_never void *TCMemoryManager<t_CParams>::f_AllocAlignedWithSize(umint &_Size, umint _Alignment)
	{
		return f_AllocAlignedWithSizeInline(_Size, _Alignment);
	}

	template <typename t_CParams>
	inline_never void *TCMemoryManager<t_CParams>::f_AllocAligned(umint _Size, umint _Alignment)
	{
		return f_AllocAlignedInline(_Size, _Alignment);
	}

	template <typename t_CParams>
	inline_never void TCMemoryManager<t_CParams>::fp_AllocBatchSlowPath(umint _Size, umint _Alignment, NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const &_fFunctor)
	{
		auto *pLocalArena = mp_LocalArena.f_TryGet();
		if (_Size <= t_CParams::mc_MaxSlabAllocSize)
		{
			if (!pLocalArena) [[unlikely]]
			{
				if (fg_GetSys()->f_ThreadDestroyed()) [[unlikely]]
					return fp_AllocBatchWithTempCheckout(_Size, _fFunctor);
				pLocalArena = &(*mp_LocalArena);
			}
			auto &LocalArena = *pLocalArena;
			auto ReentrantScope = LocalArena.f_Reentrant();
			if (LocalArena.m_pArena)
				return LocalArena.m_pArena->f_AllocBatch(_Size, _fFunctor);
			return fp_AllocBatchWithCheckout(_Size, LocalArena, _fFunctor);
		}

		TCMemoryManagerNumaArena<t_CParams> *pNumaArena;
		if (!pLocalArena) [[unlikely]]
		{
			if (fg_GetSys()->f_ThreadDestroyed()) [[unlikely]]
				pNumaArena = fp_GetAnyNumaArena();
			else
				pNumaArena = mp_LocalArena->m_pNumaArena;
		}
		else
			pNumaArena = pLocalArena->m_pNumaArena;

		if (_Size <= t_CParams::mc_MaxHeapAllocSize)
		{
			TCMemoryManagerLimitedTemporaryReturn<t_CParams> Unlock(pLocalArena);
			while (true)
			{
				umint Size = _Size;
				auto pAlloc = pNumaArena->mp_Heap.f_AllocAlignedWithSize(Size, _Alignment);
				if (!_fFunctor(pAlloc, Size))
					break;
			}
			return;
		}
		while (true)
		{
			umint Size = _Size;
			DMibMemLightweightTrack
				(
					{
						if (fsp_ShouldTrackAlloc(pLocalArena))
							pLocalArena->f_TrackAlloc(mp_Allocator.f_SizePadded(_Size));
					}
				)
			;
			auto pRet = mp_Allocator.f_AllocAlignedWithSize(_Size, _Alignment, t_CParams::mc_AllocationFlags, pNumaArena->mp_NumaNode);
			if constexpr (mcp_bEnableCallbacks)
				this->f_OnAlloc((uint8 *)pRet, _Size);
			if (!_fFunctor(pRet, Size))
				break;
		}
	}

	template <typename t_CParams>
	inline_never void *TCMemoryManager<t_CParams>::fp_AllocAlignedSlowPath(umint &_Size, umint _Alignment)
	{
		auto *pLocalArena = mp_LocalArena.f_TryGet();
		if (_Size <= t_CParams::mc_MaxSlabAllocSize)
		{
			if (!pLocalArena) [[unlikely]]
			{
				if (fg_GetSys()->f_ThreadDestroyed()) [[unlikely]]
					return fp_AllocWithTempCheckout(_Size);
				pLocalArena = &(*mp_LocalArena);
			}
			auto &LocalArena = *pLocalArena;
			auto ReentrantScope = LocalArena.f_Reentrant();
			if (LocalArena.m_pArena)
				return LocalArena.m_pArena->f_AllocWithSize(_Size);
			return fp_AllocWithCheckout(_Size, LocalArena);
		}

		TCMemoryManagerNumaArena<t_CParams> *pNumaArena;
		if (!pLocalArena) [[unlikely]]
		{
			if (fg_GetSys()->f_ThreadDestroyed()) [[unlikely]]
				pNumaArena = fp_GetAnyNumaArena();
			else
				pNumaArena = mp_LocalArena->m_pNumaArena;
		}
		else
			pNumaArena = pLocalArena->m_pNumaArena;

		if (_Size <= t_CParams::mc_MaxHeapAllocSize)
		{
			TCMemoryManagerLimitedTemporaryReturn<t_CParams> Unlock(pLocalArena);
			return pNumaArena->mp_Heap.f_AllocAlignedWithSize(_Size, _Alignment);
		}

		DMibMemLightweightTrack
			(
				{
					if (fsp_ShouldTrackAlloc(pLocalArena))
						pLocalArena->f_TrackAlloc(mp_Allocator.f_SizePadded(_Size));
				}
			)
		;
		auto pRet = mp_Allocator.f_AllocAlignedWithSize(_Size, _Alignment, t_CParams::mc_AllocationFlags, pNumaArena->mp_NumaNode);
		if constexpr (mcp_bEnableCallbacks)
			this->f_OnAlloc((uint8 *)pRet, _Size);
		return pRet;
	}

	template <typename t_CParams>
	inline_always void *TCMemoryManager<t_CParams>::fp_TryAllocCached(umint _Size)
	{
		if (_Size > TCMemoryManagerArena<t_CParams>::CSizeClasses::mc_MaxLookupSize) [[unlikely]]
			return nullptr;

		auto *pLocalArena = mp_LocalArena.f_TryGet();
		if (!pLocalArena || !pLocalArena->m_pArena) [[unlikely]]
			return nullptr;

#if DMibConfig_Memory_Shims_Lightweight
		if (fsp_ShouldTrackAlloc(pLocalArena))
			return nullptr;
#endif

		// A cache hit calls no user code and cannot return the checkout reentrantly.
		return pLocalArena->m_pArena->fp_TryAllocCached(_Size);
	}

	template <typename t_CParams>
	inline_always void *TCMemoryManager<t_CParams>::f_AllocAlignedInline(umint _Size, umint _Alignment)
	{
		if constexpr (TCMemoryManagerArena<t_CParams>::mcp_bCacheBlocks)
		{
			_Size = NPrivate::fg_AlignAllocationSizeOrThrow(_Size, _Alignment);
			if (auto *pMemory = fp_TryAllocCached(_Size)) [[likely]]
				return pMemory;

			return fp_AllocAlignedSlowPath(_Size, _Alignment);
		}
		else
			return f_AllocAlignedWithSizeInline(_Size, _Alignment);
	}

	template <typename t_CParams>
	inline_always void *TCMemoryManager<t_CParams>::f_AllocAlignedWithSizeInline(umint &_Size, umint _Alignment)
	{
		_Size = NPrivate::fg_AlignAllocationSizeOrThrow(_Size, _Alignment);

		if constexpr (TCMemoryManagerArena<t_CParams>::mcp_bCacheBlocks)
		{
			if (auto *pMemory = fp_TryAllocCached(_Size)) [[likely]]
			{
				_Size = TCMemoryManagerArena<t_CParams>::fsp_GetAllocSize(_Size);

				return pMemory;
			}

			return fp_AllocAlignedSlowPath(_Size, _Alignment);
		}

		if (_Size <= t_CParams::mc_MaxSlabAllocSize) [[likely]]
		{
			auto *pLocalArena = mp_LocalArena.f_TryGet();
			if (!pLocalArena) [[unlikely]]
				goto l_SlowPath;
			auto &LocalArena = *pLocalArena;
			auto ReentrantScope = LocalArena.f_Reentrant();
			if (LocalArena.m_pArena) [[likely]]
				return LocalArena.m_pArena->f_AllocWithSize(_Size);
			return fp_AllocWithCheckout(_Size, LocalArena);
		}

	l_SlowPath:
		return fp_AllocAlignedSlowPath(_Size, _Alignment);
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_AllocBatch(umint _Size, umint _Alignment, NFunction::TCFunctionNoAlloc<bool (void *_pAlloc, umint _Size)> const &_fFunctor)
	{
		_Size = NPrivate::fg_AlignAllocationSizeOrThrow(_Size, _Alignment);

		if constexpr (TCMemoryManagerArena<t_CParams>::mcp_bCacheBlocks)
		{
			while (auto *pMemory = fp_TryAllocCached(_Size))
			{
				if (!_fFunctor(pMemory, TCMemoryManagerArena<t_CParams>::fsp_GetAllocSize(_Size)))
					return;
			}
		}

		if (_Size <= t_CParams::mc_MaxSlabAllocSize) [[likely]]
		{
			auto *pLocalArena = mp_LocalArena.f_TryGet();
			if (!pLocalArena) [[unlikely]]
				goto l_SlowPath;
			auto &LocalArena = *pLocalArena;
			auto ReentrantScope = LocalArena.f_Reentrant();
			if (LocalArena.m_pArena)
				return LocalArena.m_pArena->f_AllocBatch(_Size, _fFunctor);
			return fp_AllocBatchWithCheckout(_Size, LocalArena, _fFunctor);
		}

	l_SlowPath:
		return fp_AllocBatchSlowPath(_Size, _Alignment, _fFunctor);
	}

	template <typename t_CParams>
	umint TCMemoryManager<t_CParams>::f_SizePadded(umint _Size)
	{
		if (_Size <= t_CParams::mc_MaxSlabAllocSize)
			return TCMemoryManagerArena<t_CParams>::fsp_GetAllocSize(_Size);
		else if (_Size <= t_CParams::mc_MaxHeapAllocSize)
			return TCMemoryManagerArenaHeap<t_CParams>::fs_GetAllocSize(_Size);
		else
			return mp_Allocator.f_SizePadded(_Size);
	}

	template <typename t_CParams>
	inline_never void TCMemoryManager<t_CParams>::f_Free(void *_pMemory, umint _Size)
	{
		return f_FreeInline(_pMemory, _Size);
	}

	template <typename t_CParams>
	inline_never void TCMemoryManager<t_CParams>::f_FreeNoSize(void *_pMemory)
	{
		return f_FreeNoSizeInline(_pMemory);
	}

	template <typename t_CParams>
	inline_never void TCMemoryManager<t_CParams>::fp_FreeSlowPath(void *_pMemory, umint _Size)
	{
		uint8 *pEndOfSlab = fg_AlignUp((uint8 *)_pMemory + 1, t_CParams::mc_SlabSize);
		CMemoryManagerSlabSharedPostfixHeader *pHeader = (CMemoryManagerSlabSharedPostfixHeader *)(pEndOfSlab - sizeof(CMemoryManagerSlabSharedPostfixHeader));

		if ((_Size != 0 && _Size <= t_CParams::mc_MaxSlabAllocSize) || (_Size == 0 && pHeader->f_GetMagic() == NPrivate::fg_CalcMagic(pEndOfSlab, mp_Magic))) [[likely]]
		{
			DMibFastCheck(pHeader->f_GetMagic() == NPrivate::fg_CalcMagic(pEndOfSlab, mp_Magic));

			TCMemoryManagerSlabShared<t_CParams> *pSlab = (TCMemoryManagerSlabShared<t_CParams> *)(pEndOfSlab - pHeader->m_SlabStartOffset);

			auto *pLocalArena = mp_LocalArena.f_TryGet();
			if (!pLocalArena) [[unlikely]]
			{
				if (fg_GetSys()->f_ThreadDestroyed()) [[unlikely]]
				{
					pSlab->m_pArena->f_FreeOtherThread(_pMemory, pSlab, nullptr);
					return;
				}
				pLocalArena = &(*mp_LocalArena);
			}

			auto &LocalArena = *pLocalArena;

			DMibMemLightweightTrack
				(
					{
						if (fsp_ShouldTrackAlloc(&LocalArena))
							LocalArena.f_TrackFree(pSlab->m_pArena->f_Size(_pMemory, pSlab));
					}
				)
			;

			auto ReentrantScope = LocalArena.f_Reentrant();
			if (pSlab->m_pArena == LocalArena.m_pArena)
				pSlab->m_pArena->f_FreeThisThread(_pMemory, pSlab);
			else
				pSlab->m_pArena->f_FreeOtherThread(_pMemory, pSlab, &LocalArena);
			return;
		}

		if (_Size == 0 || _Size <= t_CParams::mc_MaxHeapAllocSize)
		{
			TCMemoryManagerLimitedTemporaryReturn<t_CParams> Unlock(*this);

			TCMemoryManagerArenaHeapChunk<t_CParams> *pChunk;
			bool bIsChunk;
			{
				DMibLockRead(mp_HeapChunksLock);
				pChunk = mp_HeapChunks.f_FindLargestLessThanEqual(_pMemory);
				bIsChunk = pChunk && (uint8 *)_pMemory < pChunk->f_GetEndAddress();
			}

			if (bIsChunk)
			{
				DMibMemLightweightTrack
					(
						{
							auto *pLocalArena = mp_LocalArena.f_TryGet();
							if (fsp_ShouldTrackAlloc(pLocalArena))
								pLocalArena->f_TrackFree(pChunk->f_GetHeap()->f_Size(_pMemory, pChunk));
						}
					)
				;
				pChunk->f_GetHeap()->f_Free(_pMemory, pChunk);
				return;
			}
			else
				DMibFastCheck(_Size == 0);
		}

		if constexpr (mcp_bEnableCallbacks)
			this->f_OnFree((uint8 *)_pMemory);

		DMibMemLightweightTrack
			(
				{
					auto *pLocalArena = mp_LocalArena.f_TryGet();
					if (fsp_ShouldTrackAlloc(pLocalArena))
						pLocalArena->f_TrackFree(mp_Allocator.f_Size(_pMemory));
				}
			)
		;

		if (_Size)
			mp_Allocator.f_Free(_pMemory, _Size);
		else
			mp_Allocator.f_FreeNoSize(_pMemory);
	}

	template <typename t_CParams>
	inline_always bool TCMemoryManager<t_CParams>::fp_TryFreeSlab(void *_pMemory, TCMemoryManagerSlabShared<t_CParams> *_pSlab)
	{
		auto *pLocalArena = mp_LocalArena.f_TryGet();
		if (!pLocalArena) [[unlikely]]
			return false;

		if constexpr (TCMemoryManagerArena<t_CParams>::mcp_bCacheBlocks)
		{
#if DMibConfig_Memory_Shims_Lightweight
			if (fsp_ShouldTrackAlloc(pLocalArena))
				return false;
#endif

			return pLocalArena->m_pArena == _pSlab->m_pArena && pLocalArena->m_pArena->fp_TryCacheBlock(_pMemory, _pSlab);
		}
		else
		{
			DMibMemLightweightTrack
				(
					{
						if (fsp_ShouldTrackAlloc(pLocalArena))
							pLocalArena->f_TrackFree(_pSlab->m_pArena->f_Size(_pMemory, _pSlab));
					}
				)
			;

			auto ReentrantScope = pLocalArena->f_Reentrant();
			if (_pSlab->m_pArena == pLocalArena->m_pArena)
				_pSlab->m_pArena->f_FreeThisThread(_pMemory, _pSlab);
			else
				_pSlab->m_pArena->f_FreeOtherThread(_pMemory, _pSlab, pLocalArena);

			return true;
		}
	}

	template <typename t_CParams>
	inline_always void TCMemoryManager<t_CParams>::f_FreeInline(void *_pMemory, umint _Size)
	{
		if (!_pMemory)
			return;

		DMibFastCheck(_Size != 0);

		if (_Size <= t_CParams::mc_MaxSlabAllocSize) [[likely]]
		{
			uint8 *pEndOfSlab = fg_AlignUp((uint8 *)_pMemory + 1, t_CParams::mc_SlabSize);
			CMemoryManagerSlabSharedPostfixHeader *pHeader = (CMemoryManagerSlabSharedPostfixHeader *)(pEndOfSlab - sizeof(CMemoryManagerSlabSharedPostfixHeader));

			DMibFastCheck(pHeader->f_GetMagic() == NPrivate::fg_CalcMagic(pEndOfSlab, mp_Magic));

			TCMemoryManagerSlabShared<t_CParams> *pSlab = (TCMemoryManagerSlabShared<t_CParams> *)(pEndOfSlab - pHeader->m_SlabStartOffset);

			if (fp_TryFreeSlab(_pMemory, pSlab))
				return;
		}

		fp_FreeSlowPath(_pMemory, _Size);
	}

	template <typename t_CParams>
	inline_always void TCMemoryManager<t_CParams>::f_FreeNoSizeInline(void *_pMemory)
	{
		if (!_pMemory)
			return;

		uint8 *pEndOfSlab = fg_AlignUp((uint8 *)_pMemory + 1, t_CParams::mc_SlabSize);
		CMemoryManagerSlabSharedPostfixHeader *pHeader = (CMemoryManagerSlabSharedPostfixHeader *)(pEndOfSlab - sizeof(CMemoryManagerSlabSharedPostfixHeader));

		// Unsized frees are compatibility ABI paths such as C free and third-party unsized delete. Malterlib C++ code is compiled to use sized frees, so large heap blocks from
		// internal code do not normally reach this footer classifier. A forged footer attack requires both allocator metadata disclosure and attacker-controlled bytes at the
		// would-be footer inside a heap allocation. Do not harden this by checking mp_HeapChunks first: that would put a locked tree lookup on every unsized free.
		if (pHeader->f_GetMagic() == NPrivate::fg_CalcMagic(pEndOfSlab, mp_Magic)) [[likely]]
		{
			TCMemoryManagerSlabShared<t_CParams> *pSlab = (TCMemoryManagerSlabShared<t_CParams> *)(pEndOfSlab - pHeader->m_SlabStartOffset);

			if (fp_TryFreeSlab(_pMemory, pSlab))
				return;
		}

		fp_FreeSlowPath(_pMemory, 0);
	}

	///
	/// Checkout
	/// ========

	template <typename t_CParams>
	inline_always TCMemoryManagerCheckoutLight<t_CParams> TCMemoryManager<t_CParams>::fp_Checkout(TCMemoryManagerThreadLocal<t_CParams> &_ThreadLocal)
	{
		DMibFastCheck(!_ThreadLocal.m_bInLightCheckout);
		DMibFastCheck(!_ThreadLocal.m_pArena);
		fp_CheckoutHelper(_ThreadLocal);

#if DMibEnableSafeCheck > 0
		_ThreadLocal.m_bInLightCheckout = true;
#endif
		return this;
	}

	template <typename t_CParams>
	inline_always TCMemoryManagerArena<t_CParams> *TCMemoryManager<t_CParams>::fp_CheckoutHelper(TCMemoryManagerThreadLocal<t_CParams> &_ThreadLocal)
	{
		DMibFastCheck(!_ThreadLocal.m_pArena);
		auto pArena = _ThreadLocal.m_pPreferredArena;
		if (pArena) [[likely]]
		{
			if (!pArena->mp_LockState.m_Lock.f_TryLockNoSanitize()) [[unlikely]]
			{
				if (mp_nMaxArenas) [[unlikely]]
					return fp_CheckoutHelperSlowPath(_ThreadLocal);
				else
				{
					++pArena->mp_LockState.m_LockContended;
					pArena->mp_LockState.m_Lock.f_LockNoSanitize();
					--pArena->mp_LockState.m_LockContended;
				}
			}

			_ThreadLocal.m_pArena = pArena;
			return pArena;
		}

		return fp_CheckoutHelperSlowPath(_ThreadLocal);
	}

	template <typename t_CParams>
	inline_never TCMemoryManagerArena<t_CParams> *TCMemoryManager<t_CParams>::fp_CheckoutHelperSlowPath(TCMemoryManagerThreadLocal<t_CParams> &_ThreadLocal)
	{
		auto pNumaArena = _ThreadLocal.m_pNumaArena;

		if (mp_nMaxArenas == 0)
		{
			auto pArena = pNumaArena->f_NewArena();
			_ThreadLocal.m_pArena = pArena;
			_ThreadLocal.m_pPreferredArena = pArena;
			return pArena;
		}

		if (_ThreadLocal.m_pPreferredArena) [[likely]]
		{
			umint iLimitedArena = _ThreadLocal.m_pPreferredArena->mp_iLimitedArena;
			auto &LimitedArena = pNumaArena->mp_LimitedArenas[iLimitedArena];
			auto *pArena = LimitedArena.f_Load(NAtomic::gc_MemoryOrder_Relaxed);
			if (pArena->mp_LockState.m_Lock.f_TryLockNoSanitize()) [[likely]]
			{
				_ThreadLocal.m_pArena = pArena;
				return pArena;
			}
			if (t_CParams::mc_MaxArenas == 1 || mp_nMaxArenas == 1)
			{
				++pArena->mp_LockState.m_LockContended;
				pArena->mp_LockState.m_Lock.f_LockNoSanitize();
				--pArena->mp_LockState.m_LockContended;

				_ThreadLocal.m_pArena = pArena;
				return pArena;
			}
		}

		umint iLimitedArena;
		if (t_CParams::mc_MaxArenas == 1 || mp_nMaxArenas == 1)
			iLimitedArena = 0;
		else
			iLimitedArena = _ThreadLocal.m_LimitedRandom.template f_GetValue<uint32>() & (mp_nMaxArenas - 1);

		auto &LimitedArena = pNumaArena->mp_LimitedArenas[iLimitedArena];
		auto *pArena = LimitedArena.f_Load(NAtomic::gc_MemoryOrder_Relaxed);
		if (!pArena) [[unlikely]]
		{
			DMibLock(pNumaArena->mp_LimitedArenasCreateLock);
			pArena = LimitedArena.f_Load();
			if (!pArena)
			{
				pArena = pNumaArena->f_NewArena();
				pArena->mp_iLimitedArena = iLimitedArena;
				_ThreadLocal.m_pArena = pArena;
				LimitedArena.f_Store(pArena);
				return pArena;
			}
		}

		if (pArena->mp_LockState.m_Lock.f_TryLockNoSanitize()) [[likely]]
		{
			_ThreadLocal.m_pArena = pArena;
			return pArena;
		}
		else
		{
			++pArena->mp_LockState.m_LockContended;
			pArena->mp_LockState.m_Lock.f_LockNoSanitize();
			--pArena->mp_LockState.m_LockContended;
		}

		_ThreadLocal.m_pArena = pArena;
		return pArena;
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_CheckoutManual()
	{
		auto &ThreadLocal = *mp_LocalArena;
		if (ThreadLocal.m_pArena)
			ThreadLocal.m_pArena->mp_LockState.m_CheckoutCount.f_FetchAdd(1, NAtomic::gc_MemoryOrder_Relaxed);
		else
			fp_CheckoutHelper(ThreadLocal)->mp_LockState.m_CheckoutCount.f_FetchAdd(1, NAtomic::gc_MemoryOrder_Relaxed);
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_CheckinManual()
	{
		auto &ThreadLocal = *mp_LocalArena;
		DMibFastCheck(ThreadLocal.m_pArena);

		ThreadLocal.f_ReturnCheckout();
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_CheckinManualLight()
	{
		auto &ThreadLocal = *mp_LocalArena;
		DMibFastCheck(ThreadLocal.m_pArena);

		ThreadLocal.f_ReturnCheckoutLight();
	}

	template <typename t_CParams>
	bool TCMemoryManager<t_CParams>::f_IsCheckedOut()
	{
		if (mp_bThreadLocalsDestroyed || fg_GetSys()->f_ThreadDestroyed())
			return false;

		auto &ThreadLocal = *mp_LocalArena;
		return !!ThreadLocal.m_pArena;
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_LazyReturnCheckout()
	{
		if (!mp_LocalArena.f_IsValid()) [[unlikely]]
			return;
		auto &ThreadLocal = *mp_LocalArena;
		if (ThreadLocal.m_bLazyCheckout && !ThreadLocal.m_Reentrant)
		{
			ThreadLocal.m_bLazyCheckout = false;
			ThreadLocal.f_ReturnCheckout();
		}
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_LazyReturnCheckoutPrevent()
	{
		if (!mp_LocalArena.f_IsValid()) [[unlikely]]
			return;
		auto &ThreadLocal = *mp_LocalArena;
		++ThreadLocal.m_TemporaryReturnCheckoutCount;
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_LazyReturnCheckoutAllow()
	{
		if (!mp_LocalArena.f_IsValid()) [[unlikely]]
			return;
		auto &ThreadLocal = *mp_LocalArena;
		--ThreadLocal.m_TemporaryReturnCheckoutCount;
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_CanDoLazyCheckout()
	{
		if (mp_nMaxArenas != 0)
			return;

		mp_bCanDoLazyCheckout = true;
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_ReturnCheckoutVirtual()
	{
		auto &ThreadLocal = *mp_LocalArena;
		DMibFastCheck(ThreadLocal.m_pArena);

		ThreadLocal.f_ReturnCheckout();
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_TemporaryReturn()
	{
		auto &ThreadLocal = *mp_LocalArena;
		ThreadLocal.f_TemporaryReturn();
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_TemporaryGetBack()
	{
		auto &ThreadLocal = *mp_LocalArena;
		ThreadLocal.f_TemporaryGetBack();
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_TakeOwnership()
	{
		auto &ThreadLocal = *mp_LocalArena;
		ThreadLocal.f_TakeOwnership();
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_RelinquishOwnership()
	{
		auto &ThreadLocal = *mp_LocalArena;
		ThreadLocal.f_RelinquishOwnership();
	}

	template <typename t_CParams>
	void TCMemoryManager<t_CParams>::f_GarbageCollectLocalArena(bool _bDecommit)
	{
		auto &ThreadLocal = *mp_LocalArena;
		ThreadLocal.f_GarbageCollectLocalArena(_bDecommit);
	}

	template <typename t_CParams>
	bool TCMemoryManager<t_CParams>::f_GarbageCollectLocalArenaIfPending()
	{
		auto &ThreadLocal = *mp_LocalArena;
		return ThreadLocal.f_GarbageCollectLocalArenaIfPending();
	}

	template <typename t_CParams>
	TCMemoryManagerCheckout<t_CParams> TCMemoryManager<t_CParams>::f_CheckoutForce()
	{
		if (mp_bThreadLocalsDestroyed || fg_GetSys()->f_ThreadDestroyed())
			return nullptr;

		auto &ThreadLocal = *mp_LocalArena;
		if (ThreadLocal.m_pArena)
			ThreadLocal.m_pArena->mp_LockState.m_CheckoutCount.f_FetchAdd(1, NAtomic::gc_MemoryOrder_Relaxed);
		else
			fp_CheckoutHelper(ThreadLocal)->mp_LockState.m_CheckoutCount.f_FetchAdd(1, NAtomic::gc_MemoryOrder_Relaxed);

		return this;
	}

	template <typename t_CParams>
	TCMemoryManagerCheckout<t_CParams> TCMemoryManager<t_CParams>::f_Checkout()
	{
		if (mp_nMaxArenas != 0 || mp_bThreadLocalsDestroyed || fg_GetSys()->f_ThreadDestroyed())
			return nullptr;

		auto &ThreadLocal = *mp_LocalArena;
		if (ThreadLocal.m_pArena)
			ThreadLocal.m_pArena->mp_LockState.m_CheckoutCount.f_FetchAdd(1, NAtomic::gc_MemoryOrder_Relaxed);
		else
			fp_CheckoutHelper(ThreadLocal)->mp_LockState.m_CheckoutCount.f_FetchAdd(1, NAtomic::gc_MemoryOrder_Relaxed);

		return this;
	}

	template <typename t_CParams>
	CMemoryManagerCheckout TCMemoryManager<t_CParams>::f_CheckoutVirtual()
	{
		if (mp_nMaxArenas != 0)
			return nullptr;

		auto &ThreadLocal = *mp_LocalArena;
		if (ThreadLocal.m_pArena)
			ThreadLocal.m_pArena->mp_LockState.m_CheckoutCount.f_FetchAdd(1, NAtomic::gc_MemoryOrder_Relaxed);
		else
			fp_CheckoutHelper(ThreadLocal)->mp_LockState.m_CheckoutCount.f_FetchAdd(1, NAtomic::gc_MemoryOrder_Relaxed);

		return this;
	}

	///
	/// Checkout
	/// ========

	template <typename t_CParams>
	TCMemoryManagerCheckout<t_CParams>::TCMemoryManagerCheckout(TCMemoryManagerCheckout &&_Other)
		: mp_pMemoryManager(_Other.mp_pMemoryManager)
	{
		_Other.mp_pMemoryManager = nullptr;
	}

	template <typename t_CParams>
	TCMemoryManagerCheckout<t_CParams> &TCMemoryManagerCheckout<t_CParams>::operator = (TCMemoryManagerCheckout<t_CParams> &&_Other)
	{
		if (mp_pMemoryManager)
			mp_pMemoryManager->f_CheckinManual();

		mp_pMemoryManager = _Other.mp_pMemoryManager;
		_Other.mp_pMemoryManager = nullptr;
		return *this;
	}

	template <typename t_CParams>
	TCMemoryManagerCheckout<t_CParams>::TCMemoryManagerCheckout(TCMemoryManager<t_CParams> *_pMemoryManager)
		: mp_pMemoryManager(_pMemoryManager)
	{
	}

	template <typename t_CParams>
	TCMemoryManagerCheckout<t_CParams>::~TCMemoryManagerCheckout()
	{
		if (mp_pMemoryManager)
			mp_pMemoryManager->f_CheckinManual();
	}

	template <typename t_CParams>
	bool TCMemoryManagerCheckout<t_CParams>::f_IsValid() const
	{
		return !!mp_pMemoryManager;
	}

	///
	/// Light checkout
	/// ==============

	template <typename t_CParams>
	TCMemoryManagerCheckoutLight<t_CParams>::TCMemoryManagerCheckoutLight(TCMemoryManagerCheckoutLight &&_Other)
		: mp_pMemoryManager(_Other.mp_pMemoryManager)
	{
		_Other.mp_pMemoryManager = nullptr;
	}

	template <typename t_CParams>
	TCMemoryManagerCheckoutLight<t_CParams> &TCMemoryManagerCheckoutLight<t_CParams>::operator = (TCMemoryManagerCheckoutLight<t_CParams> &&_Other)
	{
		if (mp_pMemoryManager)
			mp_pMemoryManager->f_CheckinManualLight();

		mp_pMemoryManager = _Other.mp_pMemoryManager;
		_Other.mp_pMemoryManager = nullptr;
		return *this;
	}

	template <typename t_CParams>
	TCMemoryManagerCheckoutLight<t_CParams>::TCMemoryManagerCheckoutLight(TCMemoryManager<t_CParams> *_pMemoryManager)
		: mp_pMemoryManager(_pMemoryManager)
	{
	}

	template <typename t_CParams>
	TCMemoryManagerCheckoutLight<t_CParams>::~TCMemoryManagerCheckoutLight()
	{
		if (mp_pMemoryManager)
			mp_pMemoryManager->f_CheckinManualLight();
	}
}
