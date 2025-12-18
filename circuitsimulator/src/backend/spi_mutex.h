#pragma once

#ifdef _WIN32
#include <windows.h>
typedef CRITICAL_SECTION spi_mutex_t;
#define spi_mutex_init(m)    InitializeCriticalSection(m)
#define spi_mutex_lock(m)    EnterCriticalSection(m)
#define spi_mutex_unlock(m)  LeaveCriticalSection(m)
#define spi_mutex_destroy(m) DeleteCriticalSection(m)
#else
#include <pthread.h>
typedef pthread_mutex_t spi_mutex_t;
#define spi_mutex_init(m)    pthread_mutex_init(m, NULL)
#define spi_mutex_lock(m)    pthread_mutex_lock(m)
#define spi_mutex_unlock(m)  pthread_mutex_unlock(m)
#define spi_mutex_destroy(m) pthread_mutex_destroy(m)
#endif