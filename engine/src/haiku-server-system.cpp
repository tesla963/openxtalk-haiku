/* Minimal POSIX MCSystemInterface + headless server stubs for Haiku OS */
#include "prefix.h"
#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "mcio.h"
#include "system.h"
#include "osspec.h"
#include "date.h"
#include "raw-clipboard.h"
#include "platform.h"
#include "graphics.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/utsname.h>
#include <dirent.h>
#include <poll.h>
#include <limits.h>

real8 curtime = 0.0;

class MCHaikuStdioFileHandle : public MCSystemFileHandle
{
public:
    MCHaikuStdioFileHandle(FILE *p_fp, bool p_close) : m_fp(p_fp), m_close(p_close), m_eof(false) {}
    void Close(void) override
    {
        if (m_fp != NULL)
        {
            fflush(m_fp);
            if (m_close)
                fclose(m_fp);
        }
        m_fp = NULL;
        delete this;
    }
    bool IsExhausted(void) override { return m_eof || (m_fp != NULL && feof(m_fp) != 0); }
    bool Read(void *p_buffer, uint32_t p_length, uint32_t& r_read) override
    {
        if (m_fp == NULL) { r_read = 0; return false; }
        size_t n = fread(p_buffer, 1, p_length, m_fp);
        r_read = (uint32_t)n;
        if (n < p_length)
        {
            if (feof(m_fp)) { m_eof = true; return true; }
            return !ferror(m_fp);
        }
        return true;
    }
    bool Write(const void *p_buffer, uint32_t p_length) override
    {
        if (m_fp == NULL) return false;
        return fwrite(p_buffer, 1, p_length, m_fp) == p_length;
    }
    bool Seek(int64_t offset, int p_dir) override
    {
        if (m_fp == NULL) return false;
        int whence = (p_dir > 0) ? SEEK_SET : (p_dir < 0 ? SEEK_END : SEEK_CUR);
        m_eof = false;
        return fseeko(m_fp, (off_t)offset, whence) == 0;
    }
    bool Truncate(void) override
    {
        if (m_fp == NULL) return false;
        fflush(m_fp);
        return ftruncate(fileno(m_fp), ftello(m_fp)) == 0;
    }
    bool Sync(void) override { return m_fp != NULL && fflush(m_fp) == 0 && fsync(fileno(m_fp)) == 0; }
    bool Flush(void) override { return m_fp != NULL && fflush(m_fp) == 0; }
    bool PutBack(char p_char) override { return m_fp != NULL && ungetc((unsigned char)p_char, m_fp) != EOF; }
    int64_t Tell(void) override { return m_fp != NULL ? (int64_t)ftello(m_fp) : -1; }
    void *GetFilePointer(void) override { return m_fp; }
    uint64_t GetFileSize(void) override
    {
        if (m_fp == NULL) return 0;
        struct stat st;
        if (fstat(fileno(m_fp), &st) != 0) return 0;
        return (uint64_t)st.st_size;
    }
    bool TakeBuffer(void*& r_buffer, size_t& r_length) override { return false; }
private:
    FILE *m_fp;
    bool m_close;
    bool m_eof;
};

static const char *haiku_open_mode(intenum_t p_mode)
{
    switch (p_mode)
    {
        case kMCOpenFileModeRead: return "rb";
        case kMCOpenFileModeWrite: return "wb";
        case kMCOpenFileModeUpdate: return "r+b";
        case kMCOpenFileModeAppend: return "ab";
        default: return "rb";
    }
}

class MCHaikuSystem : public MCSystemInterface
{
public:
    MCServiceInterface *QueryService(MCServiceType) override { return NULL; }
    bool Initialize(void) override
    {
        IO_stdin = OpenFd(0, kMCOpenFileModeRead);
        IO_stdout = OpenFd(1, kMCOpenFileModeWrite);
        IO_stderr = OpenFd(2, kMCOpenFileModeWrite);
        return true;
    }
    void Finalize(void) override {}
    void Debug(MCStringRef p_string) override
    {
        MCAutoStringRefAsUTF8String t_utf8;
        if (t_utf8.Lock(p_string)) fprintf(stderr, "%s\n", *t_utf8);
    }
    real64_t GetCurrentTime(void) override
    {
        struct timeval tv;
        gettimeofday(&tv, NULL);
        curtime = tv.tv_sec + tv.tv_usec / 1000000.0;
        return curtime;
    }
    bool GetVersion(MCStringRef& r_string) override
    {
        struct utsname u;
        if (uname(&u) == 0)
            return MCStringFormat(r_string, "%s %s", u.sysname, u.release);
        return MCStringCreateWithCString("Haiku", r_string);
    }
    bool GetMachine(MCStringRef& r_string) override
    {
        struct utsname u;
        if (uname(&u) == 0)
            return MCStringCreateWithCString(u.machine, r_string);
        return MCStringCreateWithCString("x86_64", r_string);
    }
    bool GetAddress(MCStringRef& r_address) override
    {
        return MCStringCreateWithCString("Haiku:oxt-server", r_address);
    }
    uint32_t GetProcessId(void) override { return (uint32_t)getpid(); }
    void Alarm(real64_t p_when) override { alarm((unsigned int)p_when); }
    void Sleep(real64_t p_when) override { if (p_when > 0) usleep((useconds_t)(p_when * 1000000.0)); }
    void SetEnv(MCStringRef p_name, MCStringRef p_value) override
    {
        MCAutoStringRefAsUTF8String k, v;
        if (k.Lock(p_name) && v.Lock(p_value)) setenv(*k, *v, 1);
    }
    bool GetEnv(MCStringRef p_name, MCStringRef& r_value) override
    {
        MCAutoStringRefAsUTF8String k;
        if (!k.Lock(p_name)) return false;
        const char *v = getenv(*k);
        if (v == NULL) return false;
        return MCStringCreateWithCString(v, r_value);
    }
    Boolean CreateFolder(MCStringRef p_path) override
    {
        MCAutoStringRefAsUTF8String p;
        return p.Lock(p_path) && mkdir(*p, 0777) == 0 ? True : False;
    }
    Boolean DeleteFolder(MCStringRef p_path) override
    {
        MCAutoStringRefAsUTF8String p;
        return p.Lock(p_path) && rmdir(*p) == 0 ? True : False;
    }
    Boolean DeleteFile(MCStringRef p_path) override
    {
        MCAutoStringRefAsUTF8String p;
        return p.Lock(p_path) && unlink(*p) == 0 ? True : False;
    }
    Boolean RenameFileOrFolder(MCStringRef p_old, MCStringRef p_new) override
    {
        MCAutoStringRefAsUTF8String o, n;
        return o.Lock(p_old) && n.Lock(p_new) && rename(*o, *n) == 0 ? True : False;
    }
    Boolean BackupFile(MCStringRef p_old, MCStringRef p_new) override { return RenameFileOrFolder(p_old, p_new); }
    Boolean UnbackupFile(MCStringRef p_old, MCStringRef p_new) override { return RenameFileOrFolder(p_old, p_new); }
    Boolean CreateAlias(MCStringRef p_target, MCStringRef p_alias) override
    {
        MCAutoStringRefAsUTF8String t, a;
        return t.Lock(p_target) && a.Lock(p_alias) && symlink(*t, *a) == 0 ? True : False;
    }
    Boolean ResolveAlias(MCStringRef p_target, MCStringRef& r_dest) override
    {
        return ResolvePath(p_target, r_dest) ? True : False;
    }
    bool GetCurrentFolder(MCStringRef& r_path) override
    {
        char buf[PATH_MAX];
        if (getcwd(buf, sizeof(buf)) == NULL) return false;
        return MCStringCreateWithCString(buf, r_path);
    }
    Boolean SetCurrentFolder(MCStringRef p_path) override
    {
        MCAutoStringRefAsUTF8String p;
        return p.Lock(p_path) && chdir(*p) == 0 ? True : False;
    }
    Boolean GetStandardFolder(MCNameRef p_type, MCStringRef& r_folder) override
    {
        const char *home = getenv("HOME");
        if (home == NULL) home = "/boot/home";
        return MCStringCreateWithCString(home, r_folder) ? True : False;
    }
    real8 GetFreeDiskSpace() override { return 0.0; }
    Boolean GetDevices(MCStringRef& r_devices) override { r_devices = MCValueRetain(kMCEmptyString); return True; }
    Boolean GetDrives(MCStringRef& r_drives) override { r_drives = MCValueRetain(kMCEmptyString); return True; }
    Boolean FileExists(MCStringRef p_path) override
    {
        MCAutoStringRefAsUTF8String p;
        struct stat st;
        return p.Lock(p_path) && stat(*p, &st) == 0 && !S_ISDIR(st.st_mode) ? True : False;
    }
    Boolean FolderExists(MCStringRef p_path) override
    {
        MCAutoStringRefAsUTF8String p;
        struct stat st;
        return p.Lock(p_path) && stat(*p, &st) == 0 && S_ISDIR(st.st_mode) ? True : False;
    }
    Boolean FileNotAccessible(MCStringRef p_path) override
    {
        MCAutoStringRefAsUTF8String p;
        return p.Lock(p_path) && access(*p, R_OK) == 0 ? False : True;
    }
    Boolean ChangePermissions(MCStringRef p_path, uint2 p_mask) override
    {
        MCAutoStringRefAsUTF8String p;
        return p.Lock(p_path) && chmod(*p, p_mask) == 0 ? True : False;
    }
    uint2 UMask(uint2 p_mask) override { return (uint2)umask(p_mask); }
    IO_handle OpenFile(MCStringRef p_path, intenum_t p_mode, Boolean p_map) override
    {
        MCAutoStringRefAsUTF8String p;
        if (!p.Lock(p_path)) return NULL;
        FILE *fp = fopen(*p, haiku_open_mode(p_mode));
        if (fp == NULL) return NULL;
        return new (nothrow) MCHaikuStdioFileHandle(fp, true);
    }
    IO_handle OpenFd(uint32_t fd, intenum_t p_mode) override
    {
        if (fd == 0) return new (nothrow) MCHaikuStdioFileHandle(stdin, false);
        if (fd == 1) return new (nothrow) MCHaikuStdioFileHandle(stdout, false);
        if (fd == 2) return new (nothrow) MCHaikuStdioFileHandle(stderr, false);
        FILE *fp = fdopen((int)fd, haiku_open_mode(p_mode));
        return fp ? new (nothrow) MCHaikuStdioFileHandle(fp, true) : NULL;
    }
    IO_handle OpenDevice(MCStringRef p_path, intenum_t p_mode) override { return OpenFile(p_path, p_mode, False); }
    bool GetTemporaryFileName(MCStringRef& r_tmp_name) override
    {
        char tmpl[] = "/tmp/oxt-XXXXXX";
        int fd = mkstemp(tmpl);
        if (fd < 0) return false;
        close(fd);
        return MCStringCreateWithCString(tmpl, r_tmp_name);
    }
    bool ListFolderEntries(MCStringRef p_folder, MCSystemListFolderEntriesCallback p_callback, void *x_context) override
    {
        MCAutoStringRefAsUTF8String dir;
        if (!dir.Lock(p_folder)) return false;
        DIR *d = opendir(*dir);
        if (d == NULL) return false;
        struct dirent *ent;
        while ((ent = readdir(d)) != NULL)
        {
            MCAutoStringRef name;
            if (!MCStringCreateWithCString(ent->d_name, &name)) continue;
            MCSystemFolderEntry e = {};
            e.name = *name;
            char full[PATH_MAX];
            snprintf(full, sizeof(full), "%s/%s", *dir, ent->d_name);
            struct stat st;
            if (lstat(full, &st) == 0)
            {
                e.data_size = st.st_size;
                e.modification_time = st.st_mtime;
                e.access_time = st.st_atime;
                e.user_id = st.st_uid;
                e.group_id = st.st_gid;
                e.permissions = st.st_mode & 0777;
                e.is_folder = S_ISDIR(st.st_mode);
            }
            if (!p_callback(x_context, &e)) break;
        }
        closedir(d);
        return true;
    }
    bool PathToNative(MCStringRef p_path, MCStringRef& r_native) override { r_native = MCValueRetain(p_path); return true; }
    bool PathFromNative(MCStringRef p_native, MCStringRef& r_path) override { r_path = MCValueRetain(p_native); return true; }
    bool ResolvePath(MCStringRef p_path, MCStringRef& r_resolved) override
    {
        MCAutoStringRefAsUTF8String p;
        if (!p.Lock(p_path)) return false;
        char buf[PATH_MAX];
        if (realpath(*p, buf) != NULL)
            return MCStringCreateWithCString(buf, r_resolved);
        r_resolved = MCValueRetain(p_path);
        return true;
    }
    bool LongFilePath(MCStringRef p_path, MCStringRef& r_long) override { return ResolvePath(p_path, r_long); }
    bool ShortFilePath(MCStringRef p_path, MCStringRef& r_short) override { return ResolvePath(p_path, r_short); }
    bool Shell(MCStringRef p_cmd, MCDataRef& r_data, int& r_retcode) override
    {
        MCAutoStringRefAsUTF8String c;
        if (!c.Lock(p_cmd)) return false;
        FILE *fp = popen(*c, "r");
        if (fp == NULL) return false;
        char buf[4096];
        size_t n;
        MCAutoDataRef out;
        if (!MCDataCreateMutable(0, &out)) { pclose(fp); return false; }
        while ((n = fread(buf, 1, sizeof(buf), fp)) > 0)
            MCDataAppendBytes(*out, (const byte_t *)buf, n);
        r_retcode = pclose(fp);
        return MCDataCopy(*out, r_data);
    }
    uint32_t TextConvert(const void *p_in, uint32_t p_in_len, void *r_out, uint32_t p_out_len, uint32_t, uint32_t) override
    {
        uint32_t n = p_in_len < p_out_len ? p_in_len : p_out_len;
        if (r_out && p_in && n > 0) memcpy(r_out, p_in, n);
        return n;
    }
    bool TextConvertToUnicode(uint32_t, const void *p_in, uint4 p_in_len, void *p_out, uint4& p_out_len, uint4& r_used) override
    {
        r_used = 0; p_out_len = 0; return false;
    }
    void CheckProcesses(void) override {}
    uint32_t GetSystemError(void) override { return (uint32_t)errno; }
    bool StartProcess(MCNameRef, MCStringRef, intenum_t, Boolean) override { return false; }
    void CloseProcess(uint2) override {}
    void Kill(int4 p_pid, int4 p_sig) override { kill(p_pid, p_sig); }
    void KillAll(void) override {}
    Boolean Poll(real8 p_delay, int p_fd) override
    {
        if (p_fd >= 0) {
            struct pollfd pfd = { p_fd, POLLIN, 0 };
            return poll(&pfd, 1, (int)(p_delay * 1000.0)) > 0 ? True : False;
        }
        if (p_delay > 0) usleep((useconds_t)(p_delay * 1000000.0));
        return False;
    }
    Boolean IsInteractiveConsole(int p_fd) override { return isatty(p_fd) ? True : False; }
    int GetErrno(void) override { return errno; }
    void SetErrno(int p_errno) override { errno = p_errno; }
    void LaunchDocument(MCStringRef) override {}
    void LaunchUrl(MCStringRef) override {}
    void DoAlternateLanguage(MCStringRef, MCStringRef) override {}
    bool AlternateLanguages(MCListRef& r_list) override { r_list = MCValueRetain(kMCEmptyList); return true; }
    bool GetDNSservers(MCListRef& r_list) override { r_list = MCValueRetain(kMCEmptyList); return true; }
    void ShowMessageDialog(MCStringRef, MCStringRef) override {}
};

MCSystemInterface *MCDesktopCreateLinuxSystem(void)
{
    return new (nothrow) MCHaikuSystem();
}

/* Headless server stubs for GUI / Theme / Clipboard / Text / Browser / SkFontMgr / Pickle */
class MCHaikuNullRawClipboard : public MCRawClipboard
{
public:
    virtual uindex_t GetItemCount() const { return 0; }
    virtual const MCRawClipboardItem* GetItemAtIndex(uindex_t) const { return NULL; }
    virtual MCRawClipboardItem* GetItemAtIndex(uindex_t) { return NULL; }
    virtual void Clear() {}
    virtual bool IsOwned() const { return true; }
    virtual bool IsExternalData() const { return false; }
    virtual MCRawClipboardItem* CreateNewItem() { return NULL; }
    virtual bool AddItem(MCRawClipboardItem*) { return false; }
    virtual bool PushUpdates() { return true; }
    virtual bool PullUpdates() { return true; }
    virtual bool FlushData() { return true; }
    virtual uindex_t GetMaximumItemCount() const { return 0; }
    virtual MCStringRef GetKnownTypeString(MCRawClipboardKnownType) const { return NULL; }
    virtual MCDataRef EncodeFileListForTransfer(MCStringRef) const { return NULL; }
    virtual MCStringRef DecodeTransferredFileList(MCDataRef) const { return NULL; }
    virtual MCDataRef EncodeHTMLFragmentForTransfer(MCDataRef) const { return NULL; }
    virtual MCDataRef DecodeTransferredHTML(MCDataRef) const { return NULL; }
};

MCRawClipboard *MCRawClipboard::CreateSystemClipboard(void) { return new (nothrow) MCHaikuNullRawClipboard(); }
MCRawClipboard *MCRawClipboard::CreateSystemDragboard(void) { return new (nothrow) MCHaikuNullRawClipboard(); }
MCRawClipboard *MCRawClipboard::CreateSystemSelectionClipboard(void) { return new (nothrow) MCHaikuNullRawClipboard(); }

bool MCPlatformGetControlThemePropColor(MCPlatformControlType, MCPlatformControlPart, uint32_t, MCPlatformThemeProperty, MCColor& r_color)
{
    r_color.red = r_color.green = r_color.blue = 0;
    return false;
}
bool MCPlatformGetControlThemePropFont(MCPlatformControlType, MCPlatformControlPart, uint32_t, MCPlatformThemeProperty, MCFontRef& r_font)
{
    r_font = NULL;
    return false;
}

void MCGPlatformInitialize(void) {}
void MCGPlatformFinalize(void) {}
void MCGContextDrawPlatformText(MCGContextRef, const unichar_t *, uindex_t, MCGPoint, const MCGFont&, bool) {}
MCGFloat __MCGContextMeasurePlatformText(MCGContextRef, const unichar_t *, uindex_t p_length, const MCGFont& p_font, const MCGAffineTransform&)
{
    return (MCGFloat)(p_length * (p_font.size > 0 ? p_font.size * 0.5f : 6.0f));
}
bool MCGContextMeasurePlatformTextImageBounds(MCGContextRef, const unichar_t *, uindex_t, const MCGFont&, const MCGAffineTransform&, MCGRectangle& r_bounds)
{
    r_bounds = MCGRectangleMake(0, 0, 0, 0);
    return true;
}

class SkFontMgr { public: static SkFontMgr *Factory(); };
SkFontMgr *SkFontMgr::Factory() { return NULL; }

struct MCBrowserFactoryMap;
MCBrowserFactoryMap *s_factory_list = NULL;



const MCDateTimeLocale *MCS_getdatetimelocale(void)
{
    extern MCDateTimeLocale *g_basic_locale;
    return g_basic_locale;
}
