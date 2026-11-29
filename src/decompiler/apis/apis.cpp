#include "decompiler/apis/apis.h"
#include "decompiler/prototypes/prototypes.h"
#include "base/strings/strings.h"

const wchar_t* const decompiler::api_table [ ] = {

	L"HANDLE __stdcall CreateFileW(LPCWSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, LPSECURITY_ATTRIBUTES lpSecurityAttributes, DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, HANDLE hTemplateFile)",
	L"HANDLE __stdcall CreateFileA(LPCSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, LPSECURITY_ATTRIBUTES lpSecurityAttributes, DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, HANDLE hTemplateFile)",
	L"HANDLE __stdcall CreateFile2(LPCWSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, DWORD dwCreationDisposition, LPCREATEFILE2_EXTENDED_PARAMETERS pCreateExParams)",
	L"BOOL __stdcall ReadFile(HANDLE hFile, LPVOID lpBuffer, DWORD nNumberOfBytesToRead, LPDWORD lpNumberOfBytesRead, LPOVERLAPPED lpOverlapped)",
	L"BOOL __stdcall WriteFile(HANDLE hFile, LPCVOID lpBuffer, DWORD nNumberOfBytesToWrite, LPDWORD lpNumberOfBytesWritten, LPOVERLAPPED lpOverlapped)",
	L"BOOL __stdcall ReadFileEx(HANDLE hFile, LPVOID lpBuffer, DWORD nNumberOfBytesToRead, LPOVERLAPPED lpOverlapped, LPOVERLAPPED_COMPLETION_ROUTINE lpCompletionRoutine)",
	L"BOOL __stdcall WriteFileEx(HANDLE hFile, LPCVOID lpBuffer, DWORD nNumberOfBytesToWrite, LPOVERLAPPED lpOverlapped, LPOVERLAPPED_COMPLETION_ROUTINE lpCompletionRoutine)",
	L"BOOL __stdcall CloseHandle(HANDLE hObject)",
	L"BOOL __stdcall DuplicateHandle(HANDLE hSourceProcessHandle, HANDLE hSourceHandle, HANDLE hTargetProcessHandle, LPHANDLE lpTargetHandle, DWORD dwDesiredAccess, BOOL bInheritHandle, DWORD dwOptions)",
	L"BOOL __stdcall DeviceIoControl(HANDLE hDevice, DWORD dwIoControlCode, LPVOID lpInBuffer, DWORD nInBufferSize, LPVOID lpOutBuffer, DWORD nOutBufferSize, LPDWORD lpBytesReturned, LPOVERLAPPED lpOverlapped)",
	L"BOOL __stdcall FlushFileBuffers(HANDLE hFile)",
	L"BOOL __stdcall GetFileSizeEx(HANDLE hFile, PLARGE_INTEGER lpFileSize)",
	L"DWORD __stdcall GetFileSize(HANDLE hFile, LPDWORD lpFileSizeHigh)",
	L"DWORD __stdcall GetFileType(HANDLE hFile)",
	L"BOOL __stdcall SetFilePointerEx(HANDLE hFile, LARGE_INTEGER liDistanceToMove, PLARGE_INTEGER lpNewFilePointer, DWORD dwMoveMethod)",
	L"DWORD __stdcall SetFilePointer(HANDLE hFile, LONG lDistanceToMove, PLONG lpDistanceToMoveHigh, DWORD dwMoveMethod)",
	L"BOOL __stdcall SetEndOfFile(HANDLE hFile)",
	L"BOOL __stdcall GetFileInformationByHandle(HANDLE hFile, LPBY_HANDLE_FILE_INFORMATION lpFileInformation)",
	L"BOOL __stdcall GetFileInformationByHandleEx(HANDLE hFile, DWORD FileInformationClass, LPVOID lpFileInformation, DWORD dwBufferSize)",
	L"BOOL __stdcall SetFileInformationByHandle(HANDLE hFile, DWORD FileInformationClass, LPVOID lpFileInformation, DWORD dwBufferSize)",
	L"BOOL __stdcall GetFileTime(HANDLE hFile, LPFILETIME lpCreationTime, LPFILETIME lpLastAccessTime, LPFILETIME lpLastWriteTime)",
	L"BOOL __stdcall SetFileTime(HANDLE hFile, const FILETIME *lpCreationTime, const FILETIME *lpLastAccessTime, const FILETIME *lpLastWriteTime)",
	L"DWORD __stdcall GetFileAttributesW(LPCWSTR lpFileName)",
	L"DWORD __stdcall GetFileAttributesA(LPCSTR lpFileName)",
	L"BOOL __stdcall GetFileAttributesExW(LPCWSTR lpFileName, DWORD fInfoLevelId, LPVOID lpFileInformation)",
	L"BOOL __stdcall SetFileAttributesW(LPCWSTR lpFileName, DWORD dwFileAttributes)",
	L"BOOL __stdcall DeleteFileW(LPCWSTR lpFileName)",
	L"BOOL __stdcall DeleteFileA(LPCSTR lpFileName)",
	L"BOOL __stdcall CopyFileW(LPCWSTR lpExistingFileName, LPCWSTR lpNewFileName, BOOL bFailIfExists)",
	L"BOOL __stdcall CopyFileExW(LPCWSTR lpExistingFileName, LPCWSTR lpNewFileName, LPPROGRESS_ROUTINE lpProgressRoutine, LPVOID lpData, LPBOOL pbCancel, DWORD dwCopyFlags)",
	L"BOOL __stdcall MoveFileW(LPCWSTR lpExistingFileName, LPCWSTR lpNewFileName)",
	L"BOOL __stdcall MoveFileExW(LPCWSTR lpExistingFileName, LPCWSTR lpNewFileName, DWORD dwFlags)",
	L"BOOL __stdcall ReplaceFileW(LPCWSTR lpReplacedFileName, LPCWSTR lpReplacementFileName, LPCWSTR lpBackupFileName, DWORD dwReplaceFlags, LPVOID lpExclude, LPVOID lpReserved)",
	L"BOOL __stdcall CreateDirectoryW(LPCWSTR lpPathName, LPSECURITY_ATTRIBUTES lpSecurityAttributes)",
	L"BOOL __stdcall CreateDirectoryA(LPCSTR lpPathName, LPSECURITY_ATTRIBUTES lpSecurityAttributes)",
	L"BOOL __stdcall RemoveDirectoryW(LPCWSTR lpPathName)",
	L"HANDLE __stdcall FindFirstFileW(LPCWSTR lpFileName, LPWIN32_FIND_DATAW lpFindFileData)",
	L"HANDLE __stdcall FindFirstFileA(LPCSTR lpFileName, LPWIN32_FIND_DATAA lpFindFileData)",
	L"HANDLE __stdcall FindFirstFileExW(LPCWSTR lpFileName, DWORD fInfoLevelId, LPVOID lpFindFileData, DWORD fSearchOp, LPVOID lpSearchFilter, DWORD dwAdditionalFlags)",
	L"BOOL __stdcall FindNextFileW(HANDLE hFindFile, LPWIN32_FIND_DATAW lpFindFileData)",
	L"BOOL __stdcall FindNextFileA(HANDLE hFindFile, LPWIN32_FIND_DATAA lpFindFileData)",
	L"BOOL __stdcall FindClose(HANDLE hFindFile)",
	L"DWORD __stdcall GetFullPathNameW(LPCWSTR lpFileName, DWORD nBufferLength, LPWSTR lpBuffer, LPWSTR *lpFilePart)",
	L"DWORD __stdcall GetLongPathNameW(LPCWSTR lpszShortPath, LPWSTR lpszLongPath, DWORD cchBuffer)",
	L"DWORD __stdcall GetTempPathW(DWORD nBufferLength, LPWSTR lpBuffer)",
	L"DWORD __stdcall GetTempPath2W(DWORD BufferLength, LPWSTR Buffer)",
	L"UINT __stdcall GetTempFileNameW(LPCWSTR lpPathName, LPCWSTR lpPrefixString, UINT uUnique, LPWSTR lpTempFileName)",
	L"DWORD __stdcall GetCurrentDirectoryW(DWORD nBufferLength, LPWSTR lpBuffer)",
	L"BOOL __stdcall SetCurrentDirectoryW(LPCWSTR lpPathName)",
	L"UINT __stdcall GetSystemDirectoryW(LPWSTR lpBuffer, UINT uSize)",
	L"UINT __stdcall GetWindowsDirectoryW(LPWSTR lpBuffer, UINT uSize)",
	L"UINT __stdcall GetSystemWindowsDirectoryW(LPWSTR lpBuffer, UINT uSize)",
	L"UINT __stdcall GetDriveTypeW(LPCWSTR lpRootPathName)",
	L"DWORD __stdcall GetLogicalDrives()",
	L"BOOL __stdcall GetDiskFreeSpaceExW(LPCWSTR lpDirectoryName, PULARGE_INTEGER lpFreeBytesAvailableToCaller, PULARGE_INTEGER lpTotalNumberOfBytes, PULARGE_INTEGER lpTotalNumberOfFreeBytes)",
	L"BOOL __stdcall GetVolumeInformationW(LPCWSTR lpRootPathName, LPWSTR lpVolumeNameBuffer, DWORD nVolumeNameSize, LPDWORD lpVolumeSerialNumber, LPDWORD lpMaximumComponentLength, LPDWORD lpFileSystemFlags, LPWSTR lpFileSystemNameBuffer, DWORD nFileSystemNameSize)",
	L"HANDLE __stdcall CreateFileMappingW(HANDLE hFile, LPSECURITY_ATTRIBUTES lpFileMappingAttributes, DWORD flProtect, DWORD dwMaximumSizeHigh, DWORD dwMaximumSizeLow, LPCWSTR lpName)",
	L"HANDLE __stdcall CreateFileMappingA(HANDLE hFile, LPSECURITY_ATTRIBUTES lpFileMappingAttributes, DWORD flProtect, DWORD dwMaximumSizeHigh, DWORD dwMaximumSizeLow, LPCSTR lpName)",
	L"HANDLE __stdcall OpenFileMappingW(DWORD dwDesiredAccess, BOOL bInheritHandle, LPCWSTR lpName)",
	L"LPVOID __stdcall MapViewOfFile(HANDLE hFileMappingObject, DWORD dwDesiredAccess, DWORD dwFileOffsetHigh, DWORD dwFileOffsetLow, SIZE_T dwNumberOfBytesToMap)",
	L"LPVOID __stdcall MapViewOfFileEx(HANDLE hFileMappingObject, DWORD dwDesiredAccess, DWORD dwFileOffsetHigh, DWORD dwFileOffsetLow, SIZE_T dwNumberOfBytesToMap, LPVOID lpBaseAddress)",
	L"BOOL __stdcall UnmapViewOfFile(LPCVOID lpBaseAddress)",
	L"BOOL __stdcall FlushViewOfFile(LPCVOID lpBaseAddress, SIZE_T dwNumberOfBytesToFlush)",

	L"LPVOID __stdcall VirtualAlloc(LPVOID lpAddress, SIZE_T dwSize, DWORD flAllocationType, DWORD flProtect)",
	L"LPVOID __stdcall VirtualAllocEx(HANDLE hProcess, LPVOID lpAddress, SIZE_T dwSize, DWORD flAllocationType, DWORD flProtect)",
	L"BOOL __stdcall VirtualFree(LPVOID lpAddress, SIZE_T dwSize, DWORD dwFreeType)",
	L"BOOL __stdcall VirtualFreeEx(HANDLE hProcess, LPVOID lpAddress, SIZE_T dwSize, DWORD dwFreeType)",
	L"BOOL __stdcall VirtualProtect(LPVOID lpAddress, SIZE_T dwSize, DWORD flNewProtect, PDWORD lpflOldProtect)",
	L"BOOL __stdcall VirtualProtectEx(HANDLE hProcess, LPVOID lpAddress, SIZE_T dwSize, DWORD flNewProtect, PDWORD lpflOldProtect)",
	L"SIZE_T __stdcall VirtualQuery(LPCVOID lpAddress, PMEMORY_BASIC_INFORMATION lpBuffer, SIZE_T dwLength)",
	L"SIZE_T __stdcall VirtualQueryEx(HANDLE hProcess, LPCVOID lpAddress, PMEMORY_BASIC_INFORMATION lpBuffer, SIZE_T dwLength)",
	L"BOOL __stdcall VirtualLock(LPVOID lpAddress, SIZE_T dwSize)",
	L"BOOL __stdcall VirtualUnlock(LPVOID lpAddress, SIZE_T dwSize)",
	L"BOOL __stdcall ReadProcessMemory(HANDLE hProcess, LPCVOID lpBaseAddress, LPVOID lpBuffer, SIZE_T nSize, SIZE_T *lpNumberOfBytesRead)",
	L"BOOL __stdcall WriteProcessMemory(HANDLE hProcess, LPVOID lpBaseAddress, LPCVOID lpBuffer, SIZE_T nSize, SIZE_T *lpNumberOfBytesWritten)",
	L"BOOL __stdcall FlushInstructionCache(HANDLE hProcess, LPCVOID lpBaseAddress, SIZE_T dwSize)",
	L"HANDLE __stdcall GetProcessHeap()",
	L"DWORD __stdcall GetProcessHeaps(DWORD NumberOfHeaps, PHANDLE ProcessHeaps)",
	L"HANDLE __stdcall HeapCreate(DWORD flOptions, SIZE_T dwInitialSize, SIZE_T dwMaximumSize)",
	L"BOOL __stdcall HeapDestroy(HANDLE hHeap)",
	L"LPVOID __stdcall HeapAlloc(HANDLE hHeap, DWORD dwFlags, SIZE_T dwBytes)",
	L"LPVOID __stdcall HeapReAlloc(HANDLE hHeap, DWORD dwFlags, LPVOID lpMem, SIZE_T dwBytes)",
	L"BOOL __stdcall HeapFree(HANDLE hHeap, DWORD dwFlags, LPVOID lpMem)",
	L"SIZE_T __stdcall HeapSize(HANDLE hHeap, DWORD dwFlags, LPCVOID lpMem)",
	L"BOOL __stdcall HeapSetInformation(HANDLE HeapHandle, DWORD HeapInformationClass, PVOID HeapInformation, SIZE_T HeapInformationLength)",
	L"HLOCAL __stdcall LocalAlloc(UINT uFlags, SIZE_T uBytes)",
	L"HLOCAL __stdcall LocalReAlloc(HLOCAL hMem, SIZE_T uBytes, UINT uFlags)",
	L"HLOCAL __stdcall LocalFree(HLOCAL hMem)",
	L"HGLOBAL __stdcall GlobalAlloc(UINT uFlags, SIZE_T dwBytes)",
	L"HGLOBAL __stdcall GlobalReAlloc(HGLOBAL hMem, SIZE_T dwBytes, UINT uFlags)",
	L"HGLOBAL __stdcall GlobalFree(HGLOBAL hMem)",
	L"LPVOID __stdcall GlobalLock(HGLOBAL hMem)",
	L"BOOL __stdcall GlobalUnlock(HGLOBAL hMem)",
	L"SIZE_T __stdcall GlobalSize(HGLOBAL hMem)",

	L"FARPROC __stdcall GetProcAddress(HMODULE hModule, LPCSTR lpProcName)",
	L"HMODULE __stdcall LoadLibraryW(LPCWSTR lpLibFileName)",
	L"HMODULE __stdcall LoadLibraryA(LPCSTR lpLibFileName)",
	L"HMODULE __stdcall LoadLibraryExW(LPCWSTR lpLibFileName, HANDLE hFile, DWORD dwFlags)",
	L"HMODULE __stdcall LoadLibraryExA(LPCSTR lpLibFileName, HANDLE hFile, DWORD dwFlags)",
	L"BOOL __stdcall FreeLibrary(HMODULE hLibModule)",
	L"void __stdcall FreeLibraryAndExitThread(HMODULE hLibModule, DWORD dwExitCode)",
	L"HMODULE __stdcall GetModuleHandleW(LPCWSTR lpModuleName)",
	L"HMODULE __stdcall GetModuleHandleA(LPCSTR lpModuleName)",
	L"BOOL __stdcall GetModuleHandleExW(DWORD dwFlags, LPCWSTR lpModuleName, HMODULE *phModule)",
	L"BOOL __stdcall GetModuleHandleExA(DWORD dwFlags, LPCSTR lpModuleName, HMODULE *phModule)",
	L"DWORD __stdcall GetModuleFileNameW(HMODULE hModule, LPWSTR lpFilename, DWORD nSize)",
	L"DWORD __stdcall GetModuleFileNameA(HMODULE hModule, LPSTR lpFilename, DWORD nSize)",
	L"BOOL __stdcall DisableThreadLibraryCalls(HMODULE hLibModule)",
	L"BOOL __stdcall SetDllDirectoryW(LPCWSTR lpPathName)",
	L"BOOL __stdcall SetDefaultDllDirectories(DWORD DirectoryFlags)",
	L"HRSRC __stdcall FindResourceW(HMODULE hModule, LPCWSTR lpName, LPCWSTR lpType)",
	L"HRSRC __stdcall FindResourceExW(HMODULE hModule, LPCWSTR lpType, LPCWSTR lpName, WORD wLanguage)",
	L"HGLOBAL __stdcall LoadResource(HMODULE hModule, HRSRC hResInfo)",
	L"LPVOID __stdcall LockResource(HGLOBAL hResData)",
	L"DWORD __stdcall SizeofResource(HMODULE hModule, HRSRC hResInfo)",

	L"void __stdcall Sleep(DWORD dwMilliseconds)",
	L"DWORD __stdcall SleepEx(DWORD dwMilliseconds, BOOL bAlertable)",
	L"void __stdcall ExitProcess(UINT uExitCode)",
	L"void __stdcall ExitThread(DWORD dwExitCode)",
	L"BOOL __stdcall TerminateProcess(HANDLE hProcess, UINT uExitCode)",
	L"BOOL __stdcall TerminateThread(HANDLE hThread, DWORD dwExitCode)",
	L"BOOL __stdcall GetExitCodeProcess(HANDLE hProcess, LPDWORD lpExitCode)",
	L"BOOL __stdcall GetExitCodeThread(HANDLE hThread, LPDWORD lpExitCode)",
	L"DWORD __stdcall GetLastError()",
	L"void __stdcall SetLastError(DWORD dwErrCode)",
	L"HANDLE __stdcall CreateThread(LPSECURITY_ATTRIBUTES lpThreadAttributes, SIZE_T dwStackSize, LPTHREAD_START_ROUTINE lpStartAddress, LPVOID lpParameter, DWORD dwCreationFlags, LPDWORD lpThreadId)",
	L"HANDLE __stdcall CreateRemoteThread(HANDLE hProcess, LPSECURITY_ATTRIBUTES lpThreadAttributes, SIZE_T dwStackSize, LPTHREAD_START_ROUTINE lpStartAddress, LPVOID lpParameter, DWORD dwCreationFlags, LPDWORD lpThreadId)",
	L"HANDLE __stdcall CreateRemoteThreadEx(HANDLE hProcess, LPSECURITY_ATTRIBUTES lpThreadAttributes, SIZE_T dwStackSize, LPTHREAD_START_ROUTINE lpStartAddress, LPVOID lpParameter, DWORD dwCreationFlags, LPPROC_THREAD_ATTRIBUTE_LIST lpAttributeList, LPDWORD lpThreadId)",
	L"HANDLE __stdcall OpenThread(DWORD dwDesiredAccess, BOOL bInheritHandle, DWORD dwThreadId)",
	L"DWORD __stdcall SuspendThread(HANDLE hThread)",
	L"DWORD __stdcall ResumeThread(HANDLE hThread)",
	L"BOOL __stdcall GetThreadContext(HANDLE hThread, LPCONTEXT lpContext)",
	L"BOOL __stdcall SetThreadContext(HANDLE hThread, const CONTEXT *lpContext)",
	L"BOOL __stdcall SetThreadPriority(HANDLE hThread, int nPriority)",
	L"int __stdcall GetThreadPriority(HANDLE hThread)",
	L"DWORD_PTR __stdcall SetThreadAffinityMask(HANDLE hThread, DWORD_PTR dwThreadAffinityMask)",
	L"HRESULT __stdcall SetThreadDescription(HANDLE hThread, PCWSTR lpThreadDescription)",
	L"BOOL __stdcall SwitchToThread()",
	L"DWORD __stdcall QueueUserAPC(PAPCFUNC pfnAPC, HANDLE hThread, ULONG_PTR dwData)",
	L"BOOL __stdcall CreateProcessW(LPCWSTR lpApplicationName, LPWSTR lpCommandLine, LPSECURITY_ATTRIBUTES lpProcessAttributes, LPSECURITY_ATTRIBUTES lpThreadAttributes, BOOL bInheritHandles, DWORD dwCreationFlags, LPVOID lpEnvironment, LPCWSTR lpCurrentDirectory, LPSTARTUPINFOW lpStartupInfo, LPPROCESS_INFORMATION lpProcessInformation)",
	L"BOOL __stdcall CreateProcessA(LPCSTR lpApplicationName, LPSTR lpCommandLine, LPSECURITY_ATTRIBUTES lpProcessAttributes, LPSECURITY_ATTRIBUTES lpThreadAttributes, BOOL bInheritHandles, DWORD dwCreationFlags, LPVOID lpEnvironment, LPCSTR lpCurrentDirectory, LPSTARTUPINFOA lpStartupInfo, LPPROCESS_INFORMATION lpProcessInformation)",
	L"BOOL __stdcall CreateProcessAsUserW(HANDLE hToken, LPCWSTR lpApplicationName, LPWSTR lpCommandLine, LPSECURITY_ATTRIBUTES lpProcessAttributes, LPSECURITY_ATTRIBUTES lpThreadAttributes, BOOL bInheritHandles, DWORD dwCreationFlags, LPVOID lpEnvironment, LPCWSTR lpCurrentDirectory, LPSTARTUPINFOW lpStartupInfo, LPPROCESS_INFORMATION lpProcessInformation)",
	L"UINT __stdcall WinExec(LPCSTR lpCmdLine, UINT uCmdShow)",
	L"HANDLE __stdcall OpenProcess(DWORD dwDesiredAccess, BOOL bInheritHandle, DWORD dwProcessId)",
	L"HANDLE __stdcall GetCurrentProcess()",
	L"HANDLE __stdcall GetCurrentThread()",
	L"DWORD __stdcall GetCurrentProcessId()",
	L"DWORD __stdcall GetCurrentThreadId()",
	L"DWORD __stdcall GetProcessId(HANDLE Process)",
	L"DWORD __stdcall GetThreadId(HANDLE Thread)",
	L"BOOL __stdcall IsWow64Process(HANDLE hProcess, PBOOL Wow64Process)",
	L"BOOL __stdcall IsWow64Process2(HANDLE hProcess, USHORT *pProcessMachine, USHORT *pNativeMachine)",
	L"BOOL __stdcall QueryFullProcessImageNameW(HANDLE hProcess, DWORD dwFlags, LPWSTR lpExeName, PDWORD lpdwSize)",
	L"BOOL __stdcall GetProcessTimes(HANDLE hProcess, LPFILETIME lpCreationTime, LPFILETIME lpExitTime, LPFILETIME lpKernelTime, LPFILETIME lpUserTime)",
	L"BOOL __stdcall SetPriorityClass(HANDLE hProcess, DWORD dwPriorityClass)",
	L"BOOL __stdcall ProcessIdToSessionId(DWORD dwProcessId, DWORD *pSessionId)",
	L"HANDLE __stdcall CreateToolhelp32Snapshot(DWORD dwFlags, DWORD th32ProcessID)",
	L"BOOL __stdcall Process32FirstW(HANDLE hSnapshot, LPPROCESSENTRY32W lppe)",
	L"BOOL __stdcall Process32NextW(HANDLE hSnapshot, LPPROCESSENTRY32W lppe)",
	L"BOOL __stdcall Module32FirstW(HANDLE hSnapshot, LPMODULEENTRY32W lpme)",
	L"BOOL __stdcall Module32NextW(HANDLE hSnapshot, LPMODULEENTRY32W lpme)",
	L"BOOL __stdcall Thread32First(HANDLE hSnapshot, LPTHREADENTRY32 lpte)",
	L"BOOL __stdcall Thread32Next(HANDLE hSnapshot, LPTHREADENTRY32 lpte)",
	L"BOOL __stdcall K32EnumProcesses(DWORD *lpidProcess, DWORD cb, LPDWORD lpcbNeeded)",
	L"BOOL __stdcall K32EnumProcessModules(HANDLE hProcess, HMODULE *lphModule, DWORD cb, LPDWORD lpcbNeeded)",
	L"DWORD __stdcall K32GetModuleBaseNameW(HANDLE hProcess, HMODULE hModule, LPWSTR lpBaseName, DWORD nSize)",
	L"DWORD __stdcall K32GetModuleFileNameExW(HANDLE hProcess, HMODULE hModule, LPWSTR lpFilename, DWORD nSize)",
	L"BOOL __stdcall K32GetModuleInformation(HANDLE hProcess, HMODULE hModule, LPMODULEINFO lpmodinfo, DWORD cb)",

	L"DWORD __stdcall WaitForSingleObject(HANDLE hHandle, DWORD dwMilliseconds)",
	L"DWORD __stdcall WaitForSingleObjectEx(HANDLE hHandle, DWORD dwMilliseconds, BOOL bAlertable)",
	L"DWORD __stdcall WaitForMultipleObjects(DWORD nCount, const HANDLE *lpHandles, BOOL bWaitAll, DWORD dwMilliseconds)",
	L"DWORD __stdcall WaitForMultipleObjectsEx(DWORD nCount, const HANDLE *lpHandles, BOOL bWaitAll, DWORD dwMilliseconds, BOOL bAlertable)",
	L"DWORD __stdcall SignalObjectAndWait(HANDLE hObjectToSignal, HANDLE hObjectToWaitOn, DWORD dwMilliseconds, BOOL bAlertable)",
	L"HANDLE __stdcall CreateMutexW(LPSECURITY_ATTRIBUTES lpMutexAttributes, BOOL bInitialOwner, LPCWSTR lpName)",
	L"HANDLE __stdcall CreateMutexA(LPSECURITY_ATTRIBUTES lpMutexAttributes, BOOL bInitialOwner, LPCSTR lpName)",
	L"HANDLE __stdcall CreateMutexExW(LPSECURITY_ATTRIBUTES lpMutexAttributes, LPCWSTR lpName, DWORD dwFlags, DWORD dwDesiredAccess)",
	L"HANDLE __stdcall OpenMutexW(DWORD dwDesiredAccess, BOOL bInheritHandle, LPCWSTR lpName)",
	L"BOOL __stdcall ReleaseMutex(HANDLE hMutex)",
	L"HANDLE __stdcall CreateEventW(LPSECURITY_ATTRIBUTES lpEventAttributes, BOOL bManualReset, BOOL bInitialState, LPCWSTR lpName)",
	L"HANDLE __stdcall CreateEventA(LPSECURITY_ATTRIBUTES lpEventAttributes, BOOL bManualReset, BOOL bInitialState, LPCSTR lpName)",
	L"HANDLE __stdcall CreateEventExW(LPSECURITY_ATTRIBUTES lpEventAttributes, LPCWSTR lpName, DWORD dwFlags, DWORD dwDesiredAccess)",
	L"HANDLE __stdcall OpenEventW(DWORD dwDesiredAccess, BOOL bInheritHandle, LPCWSTR lpName)",
	L"BOOL __stdcall SetEvent(HANDLE hEvent)",
	L"BOOL __stdcall ResetEvent(HANDLE hEvent)",
	L"HANDLE __stdcall CreateSemaphoreW(LPSECURITY_ATTRIBUTES lpSemaphoreAttributes, LONG lInitialCount, LONG lMaximumCount, LPCWSTR lpName)",
	L"HANDLE __stdcall CreateSemaphoreExW(LPSECURITY_ATTRIBUTES lpSemaphoreAttributes, LONG lInitialCount, LONG lMaximumCount, LPCWSTR lpName, DWORD dwFlags, DWORD dwDesiredAccess)",
	L"BOOL __stdcall ReleaseSemaphore(HANDLE hSemaphore, LONG lReleaseCount, LPLONG lpPreviousCount)",
	L"HANDLE __stdcall CreateWaitableTimerW(LPSECURITY_ATTRIBUTES lpTimerAttributes, BOOL bManualReset, LPCWSTR lpTimerName)",
	L"HANDLE __stdcall CreateWaitableTimerExW(LPSECURITY_ATTRIBUTES lpTimerAttributes, LPCWSTR lpTimerName, DWORD dwFlags, DWORD dwDesiredAccess)",
	L"BOOL __stdcall SetWaitableTimer(HANDLE hTimer, const LARGE_INTEGER *lpDueTime, LONG lPeriod, PTIMERAPCROUTINE pfnCompletionRoutine, LPVOID lpArgToCompletionRoutine, BOOL fResume)",
	L"BOOL __stdcall CancelWaitableTimer(HANDLE hTimer)",
	L"void __stdcall InitializeCriticalSection(LPCRITICAL_SECTION lpCriticalSection)",
	L"BOOL __stdcall InitializeCriticalSectionEx(LPCRITICAL_SECTION lpCriticalSection, DWORD dwSpinCount, DWORD Flags)",
	L"BOOL __stdcall InitializeCriticalSectionAndSpinCount(LPCRITICAL_SECTION lpCriticalSection, DWORD dwSpinCount)",
	L"void __stdcall EnterCriticalSection(LPCRITICAL_SECTION lpCriticalSection)",
	L"BOOL __stdcall TryEnterCriticalSection(LPCRITICAL_SECTION lpCriticalSection)",
	L"void __stdcall LeaveCriticalSection(LPCRITICAL_SECTION lpCriticalSection)",
	L"void __stdcall DeleteCriticalSection(LPCRITICAL_SECTION lpCriticalSection)",
	L"void __stdcall InitializeSRWLock(PSRWLOCK SRWLock)",
	L"void __stdcall AcquireSRWLockExclusive(PSRWLOCK SRWLock)",
	L"void __stdcall ReleaseSRWLockExclusive(PSRWLOCK SRWLock)",
	L"void __stdcall AcquireSRWLockShared(PSRWLOCK SRWLock)",
	L"void __stdcall ReleaseSRWLockShared(PSRWLOCK SRWLock)",
	L"BOOLEAN __stdcall TryAcquireSRWLockExclusive(PSRWLOCK SRWLock)",
	L"BOOLEAN __stdcall TryAcquireSRWLockShared(PSRWLOCK SRWLock)",
	L"void __stdcall InitializeConditionVariable(PCONDITION_VARIABLE ConditionVariable)",
	L"BOOL __stdcall SleepConditionVariableSRW(PCONDITION_VARIABLE ConditionVariable, PSRWLOCK SRWLock, DWORD dwMilliseconds, ULONG Flags)",
	L"BOOL __stdcall SleepConditionVariableCS(PCONDITION_VARIABLE ConditionVariable, PCRITICAL_SECTION CriticalSection, DWORD dwMilliseconds)",
	L"void __stdcall WakeConditionVariable(PCONDITION_VARIABLE ConditionVariable)",
	L"void __stdcall WakeAllConditionVariable(PCONDITION_VARIABLE ConditionVariable)",
	L"BOOL __stdcall InitOnceExecuteOnce(PINIT_ONCE InitOnce, PINIT_ONCE_FN InitFn, PVOID Parameter, LPVOID *Context)",
	L"BOOL __stdcall WaitOnAddress(volatile void *Address, PVOID CompareAddress, SIZE_T AddressSize, DWORD dwMilliseconds)",
	L"void __stdcall WakeByAddressSingle(PVOID Address)",
	L"void __stdcall WakeByAddressAll(PVOID Address)",
	L"DWORD __stdcall TlsAlloc()",
	L"LPVOID __stdcall TlsGetValue(DWORD dwTlsIndex)",
	L"BOOL __stdcall TlsSetValue(DWORD dwTlsIndex, LPVOID lpTlsValue)",
	L"BOOL __stdcall TlsFree(DWORD dwTlsIndex)",
	L"DWORD __stdcall FlsAlloc(PFLS_CALLBACK_FUNCTION lpCallback)",
	L"PVOID __stdcall FlsGetValue(DWORD dwFlsIndex)",
	L"BOOL __stdcall FlsSetValue(DWORD dwFlsIndex, PVOID lpFlsData)",
	L"BOOL __stdcall FlsFree(DWORD dwFlsIndex)",
	L"PTP_WORK __stdcall CreateThreadpoolWork(PTP_WORK_CALLBACK pfnwk, PVOID pv, PTP_CALLBACK_ENVIRON pcbe)",
	L"void __stdcall SubmitThreadpoolWork(PTP_WORK pwk)",
	L"void __stdcall WaitForThreadpoolWorkCallbacks(PTP_WORK pwk, BOOL fCancelPendingCallbacks)",
	L"void __stdcall CloseThreadpoolWork(PTP_WORK pwk)",
	L"HANDLE __stdcall CreateIoCompletionPort(HANDLE FileHandle, HANDLE ExistingCompletionPort, ULONG_PTR CompletionKey, DWORD NumberOfConcurrentThreads)",
	L"BOOL __stdcall GetQueuedCompletionStatus(HANDLE CompletionPort, LPDWORD lpNumberOfBytesTransferred, PULONG_PTR lpCompletionKey, LPOVERLAPPED *lpOverlapped, DWORD dwMilliseconds)",
	L"BOOL __stdcall PostQueuedCompletionStatus(HANDLE CompletionPort, DWORD dwNumberOfBytesTransferred, ULONG_PTR dwCompletionKey, LPOVERLAPPED lpOverlapped)",
	L"BOOL __stdcall GetOverlappedResult(HANDLE hFile, LPOVERLAPPED lpOverlapped, LPDWORD lpNumberOfBytesTransferred, BOOL bWait)",
	L"BOOL __stdcall CancelIo(HANDLE hFile)",
	L"BOOL __stdcall CancelIoEx(HANDLE hFile, LPOVERLAPPED lpOverlapped)",
	L"HANDLE __stdcall CreateNamedPipeW(LPCWSTR lpName, DWORD dwOpenMode, DWORD dwPipeMode, DWORD nMaxInstances, DWORD nOutBufferSize, DWORD nInBufferSize, DWORD nDefaultTimeOut, LPSECURITY_ATTRIBUTES lpSecurityAttributes)",
	L"BOOL __stdcall ConnectNamedPipe(HANDLE hNamedPipe, LPOVERLAPPED lpOverlapped)",
	L"BOOL __stdcall DisconnectNamedPipe(HANDLE hNamedPipe)",
	L"BOOL __stdcall CreatePipe(PHANDLE hReadPipe, PHANDLE hWritePipe, LPSECURITY_ATTRIBUTES lpPipeAttributes, DWORD nSize)",
	L"BOOL __stdcall PeekNamedPipe(HANDLE hNamedPipe, LPVOID lpBuffer, DWORD nBufferSize, LPDWORD lpBytesRead, LPDWORD lpTotalBytesAvail, LPDWORD lpBytesLeftThisMessage)",
	L"BOOL __stdcall WaitNamedPipeW(LPCWSTR lpNamedPipeName, DWORD nTimeOut)",

	L"BOOL __stdcall QueryPerformanceCounter(LARGE_INTEGER *lpPerformanceCount)",
	L"BOOL __stdcall QueryPerformanceFrequency(LARGE_INTEGER *lpFrequency)",
	L"DWORD __stdcall GetTickCount()",
	L"ULONGLONG __stdcall GetTickCount64()",
	L"void __stdcall GetSystemTimeAsFileTime(LPFILETIME lpSystemTimeAsFileTime)",
	L"void __stdcall GetSystemTimePreciseAsFileTime(LPFILETIME lpSystemTimeAsFileTime)",
	L"void __stdcall GetSystemTime(LPSYSTEMTIME lpSystemTime)",
	L"void __stdcall GetLocalTime(LPSYSTEMTIME lpSystemTime)",
	L"BOOL __stdcall FileTimeToSystemTime(const FILETIME *lpFileTime, LPSYSTEMTIME lpSystemTime)",
	L"BOOL __stdcall SystemTimeToFileTime(const SYSTEMTIME *lpSystemTime, LPFILETIME lpFileTime)",
	L"BOOL __stdcall FileTimeToLocalFileTime(const FILETIME *lpFileTime, LPFILETIME lpLocalFileTime)",
	L"DWORD __stdcall GetTimeZoneInformation(LPTIME_ZONE_INFORMATION lpTimeZoneInformation)",
	L"void __stdcall GetStartupInfoW(LPSTARTUPINFOW lpStartupInfo)",
	L"void __stdcall GetStartupInfoA(LPSTARTUPINFOA lpStartupInfo)",
	L"LPWSTR __stdcall GetCommandLineW()",
	L"LPSTR __stdcall GetCommandLineA()",
	L"LPWCH __stdcall GetEnvironmentStringsW()",
	L"BOOL __stdcall FreeEnvironmentStringsW(LPWCH penv)",
	L"DWORD __stdcall GetEnvironmentVariableW(LPCWSTR lpName, LPWSTR lpBuffer, DWORD nSize)",
	L"DWORD __stdcall GetEnvironmentVariableA(LPCSTR lpName, LPSTR lpBuffer, DWORD nSize)",
	L"BOOL __stdcall SetEnvironmentVariableW(LPCWSTR lpName, LPCWSTR lpValue)",
	L"DWORD __stdcall ExpandEnvironmentStringsW(LPCWSTR lpSrc, LPWSTR lpDst, DWORD nSize)",
	L"DWORD __stdcall ExpandEnvironmentStringsA(LPCSTR lpSrc, LPSTR lpDst, DWORD nSize)",
	L"BOOL __stdcall GetComputerNameW(LPWSTR lpBuffer, LPDWORD nSize)",
	L"BOOL __stdcall GetComputerNameExW(DWORD NameType, LPWSTR lpBuffer, LPDWORD nSize)",
	L"BOOL __stdcall GetComputerNameExA(DWORD NameType, LPSTR lpBuffer, LPDWORD nSize)",
	L"BOOL __stdcall SetComputerNameExW(DWORD NameType, LPCWSTR lpBuffer)",
	L"void __stdcall GetSystemInfo(LPSYSTEM_INFO lpSystemInfo)",
	L"void __stdcall GetNativeSystemInfo(LPSYSTEM_INFO lpSystemInfo)",
	L"BOOL __stdcall GlobalMemoryStatusEx(LPMEMORYSTATUSEX lpBuffer)",
	L"BOOL __stdcall GetVersionExW(LPOSVERSIONINFOW lpVersionInformation)",
	L"DWORD __stdcall GetVersion()",
	L"BOOL __stdcall IsProcessorFeaturePresent(DWORD ProcessorFeature)",
	L"BOOL __stdcall IsDebuggerPresent()",
	L"BOOL __stdcall CheckRemoteDebuggerPresent(HANDLE hProcess, PBOOL pbDebuggerPresent)",
	L"void __stdcall DebugBreak()",
	L"void __stdcall OutputDebugStringW(LPCWSTR lpOutputString)",
	L"void __stdcall OutputDebugStringA(LPCSTR lpOutputString)",
	L"LPTOP_LEVEL_EXCEPTION_FILTER __stdcall SetUnhandledExceptionFilter(LPTOP_LEVEL_EXCEPTION_FILTER lpTopLevelExceptionFilter)",
	L"LONG __stdcall UnhandledExceptionFilter(struct _EXCEPTION_POINTERS *ExceptionInfo)",
	L"PVOID __stdcall AddVectoredExceptionHandler(ULONG First, PVECTORED_EXCEPTION_HANDLER Handler)",
	L"void __cdecl __setusermatherr(_UserMathErrorFunctionPointer UserMathErrorFunction)",
	L"ULONG __stdcall RemoveVectoredExceptionHandler(PVOID Handle)",
	L"void __stdcall RaiseException(DWORD dwExceptionCode, DWORD dwExceptionFlags, DWORD nNumberOfArguments, const ULONG_PTR *lpArguments)",
	L"void __stdcall RaiseFailFastException(PEXCEPTION_RECORD pExceptionRecord, PCONTEXT pContextRecord, DWORD dwFlags)",
	L"UINT __stdcall SetErrorMode(UINT uMode)",
	L"DWORD __stdcall FormatMessageW(DWORD dwFlags, LPCVOID lpSource, DWORD dwMessageId, DWORD dwLanguageId, LPWSTR lpBuffer, DWORD nSize, va_list *Arguments)",
	L"DWORD __stdcall FormatMessageA(DWORD dwFlags, LPCVOID lpSource, DWORD dwMessageId, DWORD dwLanguageId, LPSTR lpBuffer, DWORD nSize, va_list *Arguments)",
	L"BOOL __stdcall SetConsoleCtrlHandler(PHANDLER_ROUTINE HandlerRoutine, BOOL Add)",
	L"HANDLE __stdcall GetStdHandle(DWORD nStdHandle)",
	L"BOOL __stdcall SetStdHandle(DWORD nStdHandle, HANDLE hHandle)",
	L"BOOL __stdcall WriteConsoleW(HANDLE hConsoleOutput, const void *lpBuffer, DWORD nNumberOfCharsToWrite, LPDWORD lpNumberOfCharsWritten, LPVOID lpReserved)",
	L"BOOL __stdcall ReadConsoleW(HANDLE hConsoleInput, LPVOID lpBuffer, DWORD nNumberOfCharsToRead, LPDWORD lpNumberOfCharsRead, PCONSOLE_READCONSOLE_CONTROL pInputControl)",
	L"BOOL __stdcall GetConsoleMode(HANDLE hConsoleHandle, LPDWORD lpMode)",
	L"BOOL __stdcall SetConsoleMode(HANDLE hConsoleHandle, DWORD dwMode)",
	L"UINT __stdcall GetConsoleOutputCP()",
	L"UINT __stdcall GetConsoleCP()",
	L"BOOL __stdcall SetConsoleOutputCP(UINT wCodePageID)",
	L"BOOL __stdcall SetConsoleTitleW(LPCWSTR lpConsoleTitle)",
	L"BOOL __stdcall AllocConsole()",
	L"BOOL __stdcall FreeConsole()",
	L"BOOL __stdcall AttachConsole(DWORD dwProcessId)",
	L"HWND __stdcall GetConsoleWindow()",
	L"BOOL __stdcall GetConsoleScreenBufferInfo(HANDLE hConsoleOutput, PCONSOLE_SCREEN_BUFFER_INFO lpConsoleScreenBufferInfo)",
	L"BOOL __stdcall SetConsoleTextAttribute(HANDLE hConsoleOutput, WORD wAttributes)",

	L"int __stdcall MultiByteToWideChar(UINT CodePage, DWORD dwFlags, LPCCH lpMultiByteStr, int cbMultiByte, LPWSTR lpWideCharStr, int cchWideChar)",
	L"int __stdcall WideCharToMultiByte(UINT CodePage, DWORD dwFlags, LPCWCH lpWideCharStr, int cchWideChar, LPSTR lpMultiByteStr, int cbMultiByte, LPCCH lpDefaultChar, LPBOOL lpUsedDefaultChar)",
	L"UINT __stdcall GetACP()",
	L"UINT __stdcall GetOEMCP()",
	L"BOOL __stdcall GetCPInfo(UINT CodePage, LPCPINFO lpCPInfo)",
	L"BOOL __stdcall IsValidCodePage(UINT CodePage)",
	L"LCID __stdcall GetUserDefaultLCID()",
	L"LANGID __stdcall GetUserDefaultUILanguage()",
	L"int __stdcall GetUserDefaultLocaleName(LPWSTR lpLocaleName, int cchLocaleName)",
	L"int __stdcall GetLocaleInfoW(LCID Locale, LCTYPE LCType, LPWSTR lpLCData, int cchData)",
	L"int __stdcall GetLocaleInfoEx(LPCWSTR lpLocaleName, LCTYPE LCType, LPWSTR lpLCData, int cchData)",
	L"int __stdcall LCMapStringW(LCID Locale, DWORD dwMapFlags, LPCWSTR lpSrcStr, int cchSrc, LPWSTR lpDestStr, int cchDest)",
	L"int __stdcall LCMapStringEx(LPCWSTR lpLocaleName, DWORD dwMapFlags, LPCWSTR lpSrcStr, int cchSrc, LPWSTR lpDestStr, int cchDest, LPNLSVERSIONINFO lpVersionInformation, LPVOID lpReserved, LPARAM sortHandle)",
	L"int __stdcall CompareStringW(LCID Locale, DWORD dwCmpFlags, PCNZWCH lpString1, int cchCount1, PCNZWCH lpString2, int cchCount2)",
	L"int __stdcall CompareStringEx(LPCWSTR lpLocaleName, DWORD dwCmpFlags, LPCWCH lpString1, int cchCount1, LPCWCH lpString2, int cchCount2, LPNLSVERSIONINFO lpVersionInformation, LPVOID lpReserved, LPARAM lParam)",
	L"int __stdcall CompareStringOrdinal(LPCWCH lpString1, int cchCount1, LPCWCH lpString2, int cchCount2, BOOL bIgnoreCase)",
	L"BOOL __stdcall GetStringTypeW(DWORD dwInfoType, LPCWCH lpSrcStr, int cchSrc, LPWORD lpCharType)",
	L"int __stdcall lstrlenW(LPCWSTR lpString)",
	L"int __stdcall lstrlenA(LPCSTR lpString)",
	L"int __stdcall lstrcmpW(LPCWSTR lpString1, LPCWSTR lpString2)",
	L"int __stdcall lstrcmpiW(LPCWSTR lpString1, LPCWSTR lpString2)",
	L"int __stdcall lstrcmpA(LPCSTR lpString1, LPCSTR lpString2)",
	L"int __stdcall lstrcmpiA(LPCSTR lpString1, LPCSTR lpString2)",
	L"LPWSTR __stdcall lstrcpyW(LPWSTR lpString1, LPCWSTR lpString2)",
	L"LPWSTR __stdcall lstrcpynW(LPWSTR lpString1, LPCWSTR lpString2, int iMaxLength)",
	L"LPWSTR __stdcall lstrcatW(LPWSTR lpString1, LPCWSTR lpString2)",
	L"void __stdcall InitializeSListHead(PSLIST_HEADER ListHead)",
	L"PSLIST_ENTRY __stdcall InterlockedPushEntrySList(PSLIST_HEADER ListHead, PSLIST_ENTRY ListEntry)",
	L"PSLIST_ENTRY __stdcall InterlockedPopEntrySList(PSLIST_HEADER ListHead)",
	L"PSLIST_ENTRY __stdcall InterlockedFlushSList(PSLIST_HEADER ListHead)",
	L"PVOID __stdcall EncodePointer(PVOID Ptr)",
	L"PVOID __stdcall DecodePointer(PVOID Ptr)",
	L"int __stdcall GetDateFormatW(LCID Locale, DWORD dwFlags, const SYSTEMTIME *lpDate, LPCWSTR lpFormat, LPWSTR lpDateStr, int cchDate)",
	L"int __stdcall GetTimeFormatW(LCID Locale, DWORD dwFlags, const SYSTEMTIME *lpTime, LPCWSTR lpFormat, LPWSTR lpTimeStr, int cchTime)",

	L"void __stdcall RtlCaptureContext(PCONTEXT ContextRecord)",
	L"PRUNTIME_FUNCTION __stdcall RtlLookupFunctionEntry(DWORD64 ControlPc, PDWORD64 ImageBase, PUNWIND_HISTORY_TABLE HistoryTable)",
	L"PEXCEPTION_ROUTINE __stdcall RtlVirtualUnwind(DWORD HandlerType, DWORD64 ImageBase, DWORD64 ControlPc, PRUNTIME_FUNCTION FunctionEntry, PCONTEXT ContextRecord, PVOID *HandlerData, PDWORD64 EstablisherFrame, PKNONVOLATILE_CONTEXT_POINTERS ContextPointers)",
	L"void __stdcall RtlUnwindEx(PVOID TargetFrame, PVOID TargetIp, PEXCEPTION_RECORD ExceptionRecord, PVOID ReturnValue, PCONTEXT ContextRecord, PUNWIND_HISTORY_TABLE HistoryTable)",
	L"WORD __stdcall RtlCaptureStackBackTrace(DWORD FramesToSkip, DWORD FramesToCapture, PVOID *BackTrace, PDWORD BackTraceHash)",
	L"void __stdcall RtlInitUnicodeString(PUNICODE_STRING DestinationString, PCWSTR SourceString)",
	L"void __stdcall RtlInitAnsiString(PANSI_STRING DestinationString, PCSZ SourceString)",
	L"NTSTATUS __stdcall RtlGetVersion(PRTL_OSVERSIONINFOW lpVersionInformation)",
	L"ULONG __stdcall RtlNtStatusToDosError(NTSTATUS Status)",
	L"PVOID __stdcall RtlAllocateHeap(PVOID HeapHandle, ULONG Flags, SIZE_T Size)",
	L"BOOLEAN __stdcall RtlFreeHeap(PVOID HeapHandle, ULONG Flags, PVOID BaseAddress)",
	L"void __stdcall RtlZeroMemory(PVOID Destination, SIZE_T Length)",
	L"NTSTATUS __stdcall NtQueryInformationProcess(HANDLE ProcessHandle, ULONG ProcessInformationClass, PVOID ProcessInformation, ULONG ProcessInformationLength, PULONG ReturnLength)",
	L"NTSTATUS __stdcall NtQuerySystemInformation(ULONG SystemInformationClass, PVOID SystemInformation, ULONG SystemInformationLength, PULONG ReturnLength)",
	L"NTSTATUS __stdcall NtQueryInformationThread(HANDLE ThreadHandle, ULONG ThreadInformationClass, PVOID ThreadInformation, ULONG ThreadInformationLength, PULONG ReturnLength)",
	L"NTSTATUS __stdcall NtSetInformationThread(HANDLE ThreadHandle, ULONG ThreadInformationClass, PVOID ThreadInformation, ULONG ThreadInformationLength)",
	L"NTSTATUS __stdcall NtAllocateVirtualMemory(HANDLE ProcessHandle, PVOID *BaseAddress, ULONG_PTR ZeroBits, PSIZE_T RegionSize, ULONG AllocationType, ULONG Protect)",
	L"NTSTATUS __stdcall NtFreeVirtualMemory(HANDLE ProcessHandle, PVOID *BaseAddress, PSIZE_T RegionSize, ULONG FreeType)",
	L"NTSTATUS __stdcall NtProtectVirtualMemory(HANDLE ProcessHandle, PVOID *BaseAddress, PSIZE_T RegionSize, ULONG NewProtect, PULONG OldProtect)",
	L"NTSTATUS __stdcall NtReadVirtualMemory(HANDLE ProcessHandle, PVOID BaseAddress, PVOID Buffer, SIZE_T BufferSize, PSIZE_T NumberOfBytesRead)",
	L"NTSTATUS __stdcall NtWriteVirtualMemory(HANDLE ProcessHandle, PVOID BaseAddress, PVOID Buffer, SIZE_T BufferSize, PSIZE_T NumberOfBytesWritten)",
	L"NTSTATUS __stdcall NtCreateFile(PHANDLE FileHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, PIO_STATUS_BLOCK IoStatusBlock, PLARGE_INTEGER AllocationSize, ULONG FileAttributes, ULONG ShareAccess, ULONG CreateDisposition, ULONG CreateOptions, PVOID EaBuffer, ULONG EaLength)",
	L"NTSTATUS __stdcall NtOpenFile(PHANDLE FileHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, PIO_STATUS_BLOCK IoStatusBlock, ULONG ShareAccess, ULONG OpenOptions)",
	L"NTSTATUS __stdcall NtReadFile(HANDLE FileHandle, HANDLE Event, PIO_APC_ROUTINE ApcRoutine, PVOID ApcContext, PIO_STATUS_BLOCK IoStatusBlock, PVOID Buffer, ULONG Length, PLARGE_INTEGER ByteOffset, PULONG Key)",
	L"NTSTATUS __stdcall NtWriteFile(HANDLE FileHandle, HANDLE Event, PIO_APC_ROUTINE ApcRoutine, PVOID ApcContext, PIO_STATUS_BLOCK IoStatusBlock, PVOID Buffer, ULONG Length, PLARGE_INTEGER ByteOffset, PULONG Key)",
	L"NTSTATUS __stdcall NtDeviceIoControlFile(HANDLE FileHandle, HANDLE Event, PIO_APC_ROUTINE ApcRoutine, PVOID ApcContext, PIO_STATUS_BLOCK IoStatusBlock, ULONG IoControlCode, PVOID InputBuffer, ULONG InputBufferLength, PVOID OutputBuffer, ULONG OutputBufferLength)",
	L"NTSTATUS __stdcall NtClose(HANDLE Handle)",
	L"NTSTATUS __stdcall NtOpenProcess(PHANDLE ProcessHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, PCLIENT_ID ClientId)",
	L"NTSTATUS __stdcall NtCreateThreadEx(PHANDLE ThreadHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, HANDLE ProcessHandle, PVOID StartRoutine, PVOID Argument, ULONG CreateFlags, SIZE_T ZeroBits, SIZE_T StackSize, SIZE_T MaximumStackSize, PPS_ATTRIBUTE_LIST AttributeList)",
	L"NTSTATUS __stdcall NtWaitForSingleObject(HANDLE Handle, BOOLEAN Alertable, PLARGE_INTEGER Timeout)",
	L"NTSTATUS __stdcall NtDelayExecution(BOOLEAN Alertable, PLARGE_INTEGER DelayInterval)",
	L"NTSTATUS __stdcall NtTerminateProcess(HANDLE ProcessHandle, NTSTATUS ExitStatus)",
	L"NTSTATUS __stdcall NtQueryObject(HANDLE Handle, ULONG ObjectInformationClass, PVOID ObjectInformation, ULONG ObjectInformationLength, PULONG ReturnLength)",
	L"NTSTATUS __stdcall NtQueryVirtualMemory(HANDLE ProcessHandle, PVOID BaseAddress, ULONG MemoryInformationClass, PVOID MemoryInformation, SIZE_T MemoryInformationLength, PSIZE_T ReturnLength)",
	L"NTSTATUS __stdcall NtMapViewOfSection(HANDLE SectionHandle, HANDLE ProcessHandle, PVOID *BaseAddress, ULONG_PTR ZeroBits, SIZE_T CommitSize, PLARGE_INTEGER SectionOffset, PSIZE_T ViewSize, ULONG InheritDisposition, ULONG AllocationType, ULONG Win32Protect)",
	L"NTSTATUS __stdcall NtUnmapViewOfSection(HANDLE ProcessHandle, PVOID BaseAddress)",
	L"NTSTATUS __stdcall NtCreateSection(PHANDLE SectionHandle, ACCESS_MASK DesiredAccess, POBJECT_ATTRIBUTES ObjectAttributes, PLARGE_INTEGER MaximumSize, ULONG SectionPageProtection, ULONG AllocationAttributes, HANDLE FileHandle)",
	L"NTSTATUS __stdcall LdrLoadDll(PWSTR SearchPath, PULONG DllCharacteristics, PUNICODE_STRING DllName, PVOID *BaseAddress)",
	L"NTSTATUS __stdcall LdrGetProcedureAddress(PVOID BaseAddress, PANSI_STRING Name, ULONG Ordinal, PVOID *ProcedureAddress)",

	L"LSTATUS __stdcall RegOpenKeyExW(HKEY hKey, LPCWSTR lpSubKey, DWORD ulOptions, REGSAM samDesired, PHKEY phkResult)",
	L"LSTATUS __stdcall RegOpenKeyExA(HKEY hKey, LPCSTR lpSubKey, DWORD ulOptions, REGSAM samDesired, PHKEY phkResult)",
	L"LSTATUS __stdcall RegCreateKeyExW(HKEY hKey, LPCWSTR lpSubKey, DWORD Reserved, LPWSTR lpClass, DWORD dwOptions, REGSAM samDesired, const LPSECURITY_ATTRIBUTES lpSecurityAttributes, PHKEY phkResult, LPDWORD lpdwDisposition)",
	L"LSTATUS __stdcall RegCreateKeyExA(HKEY hKey, LPCSTR lpSubKey, DWORD Reserved, LPSTR lpClass, DWORD dwOptions, REGSAM samDesired, const LPSECURITY_ATTRIBUTES lpSecurityAttributes, PHKEY phkResult, LPDWORD lpdwDisposition)",
	L"LSTATUS __stdcall RegQueryValueExW(HKEY hKey, LPCWSTR lpValueName, LPDWORD lpReserved, LPDWORD lpType, LPBYTE lpData, LPDWORD lpcbData)",
	L"LSTATUS __stdcall RegQueryValueExA(HKEY hKey, LPCSTR lpValueName, LPDWORD lpReserved, LPDWORD lpType, LPBYTE lpData, LPDWORD lpcbData)",
	L"LSTATUS __stdcall RegGetValueW(HKEY hkey, LPCWSTR lpSubKey, LPCWSTR lpValue, DWORD dwFlags, LPDWORD pdwType, PVOID pvData, LPDWORD pcbData)",
	L"LSTATUS __stdcall RegSetValueExW(HKEY hKey, LPCWSTR lpValueName, DWORD Reserved, DWORD dwType, const BYTE *lpData, DWORD cbData)",
	L"LSTATUS __stdcall RegSetValueExA(HKEY hKey, LPCSTR lpValueName, DWORD Reserved, DWORD dwType, const BYTE *lpData, DWORD cbData)",
	L"LSTATUS __stdcall RegDeleteValueW(HKEY hKey, LPCWSTR lpValueName)",
	L"LSTATUS __stdcall RegDeleteKeyW(HKEY hKey, LPCWSTR lpSubKey)",
	L"LSTATUS __stdcall RegDeleteKeyExW(HKEY hKey, LPCWSTR lpSubKey, REGSAM samDesired, DWORD Reserved)",
	L"LSTATUS __stdcall RegDeleteTreeW(HKEY hKey, LPCWSTR lpSubKey)",
	L"LSTATUS __stdcall RegEnumKeyExW(HKEY hKey, DWORD dwIndex, LPWSTR lpName, LPDWORD lpcchName, LPDWORD lpReserved, LPWSTR lpClass, LPDWORD lpcchClass, PFILETIME lpftLastWriteTime)",
	L"LSTATUS __stdcall RegEnumValueW(HKEY hKey, DWORD dwIndex, LPWSTR lpValueName, LPDWORD lpcchValueName, LPDWORD lpReserved, LPDWORD lpType, LPBYTE lpData, LPDWORD lpcbData)",
	L"LSTATUS __stdcall RegQueryInfoKeyW(HKEY hKey, LPWSTR lpClass, LPDWORD lpcchClass, LPDWORD lpReserved, LPDWORD lpcSubKeys, LPDWORD lpcbMaxSubKeyLen, LPDWORD lpcbMaxClassLen, LPDWORD lpcValues, LPDWORD lpcbMaxValueNameLen, LPDWORD lpcbMaxValueLen, LPDWORD lpcbSecurityDescriptor, PFILETIME lpftLastWriteTime)",
	L"LSTATUS __stdcall RegNotifyChangeKeyValue(HKEY hKey, BOOL bWatchSubtree, DWORD dwNotifyFilter, HANDLE hEvent, BOOL fAsynchronous)",
	L"LSTATUS __stdcall RegCloseKey(HKEY hKey)",
	L"BOOL __stdcall OpenProcessToken(HANDLE ProcessHandle, DWORD DesiredAccess, PHANDLE TokenHandle)",
	L"BOOL __stdcall OpenThreadToken(HANDLE ThreadHandle, DWORD DesiredAccess, BOOL OpenAsSelf, PHANDLE TokenHandle)",
	L"BOOL __stdcall GetTokenInformation(HANDLE TokenHandle, DWORD TokenInformationClass, LPVOID TokenInformation, DWORD TokenInformationLength, PDWORD ReturnLength)",
	L"BOOL __stdcall SetTokenInformation(HANDLE TokenHandle, DWORD TokenInformationClass, LPVOID TokenInformation, DWORD TokenInformationLength)",
	L"BOOL __stdcall AdjustTokenPrivileges(HANDLE TokenHandle, BOOL DisableAllPrivileges, PTOKEN_PRIVILEGES NewState, DWORD BufferLength, PTOKEN_PRIVILEGES PreviousState, PDWORD ReturnLength)",
	L"BOOL __stdcall LookupPrivilegeValueW(LPCWSTR lpSystemName, LPCWSTR lpName, PLUID lpLuid)",
	L"BOOL __stdcall DuplicateTokenEx(HANDLE hExistingToken, DWORD dwDesiredAccess, LPSECURITY_ATTRIBUTES lpTokenAttributes, DWORD ImpersonationLevel, DWORD TokenType, PHANDLE phNewToken)",
	L"BOOL __stdcall ImpersonateLoggedOnUser(HANDLE hToken)",
	L"BOOL __stdcall RevertToSelf()",
	L"BOOL __stdcall GetUserNameW(LPWSTR lpBuffer, LPDWORD pcbBuffer)",
	L"BOOL __stdcall GetUserNameA(LPSTR lpBuffer, LPDWORD pcbBuffer)",
	L"BOOL __stdcall LookupAccountSidW(LPCWSTR lpSystemName, PSID Sid, LPWSTR Name, LPDWORD cchName, LPWSTR ReferencedDomainName, LPDWORD cchReferencedDomainName, PSID_NAME_USE peUse)",
	L"BOOL __stdcall ConvertSidToStringSidW(PSID Sid, LPWSTR *StringSid)",
	L"BOOL __stdcall ConvertStringSecurityDescriptorToSecurityDescriptorW(LPCWSTR StringSecurityDescriptor, DWORD StringSDRevision, PSECURITY_DESCRIPTOR *SecurityDescriptor, PULONG SecurityDescriptorSize)",
	L"BOOL __stdcall AllocateAndInitializeSid(PSID_IDENTIFIER_AUTHORITY pIdentifierAuthority, BYTE nSubAuthorityCount, DWORD nSubAuthority0, DWORD nSubAuthority1, DWORD nSubAuthority2, DWORD nSubAuthority3, DWORD nSubAuthority4, DWORD nSubAuthority5, DWORD nSubAuthority6, DWORD nSubAuthority7, PSID *pSid)",
	L"PVOID __stdcall FreeSid(PSID pSid)",
	L"BOOL __stdcall CheckTokenMembership(HANDLE TokenHandle, PSID SidToCheck, PBOOL IsMember)",
	L"BOOL __stdcall InitializeSecurityDescriptor(PSECURITY_DESCRIPTOR pSecurityDescriptor, DWORD dwRevision)",
	L"BOOL __stdcall SetSecurityDescriptorDacl(PSECURITY_DESCRIPTOR pSecurityDescriptor, BOOL bDaclPresent, PACL pDacl, BOOL bDaclDefaulted)",
	L"SC_HANDLE __stdcall OpenSCManagerW(LPCWSTR lpMachineName, LPCWSTR lpDatabaseName, DWORD dwDesiredAccess)",
	L"SC_HANDLE __stdcall OpenServiceW(SC_HANDLE hSCManager, LPCWSTR lpServiceName, DWORD dwDesiredAccess)",
	L"SC_HANDLE __stdcall CreateServiceW(SC_HANDLE hSCManager, LPCWSTR lpServiceName, LPCWSTR lpDisplayName, DWORD dwDesiredAccess, DWORD dwServiceType, DWORD dwStartType, DWORD dwErrorControl, LPCWSTR lpBinaryPathName, LPCWSTR lpLoadOrderGroup, LPDWORD lpdwTagId, LPCWSTR lpDependencies, LPCWSTR lpServiceStartName, LPCWSTR lpPassword)",
	L"BOOL __stdcall StartServiceW(SC_HANDLE hService, DWORD dwNumServiceArgs, LPCWSTR *lpServiceArgVectors)",
	L"BOOL __stdcall ControlService(SC_HANDLE hService, DWORD dwControl, LPSERVICE_STATUS lpServiceStatus)",
	L"BOOL __stdcall DeleteService(SC_HANDLE hService)",
	L"BOOL __stdcall QueryServiceStatusEx(SC_HANDLE hService, DWORD InfoLevel, LPBYTE lpBuffer, DWORD cbBufSize, LPDWORD pcbBytesNeeded)",
	L"BOOL __stdcall CloseServiceHandle(SC_HANDLE hSCObject)",
	L"BOOL __stdcall StartServiceCtrlDispatcherW(const SERVICE_TABLE_ENTRYW *lpServiceStartTable)",
	L"SERVICE_STATUS_HANDLE __stdcall RegisterServiceCtrlHandlerExW(LPCWSTR lpServiceName, LPHANDLER_FUNCTION_EX lpHandlerProc, LPVOID lpContext)",
	L"BOOL __stdcall SetServiceStatus(SERVICE_STATUS_HANDLE hServiceStatus, LPSERVICE_STATUS lpServiceStatus)",
	L"ULONG __stdcall EventRegister(LPCGUID ProviderId, PENABLECALLBACK EnableCallback, PVOID CallbackContext, PREGHANDLE RegHandle)",
	L"ULONG __stdcall EventUnregister(REGHANDLE RegHandle)",
	L"ULONG __stdcall EventWrite(REGHANDLE RegHandle, PCEVENT_DESCRIPTOR EventDescriptor, ULONG UserDataCount, PEVENT_DATA_DESCRIPTOR UserData)",
	L"ULONG __stdcall EventWriteTransfer(REGHANDLE RegHandle, PCEVENT_DESCRIPTOR EventDescriptor, LPCGUID ActivityId, LPCGUID RelatedActivityId, ULONG UserDataCount, PEVENT_DATA_DESCRIPTOR UserData)",
	L"ULONG __stdcall EventSetInformation(REGHANDLE RegHandle, DWORD InformationClass, PVOID EventInformation, ULONG InformationLength)",
	L"BOOL __stdcall CryptAcquireContextW(HCRYPTPROV *phProv, LPCWSTR szContainer, LPCWSTR szProvider, DWORD dwProvType, DWORD dwFlags)",
	L"BOOL __stdcall CryptReleaseContext(HCRYPTPROV hProv, DWORD dwFlags)",
	L"BOOL __stdcall CryptGenRandom(HCRYPTPROV hProv, DWORD dwLen, BYTE *pbBuffer)",
	L"BOOL __stdcall CryptCreateHash(HCRYPTPROV hProv, ALG_ID Algid, HCRYPTKEY hKey, DWORD dwFlags, HCRYPTHASH *phHash)",
	L"BOOL __stdcall CryptHashData(HCRYPTHASH hHash, const BYTE *pbData, DWORD dwDataLen, DWORD dwFlags)",
	L"BOOL __stdcall CryptGetHashParam(HCRYPTHASH hHash, DWORD dwParam, BYTE *pbData, DWORD *pdwDataLen, DWORD dwFlags)",
	L"BOOL __stdcall CryptDestroyHash(HCRYPTHASH hHash)",
	L"BOOL __stdcall CryptDeriveKey(HCRYPTPROV hProv, ALG_ID Algid, HCRYPTHASH hBaseData, DWORD dwFlags, HCRYPTKEY *phKey)",
	L"BOOL __stdcall CryptImportKey(HCRYPTPROV hProv, const BYTE *pbData, DWORD dwDataLen, HCRYPTKEY hPubKey, DWORD dwFlags, HCRYPTKEY *phKey)",
	L"BOOL __stdcall CryptEncrypt(HCRYPTKEY hKey, HCRYPTHASH hHash, BOOL Final, DWORD dwFlags, BYTE *pbData, DWORD *pdwDataLen, DWORD dwBufLen)",
	L"BOOL __stdcall CryptDecrypt(HCRYPTKEY hKey, HCRYPTHASH hHash, BOOL Final, DWORD dwFlags, BYTE *pbData, DWORD *pdwDataLen)",
	L"BOOL __stdcall CryptDestroyKey(HCRYPTKEY hKey)",
	L"NTSTATUS __stdcall BCryptOpenAlgorithmProvider(BCRYPT_ALG_HANDLE *phAlgorithm, LPCWSTR pszAlgId, LPCWSTR pszImplementation, ULONG dwFlags)",
	L"NTSTATUS __stdcall BCryptCloseAlgorithmProvider(BCRYPT_ALG_HANDLE hAlgorithm, ULONG dwFlags)",
	L"NTSTATUS __stdcall BCryptGenRandom(BCRYPT_ALG_HANDLE hAlgorithm, PUCHAR pbBuffer, ULONG cbBuffer, ULONG dwFlags)",
	L"NTSTATUS __stdcall BCryptGetProperty(BCRYPT_HANDLE hObject, LPCWSTR pszProperty, PUCHAR pbOutput, ULONG cbOutput, ULONG *pcbResult, ULONG dwFlags)",
	L"NTSTATUS __stdcall BCryptSetProperty(BCRYPT_HANDLE hObject, LPCWSTR pszProperty, PUCHAR pbInput, ULONG cbInput, ULONG dwFlags)",
	L"NTSTATUS __stdcall BCryptCreateHash(BCRYPT_ALG_HANDLE hAlgorithm, BCRYPT_HASH_HANDLE *phHash, PUCHAR pbHashObject, ULONG cbHashObject, PUCHAR pbSecret, ULONG cbSecret, ULONG dwFlags)",
	L"NTSTATUS __stdcall BCryptHashData(BCRYPT_HASH_HANDLE hHash, PUCHAR pbInput, ULONG cbInput, ULONG dwFlags)",
	L"NTSTATUS __stdcall BCryptFinishHash(BCRYPT_HASH_HANDLE hHash, PUCHAR pbOutput, ULONG cbOutput, ULONG dwFlags)",
	L"NTSTATUS __stdcall BCryptDestroyHash(BCRYPT_HASH_HANDLE hHash)",
	L"NTSTATUS __stdcall BCryptGenerateSymmetricKey(BCRYPT_ALG_HANDLE hAlgorithm, BCRYPT_KEY_HANDLE *phKey, PUCHAR pbKeyObject, ULONG cbKeyObject, PUCHAR pbSecret, ULONG cbSecret, ULONG dwFlags)",
	L"NTSTATUS __stdcall BCryptEncrypt(BCRYPT_KEY_HANDLE hKey, PUCHAR pbInput, ULONG cbInput, void *pPaddingInfo, PUCHAR pbIV, ULONG cbIV, PUCHAR pbOutput, ULONG cbOutput, ULONG *pcbResult, ULONG dwFlags)",
	L"NTSTATUS __stdcall BCryptDecrypt(BCRYPT_KEY_HANDLE hKey, PUCHAR pbInput, ULONG cbInput, void *pPaddingInfo, PUCHAR pbIV, ULONG cbIV, PUCHAR pbOutput, ULONG cbOutput, ULONG *pcbResult, ULONG dwFlags)",
	L"NTSTATUS __stdcall BCryptDestroyKey(BCRYPT_KEY_HANDLE hKey)",
	L"BOOL __stdcall CryptStringToBinaryW(LPCWSTR pszString, DWORD cchString, DWORD dwFlags, BYTE *pbBinary, DWORD *pcbBinary, DWORD *pdwSkip, DWORD *pdwFlags)",
	L"BOOL __stdcall CryptBinaryToStringW(const BYTE *pbBinary, DWORD cbBinary, DWORD dwFlags, LPWSTR pszString, DWORD *pcchString)",
	L"BOOL __stdcall CryptProtectData(DATA_BLOB *pDataIn, LPCWSTR szDataDescr, DATA_BLOB *pOptionalEntropy, PVOID pvReserved, CRYPTPROTECT_PROMPTSTRUCT *pPromptStruct, DWORD dwFlags, DATA_BLOB *pDataOut)",
	L"BOOL __stdcall CryptUnprotectData(DATA_BLOB *pDataIn, LPWSTR *ppszDataDescr, DATA_BLOB *pOptionalEntropy, PVOID pvReserved, CRYPTPROTECT_PROMPTSTRUCT *pPromptStruct, DWORD dwFlags, DATA_BLOB *pDataOut)",

	L"int __stdcall MessageBoxW(HWND hWnd, LPCWSTR lpText, LPCWSTR lpCaption, UINT uType)",
	L"int __stdcall MessageBoxA(HWND hWnd, LPCSTR lpText, LPCSTR lpCaption, UINT uType)",
	L"int __stdcall MessageBoxExW(HWND hWnd, LPCWSTR lpText, LPCWSTR lpCaption, UINT uType, WORD wLanguageId)",
	L"LRESULT __stdcall SendMessageW(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)",
	L"LRESULT __stdcall SendMessageA(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)",
	L"LRESULT __stdcall SendMessageTimeoutW(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam, UINT fuFlags, UINT uTimeout, PDWORD_PTR lpdwResult)",
	L"BOOL __stdcall PostMessageW(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)",
	L"BOOL __stdcall PostMessageA(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)",
	L"BOOL __stdcall PostThreadMessageW(DWORD idThread, UINT Msg, WPARAM wParam, LPARAM lParam)",
	L"void __stdcall PostQuitMessage(int nExitCode)",
	L"LRESULT __stdcall DefWindowProcW(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)",
	L"LRESULT __stdcall DefWindowProcA(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)",
	L"LRESULT __stdcall CallWindowProcW(WNDPROC lpPrevWndFunc, HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)",
	L"HWND __stdcall CreateWindowExW(DWORD dwExStyle, LPCWSTR lpClassName, LPCWSTR lpWindowName, DWORD dwStyle, int X, int Y, int nWidth, int nHeight, HWND hWndParent, HMENU hMenu, HINSTANCE hInstance, LPVOID lpParam)",
	L"HWND __stdcall CreateWindowExA(DWORD dwExStyle, LPCSTR lpClassName, LPCSTR lpWindowName, DWORD dwStyle, int X, int Y, int nWidth, int nHeight, HWND hWndParent, HMENU hMenu, HINSTANCE hInstance, LPVOID lpParam)",
	L"BOOL __stdcall DestroyWindow(HWND hWnd)",
	L"BOOL __stdcall ShowWindow(HWND hWnd, int nCmdShow)",
	L"BOOL __stdcall UpdateWindow(HWND hWnd)",
	L"BOOL __stdcall MoveWindow(HWND hWnd, int X, int Y, int nWidth, int nHeight, BOOL bRepaint)",
	L"BOOL __stdcall SetWindowPos(HWND hWnd, HWND hWndInsertAfter, int X, int Y, int cx, int cy, UINT uFlags)",
	L"BOOL __stdcall GetWindowRect(HWND hWnd, LPRECT lpRect)",
	L"BOOL __stdcall GetClientRect(HWND hWnd, LPRECT lpRect)",
	L"BOOL __stdcall IsWindow(HWND hWnd)",
	L"BOOL __stdcall IsWindowVisible(HWND hWnd)",
	L"BOOL __stdcall EnableWindow(HWND hWnd, BOOL bEnable)",
	L"HWND __stdcall GetForegroundWindow()",
	L"BOOL __stdcall SetForegroundWindow(HWND hWnd)",
	L"HWND __stdcall GetDesktopWindow()",
	L"HWND __stdcall GetParent(HWND hWnd)",
	L"HWND __stdcall GetWindow(HWND hWnd, UINT uCmd)",
	L"HWND __stdcall FindWindowW(LPCWSTR lpClassName, LPCWSTR lpWindowName)",
	L"HWND __stdcall FindWindowA(LPCSTR lpClassName, LPCSTR lpWindowName)",
	L"HWND __stdcall FindWindowExW(HWND hWndParent, HWND hWndChildAfter, LPCWSTR lpszClass, LPCWSTR lpszWindow)",
	L"BOOL __stdcall EnumWindows(WNDENUMPROC lpEnumFunc, LPARAM lParam)",
	L"BOOL __stdcall EnumChildWindows(HWND hWndParent, WNDENUMPROC lpEnumFunc, LPARAM lParam)",
	L"DWORD __stdcall GetWindowThreadProcessId(HWND hWnd, LPDWORD lpdwProcessId)",
	L"BOOL __stdcall SetWindowTextW(HWND hWnd, LPCWSTR lpString)",
	L"int __stdcall GetWindowTextW(HWND hWnd, LPWSTR lpString, int nMaxCount)",
	L"int __stdcall GetWindowTextA(HWND hWnd, LPSTR lpString, int nMaxCount)",
	L"int __stdcall GetWindowTextLengthW(HWND hWnd)",
	L"int __stdcall GetClassNameW(HWND hWnd, LPWSTR lpClassName, int nMaxCount)",
	L"LONG_PTR __stdcall GetWindowLongPtrW(HWND hWnd, int nIndex)",
	L"LONG_PTR __stdcall SetWindowLongPtrW(HWND hWnd, int nIndex, LONG_PTR dwNewLong)",
	L"LONG __stdcall GetWindowLongW(HWND hWnd, int nIndex)",
	L"LONG __stdcall SetWindowLongW(HWND hWnd, int nIndex, LONG dwNewLong)",
	L"ATOM __stdcall RegisterClassExW(const WNDCLASSEXW *lpwcx)",
	L"ATOM __stdcall RegisterClassW(const WNDCLASSW *lpWndClass)",
	L"BOOL __stdcall UnregisterClassW(LPCWSTR lpClassName, HINSTANCE hInstance)",
	L"BOOL __stdcall GetMessageW(LPMSG lpMsg, HWND hWnd, UINT wMsgFilterMin, UINT wMsgFilterMax)",
	L"BOOL __stdcall PeekMessageW(LPMSG lpMsg, HWND hWnd, UINT wMsgFilterMin, UINT wMsgFilterMax, UINT wRemoveMsg)",
	L"BOOL __stdcall TranslateMessage(const MSG *lpMsg)",
	L"LRESULT __stdcall DispatchMessageW(const MSG *lpMsg)",
	L"DWORD __stdcall MsgWaitForMultipleObjects(DWORD nCount, const HANDLE *pHandles, BOOL fWaitAll, DWORD dwMilliseconds, DWORD dwWakeMask)",
	L"UINT_PTR __stdcall SetTimer(HWND hWnd, UINT_PTR nIDEvent, UINT uElapse, TIMERPROC lpTimerFunc)",
	L"BOOL __stdcall KillTimer(HWND hWnd, UINT_PTR uIDEvent)",
	L"HHOOK __stdcall SetWindowsHookExW(int idHook, HOOKPROC lpfn, HINSTANCE hmod, DWORD dwThreadId)",
	L"HHOOK __stdcall SetWindowsHookExA(int idHook, HOOKPROC lpfn, HINSTANCE hmod, DWORD dwThreadId)",
	L"BOOL __stdcall UnhookWindowsHookEx(HHOOK hhk)",
	L"LRESULT __stdcall CallNextHookEx(HHOOK hhk, int nCode, WPARAM wParam, LPARAM lParam)",
	L"SHORT __stdcall GetAsyncKeyState(int vKey)",
	L"SHORT __stdcall GetKeyState(int nVirtKey)",
	L"BOOL __stdcall GetKeyboardState(PBYTE lpKeyState)",
	L"UINT __stdcall MapVirtualKeyW(UINT uCode, UINT uMapType)",
	L"UINT __stdcall SendInput(UINT cInputs, LPINPUT pInputs, int cbSize)",
	L"BOOL __stdcall GetCursorPos(LPPOINT lpPoint)",
	L"BOOL __stdcall SetCursorPos(int X, int Y)",
	L"HCURSOR __stdcall SetCursor(HCURSOR hCursor)",
	L"HCURSOR __stdcall LoadCursorW(HINSTANCE hInstance, LPCWSTR lpCursorName)",
	L"HICON __stdcall LoadIconW(HINSTANCE hInstance, LPCWSTR lpIconName)",
	L"HANDLE __stdcall LoadImageW(HINSTANCE hInst, LPCWSTR name, UINT type, int cx, int cy, UINT fuLoad)",
	L"int __stdcall LoadStringW(HINSTANCE hInstance, UINT uID, LPWSTR lpBuffer, int cchBufferMax)",
	L"BOOL __stdcall DestroyIcon(HICON hIcon)",
	L"HMENU __stdcall CreatePopupMenu()",
	L"BOOL __stdcall AppendMenuW(HMENU hMenu, UINT uFlags, UINT_PTR uIDNewItem, LPCWSTR lpNewItem)",
	L"BOOL __stdcall TrackPopupMenu(HMENU hMenu, UINT uFlags, int x, int y, int nReserved, HWND hWnd, const RECT *prcRect)",
	L"BOOL __stdcall DestroyMenu(HMENU hMenu)",
	L"int __stdcall GetSystemMetrics(int nIndex)",
	L"BOOL __stdcall SystemParametersInfoW(UINT uiAction, UINT uiParam, PVOID pvParam, UINT fWinIni)",
	L"UINT __stdcall GetDpiForWindow(HWND hwnd)",
	L"BOOL __stdcall SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT value)",
	L"HDC __stdcall GetDC(HWND hWnd)",
	L"int __stdcall ReleaseDC(HWND hWnd, HDC hDC)",
	L"HDC __stdcall BeginPaint(HWND hWnd, LPPAINTSTRUCT lpPaint)",
	L"BOOL __stdcall EndPaint(HWND hWnd, const PAINTSTRUCT *lpPaint)",
	L"BOOL __stdcall InvalidateRect(HWND hWnd, const RECT *lpRect, BOOL bErase)",
	L"int __stdcall FillRect(HDC hDC, const RECT *lprc, HBRUSH hbr)",
	L"int __stdcall DrawTextW(HDC hdc, LPCWSTR lpchText, int cchText, LPRECT lprc, UINT format)",
	L"BOOL __stdcall OpenClipboard(HWND hWndNewOwner)",
	L"BOOL __stdcall CloseClipboard()",
	L"BOOL __stdcall EmptyClipboard()",
	L"HANDLE __stdcall GetClipboardData(UINT uFormat)",
	L"HANDLE __stdcall SetClipboardData(UINT uFormat, HANDLE hMem)",
	L"INT_PTR __stdcall DialogBoxParamW(HINSTANCE hInstance, LPCWSTR lpTemplateName, HWND hWndParent, DLGPROC lpDialogFunc, LPARAM dwInitParam)",
	L"HWND __stdcall CreateDialogParamW(HINSTANCE hInstance, LPCWSTR lpTemplateName, HWND hWndParent, DLGPROC lpDialogFunc, LPARAM dwInitParam)",
	L"BOOL __stdcall EndDialog(HWND hDlg, INT_PTR nResult)",
	L"HWND __stdcall GetDlgItem(HWND hDlg, int nIDDlgItem)",
	L"UINT __stdcall GetDlgItemTextW(HWND hDlg, int nIDDlgItem, LPWSTR lpString, int cchMax)",
	L"BOOL __stdcall SetDlgItemTextW(HWND hDlg, int nIDDlgItem, LPCWSTR lpString)",
	L"int __stdcall wsprintfW(LPWSTR, LPCWSTR, ...)",
	L"int __stdcall wsprintfA(LPSTR, LPCSTR, ...)",
	L"int __stdcall wvsprintfW(LPWSTR, LPCWSTR, va_list arglist)",
	L"LPWSTR __stdcall CharUpperW(LPWSTR lpsz)",
	L"LPWSTR __stdcall CharLowerW(LPWSTR lpsz)",
	L"BOOL __stdcall ExitWindowsEx(UINT uFlags, DWORD dwReason)",
	L"BOOL __stdcall LockWorkStation()",
	L"HGDIOBJ __stdcall SelectObject(HDC hdc, HGDIOBJ h)",
	L"BOOL __stdcall DeleteObject(HGDIOBJ ho)",
	L"HGDIOBJ __stdcall GetStockObject(int i)",
	L"HDC __stdcall CreateCompatibleDC(HDC hdc)",
	L"BOOL __stdcall DeleteDC(HDC hdc)",
	L"HBITMAP __stdcall CreateCompatibleBitmap(HDC hdc, int cx, int cy)",
	L"HBITMAP __stdcall CreateDIBSection(HDC hdc, const BITMAPINFO *pbmi, UINT usage, void **ppvBits, HANDLE hSection, DWORD offset)",
	L"BOOL __stdcall BitBlt(HDC hdc, int x, int y, int cx, int cy, HDC hdcSrc, int x1, int y1, DWORD rop)",
	L"HBRUSH __stdcall CreateSolidBrush(COLORREF color)",
	L"HFONT __stdcall CreateFontIndirectW(const LOGFONTW *lplf)",
	L"COLORREF __stdcall SetTextColor(HDC hdc, COLORREF color)",
	L"int __stdcall SetBkMode(HDC hdc, int mode)",
	L"BOOL __stdcall TextOutW(HDC hdc, int x, int y, LPCWSTR lpString, int c)",
	L"int __stdcall GetDeviceCaps(HDC hdc, int index)",

	L"HINSTANCE __stdcall ShellExecuteW(HWND hwnd, LPCWSTR lpOperation, LPCWSTR lpFile, LPCWSTR lpParameters, LPCWSTR lpDirectory, INT nShowCmd)",
	L"HINSTANCE __stdcall ShellExecuteA(HWND hwnd, LPCSTR lpOperation, LPCSTR lpFile, LPCSTR lpParameters, LPCSTR lpDirectory, INT nShowCmd)",
	L"BOOL __stdcall ShellExecuteExW(SHELLEXECUTEINFOW *pExecInfo)",
	L"HRESULT __stdcall SHGetFolderPathW(HWND hwnd, int csidl, HANDLE hToken, DWORD dwFlags, LPWSTR pszPath)",
	L"HRESULT __stdcall SHGetKnownFolderPath(REFKNOWNFOLDERID rfid, DWORD dwFlags, HANDLE hToken, PWSTR *ppszPath)",
	L"BOOL __stdcall SHGetSpecialFolderPathW(HWND hwnd, LPWSTR pszPath, int csidl, BOOL fCreate)",
	L"int __stdcall SHFileOperationW(LPSHFILEOPSTRUCTW lpFileOp)",
	L"LPWSTR * __stdcall CommandLineToArgvW(LPCWSTR lpCmdLine, int *pNumArgs)",
	L"BOOL __stdcall Shell_NotifyIconW(DWORD dwMessage, PNOTIFYICONDATAW lpData)",
	L"BOOL __stdcall PathFileExistsW(LPCWSTR pszPath)",
	L"LPWSTR __stdcall PathFindFileNameW(LPCWSTR pszPath)",
	L"LPWSTR __stdcall PathFindExtensionW(LPCWSTR pszPath)",
	L"BOOL __stdcall PathRemoveFileSpecW(LPWSTR pszPath)",
	L"LPWSTR __stdcall PathCombineW(LPWSTR pszDest, LPCWSTR pszDir, LPCWSTR pszFile)",
	L"BOOL __stdcall PathAppendW(LPWSTR pszPath, LPCWSTR pszMore)",
	L"HRESULT __stdcall PathCchCombine(PWSTR pszPathOut, size_t cchPathOut, PCWSTR pszPathIn, PCWSTR pszMore)",
	L"HRESULT __stdcall PathCchAppend(PWSTR pszPath, size_t cchPath, PCWSTR pszMore)",
	L"HRESULT __stdcall PathCchRemoveFileSpec(PWSTR pszPath, size_t cchPath)",
	L"HRESULT __stdcall CoInitialize(LPVOID pvReserved)",
	L"HRESULT __stdcall CoInitializeEx(LPVOID pvReserved, DWORD dwCoInit)",
	L"void __stdcall CoUninitialize()",
	L"HRESULT __stdcall CoCreateInstance(REFCLSID rclsid, LPUNKNOWN pUnkOuter, DWORD dwClsContext, REFIID riid, LPVOID *ppv)",
	L"HRESULT __stdcall CoCreateGuid(GUID *pguid)",
	L"HRESULT __stdcall CoInitializeSecurity(PSECURITY_DESCRIPTOR pSecDesc, LONG cAuthSvc, SOLE_AUTHENTICATION_SERVICE *asAuthSvc, void *pReserved1, DWORD dwAuthnLevel, DWORD dwImpLevel, void *pAuthList, DWORD dwCapabilities, void *pReserved3)",
	L"HRESULT __stdcall CoSetProxyBlanket(IUnknown *pProxy, DWORD dwAuthnSvc, DWORD dwAuthzSvc, OLECHAR *pServerPrincName, DWORD dwAuthnLevel, DWORD dwImpLevel, RPC_AUTH_IDENTITY_HANDLE pAuthInfo, DWORD dwCapabilities)",
	L"LPVOID __stdcall CoTaskMemAlloc(SIZE_T cb)",
	L"LPVOID __stdcall CoTaskMemRealloc(LPVOID pv, SIZE_T cb)",
	L"void __stdcall CoTaskMemFree(LPVOID pv)",
	L"HRESULT __stdcall CLSIDFromString(LPCOLESTR lpsz, LPCLSID pclsid)",
	L"int __stdcall StringFromGUID2(REFGUID rguid, LPOLESTR lpsz, int cchMax)",
	L"BSTR __stdcall SysAllocString(const OLECHAR *psz)",
	L"BSTR __stdcall SysAllocStringLen(const OLECHAR *strIn, UINT ui)",
	L"void __stdcall SysFreeString(BSTR bstrString)",
	L"UINT __stdcall SysStringLen(BSTR pbstr)",
	L"void __stdcall VariantInit(VARIANTARG *pvarg)",
	L"HRESULT __stdcall VariantClear(VARIANTARG *pvarg)",

	L"int __stdcall WSAStartup(WORD wVersionRequested, LPWSADATA lpWSAData)",
	L"int __stdcall WSACleanup()",
	L"int __stdcall FindStringOrdinal(DWORD dwFindStringOrdinalFlags, LPCWSTR lpStringSource, int cchSource, LPCWSTR lpStringValue, int cchValue, BOOL bIgnoreCase)",
	L"BOOL __stdcall Beep(DWORD dwFreq, DWORD dwDuration)",
	L"LPWSTR __stdcall CharNextW(LPCWSTR lpsz)",
	L"DWORD __stdcall CharUpperBuffW(LPWSTR lpsz, DWORD cchLength)",
	L"int __stdcall CompareStringA(LCID Locale, DWORD dwCmpFlags, PCNZCH lpString1, int cchCount1, PCNZCH lpString2, int cchCount2)",
	L"BOOL __stdcall ContinueDebugEvent(DWORD dwProcessId, DWORD dwThreadId, DWORD dwContinueStatus)",
	L"BOOL __stdcall DebugBreakProcess(HANDLE Process)",
	L"void __stdcall DragAcceptFiles(HWND hWnd, BOOL fAccept)",
	L"void __stdcall DragFinish(HDROP hDrop)",
	L"UINT __stdcall DragQueryFileW(HDROP hDrop, UINT iFile, LPWSTR lpszFile, UINT cch)",
	L"HRESULT __stdcall DwmExtendFrameIntoClientArea(HWND hWnd, const MARGINS *pMarInset)",
	L"HRESULT __stdcall DwmGetCompositionTimingInfo(HWND hwnd, DWM_TIMING_INFO *pTimingInfo)",
	L"HRESULT __stdcall DwmSetWindowAttribute(HWND hwnd, DWORD dwAttribute, LPCVOID pvAttribute, DWORD cbAttribute)",
	L"HRESULT __stdcall D3D11CreateDevice(IDXGIAdapter *pAdapter, D3D_DRIVER_TYPE DriverType, HMODULE Software, UINT Flags, const D3D_FEATURE_LEVEL *pFeatureLevels, UINT FeatureLevels, UINT SDKVersion, ID3D11Device **ppDevice, D3D_FEATURE_LEVEL *pFeatureLevel, ID3D11DeviceContext **ppImmediateContext)",
	L"HRESULT __stdcall DCompositionCreateDevice(IDXGIDevice *dxgiDevice, const IID *const iid, void **dcompositionDevice)",
	L"HRESULT __stdcall DWriteCreateFactory(DWRITE_FACTORY_TYPE factoryType, const IID *const iid, IUnknown **factory)",
	L"BOOL __stdcall EnumDisplaySettingsW(LPCWSTR lpszDeviceName, DWORD iModeNum, DEVMODEW *lpDevMode)",
	L"BOOL __stdcall FlushConsoleInputBuffer(HANDLE hConsoleInput)",
	L"BOOL __stdcall GetFileVersionInfoExW(DWORD dwFlags, LPCWSTR lpwstrFilename, DWORD dwHandle, DWORD dwLen, LPVOID lpData)",
	L"DWORD __stdcall GetFileVersionInfoSizeExW(DWORD dwFlags, LPCWSTR lpwstrFilename, LPDWORD lpdwHandle)",
	L"int __stdcall GetHostNameW(PWSTR name, int namelen)",
	L"BOOL __stdcall GetMonitorInfoW(HMONITOR hMonitor, LPMONITORINFO lpmi)",
	L"LCID __stdcall GetThreadLocale()",
	L"BOOL __stdcall GetWindowPlacement(HWND hWnd, WINDOWPLACEMENT *lpwndpl)",
	L"BOOL __stdcall HeapValidate(HANDLE hHeap, DWORD dwFlags, LPCVOID lpMem)",
	L"BOOL __stdcall IsClipboardFormatAvailable(UINT format)",
	L"BOOL __stdcall IsIconic(HWND hWnd)",
	L"BOOL __stdcall IsZoomed(HWND hWnd)",
	L"HMONITOR __stdcall MonitorFromRect(LPCRECT lprc, DWORD dwFlags)",
	L"HMONITOR __stdcall MonitorFromWindow(HWND hwnd, DWORD dwFlags)",
	L"DWORD __stdcall MsgWaitForMultipleObjectsEx(DWORD nCount, const HANDLE *pHandles, DWORD dwMilliseconds, DWORD dwWakeMask, DWORD dwFlags)",
	L"int __stdcall MulDiv(int nNumber, int nNumerator, int nDenominator)",
	L"BOOL __stdcall PeekConsoleInputW(HANDLE hConsoleInput, PINPUT_RECORD lpBuffer, DWORD nLength, LPDWORD lpNumberOfEventsRead)",
	L"BOOL __stdcall ReleaseCapture()",
	L"NTSTATUS __stdcall RtlVerifyVersionInfo(PRTL_OSVERSIONINFOEXW VersionInfo, ULONG TypeMask, ULONGLONG ConditionMask)",
	L"BOOL __stdcall ScreenToClient(HWND hWnd, LPPOINT lpPoint)",
	L"HWND __stdcall SetCapture(HWND hWnd)",
	L"BOOL __stdcall SetProcessDPIAware()",
	L"LANGID __stdcall SetThreadUILanguage(LANGID LangId)",
	L"BOOL __stdcall SetWindowPlacement(HWND hWnd, const WINDOWPLACEMENT *lpwndpl)",
	L"BOOL __stdcall StrTrimW(PWSTR psz, PCWSTR pszTrimChars)",
	L"MMRESULT __stdcall timeBeginPeriod(UINT uPeriod)",
	L"MMRESULT __stdcall timeEndPeriod(UINT uPeriod)",
	L"BOOL __stdcall TrackMouseEvent(LPTRACKMOUSEEVENT lpEventTrack)",
	L"BOOL __stdcall ValidateRect(HWND hWnd, const RECT *lpRect)",
	L"ULONGLONG __stdcall VerSetConditionMask(ULONGLONG ConditionMask, ULONG TypeMask, UCHAR Condition)",
	L"BOOL __stdcall WaitForDebugEvent(LPDEBUG_EVENT lpDebugEvent, DWORD dwMilliseconds)",
	L"BOOL __stdcall Wow64GetThreadContext(HANDLE hThread, PWOW64_CONTEXT lpContext)",
	L"BOOL __stdcall Wow64SetThreadContext(HANDLE hThread, const WOW64_CONTEXT *lpContext)",
	L"int __cdecl _memicmp(const void *Buf1, const void *Buf2, size_t Size)",
	L"int __cdecl _vscwprintf(const wchar_t *Format, va_list ArgList)",
	L"int __cdecl _wstat(const wchar_t *FileName, struct _stat *Stat)",
	L"int __cdecl fgetpos(FILE *Stream, fpos_t *Position)",
	L"wchar_t * __cdecl wcspbrk(const wchar_t *Str, const wchar_t *Control)",
	L"double __cdecl wcstod(const wchar_t *String, wchar_t **EndPtr)",
	L"wchar_t * __cdecl wcstok(wchar_t *String, const wchar_t *Delimiter)",
	L"int __stdcall WSAGetLastError()",
	L"SOCKET __stdcall socket(int af, int type, int protocol)",
	L"SOCKET __stdcall WSASocketW(int af, int type, int protocol, LPWSAPROTOCOL_INFOW lpProtocolInfo, GROUP g, DWORD dwFlags)",
	L"int __stdcall closesocket(SOCKET s)",
	L"int __stdcall connect(SOCKET s, const struct sockaddr *name, int namelen)",
	L"int __stdcall bind(SOCKET s, const struct sockaddr *name, int namelen)",
	L"int __stdcall listen(SOCKET s, int backlog)",
	L"SOCKET __stdcall accept(SOCKET s, struct sockaddr *addr, int *addrlen)",
	L"int __stdcall send(SOCKET s, const char *buf, int len, int flags)",
	L"int __stdcall recv(SOCKET s, char *buf, int len, int flags)",
	L"int __stdcall sendto(SOCKET s, const char *buf, int len, int flags, const struct sockaddr *to, int tolen)",
	L"int __stdcall recvfrom(SOCKET s, char *buf, int len, int flags, struct sockaddr *from, int *fromlen)",
	L"int __stdcall select(int nfds, fd_set *readfds, fd_set *writefds, fd_set *exceptfds, const struct timeval *timeout)",
	L"int __stdcall setsockopt(SOCKET s, int level, int optname, const char *optval, int optlen)",
	L"int __stdcall getsockopt(SOCKET s, int level, int optname, char *optval, int *optlen)",
	L"int __stdcall ioctlsocket(SOCKET s, LONG cmd, u_long *argp)",
	L"int __stdcall shutdown(SOCKET s, int how)",
	L"int __stdcall gethostname(char *name, int namelen)",
	L"struct hostent * __stdcall gethostbyname(const char *name)",
	L"int __stdcall getaddrinfo(PCSTR pNodeName, PCSTR pServiceName, const ADDRINFOA *pHints, PADDRINFOA *ppResult)",
	L"int __stdcall GetAddrInfoW(PCWSTR pNodeName, PCWSTR pServiceName, const ADDRINFOW *pHints, PADDRINFOW *ppResult)",
	L"void __stdcall freeaddrinfo(PADDRINFOA pAddrInfo)",
	L"void __stdcall FreeAddrInfoW(PADDRINFOW pAddrInfo)",
	L"u_short __stdcall htons(u_short hostshort)",
	L"u_short __stdcall ntohs(u_short netshort)",
	L"u_long __stdcall htonl(u_long hostlong)",
	L"u_long __stdcall ntohl(u_long netlong)",
	L"unsigned long __stdcall inet_addr(const char *cp)",
	L"char * __stdcall inet_ntoa(struct in_addr in)",
	L"INT __stdcall inet_pton(INT Family, PCSTR pszAddrString, PVOID pAddrBuf)",
	L"PCSTR __stdcall inet_ntop(INT Family, const void *pAddr, PSTR pStringBuf, size_t StringBufSize)",
	L"int __stdcall WSAIoctl(SOCKET s, DWORD dwIoControlCode, LPVOID lpvInBuffer, DWORD cbInBuffer, LPVOID lpvOutBuffer, DWORD cbOutBuffer, LPDWORD lpcbBytesReturned, LPWSAOVERLAPPED lpOverlapped, LPWSAOVERLAPPED_COMPLETION_ROUTINE lpCompletionRoutine)",
	L"int __stdcall WSASend(SOCKET s, LPWSABUF lpBuffers, DWORD dwBufferCount, LPDWORD lpNumberOfBytesSent, DWORD dwFlags, LPWSAOVERLAPPED lpOverlapped, LPWSAOVERLAPPED_COMPLETION_ROUTINE lpCompletionRoutine)",
	L"int __stdcall WSARecv(SOCKET s, LPWSABUF lpBuffers, DWORD dwBufferCount, LPDWORD lpNumberOfBytesRecvd, LPDWORD lpFlags, LPWSAOVERLAPPED lpOverlapped, LPWSAOVERLAPPED_COMPLETION_ROUTINE lpCompletionRoutine)",
	L"HINTERNET __stdcall InternetOpenW(LPCWSTR lpszAgent, DWORD dwAccessType, LPCWSTR lpszProxy, LPCWSTR lpszProxyBypass, DWORD dwFlags)",
	L"HINTERNET __stdcall InternetOpenA(LPCSTR lpszAgent, DWORD dwAccessType, LPCSTR lpszProxy, LPCSTR lpszProxyBypass, DWORD dwFlags)",
	L"HINTERNET __stdcall InternetConnectW(HINTERNET hInternet, LPCWSTR lpszServerName, INTERNET_PORT nServerPort, LPCWSTR lpszUserName, LPCWSTR lpszPassword, DWORD dwService, DWORD dwFlags, DWORD_PTR dwContext)",
	L"HINTERNET __stdcall InternetOpenUrlW(HINTERNET hInternet, LPCWSTR lpszUrl, LPCWSTR lpszHeaders, DWORD dwHeadersLength, DWORD dwFlags, DWORD_PTR dwContext)",
	L"HINTERNET __stdcall InternetOpenUrlA(HINTERNET hInternet, LPCSTR lpszUrl, LPCSTR lpszHeaders, DWORD dwHeadersLength, DWORD dwFlags, DWORD_PTR dwContext)",
	L"BOOL __stdcall InternetReadFile(HINTERNET hFile, LPVOID lpBuffer, DWORD dwNumberOfBytesToRead, LPDWORD lpdwNumberOfBytesRead)",
	L"BOOL __stdcall InternetCloseHandle(HINTERNET hInternet)",
	L"HINTERNET __stdcall HttpOpenRequestW(HINTERNET hConnect, LPCWSTR lpszVerb, LPCWSTR lpszObjectName, LPCWSTR lpszVersion, LPCWSTR lpszReferrer, LPCWSTR *lplpszAcceptTypes, DWORD dwFlags, DWORD_PTR dwContext)",
	L"BOOL __stdcall HttpSendRequestW(HINTERNET hRequest, LPCWSTR lpszHeaders, DWORD dwHeadersLength, LPVOID lpOptional, DWORD dwOptionalLength)",
	L"BOOL __stdcall HttpQueryInfoW(HINTERNET hRequest, DWORD dwInfoLevel, LPVOID lpBuffer, LPDWORD lpdwBufferLength, LPDWORD lpdwIndex)",
	L"HINTERNET __stdcall WinHttpOpen(LPCWSTR pszAgentW, DWORD dwAccessType, LPCWSTR pszProxyW, LPCWSTR pszProxyBypassW, DWORD dwFlags)",
	L"HINTERNET __stdcall WinHttpConnect(HINTERNET hSession, LPCWSTR pswzServerName, INTERNET_PORT nServerPort, DWORD dwReserved)",
	L"HINTERNET __stdcall WinHttpOpenRequest(HINTERNET hConnect, LPCWSTR pwszVerb, LPCWSTR pwszObjectName, LPCWSTR pwszVersion, LPCWSTR pwszReferrer, LPCWSTR *ppwszAcceptTypes, DWORD dwFlags)",
	L"BOOL __stdcall WinHttpSendRequest(HINTERNET hRequest, LPCWSTR lpszHeaders, DWORD dwHeadersLength, LPVOID lpOptional, DWORD dwOptionalLength, DWORD dwTotalLength, DWORD_PTR dwContext)",
	L"BOOL __stdcall WinHttpReceiveResponse(HINTERNET hRequest, LPVOID lpReserved)",
	L"BOOL __stdcall WinHttpQueryDataAvailable(HINTERNET hRequest, LPDWORD lpdwNumberOfBytesAvailable)",
	L"BOOL __stdcall WinHttpReadData(HINTERNET hRequest, LPVOID lpBuffer, DWORD dwNumberOfBytesToRead, LPDWORD lpdwNumberOfBytesRead)",
	L"BOOL __stdcall WinHttpQueryHeaders(HINTERNET hRequest, DWORD dwInfoLevel, LPCWSTR pwszName, LPVOID lpBuffer, LPDWORD lpdwBufferLength, LPDWORD lpdwIndex)",
	L"BOOL __stdcall WinHttpSetOption(HINTERNET hInternet, DWORD dwOption, LPVOID lpBuffer, DWORD dwBufferLength)",
	L"BOOL __stdcall WinHttpCloseHandle(HINTERNET hInternet)",
	L"HRESULT __stdcall URLDownloadToFileW(LPUNKNOWN pCaller, LPCWSTR szURL, LPCWSTR szFileName, DWORD dwReserved, LPBINDSTATUSCALLBACK lpfnCB)",
	L"BOOL __stdcall WTSQueryUserToken(ULONG SessionId, PHANDLE phToken)",
	L"DWORD __stdcall WTSGetActiveConsoleSessionId()",
	L"BOOL __stdcall WTSEnumerateSessionsW(HANDLE hServer, DWORD Reserved, DWORD Version, PWTS_SESSION_INFOW *ppSessionInfo, DWORD *pCount)",
	L"void __stdcall WTSFreeMemory(PVOID pMemory)",
	L"BOOL __stdcall GetUserProfileDirectoryW(HANDLE hToken, LPWSTR lpProfileDir, LPDWORD lpcchSize)",
	L"BOOL __stdcall CreateEnvironmentBlock(LPVOID *lpEnvironment, HANDLE hToken, BOOL bInherit)",
	L"BOOL __stdcall DestroyEnvironmentBlock(LPVOID lpEnvironment)",
	L"DWORD __stdcall GetFileVersionInfoSizeW(LPCWSTR lptstrFilename, LPDWORD lpdwHandle)",
	L"BOOL __stdcall GetFileVersionInfoW(LPCWSTR lptstrFilename, DWORD dwHandle, DWORD dwLen, LPVOID lpData)",
	L"BOOL __stdcall VerQueryValueW(LPCVOID pBlock, LPCWSTR lpSubBlock, LPVOID *lplpBuffer, PUINT puLen)",
	L"DWORD __stdcall timeGetTime()",
	L"BOOL __stdcall PlaySoundW(LPCWSTR pszSound, HMODULE hmod, DWORD fdwSound)",

	L"void * __cdecl malloc(size_t Size)",
	L"void * __cdecl calloc(size_t Count, size_t Size)",
	L"void * __cdecl realloc(void *Block, size_t Size)",
	L"void __cdecl free(void *Block)",
	L"void * __cdecl _aligned_malloc(size_t Size, size_t Alignment)",
	L"void __cdecl _aligned_free(void *Block)",
	L"size_t __cdecl _msize(void *Block)",
	L"void * __cdecl _recalloc(void *Block, size_t Count, size_t Size)",
	L"void * __cdecl memcpy(void *, const void *Src, size_t Size)",
	L"void * __cdecl memmove(void *, const void *Src, size_t Size)",
	L"void * __cdecl memset(void *, int Val, size_t Size)",
	L"int __cdecl memcmp(const void *Buf1, const void *Buf2, size_t Size)",
	L"void * __cdecl memchr(const void *Buf, int Val, size_t MaxCount)",
	L"errno_t __cdecl memcpy_s(void *Dst, rsize_t DstSize, const void *Src, rsize_t MaxCount)",
	L"errno_t __cdecl memmove_s(void *Dst, rsize_t DstSize, const void *Src, rsize_t MaxCount)",
	L"size_t __cdecl strlen(const char *Str)",
	L"size_t __cdecl strnlen(const char *Str, size_t MaxCount)",
	L"size_t __cdecl wcslen(const wchar_t *String)",
	L"size_t __cdecl wcsnlen(const wchar_t *Source, size_t MaxCount)",
	L"int __cdecl strcmp(const char *Str1, const char *Str2)",
	L"int __cdecl strncmp(const char *Str1, const char *Str2, size_t MaxCount)",
	L"int __cdecl _stricmp(const char *String1, const char *String2)",
	L"int __cdecl _strnicmp(const char *String1, const char *String2, size_t MaxCount)",
	L"int __cdecl wcscmp(const wchar_t *String1, const wchar_t *String2)",
	L"int __cdecl wcsncmp(const wchar_t *String1, const wchar_t *String2, size_t MaxCount)",
	L"int __cdecl _wcsicmp(const wchar_t *String1, const wchar_t *String2)",
	L"int __cdecl _wcsnicmp(const wchar_t *String1, const wchar_t *String2, size_t MaxCount)",
	L"char * __cdecl strcpy(char *Dest, const char *Source)",
	L"char * __cdecl strncpy(char *Dest, const char *Source, size_t Count)",
	L"char * __cdecl strcat(char *Dest, const char *Source)",
	L"errno_t __cdecl strcpy_s(char *Destination, rsize_t SizeInBytes, const char *Source)",
	L"errno_t __cdecl strncpy_s(char *Destination, rsize_t SizeInBytes, const char *Source, rsize_t MaxCount)",
	L"errno_t __cdecl strcat_s(char *Destination, rsize_t SizeInBytes, const char *Source)",
	L"wchar_t * __cdecl wcscpy(wchar_t *Destination, const wchar_t *Source)",
	L"wchar_t * __cdecl wcsncpy(wchar_t *Destination, const wchar_t *Source, size_t Count)",
	L"wchar_t * __cdecl wcscat(wchar_t *Destination, const wchar_t *Source)",
	L"errno_t __cdecl wcscpy_s(wchar_t *Destination, rsize_t SizeInWords, const wchar_t *Source)",
	L"errno_t __cdecl wcsncpy_s(wchar_t *Destination, rsize_t SizeInWords, const wchar_t *Source, rsize_t MaxCount)",
	L"errno_t __cdecl wcscat_s(wchar_t *Destination, rsize_t SizeInWords, const wchar_t *Source)",
	L"char * __cdecl strchr(const char *Str, int Val)",
	L"char * __cdecl strrchr(const char *Str, int Ch)",
	L"char * __cdecl strstr(const char *Str, const char *SubStr)",
	L"char * __cdecl strtok(char *String, const char *Delimiter)",
	L"char * __cdecl strtok_s(char *String, const char *Delimiter, char **Context)",
	L"char * __cdecl _strdup(const char *Source)",
	L"wchar_t * __cdecl wcschr(const wchar_t *Str, wchar_t Ch)",
	L"wchar_t * __cdecl wcsrchr(const wchar_t *Str, wchar_t Ch)",
	L"wchar_t * __cdecl wcsstr(const wchar_t *Str, const wchar_t *SubStr)",
	L"wchar_t * __cdecl wcstok_s(wchar_t *String, const wchar_t *Delimiter, wchar_t **Context)",
	L"wchar_t * __cdecl _wcsdup(const wchar_t *String)",
	L"size_t __cdecl strspn(const char *Str, const char *Control)",
	L"size_t __cdecl strcspn(const char *Str, const char *Control)",
	L"int __cdecl atoi(const char *String)",
	L"long __cdecl atol(const char *String)",
	L"double __cdecl atof(const char *String)",
	L"long __cdecl strtol(const char *String, char **EndPtr, int Radix)",
	L"unsigned long __cdecl strtoul(const char *String, char **EndPtr, int Radix)",
	L"__int64 __cdecl _strtoi64(const char *String, char **EndPtr, int Radix)",
	L"unsigned __int64 __cdecl _strtoui64(const char *String, char **EndPtr, int Radix)",
	L"double __cdecl strtod(const char *String, char **EndPtr)",
	L"int __cdecl _wtoi(const wchar_t *String)",
	L"long __cdecl wcstol(const wchar_t *String, wchar_t **EndPtr, int Radix)",
	L"unsigned long __cdecl wcstoul(const wchar_t *String, wchar_t **EndPtr, int Radix)",
	L"__int64 __cdecl _wcstoi64(const wchar_t *String, wchar_t **EndPtr, int Radix)",
	L"unsigned __int64 __cdecl _wcstoui64(const wchar_t *String, wchar_t **EndPtr, int Radix)",
	L"int __cdecl tolower(int C)",
	L"int __cdecl toupper(int C)",
	L"wint_t __cdecl towlower(wint_t C)",
	L"wint_t __cdecl towupper(wint_t C)",
	L"int __cdecl isdigit(int C)",
	L"int __cdecl isspace(int C)",
	L"int __cdecl isalpha(int C)",
	L"int __cdecl isalnum(int C)",
	L"int __cdecl iswspace(wint_t C)",
	L"int __cdecl iswdigit(wint_t C)",
	L"int __cdecl printf(const char *Format, ...)",
	L"int __cdecl wprintf(const wchar_t *Format, ...)",
	L"int __cdecl sprintf(char *Buffer, const char *Format, ...)",
	L"int __cdecl swprintf(wchar_t *Buffer, size_t BufferCount, const wchar_t *Format, ...)",
	L"int __cdecl sprintf_s(char *Buffer, size_t BufferCount, const char *Format, ...)",
	L"int __cdecl swprintf_s(wchar_t *Buffer, size_t BufferCount, const wchar_t *Format, ...)",
	L"int __cdecl _snprintf(char *Buffer, size_t BufferCount, const char *Format, ...)",
	L"int __cdecl _snwprintf(wchar_t *Buffer, size_t BufferCount, const wchar_t *Format, ...)",
	L"int __cdecl snprintf(char *Buffer, size_t BufferCount, const char *Format, ...)",
	L"int __cdecl _snprintf_s(char *Buffer, size_t BufferCount, size_t MaxCount, const char *Format, ...)",
	L"int __cdecl _snwprintf_s(wchar_t *Buffer, size_t BufferCount, size_t MaxCount, const wchar_t *Format, ...)",
	L"int __cdecl fprintf(FILE *Stream, const char *Format, ...)",
	L"int __cdecl fwprintf(FILE *Stream, const wchar_t *Format, ...)",
	L"int __cdecl vsprintf_s(char *Buffer, size_t BufferCount, const char *Format, va_list ArgList)",
	L"int __cdecl vswprintf_s(wchar_t *Buffer, size_t BufferCount, const wchar_t *Format, va_list ArgList)",
	L"int __cdecl _vsnprintf(char *Buffer, size_t BufferCount, const char *Format, va_list ArgList)",
	L"int __cdecl _vsnwprintf(wchar_t *, size_t, const wchar_t *, va_list Args)",
	L"int __cdecl sscanf(const char *Buffer, const char *Format, ...)",
	L"int __cdecl swscanf(const wchar_t *Buffer, const wchar_t *Format, ...)",
	L"int __cdecl sscanf_s(const char *Buffer, const char *Format, ...)",
	L"int __cdecl puts(const char *Buffer)",
	L"int __cdecl _putws(const wchar_t *Buffer)",
	L"int __cdecl putchar(int Character)",
	L"int __cdecl getchar()",
	L"int __cdecl fputs(const char *Buffer, FILE *Stream)",
	L"int __cdecl fputws(const wchar_t *Buffer, FILE *Stream)",
	L"char * __cdecl fgets(char *Buffer, int MaxCount, FILE *Stream)",
	L"FILE * __cdecl fopen(const char *FileName, const char *Mode)",
	L"FILE * __cdecl _wfopen(const wchar_t *FileName, const wchar_t *Mode)",
	L"errno_t __cdecl fopen_s(FILE **Stream, const char *FileName, const char *Mode)",
	L"errno_t __cdecl _wfopen_s(FILE **Stream, const wchar_t *FileName, const wchar_t *Mode)",
	L"int __cdecl fclose(FILE *Stream)",
	L"size_t __cdecl fread(void *Buffer, size_t ElementSize, size_t ElementCount, FILE *Stream)",
	L"size_t __cdecl fwrite(const void *Buffer, size_t ElementSize, size_t ElementCount, FILE *Stream)",
	L"int __cdecl fseek(FILE *Stream, long Offset, int Origin)",
	L"int __cdecl _fseeki64(FILE *Stream, __int64 Offset, int Origin)",
	L"long __cdecl ftell(FILE *Stream)",
	L"__int64 __cdecl _ftelli64(FILE *Stream)",
	L"int __cdecl fflush(FILE *Stream)",
	L"int __cdecl feof(FILE *Stream)",
	L"int __cdecl fgetc(FILE *Stream)",
	L"int __cdecl fputc(int Character, FILE *Stream)",
	L"FILE * __cdecl __acrt_iob_func(unsigned int Index)",
	L"FILE * __cdecl __iob_func()",
	L"int __cdecl _open(const char *FileName, int OpenFlag, ...)",
	L"int __cdecl _close(int FileHandle)",
	L"int __cdecl _read(int FileHandle, void *DstBuf, unsigned int MaxCharCount)",
	L"int __cdecl _write(int FileHandle, const void *Buf, unsigned int MaxCharCount)",
	L"int __cdecl remove(const char *FileName)",
	L"int __cdecl _wremove(const wchar_t *FileName)",
	L"int __cdecl rename(const char *OldFileName, const char *NewFileName)",
	L"int __cdecl system(const char *Command)",
	L"int __cdecl _wsystem(const wchar_t *Command)",
	L"char * __cdecl getenv(const char *VarName)",
	L"wchar_t * __cdecl _wgetenv(const wchar_t *VarName)",
	L"errno_t __cdecl _dupenv_s(char **Buffer, size_t *BufferCount, const char *VarName)",
	L"void __cdecl exit(int Code)",
	L"void __cdecl _exit(int Code)",
	L"void __cdecl _Exit(int Code)",
	L"void __cdecl quick_exit(int Code)",
	L"void __cdecl abort()",
	L"int __cdecl atexit(_PVFV Function)",
	L"_onexit_t __cdecl _onexit(_onexit_t Function)",
	L"int __cdecl rand()",
	L"void __cdecl srand(unsigned int Seed)",
	L"errno_t __cdecl rand_s(unsigned int *RandomValue)",
	L"time_t __cdecl time(time_t *Time)",
	L"__time64_t __cdecl _time64(__time64_t *Time)",
	L"clock_t __cdecl clock()",
	L"struct tm * __cdecl localtime(const time_t *Time)",
	L"errno_t __cdecl _localtime64_s(struct tm *Tm, const __time64_t *Time)",
	L"size_t __cdecl strftime(char *Buffer, size_t SizeInBytes, const char *Format, const struct tm *Tm)",
	L"void __cdecl qsort(void *Base, size_t NumOfElements, size_t SizeOfElements, _CoreCrtNonSecureSearchSortCompareFunction CompareFunction)",
	L"void * __cdecl bsearch(const void *Key, const void *Base, size_t NumOfElements, size_t SizeOfElements, _CoreCrtNonSecureSearchSortCompareFunction CompareFunction)",
	L"int * __cdecl _errno()",
	L"unsigned long * __cdecl __doserrno()",
	L"void __cdecl _invalid_parameter_noinfo()",
	L"void __cdecl _invalid_parameter_noinfo_noreturn()",
	L"void __cdecl _invoke_watson(const wchar_t *Expression, const wchar_t *FunctionName, const wchar_t *FileName, unsigned int LineNo, uintptr_t Reserved)",
	L"void __cdecl _initterm(_PVFV *First, _PVFV *Last)",
	L"int __cdecl _initterm_e(_PIFV *First, _PIFV *Last)",
	L"void __cdecl _set_app_type(_crt_app_type Type)",
	L"int __cdecl _configure_narrow_argv(_crt_argv_mode mode)",
	L"int __cdecl _configure_wide_argv(_crt_argv_mode mode)",
	L"int __cdecl _initialize_narrow_environment()",
	L"int __cdecl _initialize_wide_environment()",
	L"int __cdecl _initialize_onexit_table(_onexit_table_t *Table)",
	L"int __cdecl _register_onexit_function(_onexit_table_t *Table, _onexit_t Function)",
	L"int __cdecl _execute_onexit_table(_onexit_table_t *Table)",
	L"int __cdecl _crt_atexit(_PVFV Function)",
	L"int __cdecl _crt_at_quick_exit(_PVFV Function)",
	L"char ** __cdecl __p__acmdln()",
	L"wchar_t ** __cdecl __p__wcmdln()",
	L"int * __cdecl __p___argc()",
	L"char *** __cdecl __p___argv()",
	L"wchar_t *** __cdecl __p___wargv()",
	L"char ** __cdecl _get_initial_narrow_environment()",
	L"wchar_t ** __cdecl _get_initial_wide_environment()",
	L"int * __cdecl __p__commode()",
	L"int __cdecl _set_fmode(int Mode)",
	L"int __cdecl _set_new_mode(int NewMode)",
	L"void __cdecl _cexit()",
	L"void __cdecl _c_exit()",
	L"int __cdecl _seh_filter_exe(unsigned long ExceptionNum, struct _EXCEPTION_POINTERS *ExceptionPtr)",
	L"int __cdecl _seh_filter_dll(unsigned long ExceptionNum, struct _EXCEPTION_POINTERS *ExceptionPtr)",
	L"_purecall_handler __cdecl _set_purecall_handler(_purecall_handler Handler)",
	L"int __cdecl _callnewh(size_t Size)",
	L"unsigned int __cdecl _controlfp(unsigned int NewValue, unsigned int Mask)",
	L"errno_t __cdecl _controlfp_s(unsigned int *CurrentState, unsigned int NewValue, unsigned int Mask)",
	L"int __cdecl _setmode(int FileHandle, int Mode)",
	L"intptr_t __cdecl _get_osfhandle(int FileHandle)",
	L"int __cdecl _fileno(FILE *Stream)",
	L"uintptr_t __cdecl _beginthreadex(void *Security, unsigned int StackSize, _beginthreadex_proc_type StartAddress, void *ArgList, unsigned int InitFlag, unsigned int *ThrdAddr)",
	L"void __cdecl _endthreadex(unsigned int ReturnCode)",
	L"uintptr_t __cdecl _beginthread(_beginthread_proc_type StartAddress, unsigned int StackSize, void *ArgList)",
	L"double __cdecl sqrt(double X)",
	L"double __cdecl pow(double X, double Y)",
	L"double __cdecl floor(double X)",
	L"double __cdecl ceil(double X)",
	L"double __cdecl fabs(double X)",
	L"double __cdecl fmod(double X, double Y)",
	L"double __cdecl log(double X)",
	L"double __cdecl log10(double X)",
	L"double __cdecl exp(double X)",
	L"double __cdecl sin(double X)",
	L"double __cdecl cos(double X)",
	L"double __cdecl tan(double X)",
	L"double __cdecl atan(double X)",
	L"double __cdecl atan2(double Y, double X)",
	L"int __cdecl abs(int X)",
	L"__int64 __cdecl _abs64(__int64 Number)",
	L"void __cdecl _CxxThrowException(void *pExceptionObject, _ThrowInfo *pThrowInfo)",
	L"void __cdecl __std_terminate()",
	L"void __cdecl terminate()",
	L"void __cdecl __std_exception_copy(const __std_exception_data *From, __std_exception_data *To)",
	L"void __cdecl __std_exception_destroy(__std_exception_data *Data)",
	L"void * __cdecl __current_exception()",
	L"void * __cdecl __current_exception_context()",
	L"int __cdecl __uncaught_exceptions()",
	L"void __cdecl _Xlength_error(const char *Message)",
	L"void __cdecl _Xout_of_range(const char *Message)",
	L"void __cdecl _Xbad_alloc()",
	L"void __cdecl _Xbad_function_call()",
	L"void __cdecl __report_rangecheckfailure()",
	L"void __cdecl __security_check_cookie(uintptr_t StackCookie)",
	L"void __cdecl __security_init_cookie()",
	L"void __cdecl __report_gsfailure(uintptr_t StackCookie)",
	L"void __cdecl _RTC_CheckStackVars(void *Frame, _RTC_framedesc *Descriptor)",

};

bool decompiler::matches ( const wchar_t* prototype, const wchar_t* name, int32_t length ) {

	int32_t open = 0;

	while ( prototype [ open ] && prototype [ open ] != L'(' )
		open++;

	if ( !prototype [ open ] || open < length )
		return false;

	int32_t start = open - length;

	if ( start > 0 ) {

		wchar_t before = prototype [ start - 1 ];

		if ( before != L' ' && before != L'*' )
			return false;

	}

	for ( int32_t i = 0; i < length; i++ ) {

		if ( prototype [ start + i ] != name [ i ] )
			return false;

	}

	return true;

}

const wchar_t* decompiler::api_prototype ( const wchar_t* name ) {

	if ( !name || !name [ 0 ] )
		return nullptr;

	for ( const wchar_t* at = name; *at; at++ ) {

		if ( *at == L'!' )
			name = at + 1;

	}

	static const wchar_t* const prefixes [ ] = { L"__imp_", L"_imp_", L"imp_", L"j_" };

	for ( const wchar_t* prefix : prefixes ) {

		int32_t k = 0;

		while ( prefix [ k ] && prefix [ k ] == name [ k ] )
			k++;

		if ( !prefix [ k ] ) {

			name += k;

			break;

		}

	}

	int32_t length = 0;

	while ( name [ length ] && name [ length ] != L'@' )
		length++;

	if ( !length )
		return nullptr;

	for ( const wchar_t* prototype : api_table ) {

		if ( matches ( prototype, name, length ) )
			return prototype;

	}

	return nullptr;

}

const wchar_t* decompiler::buffer_element ( const wchar_t* type, int32_t& step ) {

	step = 0;

	if ( !type || !type [ 0 ] )
		return nullptr;

	static const wchar_t* const wide [ ] = { L"LPWSTR", L"PWSTR", L"LPWCH", L"PWCH", L"LPOLESTR" };
	static const wchar_t* const narrow [ ] = { L"LPSTR", L"PSTR", L"LPCH", L"PCH" };

	for ( const wchar_t* name : wide ) {

		if ( base::same_text ( type, name ) ) {

			step = 2;

			return L"WCHAR";

		}

	}

	for ( const wchar_t* name : narrow ) {

		if ( base::same_text ( type, name ) ) {

			step = 1;

			return L"CHAR";

		}

	}

	if ( base::same_text ( type, L"wchar_t *" ) ) {

		step = 2;

		return L"wchar_t";

	}

	if ( base::same_text ( type, L"char *" ) ) {

		step = 1;

		return L"char";

	}

	return nullptr;

}

const decompiler::known_entry* decompiler::known_function ( const wchar_t* function ) {

	if ( !function )
		return nullptr;

	static const known_entry table [ ] = {

		{ L"StartAddress", { L"lpThreadParameter", nullptr, nullptr, nullptr }, { nullptr, nullptr, nullptr, nullptr } },
		{ L"ThreadProc", { L"lpParameter", nullptr, nullptr, nullptr }, { L"LPVOID", nullptr, nullptr, nullptr } },
		{ L"WndProc", { L"hWnd", L"Msg", L"wParam", L"lParam" }, { L"HWND", L"UINT", L"WPARAM", L"LPARAM" } },
		{ L"DialogFunc", { L"hWnd", L"Msg", L"wParam", L"lParam" }, { L"HWND", L"UINT", L"WPARAM", L"LPARAM" } },
		{ L"TopLevelExceptionFilter", { L"ExceptionInfo", nullptr, nullptr, nullptr }, { L"struct _EXCEPTION_POINTERS *", nullptr, nullptr, nullptr } },
		{ L"Handler", { L"ExceptionInfo", nullptr, nullptr, nullptr }, { L"struct _EXCEPTION_POINTERS *", nullptr, nullptr, nullptr } },
		{ L"HandlerRoutine", { L"CtrlType", nullptr, nullptr, nullptr }, { L"DWORD", nullptr, nullptr, nullptr } },
		{ L"UserMathErrorFunction", { nullptr, nullptr, nullptr, nullptr }, { L"struct _exception *", nullptr, nullptr, nullptr } },
		{ L"DllEntryPoint", { L"hinstDLL", L"fdwReason", L"lpReserved", nullptr }, { L"HINSTANCE", L"DWORD", L"LPVOID", nullptr } },
		{ L"DllMain", { L"hinstDLL", L"fdwReason", L"lpReserved", nullptr }, { L"HINSTANCE", L"DWORD", L"LPVOID", nullptr } },
		{ L"WinMain", { L"hInstance", L"hPrevInstance", L"lpCmdLine", L"nShowCmd" }, { L"HINSTANCE", L"HINSTANCE", L"LPSTR", L"int" } },
		{ L"wWinMain", { L"hInstance", L"hPrevInstance", L"lpCmdLine", L"nShowCmd" }, { L"HINSTANCE", L"HINSTANCE", L"LPWSTR", L"int" } },
		{ L"main", { L"argc", L"argv", L"envp", nullptr }, { L"int", L"const char **", L"const char **", nullptr } },
		{ L"wmain", { L"argc", L"argv", L"envp", nullptr }, { L"int", L"const wchar_t **", L"const wchar_t **", nullptr } },
		{ L"TlsCallback_0", { L"DllHandle", L"Reason", L"Reserved", nullptr }, { L"PVOID", L"DWORD", L"PVOID", nullptr } },
		{ L"TlsCallback_1", { L"DllHandle", L"Reason", L"Reserved", nullptr }, { L"PVOID", L"DWORD", L"PVOID", nullptr } },
		{ L"TlsCallback_2", { L"DllHandle", L"Reason", L"Reserved", nullptr }, { L"PVOID", L"DWORD", L"PVOID", nullptr } }

	};

	for ( const known_entry& item : table ) {

		if ( base::same_text ( item.name, function ) )
			return &item;

	}

	return nullptr;

}

const wchar_t* decompiler::known_parameter ( const wchar_t* function, int32_t position ) {

	const known_entry* item = known_function ( function );

	return item && position >= 0 && position < 4 ? item->params [ position ] : nullptr;

}

const wchar_t* decompiler::known_parameter_type ( const wchar_t* function, int32_t position ) {

	const known_entry* item = known_function ( function );

	return item && position >= 0 && position < 4 ? item->types [ position ] : nullptr;

}

int32_t decompiler::import_arguments ( const wchar_t* name ) {

	const wchar_t* prototype = api_prototype ( name );

	if ( !prototype )
		return -1;

	const wchar_t* at = prototype;

	while ( *at && *at != L'(' )
		at++;

	if ( !*at )
		return -1;

	at++;

	int32_t count = 0;
	int32_t depth = 0;
	const wchar_t* piece = at;

	for ( ; *at; at++ ) {

		wchar_t c = *at;

		if ( c == L'(' )
			depth++;
		else if ( c == L')' && depth > 0 )
			depth--;
		else if ( ( c == L',' || c == L')' ) && depth == 0 ) {

			int32_t from = 0;
			int32_t to = static_cast < int32_t > ( at - piece );

			while ( from < to && piece [ from ] == L' ' )
				from++;

			while ( to > from && piece [ to - 1 ] == L' ' )
				to--;

			bool dots = to - from == 3 && piece [ from ] == L'.';
			bool lone_void = to - from == 4 && piece [ from ] == L'v' && piece [ from + 1 ] == L'o' && piece [ from + 2 ] == L'i' && piece [ from + 3 ] == L'd';

			if ( to > from && !dots && !lone_void )
				count++;

			piece = at + 1;

			if ( c == L')' )
				break;

		}

	}

	return count;

}