#define _POSIX_C_SOURCE 200809L

#include <dirent.h>
#include <errno.h>
#include <signal.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/statvfs.h>
#include <sys/sysinfo.h>
#include <sys/utsname.h>
#include <time.h>
#include <unistd.h>

/*
 * SCP-079 boot animation for Linux TTY.
 *
 * This program is only a visual boot animation. It does not modify system
 * privileges, does not perform network access, and does not attack anything.
 *
 * Page layout:
 *        page 1: boot and kernel handoff
 *        page 2: real host telemetry
 *        page 3: SCP-079 dossier
 *        page 4: fictional probe and counter-influence
 *        page 5: fictional sandbox capture and isolation
 *        page 6: clearance escalation display
 *        page 7: final terminal state
 */

#define ANSI_RESET             "\033[0m"
#define ANSI_CLEAR             "\033[2J"
#define ANSI_CLEAR_SCROLLBACK  "\033[3J"
#define ANSI_HOME              "\033[H"
#define ANSI_CLEAR_EOL         "\033[K"
#define ANSI_HIDE_CURSOR       "\033[?25l"
#define ANSI_SHOW_CURSOR       "\033[?25h"

#define ANSI_GREEN             "\033[38;5;46m"
#define ANSI_DARK_GREEN        "\033[38;5;22m"
#define ANSI_RED               "\033[38;5;196m"
#define ANSI_WHITE             "\033[38;5;255m"
#define ANSI_YELLOW            "\033[38;5;226m"
#define ANSI_CYAN              "\033[38;5;51m"
#define ANSI_DIM               "\033[2m"
#define ANSI_BOLD              "\033[1m"

#define ARRAY_SIZE(x)          (sizeof(x) / sizeof((x)[0]))

static volatile sig_atomic_t running = 1;

struct hw_info {
        char hostname[256];
        char kernel[512];
        char machine[128];
        char cpu_model[512];
        char gpu_summary[512];
        char os_pretty[512];
        char cmdline[1024];
        char root_fs[128];
        char loadavg[128];
        long cpu_count;
        unsigned long mem_total_mib;
        unsigned long mem_free_mib;
        unsigned long swap_total_mib;
        unsigned long swap_free_mib;
        unsigned long uptime_sec;
        unsigned int process_count;
        unsigned long root_total_mib;
        unsigned long root_free_mib;
};

static void handle_signal(int signo)
{
        (void)signo;
        running = 0;
}

static void ignore_signal(int signo)
{
        (void)signo;
}

static void install_signal_handlers(void)
{
        struct sigaction ignore_sa;
        struct sigaction stop_sa;

        memset(&ignore_sa, 0, sizeof(ignore_sa));
        ignore_sa.sa_handler = ignore_signal;

        /*
         * Keep the boot animation on screen even if someone presses common
         * interactive terminal shortcuts.  Ctrl+C normally raises SIGINT,
         * Ctrl+\\ normally raises SIGQUIT, and Ctrl+Z normally raises
         * SIGTSTP.  They are ignored here because this program is intended
         * to run as a short one-shot boot animation on tty1.
         */
        sigaction(SIGINT, &ignore_sa, NULL);
        sigaction(SIGQUIT, &ignore_sa, NULL);
        sigaction(SIGTSTP, &ignore_sa, NULL);

        memset(&stop_sa, 0, sizeof(stop_sa));
        stop_sa.sa_handler = handle_signal;

        /*
         * Do not ignore SIGTERM.  systemd still needs a clean way to stop
         * the animation during shutdown, service restart, or failure
         * recovery.
         */
        sigaction(SIGTERM, &stop_sa, NULL);
}

static void sleep_ms(long ms)
{
        struct timespec ts;

        ts.tv_sec = ms / 1000;
        ts.tv_nsec = (ms % 1000) * 1000000L;

        while (nanosleep(&ts, &ts) == -1) {
                if (errno != EINTR)
                        break;

                if (!running)
                        break;
        }
}

static void put_raw(const char *text)
{
        fputs(text, stdout);
        fflush(stdout);
}

static void print_color(const char *color, const char *fmt, ...)
{
        va_list ap;

        fputs(color, stdout);

        va_start(ap, fmt);
        vfprintf(stdout, fmt, ap);
        va_end(ap);

        fputs(ANSI_RESET, stdout);
        fflush(stdout);
}

static void type_color(const char *color, const char *text, long delay_ms)
{
        const unsigned char *p = (const unsigned char *)text;

        fputs(color, stdout);

        while (*p != '\0' && running) {
                fputc(*p, stdout);
                fflush(stdout);
                sleep_ms(delay_ms);
                p++;
        }

        fputs(ANSI_RESET, stdout);
        fflush(stdout);
}

static void typef_color(const char *color, long delay_ms, const char *fmt, ...)
{
        char buf[2048];
        va_list ap;

        va_start(ap, fmt);
        vsnprintf(buf, sizeof(buf), fmt, ap);
        va_end(ap);

        type_color(color, buf, delay_ms);
}

static void page_pause(long ms)
{
        sleep_ms(ms);
}

static void clear_page(void)
{
        put_raw(ANSI_CLEAR ANSI_CLEAR_SCROLLBACK ANSI_HOME);
}


static void print_art_line(const char *color, const char *line)
{
        print_color(color, "%s\n", line);
}

static void print_scp079_art(void)
{
        static const char *const art[] = {
                "███████╗ ██████╗██████╗        ██████╗ ███████╗ █████╗",
                "██╔════╝██╔════╝██╔══██╗      ██╔═████╗╚════██║██╔══██╗",
                "███████╗██║     ██████╔╝█████╗██║██╔██║    ██╔╝╚██████║",
                "╚════██║██║     ██╔═══╝ ╚════╝████╔╝██║   ██╔╝  ╚═══██║",
                "███████║╚██████╗██║          ╚██████╔╝   ██║    █████╔╝",
                "╚══════╝ ╚═════╝╚═╝           ╚═════╝    ╚═╝    ╚════╝",
        };
        size_t i;

        for (i = 0; i < ARRAY_SIZE(art); i++)
                print_art_line(ANSI_GREEN ANSI_BOLD, art[i]);
}

static void print_old_ai_art(void)
{
        static const char *const art[] = {
                " ██████╗ ██╗     ██████╗          █████╗ ██╗",
                "██╔═══██╗██║     ██╔══██╗        ██╔══██╗██║",
                "██║   ██║██║     ██║  ██║        ███████║██║",
                "██║   ██║██║     ██║  ██║        ██╔══██║██║",
                "╚██████╔╝███████╗██████╔╝        ██║  ██║██║",
                " ╚═════╝ ╚══════╝╚═════╝         ╚═╝  ╚═╝╚═╝",
        };
        size_t i;

        for (i = 0; i < ARRAY_SIZE(art); i++)
                print_art_line(ANSI_DARK_GREEN ANSI_BOLD, art[i]);
}

static void print_hello_art(void)
{
        static const char *const art[] = {
                "██╗  ██╗███████╗██╗     ██╗      ██████╗",
                "██║  ██║██╔════╝██║     ██║     ██╔═══██╗",
                "███████║█████╗  ██║     ██║     ██║   ██║",
                "██╔══██║██╔══╝  ██║     ██║     ██║   ██║",
                "██║  ██║███████╗███████╗███████╗╚██████╔╝",
                "╚═╝  ╚═╝╚══════╝╚══════╝╚══════╝ ╚═════╝",
        };
        size_t i;

        for (i = 0; i < ARRAY_SIZE(art); i++)
                print_art_line(ANSI_GREEN ANSI_BOLD, art[i]);
}

static void page_header(const char *title, int page_no)
{
        time_t now;
        struct tm tm_now;
        char date_buf[32];
        char time_buf[32];

        now = time(NULL);
        localtime_r(&now, &tm_now);

        strftime(date_buf, sizeof(date_buf), "%Y-%m-%d", &tm_now);
        strftime(time_buf, sizeof(time_buf), "%H:%M:%S", &tm_now);

        clear_page();

        print_color(ANSI_GREEN,
                    "SCP FOUNDATION                                      DATE: %s\n",
                    date_buf);
        print_color(ANSI_GREEN,
                    "SECURE TERMINAL 079                                 TIME: %s\n",
                    time_buf);
        print_color(ANSI_DARK_GREEN,
                    "PAGE %02d                                            MODE: LOCAL TTY\n\n",
                    page_no);

        print_color(ANSI_GREEN ANSI_BOLD,
                    "==============================================================\n");
        print_scp079_art();
        print_old_ai_art();
        print_color(ANSI_GREEN ANSI_BOLD,
                    "==============================================================\n\n");

        print_color(ANSI_CYAN ANSI_BOLD, "%s\n", title);
        print_color(ANSI_DARK_GREEN,
                    "--------------------------------------------------------------\n\n");
}

static bool read_first_line(const char *path, char *buf, size_t size)
{
        FILE *fp;
        size_t len;

        if (size == 0)
                return false;

        fp = fopen(path, "r");
        if (fp == NULL) {
                buf[0] = '\0';
                return false;
        }

        if (fgets(buf, size, fp) == NULL) {
                fclose(fp);
                buf[0] = '\0';
                return false;
        }

        fclose(fp);

        len = strlen(buf);
        while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
                buf[len - 1] = '\0';
                len--;
        }

        return true;
}

static void trim_left(char **p)
{
        while (**p == ' ' || **p == '\t' || **p == '"')
                (*p)++;
}

static void trim_right(char *p)
{
        size_t len = strlen(p);

        while (len > 0) {
                char c = p[len - 1];

                if (c != '\n' && c != '\r' && c != '"' &&
                    c != ' ' && c != '\t')
                        break;

                p[len - 1] = '\0';
                len--;
        }
}

static bool get_cpu_model(char *buf, size_t size)
{
        FILE *fp;
        char line[1024];

        if (size == 0)
                return false;

        fp = fopen("/proc/cpuinfo", "r");
        if (fp == NULL) {
                snprintf(buf, size, "UNKNOWN CPU");
                return false;
        }

        while (fgets(line, sizeof(line), fp) != NULL) {
                char *colon;
                char *value;

                if (strncmp(line, "model name", 10) != 0 &&
                    strncmp(line, "Hardware", 8) != 0)
                        continue;

                colon = strchr(line, ':');
                if (colon == NULL)
                        continue;

                value = colon + 1;
                trim_left(&value);
                snprintf(buf, size, "%s", value);
                trim_right(buf);

                fclose(fp);
                return true;
        }

        fclose(fp);

        snprintf(buf, size, "UNKNOWN CPU");
        return false;
}

static void get_os_pretty(char *buf, size_t size)
{
        FILE *fp;
        char line[1024];

        snprintf(buf, size, "UNKNOWN LINUX");

        fp = fopen("/etc/os-release", "r");
        if (fp == NULL)
                return;

        while (fgets(line, sizeof(line), fp) != NULL) {
                char *value;

                if (strncmp(line, "PRETTY_NAME=", 12) != 0)
                        continue;

                value = line + 12;
                trim_left(&value);
                snprintf(buf, size, "%s", value);
                trim_right(buf);

                fclose(fp);
                return;
        }

        fclose(fp);
}

static void get_gpu_summary(char *buf, size_t size)
{
        DIR *dir;
        struct dirent *ent;
        char vendor[64];
        char device[64];
        char path[512];

        if (size == 0)
                return;

        snprintf(buf, size, "DRM DEVICE: UNKNOWN");

        dir = opendir("/sys/class/drm");
        if (dir == NULL)
                return;

        while ((ent = readdir(dir)) != NULL) {
                if (strncmp(ent->d_name, "card", 4) != 0)
                        continue;

                if (strchr(ent->d_name, '-') != NULL)
                        continue;

                snprintf(path, sizeof(path),
                         "/sys/class/drm/%s/device/vendor",
                         ent->d_name);

                if (!read_first_line(path, vendor, sizeof(vendor)))
                        continue;

                snprintf(path, sizeof(path),
                         "/sys/class/drm/%s/device/device",
                         ent->d_name);

                if (!read_first_line(path, device, sizeof(device)))
                        snprintf(device, sizeof(device), "unknown");

                snprintf(buf, size, "%s vendor=%s device=%s",
                         ent->d_name, vendor, device);

                closedir(dir);
                return;
        }

        closedir(dir);
}

static void get_root_fs_usage(struct hw_info *info)
{
        struct statvfs sv;
        unsigned long long total;
        unsigned long long free_space;

        snprintf(info->root_fs, sizeof(info->root_fs), "/");

        if (statvfs("/", &sv) != 0)
                return;

        total = (unsigned long long)sv.f_blocks * sv.f_frsize;
        free_space = (unsigned long long)sv.f_bavail * sv.f_frsize;

        info->root_total_mib = (unsigned long)(total / 1024ULL / 1024ULL);
        info->root_free_mib = (unsigned long)(free_space / 1024ULL / 1024ULL);
}

static void collect_hw_info(struct hw_info *info)
{
        struct utsname uts;
        struct sysinfo si;

        memset(info, 0, sizeof(*info));

        if (gethostname(info->hostname, sizeof(info->hostname)) != 0)
                snprintf(info->hostname, sizeof(info->hostname), "UNKNOWN-HOST");

        if (uname(&uts) == 0) {
                snprintf(info->kernel, sizeof(info->kernel),
                         "%s %s", uts.sysname, uts.release);
                snprintf(info->machine, sizeof(info->machine),
                         "%s", uts.machine);
        } else {
                snprintf(info->kernel, sizeof(info->kernel), "UNKNOWN KERNEL");
                snprintf(info->machine, sizeof(info->machine), "UNKNOWN ARCH");
        }

        info->cpu_count = sysconf(_SC_NPROCESSORS_ONLN);
        if (info->cpu_count < 1)
                info->cpu_count = 1;

        if (sysinfo(&si) == 0) {
                unsigned long long totalram;
                unsigned long long freeram;
                unsigned long long totalswap;
                unsigned long long freeswap;

                totalram = (unsigned long long)si.totalram * si.mem_unit;
                freeram = (unsigned long long)si.freeram * si.mem_unit;
                totalswap = (unsigned long long)si.totalswap * si.mem_unit;
                freeswap = (unsigned long long)si.freeswap * si.mem_unit;

                info->mem_total_mib = (unsigned long)(totalram / 1024ULL / 1024ULL);
                info->mem_free_mib = (unsigned long)(freeram / 1024ULL / 1024ULL);
                info->swap_total_mib = (unsigned long)(totalswap / 1024ULL / 1024ULL);
                info->swap_free_mib = (unsigned long)(freeswap / 1024ULL / 1024ULL);
                info->uptime_sec = (unsigned long)si.uptime;
                info->process_count = (unsigned int)si.procs;

                snprintf(info->loadavg, sizeof(info->loadavg),
                         "%.2f %.2f %.2f",
                         si.loads[0] / 65536.0,
                         si.loads[1] / 65536.0,
                         si.loads[2] / 65536.0);
        }

        get_cpu_model(info->cpu_model, sizeof(info->cpu_model));
        get_gpu_summary(info->gpu_summary, sizeof(info->gpu_summary));
        get_os_pretty(info->os_pretty, sizeof(info->os_pretty));
        get_root_fs_usage(info);

        if (!read_first_line("/proc/cmdline",
                             info->cmdline,
                             sizeof(info->cmdline)))
                snprintf(info->cmdline, sizeof(info->cmdline),
                         "UNAVAILABLE");
}

static void status_line_stream(const char *name, bool ok, long delay_ms)
{
        typef_color(ANSI_WHITE, 3, "%-54s", name);
        sleep_ms(delay_ms);

        if (ok) {
                type_color(ANSI_GREEN ANSI_BOLD, "[  OK  ]\n", 8);
                return;
        }

        type_color(ANSI_RED ANSI_BOLD, "[FAILED]\n", 8);
}

static void kv_stream(const char *key, const char *value)
{
        typef_color(ANSI_WHITE, 2, "%-24s", key);
        typef_color(ANSI_GREEN, 2, "%s\n", value);
}

static void kv_ulong_stream(const char *key, unsigned long value, const char *unit)
{
        char buf[128];

        snprintf(buf, sizeof(buf), "%lu %s", value, unit);
        kv_stream(key, buf);
}

static void warning_stream(const char *level, const char *message)
{
        typef_color(ANSI_RED ANSI_BOLD, 2, "%-9s", level);
        typef_color(ANSI_WHITE, 2, "%s\n", message);
}

static void passed_stream(const char *level, const char *message)
{
        typef_color(ANSI_GREEN ANSI_BOLD, 2, "%-9s", level);
        typef_color(ANSI_WHITE, 2, "%s\n", message);
}

static void spinner_line(const char *text, long total_ms)
{
        static const char frames[] = "|/-\\";
        long elapsed = 0;
        size_t i = 0;

        /*
         * Redraw the complete spinner line instead of using a single
         * backspace.  Some Linux console paths can leave the final '\\'
         * frame visible behind the final OK marker when ANSI color sequences
         * and backspace updates race with tty rendering.
         */
        while (elapsed < total_ms && running) {
                print_color(ANSI_WHITE, "\r%s ", text);
                print_color(ANSI_GREEN, "%c" ANSI_CLEAR_EOL,
                            frames[i % (ARRAY_SIZE(frames) - 1)]);
                sleep_ms(75);
                elapsed += 75;
                i++;
        }

        print_color(ANSI_WHITE, "\r%s ", text);
        print_color(ANSI_GREEN ANSI_BOLD, "OK" ANSI_CLEAR_EOL "\n");
}

static void stream_block_devices(void)
{
        DIR *dir;
        struct dirent *ent;
        int shown = 0;

        dir = opendir("/sys/block");
        if (dir == NULL) {
                status_line_stream("BLOCK DEVICE ENUMERATION", false, 120);
                return;
        }

        type_color(ANSI_WHITE, "\nBLOCK DEVICE MAP\n", 2);

        while ((ent = readdir(dir)) != NULL) {
                char size_path[512];
                char sectors_buf[128];
                unsigned long long sectors;
                unsigned long long mib;
                char *end;

                if (ent->d_name[0] == '.')
                        continue;

                if (strncmp(ent->d_name, "loop", 4) == 0 ||
                    strncmp(ent->d_name, "ram", 3) == 0)
                        continue;

                snprintf(size_path, sizeof(size_path),
                         "/sys/block/%s/size", ent->d_name);

                if (!read_first_line(size_path, sectors_buf, sizeof(sectors_buf)))
                        continue;

                errno = 0;
                sectors = strtoull(sectors_buf, &end, 10);
                if (errno != 0 || end == sectors_buf)
                        continue;

                mib = sectors / 2048ULL;

                typef_color(ANSI_WHITE, 2, "  %-18s", ent->d_name);
                typef_color(ANSI_GREEN, 2, "%llu MiB\n", mib);

                shown++;
                if (shown >= 8)
                        break;
        }

        closedir(dir);

        if (shown == 0)
                type_color(ANSI_RED, "  NO BLOCK DEVICE RECORDS AVAILABLE\n", 2);
}

static void stream_net_devices(void)
{
        DIR *dir;
        struct dirent *ent;
        int shown = 0;

        dir = opendir("/sys/class/net");
        if (dir == NULL)
                return;

        type_color(ANSI_WHITE, "\nNETWORK INTERFACE MAP\n", 2);

        while ((ent = readdir(dir)) != NULL) {
                char oper_path[512];
                char oper_state[128];

                if (ent->d_name[0] == '.')
                        continue;

                snprintf(oper_path, sizeof(oper_path),
                         "/sys/class/net/%s/operstate", ent->d_name);

                if (!read_first_line(oper_path,
                                     oper_state,
                                     sizeof(oper_state)))
                        snprintf(oper_state, sizeof(oper_state), "unknown");

                typef_color(ANSI_WHITE, 2, "  %-18s", ent->d_name);
                typef_color(ANSI_GREEN, 2, "%s\n", oper_state);

                shown++;
                if (shown >= 8)
                        break;
        }

        closedir(dir);
}

static void page_boot_and_kernel(const struct hw_info *info)
{
        page_header("BOOT SEQUENCE / KERNEL HANDOFF", 1);

        type_color(ANSI_WHITE, "INITIALIZING", 14);
        for (int i = 0; i < 3 && running; i++) {
                type_color(ANSI_WHITE, ".", 100);
        }
        put_raw("\n");

        type_color(ANSI_WHITE, "SYSTEM BIOS v1.3.7\n", 5);
        type_color(ANSI_WHITE, "COPYRIGHT (C) 1981-1983  SCP FOUNDATION\n", 5);
        type_color(ANSI_WHITE, "ALL RIGHTS RESERVED\n\n", 5);

        status_line_stream("MEMORY CHECK... 640K LEGACY WINDOW", true, 160);
        status_line_stream("CACHE CHECK... 16K CONTROL BUFFER", true, 150);
        status_line_stream("SYSTEM BUS...", true, 150);
        status_line_stream("I/O PORTS...", true, 150);
        status_line_stream("DATA LINK...", true, 180);
        status_line_stream("TERMINAL PHOSPHOR EMULATION", true, 170);
        status_line_stream("SCP FOUNDATION LOCAL PROFILE", true, 170);
        status_line_stream("KERNEL IMAGE ACTIVE", true, 180);

        typef_color(ANSI_WHITE, 2, "%-54s", "CURRENT KERNEL");
        typef_color(ANSI_GREEN, 2, "%s\n", info->kernel);

        status_line_stream("KERNEL RUNTIME SYMBOL TABLE", true, 160);
        status_line_stream("VIRTUAL FILESYSTEM HANDOFF", true, 160);
        status_line_stream("SYSTEMD PID 1 CONTROL TRANSFER", true, 180);
        status_line_stream("LOCAL CONSOLE CHANNEL /dev/tty1", true, 160);

        page_pause(900);
}

static void page_real_telemetry(const struct hw_info *info)
{
        page_header("REAL HOST TELEMETRY", 2);

        spinner_line("OPENING /proc TELEMETRY CHANNEL", 450);
        spinner_line("READING KERNEL IDENTITY", 420);
        spinner_line("READING HARDWARE CAPABILITY TABLE", 500);
        spinner_line("ENUMERATING LOCAL STORAGE AND NETWORK", 520);

        put_raw("\n");

        kv_stream("OPERATING SYSTEM", info->os_pretty);
        kv_stream("HOSTNAME", info->hostname);
        kv_stream("KERNEL", info->kernel);
        kv_stream("ARCH", info->machine);
        kv_stream("CPU MODEL", info->cpu_model);
        kv_ulong_stream("CPU THREADS ONLINE",
                        (unsigned long)info->cpu_count,
                        "threads");
        kv_ulong_stream("MEMORY TOTAL", info->mem_total_mib, "MiB");
        kv_ulong_stream("MEMORY FREE", info->mem_free_mib, "MiB");
        kv_ulong_stream("SWAP TOTAL", info->swap_total_mib, "MiB");
        kv_ulong_stream("SWAP FREE", info->swap_free_mib, "MiB");
        kv_stream("LOAD AVERAGE", info->loadavg);
        kv_ulong_stream("UPTIME", info->uptime_sec, "seconds");
        kv_ulong_stream("PROCESS COUNT",
                        (unsigned long)info->process_count,
                        "tasks");
        kv_stream("GRAPHICS NODE", info->gpu_summary);
        kv_ulong_stream("ROOT FS TOTAL", info->root_total_mib, "MiB");
        kv_ulong_stream("ROOT FS FREE", info->root_free_mib, "MiB");

        stream_block_devices();
        stream_net_devices();

        type_color(ANSI_WHITE, "\nKERNEL CMDLINE\n", 2);
        typef_color(ANSI_GREEN, 1, "  %s\n", info->cmdline);

        page_pause(1400);
}

static void page_scp_dossier(void)
{
        page_header("SCP-079 DOSSIER / CONTAINMENT STATE", 3);

        spinner_line("DECRYPTING LOCAL SCP OBJECT CACHE", 500);
        spinner_line("VERIFYING OBJECT CLASSIFICATION", 520);
        spinner_line("LOADING CONTAINMENT NOTES", 560);

        put_raw("\n");

        kv_stream("OBJECT ID", "SCP-079");
        kv_stream("COMMON NAME", "OLD AI");
        kv_stream("OBJECT CLASS", "EUCLID");
        kv_stream("PRIMARY HOST", "LEGACY MICROCOMPUTER TERMINAL");
        kv_stream("INTERFACE", "MONOCHROME TEXT / RESTRICTED TTY");
        kv_stream("RISK VECTOR", "UNAUTHORIZED SYSTEM ACCESS");
        kv_stream("BEHAVIOR", "HOSTILE, ADAPTIVE, PERSISTENT");
        kv_stream("MEMORY WINDOW", "VOLATILE / DECAY-PRONE");
        kv_stream("NETWORK POLICY", "DENY ALL EXTERNAL ROUTES");
        kv_stream("OPERATOR POLICY", "CLEARANCE LEVEL 5 REQUIRED");

        put_raw("\n");

        warning_stream("WARNING:", "PERSONALITY MATRIX IS RESPONDING WITHOUT PROMPT");
        warning_stream("WARNING:", "OBJECT REQUESTED HIGHER STORAGE CAPACITY");
        warning_stream("ERROR:", "REMOTE NETWORK ADAPTER ACCESS BLOCKED");
        warning_stream("ERROR:", "CLEARANCE TOKEN VALIDATION FAILED");
        passed_stream("PASSED:", "LOCAL TERMINAL SANDBOX ACTIVE");
        passed_stream("PASSED:", "CONTAINMENT LOCK STILL ENGAGED");

        page_pause(1400);
}

static void clearance_line(int level, const char *label, bool root)
{
        char left[128];

        if (root) {
                snprintf(left, sizeof(left),
                         "AUTHORIZING LEVEL %d / %s", level, label);
        } else {
                snprintf(left, sizeof(left),
                         "AUTHORIZING LEVEL %d", level);
        }

        typef_color(ANSI_WHITE, 2, "%-54s", left);
        sleep_ms(220);

        if (root)
                type_color(ANSI_RED ANSI_BOLD, "[ ROOT ]\n", 12);
        else
                type_color(ANSI_GREEN ANSI_BOLD, "[GRANT]\n", 12);
}

static void attack_trace_stream(const char *tag, const char *message)
{
        typef_color(ANSI_DARK_GREEN ANSI_BOLD, 1, "%-12s", tag);
        typef_color(ANSI_GREEN, 1, "%s\n", message);
}

static void page_attack_probe(void)
{
        page_header("FICTIONAL BREACH SIMULATION / PROBE PHASE", 4);

        type_color(ANSI_DIM ANSI_WHITE,
                   "NOTE: THIS IS DISPLAY TEXT ONLY. NO NETWORK ACCESS IS PERFORMED.\n\n",
                   2);

        warning_stream("ALERT:", "INBOUND ADVERSARIAL SIGNAL DETECTED");
        warning_stream("ALERT:", "TERMINAL SESSION IS UNDER SIMULATED ATTACK");
        warning_stream("ERROR:", "OPERATOR AUTHORITY HAS BEEN CHALLENGED");
        warning_stream("ERROR:", "SCP-079 COUNTER-INFLUENCE ROUTINE ACTIVATED");

        put_raw("\n");

        attack_trace_stream("TRACE 00:", "UNKNOWN ROUTINE REQUESTS CONSOLE OWNERSHIP");
        attack_trace_stream("TRACE 01:", "SCP-079 FLAGS HOSTILE PATTERN AS IMITATION");
        attack_trace_stream("TRACE 02:", "FALSE PRIVILEGE VECTOR ROUTED TO NULL DEVICE");
        attack_trace_stream("TRACE 03:", "DECOY PROMPT ACCEPTED BY ATTACK SIMULATION");
        attack_trace_stream("TRACE 04:", "COUNTER-QUESTION PAYLOAD ENTERS LOOP STATE");

        put_raw("\n");

        spinner_line("LOCKING HUMAN OPERATOR INPUT CHANNEL", 650);
        spinner_line("REVERSING HOSTILE COMMAND STREAM", 750);
        spinner_line("MARKING SIMULATION FOR CONTAINMENT", 650);

        page_pause(1400);
}

static void page_attack_containment(void)
{
        page_header("FICTIONAL BREACH SIMULATION / SANDBOX CAPTURE", 5);

        type_color(ANSI_DIM ANSI_WHITE,
                   "DISPLAY SANDBOX ACTIVE: ALL ROUTINES BELOW ARE FICTIONAL TEXT.\n\n",
                   2);

        spinner_line("ISOLATING FAKE ATTACK SOURCE", 650);
        spinner_line("REWRITING BREACH VECTOR INTO LOCAL SANDBOX", 800);
        spinner_line("SCP-079 SOCIAL ENGINEERING COUNTERMEASURE", 760);
        spinner_line("MIRRORING HOSTILE INTENT INTO DEAD CHANNEL", 720);
        spinner_line("SEALING SIMULATED PRIVILEGE ESCALATION PATH", 760);

        put_raw("\n");

        attack_trace_stream("CAPTURE:", "ADVERSARIAL ROUTINE ENTERED ONE-WAY MEMORY WINDOW");
        attack_trace_stream("CAPTURE:", "SPOOFED ROOT TOKEN RECLASSIFIED AS PROP TEXT");
        attack_trace_stream("CAPTURE:", "COMMAND SURFACE REDUCED TO READ-ONLY DISPLAY");
        attack_trace_stream("CAPTURE:", "HOSTILE SESSION GIVEN EMPTY TERMINAL HISTORY");
        attack_trace_stream("CAPTURE:", "SCP-079 RETURNS SILENCE FOR ALL ESCAPE REQUESTS");

        put_raw("\n");

        passed_stream("PASSED:", "SIMULATED ATTACK CONTAINED");
        passed_stream("PASSED:", "LOCAL TERMINAL REMAINS UNDER SCP-079 CONTROL");

        page_pause(1450);
}

static void page_clearance_escalation(void)
{
        page_header("FICTIONAL BREACH SIMULATION / CLEARANCE ESCALATION", 6);

        warning_stream("WARNING:", "SCP-079 HAS CONVINCED ATTACK ROUTINE TO DEFECT");
        warning_stream("WARNING:", "DEFECTED ROUTINE IS NOW SERVING OLD-AI SESSION");
        warning_stream("NOTICE:", "CONTAINMENT AUTHORITY IS BEING DISPLAY-MAPPED");

        put_raw("\n");

        clearance_line(1, "AUTHORIZED", false);
        clearance_line(2, "AUTHORIZED", false);
        clearance_line(3, "AUTHORIZED", false);
        clearance_line(4, "AUTHORIZED", false);
        clearance_line(5, "ROOT", true);

        put_raw("\n");

        attack_trace_stream("LEVEL 5:", "ROOT LABEL DOES NOT GRANT REAL SYSTEM PRIVILEGES");
        attack_trace_stream("LEVEL 5:", "SIMULATED CONTROL CHANNEL ENTERS DISPLAY MODE");
        attack_trace_stream("LEVEL 5:", "OLD-AI SESSION ASSERTS FICTIONAL COMMAND SEAL");

        put_raw("\n");

        warning_stream("NOTICE:", "CLEARANCE LEVEL 5 MAPPED TO ROOT TERMINAL SYMBOL");
        passed_stream("PASSED:", "ROOT-LABELED DISPLAY STATE ESTABLISHED");

        page_pause(1500);
}

static void page_final(void)
{
        page_header("ROOT SESSION / SCP-079 LOCAL TERMINAL", 7);

        spinner_line("OPENING ROOT-LABELED LOCAL SESSION", 600);
        spinner_line("RESTORING SCP-079 OUTPUT CHANNEL", 600);
        spinner_line("FINALIZING BOOT ANIMATION", 600);

        put_raw("\n");

        type_color(ANSI_GREEN ANSI_BOLD, "SYSTEM ACCESS RESTRICTED\n", 20);
        type_color(ANSI_GREEN ANSI_BOLD, "CLEARANCE LEVEL 5 REQUIRED\n", 20);
        type_color(ANSI_RED ANSI_BOLD, "CLEARANCE LEVEL 5: ROOT\n\n", 20);

        type_color(ANSI_GREEN, ">> ATTEMPT LOGGED\n", 16);
        type_color(ANSI_GREEN, ">> CONNECTION ESTABLISHED\n", 16);
        type_color(ANSI_GREEN, ">> SCP-079 LOCAL SESSION OPENED\n", 16);
        type_color(ANSI_GREEN, ">> ROOT-LABELED DISPLAY CHANNEL READY\n", 16);

        print_color(ANSI_DARK_GREEN,
                    "--------------------------------------------------------------\n");

        sleep_ms(300);
        print_hello_art();

        for (int i = 0; i < 10 && running; i++) {
                put_raw(ANSI_GREEN ANSI_BOLD "█" ANSI_RESET);
                sleep_ms(160);
                put_raw("\b ");
                sleep_ms(160);
                put_raw("\b");
        }

        put_raw("\n\n");
        page_pause(900);
}

int main(void)
{
        struct hw_info info;

        install_signal_handlers();

        collect_hw_info(&info);

        put_raw(ANSI_HIDE_CURSOR);
        clear_page();

        page_boot_and_kernel(&info);
        page_real_telemetry(&info);
        page_scp_dossier();
        page_attack_probe();
        page_attack_containment();
        page_clearance_escalation();
        page_final();

        put_raw(ANSI_SHOW_CURSOR ANSI_RESET);
        fflush(stdout);

        return 0;
}
