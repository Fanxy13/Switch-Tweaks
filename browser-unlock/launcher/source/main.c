// Ivy - a small launcher that opens the Nintendo Switch's own web browser.
//
// The browser (the "web applet") already sits inside the console; there is no
// user-facing browser app. This launcher asks the system to open it on a page
// you choose, full screen, with the normal navigation footer.
//
// On newer firmware the console refuses to open the browser with the message
// "This feature is not available" when it cannot reach Nintendo's servers (for
// example with 90DNS or a DNS blocker, when offline for a long time, or after a
// ban). That refusal happens before this launcher regains control; the
// accompanying "unlock" sysmodule is what answers that check locally. This
// launcher only opens the browser and, if it is still refused, explains why.
//
// The web applet needs application memory, so run this by holding R while you
// start a game (title takeover). Started from the album it has too little
// memory and cannot open the browser.

#include <switch.h>

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#define DEFAULT_URL "https://www.google.com/"
#define CONFIG_DIR "sdmc:/switch/ivy"
#define CONFIG_FILE CONFIG_DIR "/home.txt"
#define URL_MAX 0xC00

// The web applet can run the scripts of modern sites only from system 18 on;
// older browsers open the page but leave much of it dead.
#define OLDEST_GOOD MAKEHOSVERSION(18, 0, 0)

static bool g_de = false;

static bool is_german(void) {
    u64 code = 0;
    SetLanguage lang = SetLanguage_ENUS;
    if (R_SUCCEEDED(setInitialize())) {
        if (R_SUCCEEDED(setGetSystemLanguage(&code))) setMakeLanguage(code, &lang);
        setExit();
    }
    return lang == SetLanguage_DE;
}

// The browser keeps a sign-in only when it knows which console user it belongs
// to, so pick one. Never leave it unset, or cookies are dropped on close.
static bool find_user(AccountUid *uid) {
    if (R_FAILED(accountInitialize(AccountServiceType_Application))) return false;
    const PselUserSelectionSettings sel = {0};
    bool ok = (R_SUCCEEDED(accountGetPreselectedUser(uid)) && accountUidIsValid(uid)) ||
              (R_SUCCEEDED(accountGetLastOpenedUser(uid)) && accountUidIsValid(uid)) ||
              (R_SUCCEEDED(pselShowUserSelector(uid, &sel)) && accountUidIsValid(uid));
    accountExit();
    return ok;
}

static void trim(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r' || s[n - 1] == ' ')) s[--n] = '\0';
}

static void load_home(char *out, size_t out_size) {
    strncpy(out, DEFAULT_URL, out_size - 1);
    out[out_size - 1] = '\0';
    FILE *f = fopen(CONFIG_FILE, "r");
    if (f) {
        char line[URL_MAX] = {0};
        if (fgets(line, sizeof line, f)) {
            trim(line);
            if (strncmp(line, "http://", 7) == 0 || strncmp(line, "https://", 8) == 0) {
                strncpy(out, line, out_size - 1);
                out[out_size - 1] = '\0';
            }
        }
        fclose(f);
    }
}

static void save_home(const char *url) {
    mkdir("sdmc:/switch", 0777);
    mkdir(CONFIG_DIR, 0777);
    FILE *f = fopen(CONFIG_FILE, "w");
    if (f) {
        fputs(url, f);
        fclose(f);
    }
}

// Ask for an address with the on-screen keyboard. Returns false on cancel.
static bool ask_url(char *out, size_t out_size, const char *initial) {
    SwkbdConfig kbd;
    if (R_FAILED(swkbdCreate(&kbd, 0))) return false;
    swkbdConfigMakePresetDefault(&kbd);
    swkbdConfigSetHeaderText(&kbd, g_de ? "Adresse" : "Address");
    swkbdConfigSetGuideText(&kbd, g_de ? "https://..." : "https://...");
    swkbdConfigSetInitialText(&kbd, (initial && initial[0]) ? initial : "https://");
    swkbdConfigSetOkButtonText(&kbd, g_de ? "Öffnen" : "Open");
    char tmp[URL_MAX] = {0};
    Result rc = swkbdShow(&kbd, tmp, sizeof tmp);
    swkbdClose(&kbd);
    if (R_FAILED(rc)) return false;
    trim(tmp);
    if (tmp[0] == '\0') return false;
    // Add a scheme if the user left it off, so the applet does not reject it.
    if (strncmp(tmp, "http://", 7) != 0 && strncmp(tmp, "https://", 8) != 0) {
        snprintf(out, out_size, "https://%s", tmp);
    } else {
        strncpy(out, tmp, out_size - 1);
        out[out_size - 1] = '\0';
    }
    return true;
}

// Opens the browser on a page and returns when the user closes it.
static Result open_browser(const char *url, WebExitReason *reason) {
    WebCommonConfig config;
    WebCommonReply reply;
    Result rc = webPageCreate(&config, url);
    if (R_FAILED(rc)) return rc;
    // Allow leaving the start domain; a sign-in hops across other hosts.
    webConfigSetWhitelist(&config, ".*");
    AccountUid uid;
    if (find_user(&uid)) webConfigSetUid(&config, uid);
    webConfigSetJsExtension(&config, true);
    webConfigSetPageCache(&config, true);
    webConfigSetBootLoadingIcon(&config, true);
    webConfigSetPointer(&config, true);
    webConfigSetLeftStickMode(&config, WebLeftStickMode_Pointer);
    webConfigSetTouchEnabledOnContents(&config, true);
    // Keep the footer so back, forward and the address are reachable.
    webConfigSetFooter(&config, true);
    webConfigSetDisplayUrlKind(&config, true);
    webConfigSetBootDisplayKind(&config, WebBootDisplayKind_White);
    rc = webConfigShow(&config, &reply);
    if (R_SUCCEEDED(rc) && reason) webReplyGetExitReason(&reply, reason);
    return rc;
}

static void wait_button(u64 mask) {
    PadState pad;
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&pad);
    padUpdate(&pad);
    while (appletMainLoop()) {
        padUpdate(&pad);
        if (padGetButtonsDown(&pad) & mask) break;
        consoleUpdate(NULL);
        svcSleepThread(16000000ULL);
    }
}

static void draw_menu(const char *home) {
    consoleClear();
    printf("\n  Ivy\n");
    printf("  %s\n\n", g_de ? "Der Browser der Switch, ohne Umwege." : "The Switch's own browser.");
    printf("  %s\n", g_de ? "Startseite:" : "Home:");
    printf("    %s\n\n", home);
    printf("  A   %s\n", g_de ? "Startseite öffnen" : "Open home");
    printf("  Y   %s\n", g_de ? "Adresse eingeben" : "Enter an address");
    printf("  X   %s\n", g_de ? "Startseite ändern" : "Change home");
    printf("  +   %s\n", g_de ? "Beenden" : "Quit");
    printf("\n");
    consoleUpdate(NULL);
}

static void report(Result rc, WebExitReason reason, u64 seconds) {
    consoleClear();
    printf("\n  Ivy\n\n");
    if (R_SUCCEEDED(rc) && seconds < 1) {
        // The applet returned at once: on a real console this means the browser
        // was refused. Emulators behave the same way as they have no browser.
        printf(g_de ? "  Der Browser ging nicht auf.\n\n" : "  The browser did not open.\n\n");
        printf(g_de
                   ? "  Auf neueren Systemen sperrt die Switch den Browser,\n"
                     "  wenn sie Nintendos Server nicht erreicht (90DNS, DNS-\n"
                     "  Blocker, lange offline oder gebannt).\n\n"
                     "  Dagegen hilft der Dienst \"browser-unlock\" aus diesem\n"
                     "  Paket. Liegt er unter atmosphere/contents und ist die\n"
                     "  Switch neu gestartet? In einem Emulator gibt es keinen\n"
                     "  Browser, dort bleibt dieser Hinweis.\n"
                   : "  Newer systems lock the browser when the console cannot\n"
                     "  reach Nintendo's servers (90DNS, a DNS blocker, long\n"
                     "  offline, or a ban).\n\n"
                     "  The \"browser-unlock\" service in this package answers\n"
                     "  that check. Is it under atmosphere/contents and the\n"
                     "  console rebooted? Emulators have no browser, so this\n"
                     "  message stays there.\n");
    } else if (R_FAILED(rc)) {
        printf(g_de ? "  Die Switch meldet Fehler %d-%04d.\n" : "  The console reports error %d-%04d.\n",
               2000 + R_MODULE(rc), R_DESCRIPTION(rc));
        printf(g_de ? "\n  (Austrittsgrund %d)\n" : "\n  (exit reason %d)\n", reason);
    } else {
        printf(g_de ? "  Browser geschlossen.\n" : "  Browser closed.\n");
    }
    printf(g_de ? "\n  A: zurück\n" : "\n  A: back\n");
    consoleUpdate(NULL);
    wait_button(HidNpadButton_A | HidNpadButton_B);
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    consoleInit(NULL);
    g_de = is_german();

    PadState pad;
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&pad);

    // The browser needs application memory. hbmenu gives it only after a title
    // takeover (hold R while starting a game), never from the album.
    if (appletGetAppletType() != AppletType_Application) {
        consoleClear();
        printf("\n  Ivy\n\n");
        printf(g_de
                   ? "  Starte Ivy über ein Spiel.\n\n"
                     "  Dem Browser fehlt sonst der Speicher. Halte R\n"
                     "  gedrückt, während du ein Spiel startest, und\n"
                     "  öffne Ivy dort noch einmal.\n"
                   : "  Open Ivy from a game.\n\n"
                     "  The browser needs more memory. Hold R while you\n"
                     "  start any game, then open Ivy again from there.\n");
        printf(g_de ? "\n  +: beenden\n" : "\n  +: quit\n");
        consoleUpdate(NULL);
        wait_button(HidNpadButton_Plus);
        consoleExit(NULL);
        return 0;
    }

    const u32 sys = hosversionGet();
    char home[URL_MAX];
    load_home(home, sizeof home);
    draw_menu(home);

    while (appletMainLoop()) {
        padUpdate(&pad);
        const u64 down = padGetButtonsDown(&pad);

        if (down & HidNpadButton_Plus) break;

        char url[URL_MAX] = {0};
        bool go = false;

        if (down & HidNpadButton_A) {
            strncpy(url, home, sizeof url - 1);
            go = true;
        } else if (down & HidNpadButton_Y) {
            go = ask_url(url, sizeof url, "https://");
        } else if (down & HidNpadButton_X) {
            char picked[URL_MAX] = {0};
            if (ask_url(picked, sizeof picked, home)) {
                strncpy(home, picked, sizeof home - 1);
                home[sizeof home - 1] = '\0';
                save_home(home);
            }
            draw_menu(home);
        }

        if (go) {
            if (sys != 0 && sys < OLDEST_GOOD) {
                consoleClear();
                printf(g_de ? "\n  Dieses System ist alt; vieles reagiert\n  vielleicht nicht. A: trotzdem öffnen\n"
                            : "\n  This system is old; much may not react.\n  A: open anyway\n");
                consoleUpdate(NULL);
                wait_button(HidNpadButton_A);
            }
            WebExitReason reason = WebExitReason_ExitButton;
            const u64 start = armGetSystemTick();
            Result rc = open_browser(url, &reason);
            const u64 seconds = armTicksToNs(armGetSystemTick() - start) / 1000000000ULL;
            report(rc, reason, seconds);
            draw_menu(home);
        }

        consoleUpdate(NULL);
        svcSleepThread(16000000ULL);
    }

    consoleExit(NULL);
    return 0;
}
