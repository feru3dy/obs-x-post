// X 投稿パネル（OBS プラグイン）セットアップ
// ダブルクリックで %ProgramData%\obs-studio\plugins\obs-x-post に導入する。
// プラグイン本体（DLL・言語ファイル）はこの exe のリソースに埋め込んである。
#include <windows.h>
#include <shlobj.h>
#include <tlhelp32.h>
#include <string>
#include "resource.h"
#include "version.h"

static const wchar_t *TITLE = L"X 投稿パネル セットアップ";
static const wchar_t *VERSION = XPOST_VERSION_W;
static const wchar_t *UNINSTALL_KEY = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\obs-x-post";

static std::wstring pluginDir()
{
	PWSTR pd = nullptr;
	std::wstring dir;
	if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_ProgramData, 0, nullptr, &pd)))
		dir = std::wstring(pd) + L"\\obs-studio\\plugins\\obs-x-post";
	CoTaskMemFree(pd);
	return dir;
}

static bool obsRunning()
{
	HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	if (snap == INVALID_HANDLE_VALUE)
		return false;
	PROCESSENTRY32W pe{sizeof(pe)};
	bool found = false;
	for (BOOL ok = Process32FirstW(snap, &pe); ok; ok = Process32NextW(snap, &pe)) {
		if (_wcsicmp(pe.szExeFile, L"obs64.exe") == 0 || _wcsicmp(pe.szExeFile, L"obs32.exe") == 0) {
			found = true;
			break;
		}
	}
	CloseHandle(snap);
	return found;
}

// OBS が閉じられるまで待つ。やめたら false
static bool waitObsClosed()
{
	while (obsRunning()) {
		if (MessageBoxW(nullptr, L"OBS が起動しています。\nOBS を閉じてから「再試行」を押してください。", TITLE,
				MB_RETRYCANCEL | MB_ICONWARNING) != IDRETRY)
			return false;
	}
	return true;
}

static bool writeResource(int id, const std::wstring &path, DWORD *bytes)
{
	HRSRC r = FindResourceW(nullptr, MAKEINTRESOURCEW(id), RT_RCDATA);
	if (!r)
		return false;
	HGLOBAL g = LoadResource(nullptr, r);
	const void *data = g ? LockResource(g) : nullptr;
	DWORD size = SizeofResource(nullptr, r);
	if (!data)
		return false;
	HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (f == INVALID_HANDLE_VALUE)
		return false;
	DWORD written = 0;
	BOOL ok = WriteFile(f, data, size, &written, nullptr);
	CloseHandle(f);
	if (bytes)
		*bytes += size;
	return ok && written == size;
}

static void setString(HKEY k, const wchar_t *name, const std::wstring &v)
{
	RegSetValueExW(k, name, 0, REG_SZ, reinterpret_cast<const BYTE *>(v.c_str()),
		       DWORD((v.size() + 1) * sizeof(wchar_t)));
}

static void setDword(HKEY k, const wchar_t *name, DWORD v)
{
	RegSetValueExW(k, name, 0, REG_DWORD, reinterpret_cast<const BYTE *>(&v), sizeof(v));
}

static bool install(const std::wstring &dir)
{
	if (!waitObsClosed())
		return false;
	SHCreateDirectoryExW(nullptr, (dir + L"\\bin\\64bit").c_str(), nullptr);
	SHCreateDirectoryExW(nullptr, (dir + L"\\data\\locale").c_str(), nullptr);
	DWORD bytes = 0;
	if (!writeResource(IDR_PLUGIN_DLL, dir + L"\\bin\\64bit\\obs-x-post.dll", &bytes) ||
	    !writeResource(IDR_LOCALE_EN, dir + L"\\data\\locale\\en-US.ini", &bytes)) {
		MessageBoxW(nullptr, L"ファイルを書き込めませんでした。\nOBS が完全に終了しているか確認して、もう一度実行してください。",
			    TITLE, MB_OK | MB_ICONERROR);
		return false;
	}

	// アンインストール用に自分自身を置き、「アプリと機能」に登録する
	wchar_t self[MAX_PATH];
	GetModuleFileNameW(nullptr, self, MAX_PATH);
	const std::wstring uninstaller = dir + L"\\uninstall.exe";
	if (_wcsicmp(self, uninstaller.c_str()) != 0)
		CopyFileW(self, uninstaller.c_str(), FALSE);

	HKEY k;
	if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, UNINSTALL_KEY, 0, nullptr, 0, KEY_WRITE, nullptr, &k, nullptr) ==
	    ERROR_SUCCESS) {
		setString(k, L"DisplayName", L"X 投稿パネル（OBS プラグイン）");
		setString(k, L"DisplayVersion", VERSION);
		setString(k, L"InstallLocation", dir);
		setString(k, L"DisplayIcon", uninstaller);
		setString(k, L"UninstallString", L"\"" + uninstaller + L"\" /uninstall");
		setDword(k, L"NoModify", 1);
		setDword(k, L"NoRepair", 1);
		setDword(k, L"EstimatedSize", bytes / 1024 + 1);
		RegCloseKey(k);
	}

	MessageBoxW(nullptr,
		    L"X 投稿パネルを導入しました。\n\nOBS を起動すると「X 投稿」パネルが出ます。\n"
		    L"出ない時は、メニューの「ドック」→「X 投稿」にチェックを入れてください。",
		    TITLE, MB_OK | MB_ICONINFORMATION);
	return true;
}

static bool uninstall(const std::wstring &dir)
{
	if (MessageBoxW(nullptr, L"X 投稿パネルをアンインストールしますか？", TITLE, MB_OKCANCEL | MB_ICONQUESTION) != IDOK)
		return false;
	if (!waitObsClosed())
		return false;

	DeleteFileW((dir + L"\\bin\\64bit\\obs-x-post.dll").c_str());
	DeleteFileW((dir + L"\\data\\locale\\en-US.ini").c_str());
	RegDeleteKeyW(HKEY_LOCAL_MACHINE, UNINSTALL_KEY);

	// 実行中の uninstall.exe とフォルダーは、終了後に消す
	std::wstring cmd = L"cmd.exe /c timeout /t 2 /nobreak >nul & rmdir /s /q \"" + dir + L"\"";
	STARTUPINFOW si{sizeof(si)};
	PROCESS_INFORMATION pi{};
	if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
	}

	MessageBoxW(nullptr,
		    L"X 投稿パネルをアンインストールしました。\n\n"
		    L"入力した設定は %APPDATA%\\obs-studio\\plugin_config\\obs-x-post に残っています。不要なら消してください。",
		    TITLE, MB_OK | MB_ICONINFORMATION);
	return true;
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR cmdLine, int)
{
	const std::wstring dir = pluginDir();
	if (dir.empty()) {
		MessageBoxW(nullptr, L"ProgramData フォルダーが見つかりません。", TITLE, MB_OK | MB_ICONERROR);
		return 1;
	}
	const std::wstring args = cmdLine ? cmdLine : L"";
	if (args.find(L"/uninstall") != std::wstring::npos)
		return uninstall(dir) ? 0 : 1;

	const bool installed = GetFileAttributesW((dir + L"\\bin\\64bit\\obs-x-post.dll").c_str()) != INVALID_FILE_ATTRIBUTES;
	if (installed) {
		int r = MessageBoxW(nullptr,
				    L"X 投稿パネルはすでに入っています。\n\n"
				    L"「はい」… 上書きして入れ直す（入力した設定は残ります）\n"
				    L"「いいえ」… アンインストールする",
				    TITLE, MB_YESNOCANCEL | MB_ICONQUESTION);
		if (r == IDYES)
			return install(dir) ? 0 : 1;
		if (r == IDNO)
			return uninstall(dir) ? 0 : 1;
		return 0;
	}
	if (MessageBoxW(nullptr,
			L"OBS に「X 投稿パネル」を導入します。\n\n"
			L"配信を始めると、タイトルと配信 URL を入れた X の投稿画面を自動で開くパネルです。\n"
			L"（対応: Windows 64bit、OBS Studio 31 以降）",
			TITLE, MB_OKCANCEL | MB_ICONINFORMATION) != IDOK)
		return 0;
	return install(dir) ? 0 : 1;
}
