// First-run setup. When the game has not been unpacked yet, asks the player for their copy of the Bionic Commando Rearmed 2 package, checks it against the
// known checksum, unpacks it beside the host (host\game) and offers to start. Later runs find the unpacked game and skip all of this.
#include "firstrun.h"
#include "extract.h"
#include "paths.h"
#define NOMINMAX
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#include <commdlg.h>
#include <string>
#include <cstdio>
#include <cstring>

namespace {

const char* const kTitle = "Bio Nick 2 - First-time setup";

std::string exe_dir() {
    char p[MAX_PATH]; GetModuleFileNameA(nullptr, p, MAX_PATH);
    std::string s = p; const size_t k = s.find_last_of("\\/");
    return k == std::string::npos ? "." : s.substr(0, k);
}

bool exists(const std::string& p) { return GetFileAttributesA(p.c_str()) != INVALID_FILE_ATTRIBUTES; }

std::wstring wide(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0'); MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), &w[0], n); return w;
}

void remove_tree(const std::string& dir) {
    if (!exists(dir)) return;
    std::string from = dir; from.push_back('\0');   // SHFileOperation wants a double-terminated list
    SHFILEOPSTRUCTA op{}; op.wFunc = FO_DELETE; op.pFrom = from.c_str(); op.fFlags = FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_SILENT;
    SHFileOperationA(&op);
}

// The standard Windows progress dialog, with Cancel.
struct Progress {
    IProgressDialog* d = nullptr;
    Progress(const char* title, const char* line1) {
        if (SUCCEEDED(CoCreateInstance(CLSID_ProgressDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d)))) {
            d->SetTitle(wide(title).c_str());
            d->SetLine(1, wide(line1).c_str(), FALSE, nullptr);
            d->StartProgressDialog(nullptr, nullptr, PROGDLG_NORMAL | PROGDLG_AUTOTIME, nullptr);
        }
    }
    ~Progress() { if (d) { d->StopProgressDialog(); d->Release(); } }
    bool update(unsigned long long done, unsigned long long total, const std::string& line2) {
        if (!d) return true;
        d->SetProgress64(done, total ? total : 1);
        d->SetLine(2, wide(line2).c_str(), TRUE, nullptr);
        return !d->HasUserCancelled();
    }
};

bool browse(std::string& path) {
    char file[MAX_PATH * 2] = {};
    OPENFILENAMEA o{}; o.lStructSize = sizeof(o);
    o.lpstrFilter = "All files (*.*)\0*.*\0";
    o.lpstrFile = file; o.nMaxFile = sizeof(file);
    o.lpstrTitle = "Select your Bionic Commando Rearmed 2 (XBLA, World) file";
    o.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_EXPLORER;
    if (!GetOpenFileNameA(&o)) return false;
    path = file; return true;
}

}  // namespace

bool game_is_unpacked(const std::string& gameDir) {
    return exists(gameDir + "\\basefile.bin") && exists(gameDir + "\\extracted_out\\assets\\all.bundle") && exists(gameDir + "\\.complete");
}

std::string game_dir() { return bcr2_data_root() + "\\game"; }

bool first_run_setup(std::string& basefile, std::string& contentRoot) {
    const std::string dir = game_dir();
    basefile = dir + "\\basefile.bin"; contentRoot = dir + "\\extracted_out";
    if (game_is_unpacked(dir)) return true;
    if (getenv("RECOMPLAUNCHER")) return false;   // the launcher does the setup (--prepare) and explains exit code 4 (main.cpp)

    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    struct CoGuard { ~CoGuard() { CoUninitialize(); } } coGuard;

    char notice[2048];
    snprintf(notice, sizeof(notice),
             "Bio Nick 2 requires the XBLA \"World\" release of Bionic Commando Rearmed 2. You will need to dump this yourself. Please browse for your copy of the file "
             "(most likely named \"52F33688A9A36ABD078C31F43611F166352655B958\" with no extension).\n\n"
             "The file this version needs:\n"
             "  Size: about 1.41 GB\n"
             "  SHA-256: %s\n"
             "  SHA-1: %s\n"
             "  MD5: %s\n\n"
             "It is checked before anything is unpacked.", kPackageSha256, kPackageSha1, kPackageMd5);
    if (MessageBoxA(nullptr, notice, kTitle, MB_OKCANCEL | MB_ICONINFORMATION | MB_SETFOREGROUND) != IDOK) return false;

    for (;;) {
        std::string pkg;
        if (!browse(pkg)) return false;

        std::string sha; bool cancelled = false;
        {
            Progress p(kTitle, "Checking the file...");
            sha = file_sha256(pkg, [&](unsigned long long d, unsigned long long t, const std::string&) { bool ok = p.update(d, t, pkg); if (!ok) cancelled = true; return ok; });
        }
        if (cancelled) return false;
        if (sha != kPackageSha256) {
            char m[2048];
            if (sha.empty())
                snprintf(m, sizeof(m), "That file could not be read:\n%s", pkg.c_str());
            else
                snprintf(m, sizeof(m), "That is not the file this version needs.\n\nSHA-256 of the file you chose:\n  %s\n\nSHA-256 needed:\n  %s\n\nIt must be the XBLA \"World\" release of Bionic Commando Rearmed 2. Choose another file?", sha.c_str(), kPackageSha256);
            if (MessageBoxA(nullptr, m, kTitle, MB_RETRYCANCEL | MB_ICONWARNING | MB_SETFOREGROUND) == IDRETRY) continue;
            return false;
        }

        // Unpack beside the final folder and move it into place at the end, so an interrupted run leaves nothing half done.
        const std::string tmp = dir + ".tmp";
        remove_tree(tmp); remove_tree(dir);
        ExtractResult r;
        cancelled = false;
        {
            Progress p(kTitle, "Unpacking the game (this takes a minute)...");
            r = extract_package(pkg, tmp, [&](unsigned long long d, unsigned long long t, const std::string& what) { bool ok = p.update(d, t, what); if (!ok) cancelled = true; return ok; });
        }
        if (!r.ok) {
            remove_tree(tmp);
            if (cancelled) return false;
            std::string m = "Unpacking failed:\n" + r.error + "\n\nTry again?";
            if (MessageBoxA(nullptr, m.c_str(), kTitle, MB_RETRYCANCEL | MB_ICONERROR | MB_SETFOREGROUND) == IDRETRY) continue;
            return false;
        }
        if (FILE* f = fopen((tmp + "\\.complete").c_str(), "w")) { fputs("ok\n", f); fclose(f); }
        if (!MoveFileExA(tmp.c_str(), dir.c_str(), 0)) {
            remove_tree(tmp);
            MessageBoxA(nullptr, "Could not put the unpacked game in place.", kTitle, MB_OK | MB_ICONERROR | MB_SETFOREGROUND);
            return false;
        }
        if (!r.baseKnown)
            MessageBoxA(nullptr, "The game was unpacked, but its program image is not the one this version of Bio Nick 2 was built from. It may not run correctly.", kTitle, MB_OK | MB_ICONWARNING | MB_SETFOREGROUND);
        return MessageBoxA(nullptr, "Setup is complete.\n\nOpen Bio Nick 2 now?\n\nThe first start compiles the game's shaders, which takes a little while.", kTitle, MB_YESNO | MB_ICONQUESTION | MB_SETFOREGROUND) == IDYES;
    }
}

// RecompLauncher's setup step (recomplauncher.json, "prepare"). It never opens a window or waits for input. The launcher runs it again after every new
// release and may run it without the player's file (keeps_copy): an unpacked game is all it needs, so that run only says "Already built". A run the
// launcher cancelled can leave game.tmp behind; it is removed first.
int prepare_main(int argc, char** argv) {
    std::string pkg;
    for (int i = 2; i < argc; i++) {
        if (!strncmp(argv[i], "--game=", 7)) pkg = argv[i] + 7;
        else if (!strcmp(argv[i], "--game") && i + 1 < argc) pkg = argv[++i];
    }
    auto say = [](const std::string& s) { printf("%s\n", s.c_str()); fflush(stdout); };
    auto progress = [&](double f, const char* text) { char b[160]; snprintf(b, sizeof b, "progress %.2f %s", f, text); say(b); };

    const std::string dir = game_dir(), tmp = dir + ".tmp";
    remove_tree(tmp);
    if (game_is_unpacked(dir)) { progress(1, "Already built"); return 0; }
    if (pkg.empty()) { say("The game isn't unpacked yet, and no copy of it was given. Pick your Bionic Commando Rearmed 2 file and set up again."); return 2; }
    if (!exists(pkg)) { say("wrong-input game That file can't be found: " + pkg); return 1; }

    progress(0, "Checking your copy");
    double shown = 0;
    const std::string sha = file_sha256(pkg, [&](unsigned long long d, unsigned long long t, const std::string&) {
        const double f = t ? 0.3 * (double)d / (double)t : 0;
        if (f - shown >= 0.01) { shown = f; progress(f, "Checking your copy"); }
        return true;
    });
    if (sha.empty()) { say("wrong-input game That file can't be read."); return 1; }
    if (sha != kPackageSha256) {
        say(std::string("wrong-input game This isn't the XBLA \"World\" release of Bionic Commando Rearmed 2 that Bio Nick 2 needs (its SHA-256 is ") + sha + ", not " + kPackageSha256 + ").");
        return 1;
    }

    // Unpack beside the final folder and move it into place at the end, so a run that is cut off leaves nothing half done.
    remove_tree(dir);
    shown = 0.3;
    const ExtractResult r = extract_package(pkg, tmp, [&](unsigned long long d, unsigned long long t, const std::string&) {
        const double f = 0.3 + (t ? 0.68 * (double)d / (double)t : 0);
        if (f - shown >= 0.01) { shown = f; progress(f, "Unpacking the game"); }
        return true;
    });
    if (!r.ok) { remove_tree(tmp); say("Unpacking the game failed: " + r.error); return 1; }
    if (FILE* f = fopen((tmp + "\\.complete").c_str(), "w")) { fputs("ok\n", f); fclose(f); }
    if (!MoveFileExA(tmp.c_str(), dir.c_str(), 0)) { remove_tree(tmp); say("The unpacked game couldn't be put in place (" + dir + ")."); return 1; }
    if (!r.baseKnown) say("The game was unpacked, but its program image isn't the one this version of Bio Nick 2 was built from. It may not run correctly.");
    progress(1, "Done");
    return 0;
}
