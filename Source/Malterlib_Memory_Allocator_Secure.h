// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#pragma once

#include <Mib/Core/Core>

namespace NMib::NMemory
{
	/************************************************************************************************\
	||¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯¯||
	|| Secure Allocator
	||______________________________________________________________________________________________||
	\************************************************************************************************/

	template <typename t_CBaseAllocator, bool t_bStatic = t_CBaseAllocator::mc_bMethodsStatic>
	struct TCAllocator_Secure : public t_CBaseAllocator
	{
		using CBaseAllocator = t_CBaseAllocator;
		using t_CBaseAllocator::operator <=>;
		using t_CBaseAllocator::operator ==;

		void *f_Realloc(void *_pMem, umint &_Size, umint _OldSize, EAllocationFlag _AllocFlags = EAllocationFlag_None, ENumaNode _NumaNode = ENumaNode_Default);
		auto f_ReallocDebug
			(
				void *_pMem
				, umint &_Size
				, umint _OldSize
				, DMibStaticStorage ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibFreshStorage void *f_Resize(void *_pMem, umint &_Size, umint _OldSize, EAllocationFlag _AllocFlags = EAllocationFlag_None, ENumaNode _NumaNode = ENumaNode_Default);
		DMibFreshStorage auto f_ResizeDebug
			(
				void *_pMem
				, umint &_Size
				, umint _OldSize
				, DMibStaticStorage ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		void f_Free(void *_pBlock, umint _Size);
		void f_FreeNoSize(void *_pBlock);
	};

	template <typename t_CBaseAllocator>
	struct TCAllocator_Secure<t_CBaseAllocator, true> : public t_CBaseAllocator
	{
		using CBaseAllocator = t_CBaseAllocator;
		using t_CBaseAllocator::operator <=>;
		using t_CBaseAllocator::operator ==;

		DMibNamedAsMemberFunction static void *f_Realloc
			(
				void *_pMem
				, umint &_Size
				, umint _OldSize
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		DMibNamedAsMemberFunction static auto f_ReallocDebug
			(
				void *_pMem
				, umint &_Size
				, umint _OldSize
				, DMibStaticStorage ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibFreshStorage DMibNamedAsMemberFunction static void *f_Resize
			(
				void *_pMem
				, umint &_Size
				, umint _OldSize
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
		;
		DMibFreshStorage DMibNamedAsMemberFunction static auto f_ResizeDebug
			(
				void *_pMem
				, umint &_Size
				, umint _OldSize
				, DMibStaticStorage ch8 const *_pFile
				, aint _Line
				, EHeapDebugFlag _Flags = EHeapDebugFlag_None
				, EAllocationFlag _AllocFlags = EAllocationFlag_None
				, ENumaNode _NumaNode = ENumaNode_Default
			)
			-> void *
		;
		DMibNamedAsMemberFunction static void f_Free(void *_pBlock, umint _Size);
		DMibNamedAsMemberFunction static void f_FreeNoSize(void *_pBlock);
	};

	struct CAllocator_HeapSecure : public TCAllocator_Secure<CAllocator_Heap, true>
	{
		using TCAllocator_Secure<CAllocator_Heap, true>::operator <=>;
		using TCAllocator_Secure<CAllocator_Heap, true>::operator ==;
	};
}
