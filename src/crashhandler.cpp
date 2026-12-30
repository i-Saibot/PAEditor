#include "crashhandler.h"
#include "version.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QSettings>
#include <QDir>

#include <windows.h>
#include <dbghelp.h>

namespace
{

using MiniDumpWriteDumpFn = BOOL(WINAPI*)(
	HANDLE,
	DWORD,
	HANDLE,
	MINIDUMP_TYPE,
	PMINIDUMP_EXCEPTION_INFORMATION,
	PMINIDUMP_USER_STREAM_INFORMATION,
	PMINIDUMP_CALLBACK_INFORMATION
);
wchar_t g_dumpDir[MAX_PATH] = { 0 };

LONG WINAPI handler(EXCEPTION_POINTERS* info)
{
	HMODULE dll = LoadLibraryW(L"dbghelp.dll");

	if (!dll)
	{
		return EXCEPTION_EXECUTE_HANDLER;
	}
	auto writeDump = reinterpret_cast<MiniDumpWriteDumpFn>(GetProcAddress(dll, "MiniDumpWriteDump"));

	if (!writeDump)
	{
		return EXCEPTION_EXECUTE_HANDLER;
	}
	CreateDirectoryW(g_dumpDir, nullptr);

	SYSTEMTIME t;
	GetLocalTime(&t);

	wchar_t path[MAX_PATH];

	wsprintfW(
		path,
		L"%s\\crash_%04d-%02d-%02d_%02d-%02d-%02d.dmp",
		g_dumpDir,
		t.wYear,
		t.wMonth,
		t.wDay,
		t.wHour,
		t.wMinute,
		t.wSecond
	);
	HANDLE file = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);

	if (file != INVALID_HANDLE_VALUE)
	{
		MINIDUMP_EXCEPTION_INFORMATION mei;

		mei.ThreadId = GetCurrentThreadId();
		mei.ExceptionPointers = info;
		mei.ClientPointers = FALSE;

		const MINIDUMP_TYPE type = MINIDUMP_TYPE(
			MiniDumpWithIndirectlyReferencedMemory
			| MiniDumpWithDataSegs
			| MiniDumpWithThreadInfo
		);
		writeDump(GetCurrentProcess(), GetCurrentProcessId(), file, type, &mei, nullptr, nullptr);
		CloseHandle(file);

		HKEY key;

		if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\" APP_ORGANIZATION L"\\" APP_NAME, 0, nullptr, 0,KEY_SET_VALUE, nullptr, &key, nullptr) == ERROR_SUCCESS)
		{
			RegSetValueExW(
				key,
				L"lastCrash",
				0,
				REG_SZ,
				reinterpret_cast<const BYTE*>(path),
				DWORD((lstrlenW(path) + 1) * sizeof(wchar_t))
			);
			RegCloseKey(key);
		}
	}
	return EXCEPTION_EXECUTE_HANDLER;
}

}

void crash_handler::install()
{
	const QString dir = QDir::toNativeSeparators(
		QCoreApplication::applicationDirPath() + QStringLiteral("/log")
	);
	dir.toWCharArray(g_dumpDir);
	g_dumpDir[dir.size()] = 0;
	SetUnhandledExceptionFilter(handler);
}

QString crash_handler::consumeLastCrash()
{
	QSettings settings;
	const QString path = settings.value(QStringLiteral("lastCrash")).toString();

	if (!path.isEmpty())
	{
		settings.remove(QStringLiteral("lastCrash"));

		if (QFileInfo::exists(path))
		{
			return path;
		}
	}
	return QString();
}