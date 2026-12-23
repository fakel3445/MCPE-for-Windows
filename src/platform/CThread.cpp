/*
 *  CThread.cpp
 *  oxeye
 *
 *  Created by aegzorz on 2007-02-09.
 *  Copyright 2007 Mojang AB. All rights reserved.
 *
 */

#include "CThread.h"

#ifdef MCPE_WEB
#include <vector>
#include <algorithm>
namespace {
	std::vector<CThread*>& webQueue() { static std::vector<CThread*> q; return q; }
}
#endif



	CThread::CThread( pthread_fn threadFunc, void* threadParam )
	{
	#ifdef MCPE_WEB
		mp_threadFunc = threadFunc;
		mp_param = threadParam;
		m_queued = true;
		webQueue().push_back(this);
	#endif
	#if defined(WIN32) && !defined(MCPE_WEB) && !defined(MCPE_MAC)
		mp_threadFunc = (LPTHREAD_START_ROUTINE) threadFunc;
		
		m_threadHandle = CreateThread(
			NULL,				// pointer to security attributes
			NULL,               // initial thread stack size
			mp_threadFunc,		// pointer to thread function
			threadParam,        // argument for new thread
			NULL,               // creation flags
			&m_threadID        // pointer to receive thread ID
		);
	#endif
	#if defined(LINUX) || defined(ANDROID) || defined(__APPLE__) || defined(POSIX)
		mp_threadFunc = (pthread_fn)threadFunc;

		pthread_attr_init(&m_attributes);
	#ifndef MCPE_MAC // Mac: joinable, the destructor joins it (joining a detached thread is not allowed)
		pthread_attr_setdetachstate( &m_attributes, PTHREAD_CREATE_DETACHED );
	#endif
		/*int error =*/ pthread_create(&m_thread, &m_attributes, mp_threadFunc,threadParam);
	#endif
	#ifdef MACOSX
		mp_threadFunc = (TaskProc) threadFunc;
	
		MPCreateTask(
			mp_threadFunc,		// pointer to thread function
			threadParam,		// argument for new thread
			0,					// initial thread stack size
			NULL,				// queue id
			NULL,				// termination param 1
			NULL,				// termination param 2
			0,					// task options
			&m_threadID			// pointer to receive task ID
		);
	#endif
	}
	
	void CThread::sleep( const unsigned int millis )
	{
		#ifdef MCPE_WEB
			(void)millis; // nothing to wait for without threads
		#endif
		#if defined(WIN32) && !defined(MCPE_WEB) && !defined(MCPE_MAC)
			Sleep( millis );
		#endif
		#if defined(LINUX) || defined(ANDROID) || defined(__APPLE__) || defined(POSIX)
			usleep(millis * 1000);
		#endif
	}

	#ifdef MCPE_WEB
	bool CThread::hasPending() { return !webQueue().empty(); }

	bool CThread::runPending()
	{
		std::vector<CThread*>& q = webQueue();
		if (q.empty()) return false;
		CThread* t = q.front();
		q.erase(q.begin());
		t->m_queued = false;
		t->mp_threadFunc(t->mp_param);
		return true;
	}
	#endif

	CThread::~CThread()
	{
	#ifdef MCPE_WEB
		if (m_queued) { // never ran: take it out of the queue
			std::vector<CThread*>& q = webQueue();
			q.erase(std::remove(q.begin(), q.end(), this), q.end());
		}
	#endif
	#if defined(WIN32) && !defined(MCPE_WEB) && !defined(MCPE_MAC)
		TerminateThread(m_threadHandle, 0);
	#endif
	#if defined(LINUX) || defined(ANDROID) || defined(__APPLE__) || defined(POSIX)
		pthread_join(m_thread, NULL);
		pthread_attr_destroy(&m_attributes);
	#endif
	}


