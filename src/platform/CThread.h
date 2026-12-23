/*
 *  CThread.h
 *  Created by aegzorz on 2007-02-09.
 *  Copyright 2007 Oxeye. All rights reserved.
 */

#ifndef _OX_CORE_CTHREAD_H_
#define _OX_CORE_CTHREAD_H_

#if defined(WIN32) && !defined(MCPE_WEB) && !defined(MCPE_MAC)
	#include <windows.h>
#endif

typedef void *( * pthread_fn )( void * );

#if defined(LINUX) || defined(ANDROID) || defined(__APPLE__) || defined(POSIX)
	#include <pthread.h>
	#include <unistd.h>

#endif
#ifdef MACOSX
	#include <CoreServices/CoreServices.h>
	#include <unistd.h>
#endif

	class CThread
	{
	public:
		CThread( pthread_fn threadFunc, void* threadParam );

		virtual ~CThread();
		
		static void sleep( const unsigned int millis );
	#ifdef MCPE_WEB
		// Runs the oldest queued job (blocking). Returns false if there was none.
		static bool runPending();
		static bool hasPending();
	#endif
	
	private:
	#if defined(WIN32) && !defined(MCPE_WEB) && !defined(MCPE_MAC)
		LPTHREAD_START_ROUTINE		mp_threadFunc;
		DWORD						m_threadID;
		HANDLE						m_threadHandle;
	#endif
	#if defined(LINUX) || defined(ANDROID) || defined(__APPLE__) || defined(POSIX)
		pthread_fn					mp_threadFunc;
		pthread_t					m_thread;
		pthread_attr_t				m_attributes;
	#endif
	#ifdef MACOSX
		TaskProc					mp_threadFunc;
		MPTaskID					m_threadID;
	#endif
	#ifdef MCPE_WEB
		// Browser build: no threads. The job is queued and run by CThread::runPending()
		// on the main thread (one job per call, called by the main loop between two frames).
		pthread_fn					mp_threadFunc;
		void*						mp_param;
		bool						m_queued;
	#endif
	
	};



#endif // _OX_CORE_CTHREAD_H_
