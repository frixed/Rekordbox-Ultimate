// ==WindhawkMod==
// @id              rekordbox-ultimate
// @name            Rekordbox Ultimate
// @description     Smooth Mixer (up to 120+ FPS, auto refresh-rate preset) + RekordboxAgent popup and Studio Plan banner blocker + monitor placement + built-in update blocker + light/dark theme and accent color that follow Windows, in a single mod
// @version         1.11.0
// @author          Frixed
// @github          https://github.com/frixed
// @include         rekordbox.exe
// @include         Upmgr rekordbox.exe
// @architecture    x86-64
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# Rekordbox Ultimate v1.11.0

A single mod with several independent modules (each one can be turned off):

## 1. Smooth Mixer
Windhawk port of https://github.com/SebitosMixx/rekordbox-smooth-mixer-patcher

- Patches the mixer repaint timer, the OpenGL renderer "gate" and the extra
  60 FPS caps **in memory**. The .exe on disk is never modified.
- Uses a semantic scanner (it looks for the structure of the instructions, not
  fixed bytes), so it should survive Rekordbox updates.
- If the code is not found, the module stays inert and dumps diagnostic bytes
  to the log.
- When the mod is disabled, the original values are restored.
- Presets: Original (~30 FPS), 60, 70, 120, Custom, and **Automatic**.
  Automatic reads the refresh rate of the monitor that Rekordbox is on (or the
  primary monitor if its window does not exist yet) and sets the timer cap to
  that value and the gate to 1000 / Hz. Clamped to 30-240 Hz.

## 2. Popup Blocker
- **Agent popup:** hides the Chromium window of RekordboxAgent.exe
  (Chrome_WidgetWin_1 / "rekordboxAgent" / top-level / roughly 600-1100 x 300-850)
  with ShowWindowAsync(SW_HIDE). The process is never terminated.
- **Studio Plan banner:** hides the direct JUCE child HWND of the main window
  that matches the banner signature (empty title, roughly 230-320 x 200-290,
  15-100 px right and bottom margins).
- **Plan badge:** hides the golden "Free" / "TRIAL" / "... Plus" button of the
  top bar (cosmetic only, the plan is untouched). It hooks the function that
  updates that button and juce::Component::setVisible for that one button.
  Takes effect when Rekordbox starts.
- No polling: the worker sleeps until Windows reports that a window was shown
  (SetWinEventHook). Only windows of RekordboxAgent.exe and child windows of
  rekordbox.exe wake it up; with nothing happening it uses no CPU.
- Window size checks are **DPI-aware**: each measurement is accepted either as
  raw pixels or normalized by the window's DPI scale, so the blockers keep
  working at 125% / 150% display scaling.
- Both blockers share one worker thread. Their dry-run options are independent.
  "Restore on unload" only restores windows that this mod itself hid.

## 3. Monitor Placement
Chooses which monitor the Rekordbox main window opens on (useful for DJ setups
with a secondary screen, e.g. a tablet used as a monitor through Spacedesk).

- Modes: leave it to Windows, primary monitor, first secondary monitor, by
  number, or by name.
- "By number" uses the order of the Windows device names (DISPLAY1, DISPLAY2,
  ...), starting at 1. This can differ from the numbers shown in Windows
  Settings. The mod logs every monitor it sees ("MONITOR idx=...") at startup,
  so check the log to pick the right one.
- "By name" does a case-insensitive substring match against the device name,
  the graphics adapter name and the monitor name (for example "spacedesk").
- The window is moved once, when Rekordbox shows its main window. Its
  maximized/normal state is kept and it is clamped to the work area of the
  target monitor.
- If the target monitor is not available yet (for example the tablet is still
  connecting), the mod keeps retrying for 30 seconds and then gives up without
  moving anything.
- The window is moved after Rekordbox creates it, so it may appear for a moment
  on the original monitor before jumping.

## 4. Update Blocker (built in) + optional network blocker
Rekordbox does not update itself: on every start rekordbox.exe launches the
separate updater **"Upmgr rekordbox.exe"** (with "-ua"), which checks
https://rekordbox.com/hidden2/rb7_release/apl/check_updater.php and downloads
the installer from https://dl.rekordbox.com/application/hidden2/.../apl/.
RekordboxAgent.exe has no auto-updater, and rekordbox.exe contains no update URL.

With "Block updates" on (off by default, opt-in), the mod also loads into the updater and
cuts all its connections to the built-in host list:
`rekordbox.com` (incl. dl.rekordbox.com), `pioneerdj.com`, `alphatheta.com`.
That process only handles updates, so nothing else is affected. In the
updater the mod does nothing else (no mixer, popups, theme or monitor code).

"Skip update check at startup" (off by default) goes one step earlier: it
stops rekordbox.exe from launching "Upmgr rekordbox.exe -ua" at all, so there
is no check, no network traffic and no "new version" prompt. Help > Update
Manager launches the updater with "-u" instead and still works. Log line:
"UPDATE Chequeo de actualizacion al iniciar omitido".
"Block updates" turns this on by itself: with its network cut the updater
would only fail at every start and show a "no internet connection" error.

These hosts are deliberately NOT blocked inside rekordbox.exe: login, plan,
cloud sync, stems models (Demucs), Lighting, lyrics fonts and sample packs use
rekordbox.com / dl.rekordbox.com too.

Optional: "Extra hosts to block" cuts other hosts inside rekordbox.exe
(substring match, case-insensitive). "Log network hosts" logs every host once
("NET host=... via=...") in both processes.

How it works: hooks on name resolution and connection APIs (getaddrinfo,
GetAddrInfoExW, gethostbyname, WinHTTP and WinINet connect). The updater uses
WinINet (InternetConnectW), so a blocked check fails as "cannot connect".

Caveats:
- Help > Update Manager will also fail to connect while blocking is on. Turn
  "Block updates" off when you do want to update.
- If a future build moves the check to another domain, turn on "Log network
  hosts" and look for NET lines from "Upmgr rekordbox.exe".
- Updates can include security fixes. Skipping them is your call.

## 5. Theme Sync (light/dark follows Windows)
Makes the Rekordbox color theme follow the Windows app mode
(Settings > Personalization > Colors > "Choose your default app mode"), or
forces it to always light or always dark.

How it works: Rekordbox keeps the theme in
`%APPDATA%\Pioneer\rekordbox6\rekordbox3.settings` as
`<VALUE name="ColorThemeMode" val="N"/>`. Windhawk
loads the mod before Rekordbox reads that file, so the mod writes the right
value first (temporary file + atomic replace) and Rekordbox starts with that
theme. Nothing is written if the value is already correct.

Live switching ("Follow Windows" only): while Rekordbox is open, the mod
watches the Windows app mode and switches the Rekordbox theme in place within
about one second, using Rekordbox's own internal theme routine (the same code
that runs when you change it in Preferences) on the UI thread. The internal
code is located at runtime (RTTI + a unique byte pattern), not by fixed
addresses. If it is not found in another Rekordbox build, the log says
"THEME_LIVE No se encontro el codigo interno" and only the startup sync is
used.

Limits:
- If the mod is enabled or reloaded while Rekordbox is already running, the
  file is not touched; with live switching available the theme is switched
  in place instead.
- A manual change in Rekordbox Preferences is overridden on the next launch
  while the mode is "Follow Windows", "Always dark" or "Always light".
- Only values confirmed from a file saved by Rekordbox itself are ever
  written (v1.4.0 wrote 0, which is invalid and made Rekordbox crash at
  startup). Unknown values are left untouched and logged.
- Confirmed values (rekordbox 7.2.20): 1 = dark, 2 = light.

## 6. Accent Color (Rekordbox blue follows Windows)
Replaces Rekordbox's blue (#1473EB) with the Windows accent color or a color
of your choice.

- "Follow Windows": uses Settings > Personalization > Colors > Accent color.
  When you change it, the interface picks it up live (~1 s).
- "Adaptive" shade: a lighter shade on the dark theme and a darker one on the
  light theme, like Windows 11 does.
- "Custom": any #RRGGBB color.

What changes: the interface palette (29 values of the theme palette), the
FX / CFX knobs, the selected row in lists (a darker shade of the accent),
other custom-drawn parts that use the same blue, and about 100 SVG icons in the
skins folder (the accent blue and the other UI blues of "on" buttons and the
submenu arrow; brand logos are left alone). The icons are recolored
while Rekordbox reads them at startup (nothing is written to disk). Knobs and
icons take their color when they are created, so after changing the Windows
accent with Rekordbox open they pick up the new color on the next restart.

What stays blue: PNG images that have the blue baked in and anything
Rekordbox draws with a fixed color in code.

Log lines: "ACCENT listo: ..." (what was found), "ACCENT reaplicando..."
(live change).

## Notes
- If you still have the older mods ("Rekordbox Smooth Mixer" or "Rekordbox
  Popup Blocker Suite") enabled, disable or delete them first, otherwise they
  will overlap with this one.
- Changing any setting makes Windhawk reload the mod automatically.
- The log shows one summary line per module. Internal details (addresses
  found, signatures, thread start/stop, every Agent window) only appear with
  "[Diagnostico] Log detallado", useful to diagnose a new Rekordbox build.
- At startup the mod scans Rekordbox's code once (~60 ms) and shares the
  result between all modules.

## Useful log lines
- Mixer: "MIXER Encontrado", "MIXER Aplicado"
- Agent: AGENT_TARGET_MATCH, AGENT_POPUP_HIDE_REQUESTED, AGENT_POPUP_HIDDEN_CONFIRMED
- Banner: BANNER_TARGET_MATCH, BANNER_HIDE_REQUESTED, BANNER_HIDDEN_CONFIRMED
- Theme: "THEME ColorThemeMode ...", "THEME_LIVE activo"
- Accent: "ACCENT listo: #RRGGBB ... paleta=1 knobs=1 seleccion=1 iconos=1"
- Updates: "UPDATE Chequeo de actualizacion al iniciar omitido", "NET BLOCKED ..."

[**Donate with PayPal**](https://www.paypal.com/donate?hosted_button_id=W7BHDHGZP6CHY)
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- mixerEnabled: true
  $name: "[Mixer] Activar Smooth Mixer"
  $description: Parchea en memoria los limites de FPS del mixer.
- mixerPreset: auto
  $name: "[Mixer] Preset"
  $options:
  - auto: Automatico (segun los Hz del monitor)
  - original: Original (~30 FPS)
  - fps60: 60 FPS
  - fps70: 70 FPS (recomendado para pantallas de 60 Hz)
  - fps120: 120 FPS
  - custom: Personalizado
- mixerCustomTimerCap: 90
  $name: "[Mixer] Timer cap (solo preset personalizado)"
- mixerCustomGateMs: 11
  $name: "[Mixer] Gate OpenGL en ms (solo preset personalizado, 1-127)"
- blockAgentPopup: true
  $name: "[Popups] Bloquear popup de RekordboxAgent"
  $description: Oculta la ventana Chromium promocional de RekordboxAgent.exe.
- blockStudioPlanBanner: true
  $name: "[Popups] Bloquear banner Studio Plan"
  $description: Oculta el HWND hijo JUCE que coincide con el banner de Studio Plan.
- hidePlanBadge: true
  $name: "[Popups] Ocultar el cartel del plan (Free)"
  $description: Oculta el boton dorado con el nombre del plan (Free, TRIAL, Plus...) de la barra superior. Es solo visual, no cambia el plan. Se aplica al iniciar Rekordbox.
- restoreOnUnload: true
  $name: "[Popups] Restaurar al desactivar el mod"
  $description: Intenta volver a mostrar las ventanas que este mod haya ocultado.
- monitorTarget: off
  $name: "[Monitor] Monitor donde abre Rekordbox"
  $options:
  - off: No tocar (decide Windows)
  - primary: Monitor principal
  - secondary: Primer monitor secundario
  - index: Por numero (ajuste siguiente)
  - name: Por nombre (ajuste del nombre)
- monitorIndex: 2
  $name: "[Monitor] Numero de monitor (modo \"Por numero\")"
  $description: Orden de los dispositivos DISPLAYn, empezando en 1. Puede no coincidir con la numeracion de Configuracion de Windows; el log lista todos los monitores al iniciar.
- monitorName: spacedesk
  $name: "[Monitor] Texto del nombre (modo \"Por nombre\")"
  $description: Se busca, sin distinguir mayusculas, dentro del nombre del dispositivo, del adaptador grafico y del monitor.
- skipUpdateCheck: false
  $name: "[Actualizaciones] No buscar actualizaciones al iniciar"
  $description: Opcional (desactivado por defecto). Evita que rekordbox lance el actualizador (Upmgr rekordbox.exe -ua) en cada inicio, asi no hay chequeo ni avisos de version nueva. Ayuda > Update Manager sigue funcionando si lo abris a mano.
- blockUpdates: false
  $name: "[Actualizaciones] Bloquear actualizaciones"
  $description: Opcional (desactivado por defecto). Corta la red del actualizador (Upmgr rekordbox.exe) hacia los servidores de rekordbox (lista integrada), incluido Ayuda > Update Manager, y ademas no busca actualizaciones al iniciar (asi no aparece el error de conexion). Rekordbox en si no se ve afectado (login, nube, stems, Lighting siguen funcionando).
- blockedHosts: ""
  $name: "[Red] Hosts extra a bloquear (rekordbox.exe)"
  $description: Opcional. Fragmentos de host separados por coma, punto y coma o espacio, que se cortan dentro de rekordbox.exe. No hace falta para las actualizaciones. No pongas rekordbox.com aqui, porque romperia el login, la nube y las descargas de stems.
- themeSync: system
  $name: "[Tema] Tema claro/oscuro de Rekordbox"
  $description: Se aplica al abrir Rekordbox y, en "Seguir a Windows", tambien en caliente (en ~1 s) cuando cambias el tema de Windows con Rekordbox abierto.
  $options:
  - off: No tocar (lo decide Rekordbox)
  - system: Seguir a Windows (modo de aplicaciones)
  - dark: Siempre oscuro
  - light: Siempre claro
- accentColor: system
  $name: "[Tema] Color de enfasis (el azul de Rekordbox)"
  $description: 'Reemplaza el azul de Rekordbox (#1473EB) en la interfaz, los knobs de FX, la seleccion de las listas y los iconos SVG. Con "Seguir a Windows" la mayor parte cambia en caliente (~1 s) al cambiar el color de enfasis de Windows; los iconos y algunos elementos toman el color nuevo al reiniciar Rekordbox. Las imagenes PNG quedan azules.'
  $options:
  - off: No tocar (azul original)
  - system: Seguir a Windows (color de enfasis)
  - custom: Color personalizado
- accentShade: accent
  $name: "[Tema] Tono del color de enfasis de Windows"
  $options:
  - accent: El color de enfasis tal cual
  - adaptive: Adaptado (mas claro en tema oscuro, mas oscuro en tema claro, como Windows 11)
- accentCustom: "#1473EB"
  $name: "[Tema] Color personalizado (#RRGGBB)"
  $description: 'Solo para "Color personalizado". Ejemplo #E91E63.'
- verboseLog: false
  $name: "[Diagnostico] Log detallado"
  $description: Agrega al log los detalles internos (direcciones encontradas, firmas, cada ventana del Agent). Util solo para diagnosticar una version nueva de Rekordbox.
- logNetworkHosts: false
  $name: "[Diagnostico] Registrar hosts de red"
  $description: Escribe en el log cada host al que Rekordbox o su actualizador intentan conectarse (una vez por host).
- dryRunAgent: false
  $name: "[Diagnostico] Solo detectar el popup Agent (no ocultarlo)"
  $description: Registra las coincidencias del popup Agent sin ocultarlo.
- dryRunBanner: false
  $name: "[Diagnostico] Solo detectar el banner Studio Plan (no ocultarlo)"
  $description: Registra las coincidencias del banner sin ocultarlo.
*/
// ==/WindhawkModSettings==

#include <windows.h>
#include <tlhelp32.h>
#include <shellapi.h>
#include <cwchar>
#include <cwctype>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>

// -----------------------------------------------------------------------------
// Shared module state
// -----------------------------------------------------------------------------

static HANDLE g_stopEvent = nullptr;
static HANDLE g_workerThread = nullptr;
static DWORD g_processId = 0;
static bool g_mixerEnabled = true;
static bool g_blockAgentPopup = true;
static bool g_blockStudioPlanBanner = true;
static bool g_dryRunAgent = false;
static bool g_dryRunBanner = false;
static bool g_hidePlanBadge = true;
static bool g_restoreOnUnload = true;
static bool g_verboseLog = false;
// Diagnostic details (addresses, signatures, thread start/stop): only with "Log detallado".
#define Wh_LogVerbose(...) do { if (g_verboseLog) Wh_Log(__VA_ARGS__); } while (0)
static HANDLE g_monitorThread = nullptr;
static int g_monitorMode = 0;       // 0 off, 1 primary, 2 secondary, 3 index, 4 name
static int g_monitorIndex = 2;
static std::wstring g_monitorName;

static std::wstring GetWindowString(HWND hwnd, bool getClass) {
    wchar_t buffer[512] = {};
    int length = getClass
        ? GetClassNameW(hwnd, buffer, static_cast<int>(_countof(buffer)))
        : InternalGetWindowText(hwnd, buffer, static_cast<int>(_countof(buffer)));   // never sends WM_GETTEXT
    if (length <= 0) return L"";
    return std::wstring(buffer, static_cast<size_t>(length));
}

static bool StartsWith(const std::wstring& value, const wchar_t* prefix) {
    const size_t n = wcslen(prefix);
    return value.size() >= n && _wcsnicmp(value.c_str(), prefix, n) == 0;
}

// -----------------------------------------------------------------------------
// DPI helpers
// -----------------------------------------------------------------------------

typedef UINT (WINAPI *GetDpiForWindowFn)(HWND);

// Scale factor of a window (1.0 = 96 DPI). Loaded dynamically so the mod does not
// depend on the SDK version. Falls back to 1.0 if the API is unavailable.
static double GetWindowScale(HWND hwnd) {
    static GetDpiForWindowFn fn = reinterpret_cast<GetDpiForWindowFn>(
        GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow"));
    if (!fn || !hwnd) return 1.0;
    const UINT dpi = fn(hwnd);
    if (dpi < 96) return 1.0;
    return static_cast<double>(dpi) / 96.0;
}

// Accepts the value if it is inside [lo, hi] as raw pixels, or after dividing by
// the DPI scale. Covers both DPI-virtualized and physical-pixel coordinates.
static bool InRangeScaled(LONG value, LONG lo, LONG hi, double scale) {
    if (value >= lo && value <= hi) return true;
    if (scale > 1.001) {
        const double normalized = static_cast<double>(value) / scale;
        return normalized >= static_cast<double>(lo) - 1.0 &&
               normalized <= static_cast<double>(hi) + 1.0;
    }
    return false;
}

static HWND FindMainRekordboxWindow();

// =============================================================================
// MODULE 1: SMOOTH MIXER
// =============================================================================

struct ExtraCap {
    BYTE*   imm;    // imm32 del "mov eax, 60" que hace de techo
    int32_t orig;
};

struct MixerPatch {
    BYTE* timerCap = nullptr;   // imm32
    BYTE* divisor  = nullptr;   // imm32
    BYTE* gate     = nullptr;   // imm8

    int32_t origTimerCap = 0;
    int32_t origDivisor  = 0;
    BYTE    origGate     = 0;

    bool found = false;
};

static MixerPatch g_mixer;
static std::vector<ExtraCap> g_mixerExtra;

struct Range {
    BYTE*  start;
    size_t size;
};

struct TimerCand {
    BYTE*   anchor;     // inicio de "mov eax, 1000"
    BYTE*   capImm;     // imm32 del mov reg, cap
    int32_t cap;
    bool    cmovl;      // clamp con cmovl (min) justo antes del anchor
    int     dist;       // distancia entre el mov cap y el anchor
};

struct GateCand {
    BYTE* cmp;          // inicio de "cmp rax, imm8"
    BYTE  value;
    bool  hasSub;       // precedido por "sub rax, [reg+disp32]"
};

// --- One pass over the executable code, shared by every module ---------------
// Scanning the 56 MB of code once per pattern cost ~225 ms at startup; a single
// pass collects every candidate (~60 ms) and each finder checks its own.
struct TextScan {
    bool done = false;
    std::vector<TimerCand> timers;
    std::vector<BYTE*> timerAnchors;
    std::vector<GateCand> gates;
    std::vector<BYTE*> gateAnchors;
    std::vector<BYTE*> prologues;     // 48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 48 83 EC
    std::vector<BYTE*> colourInits;   // mov r9b,B; lea rcx,[g]; mov r8b,G; mov dl,R; jmp
    std::vector<BYTE*> planIconRefs;  // lea r64, [rip -> "plannamebutton_cloudIcon.svg"]
};
static BYTE* g_planIconStr = nullptr;   // set before the scan when the badge is hidden
static TextScan g_textScan;
static const TextScan& GetTextScan();   // runs the scan on first use
static void ReleaseTextScan() { g_textScan = TextScan(); g_textScan.done = true; }

static std::vector<Range> GetExecRanges() {
    std::vector<Range> out;

    BYTE* base = (BYTE*)GetModuleHandleW(nullptr);
    auto* dos = (IMAGE_DOS_HEADER*)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return out;
    auto* nt = (IMAGE_NT_HEADERS*)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return out;

    auto* sec = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; i++, sec++) {
        if (!(sec->Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
        out.push_back({ base + sec->VirtualAddress, (size_t)sec->Misc.VirtualSize });
    }
    return out;
}

static bool WriteBytes(void* dst, const void* src, size_t n) {
    DWORD oldProt;
    if (!VirtualProtect(dst, n, PAGE_EXECUTE_READWRITE, &oldProt)) return false;
    memcpy(dst, src, n);
    VirtualProtect(dst, n, oldProt, &oldProt);
    FlushInstructionCache(GetCurrentProcess(), dst, n);
    return true;
}

static void DumpHex(const wchar_t* label, BYTE* from, int n) {
    static const wchar_t* hex = L"0123456789ABCDEF";
    wchar_t buf[3 * 96 + 1];
    if (n > 96) n = 96;
    for (int i = 0; i < n; i++) {
        buf[i * 3 + 0] = hex[from[i] >> 4];
        buf[i * 3 + 1] = hex[from[i] & 15];
        buf[i * 3 + 2] = L' ';
    }
    buf[n * 3] = 0;
    Wh_Log(L"[diag] %s: %s", label, buf);
}

// Scanner TIMER
//
//   mov  r32, <cap>        (B8+r imm32, con o sin REX.B)
//   ...
//   [cmovl r32, r32]       [REX] 0F 4C modrm   (clamp min, distingue el timer principal)
//   mov  eax, 1000         B8 E8 03 00 00
//   cdq                    99
//   idiv r32               [REX] F7 F8+r      <- mismo registro que el mov de arriba
static void TimerMatchAt(BYTE* p, const Range& r, TextScan& s) {
    static const BYTE kAnchor[] = { 0xB8, 0xE8, 0x03, 0x00, 0x00, 0x99 };
    if (memcmp(p, kAnchor, sizeof(kAnchor)) != 0) return;
    s.timerAnchors.push_back(p);

    // idiv inmediatamente despues del cdq
    BYTE* q = p + 6;
    int rexB = 0;
    if ((q[0] & 0xF0) == 0x40) { rexB = q[0] & 1; q++; }
    if (q[0] != 0xF7 || (q[1] & 0xF8) != 0xF8) return;
    int reg = q[1] & 7;

    bool cmovl = (p[-3] == 0x0F && p[-2] == 0x4C);

    // buscar hacia atras el mov reg, imm32 al mismo registro (el mas cercano)
    for (int d = 5; d <= 56; d++) {
        BYTE* m = p - d;
        if (m < r.start) break;

        int immOff = 0;
        if ((m[0] & 0xF0) == 0x40 && (m[0] & 1) == rexB && m[1] == (BYTE)(0xB8 + reg))
            immOff = 2;
        else if (rexB == 0 && m[0] == (BYTE)(0xB8 + reg))
            immOff = 1;
        else
            continue;

        if (m + immOff + 4 > p) continue;

        int32_t cap;
        memcpy(&cap, m + immOff, 4);
        if (cap < 1 || cap > 1000) continue;

        s.timers.push_back({ p, m + immOff, cap, cmovl, d });
        break;
    }
}

// Scanner GATE
//
//   [sub rax, [reg+disp32]]   48 2B (8x) disp32      (opcional, solo desempata)
//   cmp  rax, imm8            48 83 F8 imm8
//   jcc  short                7x rel8
//   ...
//   call rel32                E8 rel32
//   test al, al               84 C0
//   jz/jnz short              74/75 rel8
//   mov  byte [reg+disp32], 1 C6 (8x) disp32 01
static void GateMatchAt(BYTE* p, TextScan& s) {
    if (p[3] == 0x22) s.gateAnchors.push_back(p);

    int8_t imm = (int8_t)p[3];
    if (imm < 1) return;
    if ((p[4] & 0xF0) != 0x70) return;

    bool matched = false;
    for (int k = 6; k <= 30 && !matched; k++) {
        BYTE* q = p + k;
        if (q[0] != 0x84 || q[1] != 0xC0) continue;
        if (q[-5] != 0xE8) continue;
        if (q[2] != 0x74 && q[2] != 0x75) continue;
        if (q[4] != 0xC6 || (q[5] & 0xC0) != 0x80) continue;
        if (q[10] != 0x01) continue;
        matched = true;
    }
    if (!matched) return;

    bool hasSub = (p[-7] == 0x48 && p[-6] == 0x2B && (p[-5] & 0xC0) == 0x80);
    s.gates.push_back({ p, (BYTE)imm, hasSub });
}

static const TextScan& GetTextScan() {
    if (g_textScan.done) return g_textScan;
    static const BYTE kPrologue[] = { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10,
                                      0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC };
    TextScan& s = g_textScan;
    for (const Range& r : GetExecRanges()) {
        if (r.size < 256) continue;
        BYTE* end = r.start + r.size - 128;   // every matcher reads < 128 bytes ahead
        for (BYTE* p = r.start + 16; p < end; p++) {
            switch (p[0]) {
                case 0xB8:
                    if (p[1] == 0xE8) TimerMatchAt(p, r, s);
                    break;
                case 0x48:
                    if (p[1] == 0x83 && p[2] == 0xF8) {
                        GateMatchAt(p, s);
                    } else if (p[1] == 0x89 && p[2] == 0x5C &&
                               memcmp(p, kPrologue, sizeof(kPrologue)) == 0) {
                        s.prologues.push_back(p);
                    } else if (p[1] == 0x8D && (p[2] & 0xC7) == 0x05 && g_planIconStr) {
                        int32_t disp;
                        memcpy(&disp, p + 3, 4);
                        if (p + 7 + disp == g_planIconStr) s.planIconRefs.push_back(p);
                    }
                    break;
                case 0x4C:
                    if (p[1] == 0x8D && (p[2] & 0xC7) == 0x05 && g_planIconStr) {
                        int32_t disp;
                        memcpy(&disp, p + 3, 4);
                        if (p + 7 + disp == g_planIconStr) s.planIconRefs.push_back(p);
                    }
                    break;
                case 0x41:
                    if (p[1] == 0xB1 && p[3] == 0x48 && p[4] == 0x8D && p[5] == 0x0D &&
                        p[10] == 0x41 && p[11] == 0xB0 && p[13] == 0xB2 && p[15] == 0xE9) {
                        s.colourInits.push_back(p);
                    }
                    break;
            }
        }
    }
    s.done = true;
    return s;
}

static std::vector<TimerCand> FindTimerCandidates(std::vector<BYTE*>* rawAnchors) {
    const TextScan& s = GetTextScan();
    if (rawAnchors) *rawAnchors = s.timerAnchors;
    return s.timers;
}

static std::vector<GateCand> FindGateCandidates(std::vector<BYTE*>* rawAnchors) {
    const TextScan& s = GetTextScan();
    if (rawAnchors) *rawAnchors = s.gateAnchors;
    return s.gates;
}

static bool IsKnownCap(int32_t v)  { return v == 30 || v == 60 || v == 70 || v == 120; }
static bool IsKnownGate(BYTE v)    { return v == 34 || v == 16 || v == 14 || v == 8; }

static bool MixerLocate() {
    std::vector<BYTE*> timerAnchors, gateAnchors;

    auto timers = FindTimerCandidates(&timerAnchors);
    auto gates  = FindGateCandidates(&gateAnchors);

    Wh_LogVerbose(L"MIXER Timer: %d anclas, %d candidatos | Gate: %d anclas(34), %d candidatos",
           (int)timerAnchors.size(), (int)timers.size(),
           (int)gateAnchors.size(), (int)gates.size());

    // --- timer ---
    if (timers.size() > 1) {
        std::vector<TimerCand> f;
        for (auto& c : timers) if (c.cmovl) f.push_back(c);
        if (!f.empty()) timers = f;
    }
    if (timers.size() > 1) {
        std::vector<TimerCand> f;
        for (auto& c : timers) if (IsKnownCap(c.cap)) f.push_back(c);
        if (!f.empty()) timers = f;
    }
    if (timers.size() > 1) {
        int best = 1 << 30;
        for (auto& c : timers) if (c.dist < best) best = c.dist;
        std::vector<TimerCand> f;
        for (auto& c : timers) if (c.dist == best) f.push_back(c);
        timers = f;
    }

    // --- gate ---
    if (gates.size() > 1) {
        std::vector<GateCand> f;
        for (auto& c : gates) if (IsKnownGate(c.value)) f.push_back(c);
        if (!f.empty()) gates = f;
    }
    if (gates.size() > 1) {
        std::vector<GateCand> f;
        for (auto& c : gates) if (c.hasSub) f.push_back(c);
        if (!f.empty()) gates = f;
    }

    if (timers.size() != 1 || gates.size() != 1) {
        Wh_Log(L"MIXER Ambiguo o no encontrado (timer=%d, gate=%d). Volcando diagnostico.",
               (int)timers.size(), (int)gates.size());

        for (size_t i = 0; i < timers.size() && i < 4; i++)
            DumpHex(L"timer-candidato (-48..+16)", timers[i].anchor - 48, 64);
        for (size_t i = 0; i < gates.size() && i < 4; i++)
            DumpHex(L"gate-candidato (-16..+48)", gates[i].cmp - 16, 64);

        if (timers.empty())
            for (size_t i = 0; i < timerAnchors.size() && i < 6; i++)
                DumpHex(L"timer-ancla (-48..+16)", timerAnchors[i] - 48, 64);
        if (gates.empty())
            for (size_t i = 0; i < gateAnchors.size() && i < 6; i++)
                DumpHex(L"gate-ancla (-16..+48)", gateAnchors[i] - 16, 64);
        return false;
    }

    TimerCand& t = timers[0];
    GateCand&  g = gates[0];

    int32_t div;
    memcpy(&div, t.anchor + 1, 4);

    g_mixer.timerCap = t.capImm;
    g_mixer.divisor  = t.anchor + 1;
    g_mixer.gate     = g.cmp + 3;
    g_mixer.origTimerCap = t.cap;
    g_mixer.origDivisor  = div;
    g_mixer.origGate     = g.value;
    g_mixer.found = true;

    // --- techos extra: mov eax, <60> / cmp r8d, eax / cmovg r8d, eax / mov eax, 1000 ---
    g_mixerExtra.clear();
    for (BYTE* a : timerAnchors) {
        if (a == t.anchor) continue;
        if (a[-12] != 0xB8) continue;
        if (a[-7] != 0x44 || a[-6] != 0x3B || a[-5] != 0xC0) continue;
        if (a[-4] != 0x44 || a[-3] != 0x0F || a[-2] != 0x4F || a[-1] != 0xC0) continue;
        int32_t v;
        memcpy(&v, a - 11, 4);
        if (v != 60) continue;
        g_mixerExtra.push_back({ a - 11, v });
    }

    Wh_Log(L"MIXER Encontrado. Original: timer=%d divisor=%d gate=%u ms | techos extra de 60: %d",
           t.cap, div, (unsigned)g.value, (int)g_mixerExtra.size());
    return true;
}

// Refresh rate of the monitor Rekordbox is on (primary monitor if the window
// does not exist yet). Returns 60 if it cannot be determined.
static int DetectRefreshHz() {
    const HWND mainHwnd = FindMainRekordboxWindow();
    const POINT origin{ 0, 0 };
    const HMONITOR monitor = mainHwnd
        ? MonitorFromWindow(mainHwnd, MONITOR_DEFAULTTOPRIMARY)
        : MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY);

    MONITORINFOEXW info{};
    info.cbSize = sizeof(info);
    const wchar_t* deviceName = GetMonitorInfoW(monitor, &info) ? info.szDevice : nullptr;

    DEVMODEW mode{};
    mode.dmSize = sizeof(mode);
    if (!EnumDisplaySettingsW(deviceName, ENUM_CURRENT_SETTINGS, &mode)) return 60;

    int hz = static_cast<int>(mode.dmDisplayFrequency);
    if (hz <= 1) return 60;   // 0 / 1 = "hardware default"
    if (hz < 30) hz = 30;
    if (hz > 240) hz = 240;
    return hz;
}

static void MixerApply() {
    if (!g_mixer.found) return;

    PCWSTR preset = Wh_GetStringSetting(L"mixerPreset");
    bool isOriginal = false;
    int32_t cap = g_mixer.origTimerCap;
    int32_t div = g_mixer.origDivisor;
    BYTE gate = g_mixer.origGate;

    if (wcscmp(preset, L"auto") == 0) {
        const int hz = DetectRefreshHz();
        int g = 1000 / hz;
        if (g < 1) g = 1;
        if (g > 127) g = 127;
        cap = hz; gate = (BYTE)g; div = 1000;
        Wh_Log(L"MIXER Preset automatico: monitor a %d Hz -> timer=%d gate=%d ms", hz, hz, g);
    }
    else if (wcscmp(preset, L"fps60") == 0)  { cap = 60;  gate = 16; div = 1000; }
    else if (wcscmp(preset, L"fps70") == 0)  { cap = 70;  gate = 14; div = 1000; }
    else if (wcscmp(preset, L"fps120") == 0) { cap = 120; gate = 8;  div = 1000; }
    else if (wcscmp(preset, L"custom") == 0) {
        int c = Wh_GetIntSetting(L"mixerCustomTimerCap");
        int gm = Wh_GetIntSetting(L"mixerCustomGateMs");
        if (c < 1) c = 1;
        if (c > 240) c = 240;
        if (gm < 1) gm = 1;
        if (gm > 127) gm = 127; // imm8 con signo
        cap = c; gate = (BYTE)gm; div = 1000;
    }
    else {
        isOriginal = true;
    }
    Wh_FreeStringSetting(preset);

    bool ok = WriteBytes(g_mixer.timerCap, &cap, 4)
           && WriteBytes(g_mixer.divisor,  &div, 4)
           && WriteBytes(g_mixer.gate,     &gate, 1);

    for (const ExtraCap& e : g_mixerExtra) {
        int32_t v = isOriginal ? e.orig : cap;
        ok = WriteBytes(e.imm, &v, 4) && ok;
    }

    if (ok) {
        Wh_Log(L"MIXER Aplicado: timer=%d divisor=%d gate=%u ms (techos extra: %d)",
               cap, div, (unsigned)gate, (int)g_mixerExtra.size());
    } else {
        Wh_Log(L"MIXER ERROR escribiendo memoria (timer=%d divisor=%d gate=%u)",
               cap, div, (unsigned)gate);
    }
}

static void MixerRestore() {
    if (!g_mixer.found) return;
    WriteBytes(g_mixer.timerCap, &g_mixer.origTimerCap, 4);
    WriteBytes(g_mixer.divisor,  &g_mixer.origDivisor, 4);
    WriteBytes(g_mixer.gate,     &g_mixer.origGate, 1);
    for (const ExtraCap& e : g_mixerExtra)
        WriteBytes(e.imm, &e.orig, 4);
    g_mixer.found = false;
    g_mixerExtra.clear();
    Wh_Log(L"MIXER Valores originales restaurados");
}

// =============================================================================
// MODULE 2: POPUP BLOCKER - Agent popup
// =============================================================================

struct AgentWindowInfo {
    HWND hwnd = nullptr;
    DWORD pid = 0;
    DWORD tid = 0;
    std::wstring className;
    std::wstring title;
    LONG_PTR style = 0;
    LONG_PTR exStyle = 0;
    HWND parent = nullptr;
    HWND owner = nullptr;
    bool visible = false;
    bool iconic = false;
    bool rectValid = false;
    RECT rect{};
};

struct AgentTargetState {
    HWND hwnd = nullptr;
    DWORD pid = 0;
    DWORD lastHideAttempt = 0;
    bool wasVisible = false;
    bool hidByUs = false;
    bool matchLogged = false;
};

static std::vector<AgentWindowInfo> g_agentPreviousWindows;
static std::vector<AgentTargetState> g_agentTargets;
static std::vector<DWORD> g_agentPids;

static bool AgentContainsPid(const std::vector<DWORD>& pids, DWORD pid) {
    return std::find(pids.begin(), pids.end(), pid) != pids.end();
}

static bool IsAgentExecutable(DWORD pid) {
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process) return false;

    wchar_t path[2048] = {};
    DWORD chars = static_cast<DWORD>(_countof(path));
    BOOL ok = QueryFullProcessImageNameW(process, 0, path, &chars);
    CloseHandle(process);
    if (!ok) return false;

    const wchar_t* baseName = wcsrchr(path, L'\\');
    baseName = baseName ? baseName + 1 : path;
    return _wcsicmp(baseName, L"RekordboxAgent.exe") == 0;
}

static std::vector<DWORD> FindAgentProcesses() {
    std::vector<DWORD> pids;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        Wh_Log(L"AGENT_ERROR CreateToolhelp32Snapshot=%lu", GetLastError());
        return pids;
    }

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, L"RekordboxAgent.exe") == 0 &&
                IsAgentExecutable(entry.th32ProcessID)) {
                pids.push_back(entry.th32ProcessID);
            }
        } while (Process32NextW(snapshot, &entry));
    }

    CloseHandle(snapshot);
    return pids;
}

static AgentWindowInfo ReadAgentWindowInfo(HWND hwnd) {
    AgentWindowInfo info{};
    info.hwnd = hwnd;
    info.tid = GetWindowThreadProcessId(hwnd, &info.pid);
    info.className = GetWindowString(hwnd, true);
    info.title = GetWindowString(hwnd, false);
    info.style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    info.exStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    info.parent = GetParent(hwnd);
    info.owner = GetWindow(hwnd, GW_OWNER);
    info.visible = IsWindowVisible(hwnd) != FALSE;
    info.iconic = IsIconic(hwnd) != FALSE;
    info.rectValid = GetWindowRect(hwnd, &info.rect) != FALSE;
    return info;
}

static bool SameAgentWindowInfo(const AgentWindowInfo& a, const AgentWindowInfo& b) {
    return a.hwnd == b.hwnd && a.pid == b.pid && a.tid == b.tid &&
        a.className == b.className && a.title == b.title &&
        a.style == b.style && a.exStyle == b.exStyle &&
        a.parent == b.parent && a.owner == b.owner &&
        a.visible == b.visible && a.iconic == b.iconic &&
        a.rectValid == b.rectValid &&
        (!a.rectValid || (a.rect.left == b.rect.left && a.rect.top == b.rect.top &&
                          a.rect.right == b.rect.right && a.rect.bottom == b.rect.bottom));
}

static void LogAgentWindow(const wchar_t* eventName, const AgentWindowInfo& w) {
    const LONG width = w.rectValid ? (w.rect.right - w.rect.left) : 0;
    const LONG height = w.rectValid ? (w.rect.bottom - w.rect.top) : 0;
    Wh_Log(L"%s hwnd=%p pid=%lu tid=%lu visible=%d enabled=%d iconic=%d "
           L"title=\"%s\" class=\"%s\" style=0x%llX exStyle=0x%llX "
           L"rect=(%ld,%ld)-(%ld,%ld) size=%ldx%ld parent=%p owner=%p",
           eventName, w.hwnd, w.pid, w.tid, w.visible ? 1 : 0,
           IsWindowEnabled(w.hwnd) ? 1 : 0, w.iconic ? 1 : 0,
           w.title.c_str(), w.className.c_str(),
           static_cast<unsigned long long>(w.style),
           static_cast<unsigned long long>(w.exStyle),
           w.rect.left, w.rect.top, w.rect.right, w.rect.bottom,
           width, height, w.parent, w.owner);
}

struct AgentEnumContext {
    const std::vector<DWORD>* pids;
    std::vector<AgentWindowInfo>* windows;
};

static BOOL CALLBACK EnumAgentWindowsProc(HWND hwnd, LPARAM lParam) {
    auto* context = reinterpret_cast<AgentEnumContext*>(lParam);
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (!pid || !AgentContainsPid(*context->pids, pid)) return TRUE;

    context->windows->push_back(ReadAgentWindowInfo(hwnd));
    return TRUE;
}

// Firma observada: Chrome_WidgetWin_1 / "rekordboxAgent" / aproximadamente 765x506.
static bool IsAgentPromotionalWindow(const AgentWindowInfo& w, const wchar_t** reason) {
    auto reject = [reason](const wchar_t* why) {
        if (reason) *reason = why;
        return false;
    };

    if (!IsWindow(w.hwnd)) return reject(L"HWND ya no existe");
    if (w.className != L"Chrome_WidgetWin_1")
        return reject(L"clase distinta de Chrome_WidgetWin_1");
    if (_wcsicmp(w.title.c_str(), L"rekordboxAgent") != 0)
        return reject(L"titulo distinto de rekordboxAgent");
    if (w.parent != nullptr || w.owner != nullptr)
        return reject(L"no es una ventana top-level sin owner");
    if ((w.style & WS_CHILD) != 0)
        return reject(L"tiene estilo WS_CHILD");
    if (!w.rectValid) return reject(L"no se pudo leer el rectangulo");

    const LONG width = w.rect.right - w.rect.left;
    const LONG height = w.rect.bottom - w.rect.top;
    const double scale = GetWindowScale(w.hwnd);
    if (!InRangeScaled(width, 600, 1100, scale) || !InRangeScaled(height, 300, 850, scale))
        return reject(L"dimensiones fuera del rango esperado");

    if (reason) *reason = nullptr;
    return true;
}

static AgentTargetState* FindOrAddAgentTarget(HWND hwnd, DWORD pid) {
    for (auto& item : g_agentTargets) {
        if (item.hwnd == hwnd && item.pid == pid) return &item;
    }

    g_agentTargets.push_back({ hwnd, pid, 0, false, false, false });
    return &g_agentTargets.back();
}

static void ScanAgentWindows() {
    std::vector<AgentWindowInfo> current;
    AgentEnumContext context{ &g_agentPids, &current };
    EnumWindows(EnumAgentWindowsProc, reinterpret_cast<LPARAM>(&context));

    for (const auto& w : current) {
        auto previous = std::find_if(g_agentPreviousWindows.begin(), g_agentPreviousWindows.end(),
            [&w](const AgentWindowInfo& old) { return old.hwnd == w.hwnd && old.pid == w.pid; });
        const bool isNew = previous == g_agentPreviousWindows.end();
        const bool changed = !isNew && !SameAgentWindowInfo(*previous, w);

        if (g_verboseLog && (isNew || changed)) {
            LogAgentWindow(isNew ? L"AGENT_WINDOW_NEW" : L"AGENT_WINDOW_CHANGED", w);
        }

        const wchar_t* reason = nullptr;
        if (IsAgentPromotionalWindow(w, &reason)) {
            AgentTargetState* state = FindOrAddAgentTarget(w.hwnd, w.pid);
            if (!state->matchLogged) {
                Wh_Log(L"AGENT_TARGET_MATCH hwnd=%p pid=%lu class=Chrome_WidgetWin_1 "
                       L"title=rekordboxAgent size=%ldx%ld scale=%d%%",
                       w.hwnd, w.pid, w.rect.right - w.rect.left, w.rect.bottom - w.rect.top,
                       static_cast<int>(GetWindowScale(w.hwnd) * 100.0 + 0.5));
                state->matchLogged = true;
            }

            if (w.visible) {
                const DWORD now = GetTickCount();
                if (!state->wasVisible) {
                    Wh_Log(L"AGENT_POPUP_VISIBLE hwnd=%p pid=%lu dryRun=%d",
                           w.hwnd, w.pid, g_dryRunAgent ? 1 : 0);
                }

                if (!g_dryRunAgent &&
                    (state->lastHideAttempt == 0 || now - state->lastHideAttempt >= 500)) {
                    state->lastHideAttempt = now;
                    const BOOL previouslyVisible = ShowWindowAsync(w.hwnd, SW_HIDE);
                    state->hidByUs = true;
                    // Retries every 500 ms while it stays visible: log only the first one.
                    if (!state->wasVisible || g_verboseLog) {
                        Wh_Log(L"AGENT_POPUP_HIDE_REQUESTED hwnd=%p pid=%lu previousVisible=%d",
                               w.hwnd, w.pid, previouslyVisible ? 1 : 0);
                    }
                }
                state->wasVisible = true;
            } else {
                if (state->wasVisible && !g_dryRunAgent) {
                    Wh_Log(L"AGENT_POPUP_HIDDEN_CONFIRMED hwnd=%p pid=%lu", w.hwnd, w.pid);
                }
                state->wasVisible = false;
            }
        } else if (w.className == L"Chrome_WidgetWin_1" && w.title == L"rekordboxAgent" &&
                   (isNew || changed)) {
            Wh_Log(L"AGENT_TARGET_REJECT hwnd=%p pid=%lu reason=%s",
                   w.hwnd, w.pid, reason ? reason : L"firma no valida");
        }
    }

    for (const auto& old : g_agentPreviousWindows) {
        auto now = std::find_if(current.begin(), current.end(),
            [&old](const AgentWindowInfo& w) { return w.hwnd == old.hwnd && w.pid == old.pid; });
        if (g_verboseLog && now == current.end()) LogAgentWindow(L"AGENT_WINDOW_REMOVED", old);
    }

    g_agentPreviousWindows.swap(current);
}

// =============================================================================
// MODULE 2: POPUP BLOCKER - Studio Plan banner
// =============================================================================

struct BannerWindowInfo {
    HWND hwnd = nullptr;
    HWND parent = nullptr;
    DWORD pid = 0;
    std::wstring className;
    std::wstring title;
    bool visible = false;
    bool rectValid = false;
    RECT rect{};
};

struct BannerTargetState {
    HWND hwnd = nullptr;
    HWND mainHwnd = nullptr;
    bool hidByUs = false;
    bool wasVisible = false;
    DWORD lastHideAttempt = 0;
    bool matchLogged = false;
};

static std::vector<BannerTargetState> g_bannerTargets;

static BannerWindowInfo ReadBannerWindowInfo(HWND hwnd) {
    BannerWindowInfo w{};
    w.hwnd = hwnd;
    GetWindowThreadProcessId(hwnd, &w.pid);
    w.parent = GetParent(hwnd);
    w.className = GetWindowString(hwnd, true);
    w.title = GetWindowString(hwnd, false);
    w.visible = IsWindowVisible(hwnd) != FALSE;
    w.rectValid = GetWindowRect(hwnd, &w.rect) != FALSE;
    return w;
}

struct MainWindowSearchContext {
    DWORD pid;
    HWND result;
};

static BOOL CALLBACK FindMainWindowProc(HWND hwnd, LPARAM lParam) {
    auto* context = reinterpret_cast<MainWindowSearchContext*>(lParam);
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid != context->pid) return TRUE;

    const std::wstring title = GetWindowString(hwnd, false);
    const std::wstring className = GetWindowString(hwnd, true);
    if (title == L"rekordbox" && StartsWith(className, L"JUCE_") && IsWindowVisible(hwnd)) {
        context->result = hwnd;
        return FALSE;
    }
    return TRUE;
}

static HWND FindMainRekordboxWindow() {
    MainWindowSearchContext context{ g_processId, nullptr };
    EnumWindows(FindMainWindowProc, reinterpret_cast<LPARAM>(&context));
    return context.result;
}

// Firma medida en el log/captura: 271x246, margen derecho 42 px e inferior 47 px.
static bool IsStudioPlanBannerCandidate(HWND hwnd, HWND mainHwnd,
                                        const BannerWindowInfo& w,
                                        const BannerWindowInfo& mainInfo,
                                        const wchar_t** reason) {
    auto reject = [reason](const wchar_t* why) {
        if (reason) *reason = why;
        return false;
    };

    if (!IsWindow(hwnd) || !IsWindow(mainHwnd)) return reject(L"HWND invalido");
    if (w.pid != g_processId) return reject(L"PID distinto");
    if (w.parent != mainHwnd) return reject(L"no es hijo directo de la ventana principal");
    if (!StartsWith(w.className, L"JUCE_")) return reject(L"clase no JUCE");
    if (w.className != mainInfo.className)
        return reject(L"clase distinta de la ventana principal");
    if (!w.title.empty()) return reject(L"el titulo no esta vacio");
    if (!w.rectValid || !mainInfo.rectValid) return reject(L"no se pudo leer el rectangulo");

    const LONG width = w.rect.right - w.rect.left;
    const LONG height = w.rect.bottom - w.rect.top;
    const LONG rightGap = mainInfo.rect.right - w.rect.right;
    const LONG bottomGap = mainInfo.rect.bottom - w.rect.bottom;

    const double scale = GetWindowScale(mainHwnd);
    if (!InRangeScaled(width, 230, 320, scale)) return reject(L"ancho fuera del rango 230-320");
    if (!InRangeScaled(height, 200, 290, scale)) return reject(L"alto fuera del rango 200-290");
    if (!InRangeScaled(rightGap, 15, 100, scale))
        return reject(L"margen derecho fuera del rango 15-100");
    if (!InRangeScaled(bottomGap, 15, 100, scale))
        return reject(L"margen inferior fuera del rango 15-100");

    if (reason) *reason = nullptr;
    return true;
}

static BannerTargetState* FindOrAddBannerTarget(HWND hwnd, HWND mainHwnd) {
    for (auto& item : g_bannerTargets) {
        if (item.hwnd == hwnd && item.mainHwnd == mainHwnd) return &item;
    }

    g_bannerTargets.push_back({ hwnd, mainHwnd, false, false, 0, false });
    return &g_bannerTargets.back();
}

struct BannerChildScanContext {
    HWND mainHwnd;
    BannerWindowInfo mainInfo;
};

static BOOL CALLBACK ScanBannerChildProc(HWND hwnd, LPARAM lParam) {
    auto* context = reinterpret_cast<BannerChildScanContext*>(lParam);

    // Solo actuar sobre hijos directos de la ventana principal.
    if (GetParent(hwnd) != context->mainHwnd) return TRUE;

    const BannerWindowInfo w = ReadBannerWindowInfo(hwnd);
    const wchar_t* reason = nullptr;
    if (!IsStudioPlanBannerCandidate(hwnd, context->mainHwnd, w,
                                     context->mainInfo, &reason)) {
        return TRUE;
    }

    BannerTargetState* state = FindOrAddBannerTarget(hwnd, context->mainHwnd);
    const LONG width = w.rect.right - w.rect.left;
    const LONG height = w.rect.bottom - w.rect.top;
    const LONG rightGap = context->mainInfo.rect.right - w.rect.right;
    const LONG bottomGap = context->mainInfo.rect.bottom - w.rect.bottom;

    if (!state->matchLogged) {
        Wh_Log(L"BANNER_TARGET_MATCH hwnd=%p parent=%p class=JUCE_* size=%ldx%ld "
               L"rightGap=%ld bottomGap=%ld visible=%d dryRun=%d scale=%d%%",
               hwnd, context->mainHwnd, width, height, rightGap, bottomGap,
               w.visible ? 1 : 0, g_dryRunBanner ? 1 : 0,
               static_cast<int>(GetWindowScale(context->mainHwnd) * 100.0 + 0.5));
        state->matchLogged = true;
    }

    if (w.visible) {
        const DWORD now = GetTickCount();
        if (!g_dryRunBanner &&
            (state->lastHideAttempt == 0 || now - state->lastHideAttempt >= 500)) {
            state->lastHideAttempt = now;
            const BOOL previouslyVisible = ShowWindowAsync(hwnd, SW_HIDE);
            state->hidByUs = true;
            Wh_Log(L"BANNER_HIDE_REQUESTED hwnd=%p previousVisible=%d",
                   hwnd, previouslyVisible ? 1 : 0);
        }
        state->wasVisible = true;
    } else {
        if (state->wasVisible && !g_dryRunBanner) {
            Wh_Log(L"BANNER_HIDDEN_CONFIRMED hwnd=%p", hwnd);
        }
        state->wasVisible = false;
    }

    return TRUE;
}

static void ScanStudioPlanBanner() {
    const HWND mainHwnd = FindMainRekordboxWindow();
    if (!mainHwnd) return;

    const BannerWindowInfo mainInfo = ReadBannerWindowInfo(mainHwnd);
    if (!mainInfo.rectValid) return;

    BannerChildScanContext context{ mainHwnd, mainInfo };
    EnumChildWindows(mainHwnd, ScanBannerChildProc, reinterpret_cast<LPARAM>(&context));
}

// =============================================================================
// MODULE 3: MONITOR PLACEMENT
// =============================================================================

struct MonitorEntry {
    HMONITOR handle = nullptr;
    RECT full{};
    RECT work{};
    bool primary = false;
    std::wstring device;   // e.g. DISPLAY2 device name reported by Windows
    std::wstring name;     // graphics adapter | monitor name
};

static std::wstring ToLowerCopy(std::wstring text) {
    for (auto& c : text) c = static_cast<wchar_t>(towlower(c));
    return text;
}

static std::wstring GetMonitorFriendlyName(const wchar_t* device) {
    std::wstring result;

    for (DWORD i = 0;; i++) {
        DISPLAY_DEVICEW adapter{};
        adapter.cb = sizeof(adapter);
        if (!EnumDisplayDevicesW(nullptr, i, &adapter, 0)) break;
        if (_wcsicmp(adapter.DeviceName, device) == 0) {
            result = adapter.DeviceString;
            break;
        }
    }

    DISPLAY_DEVICEW monitor{};
    monitor.cb = sizeof(monitor);
    if (EnumDisplayDevicesW(device, 0, &monitor, 0)) {
        if (!result.empty()) result += L" | ";
        result += monitor.DeviceString;
    }
    return result;
}

static BOOL CALLBACK MonitorEnumProc(HMONITOR handle, HDC, LPRECT, LPARAM lParam) {
    auto* list = reinterpret_cast<std::vector<MonitorEntry>*>(lParam);

    MONITORINFOEXW info{};
    info.cbSize = sizeof(info);
    if (!GetMonitorInfoW(handle, &info)) return TRUE;

    MonitorEntry entry;
    entry.handle = handle;
    entry.full = info.rcMonitor;
    entry.work = info.rcWork;
    entry.primary = (info.dwFlags & MONITORINFOF_PRIMARY) != 0;
    entry.device = info.szDevice;
    entry.name = GetMonitorFriendlyName(info.szDevice);
    list->push_back(entry);
    return TRUE;
}

// Monitors sorted by device name (DISPLAY1, DISPLAY2, ..., DISPLAY10) so the
// numbering is stable between runs.
static std::vector<MonitorEntry> ListMonitors() {
    std::vector<MonitorEntry> list;
    EnumDisplayMonitors(nullptr, nullptr, MonitorEnumProc, reinterpret_cast<LPARAM>(&list));
    std::sort(list.begin(), list.end(), [](const MonitorEntry& a, const MonitorEntry& b) {
        if (a.device.size() != b.device.size()) return a.device.size() < b.device.size();
        return a.device < b.device;
    });
    return list;
}

static void LogMonitors() {
    const auto monitors = ListMonitors();
    Wh_Log(L"MONITOR %d monitor(es) detectado(s)", static_cast<int>(monitors.size()));
    for (size_t i = 0; i < monitors.size(); i++) {
        const MonitorEntry& m = monitors[i];
        Wh_Log(L"MONITOR idx=%d device=%s primary=%d rect=(%ld,%ld)-(%ld,%ld) name=\"%s\"",
               static_cast<int>(i + 1), m.device.c_str(), m.primary ? 1 : 0,
               m.full.left, m.full.top, m.full.right, m.full.bottom, m.name.c_str());
    }
}

static bool PickTargetMonitor(MonitorEntry* out) {
    const auto monitors = ListMonitors();
    if (monitors.empty()) return false;

    switch (g_monitorMode) {
        case 1:
            for (const auto& m : monitors) {
                if (m.primary) { *out = m; return true; }
            }
            return false;

        case 2:
            for (const auto& m : monitors) {
                if (!m.primary) { *out = m; return true; }
            }
            return false;

        case 3:
            if (g_monitorIndex >= 1 && g_monitorIndex <= static_cast<int>(monitors.size())) {
                *out = monitors[static_cast<size_t>(g_monitorIndex - 1)];
                return true;
            }
            return false;

        case 4: {
            if (g_monitorName.empty()) return false;
            const std::wstring needle = ToLowerCopy(g_monitorName);
            for (const auto& m : monitors) {
                const std::wstring haystack = ToLowerCopy(m.device + L" " + m.name);
                if (haystack.find(needle) != std::wstring::npos) { *out = m; return true; }
            }
            return false;
        }

        default:
            return false;
    }
}

// Moves the window to the target monitor, keeping its normal/maximized state.
// The normal-position rectangle is centered on the target work area and clamped
// to its size; SetWindowPlacement maximizes on the monitor of that rectangle.
static bool MoveWindowToMonitor(HWND hwnd, const MonitorEntry& target) {

    WINDOWPLACEMENT placement{};
    placement.length = sizeof(placement);
    if (!GetWindowPlacement(hwnd, &placement)) return false;

    const LONG workW = target.work.right - target.work.left;
    const LONG workH = target.work.bottom - target.work.top;
    LONG w = placement.rcNormalPosition.right - placement.rcNormalPosition.left;
    LONG h = placement.rcNormalPosition.bottom - placement.rcNormalPosition.top;
    if (w > workW) w = workW;
    if (h > workH) h = workH;

    const LONG x = target.work.left + (workW - w) / 2;
    const LONG y = target.work.top + (workH - h) / 2;
    placement.rcNormalPosition = RECT{ x, y, x + w, y + h };

    return SetWindowPlacement(hwnd, &placement) != FALSE;
}

static DWORD WINAPI MonitorThread(void*) {
    Wh_LogVerbose(L"MONITOR thread iniciado modo=%d indice=%d nombre=\"%s\"",
           g_monitorMode, g_monitorIndex, g_monitorName.c_str());
    LogMonitors();

    const DWORD startTick = GetTickCount();
    DWORD foundTick = 0;
    bool waitLogged = false;

    while (WaitForSingleObject(g_stopEvent, 150) == WAIT_TIMEOUT) {
        const DWORD now = GetTickCount();
        const HWND mainHwnd = FindMainRekordboxWindow();

        if (!mainHwnd) {
            if (now - startTick > 120000) {
                Wh_Log(L"MONITOR La ventana principal no aparecio en 120 s; abandono");
                break;
            }
            continue;
        }

        if (!foundTick) {
            foundTick = now;
            Wh_Log(L"MONITOR Ventana principal detectada hwnd=%p", mainHwnd);
        }

        MonitorEntry target;
        if (PickTargetMonitor(&target)) {
            if (MonitorFromWindow(mainHwnd, MONITOR_DEFAULTTONEAREST) == target.handle) {
                Wh_Log(L"MONITOR La ventana ya esta en el monitor destino (%s)",
                       target.device.c_str());
            } else if (MoveWindowToMonitor(mainHwnd, target)) {
                Wh_Log(L"MONITOR Ventana movida a device=%s name=\"%s\"",
                       target.device.c_str(), target.name.c_str());
            } else {
                Wh_Log(L"MONITOR ERROR moviendo la ventana (GetLastError=%lu)", GetLastError());
            }
            break;
        }

        if (now - foundTick > 30000) {
            Wh_Log(L"MONITOR Monitor destino no disponible tras 30 s; no se mueve la ventana");
            break;
        }
        if (!waitLogged) {
            Wh_Log(L"MONITOR Monitor destino todavia no disponible; reintento hasta 30 s");
            waitLogged = true;
        }
    }

    Wh_LogVerbose(L"MONITOR thread detenido");
    return 0;
}

// =============================================================================
// MODULE 4: NETWORK BLOCKER (optional update blocking)
// =============================================================================

static bool g_netBlockUpdates = false;
static bool g_netLogHosts = false;
static std::vector<std::wstring> g_netPatterns;
static std::vector<std::wstring> g_netSeen;
static SRWLOCK g_netLock = SRWLOCK_INIT;

constexpr int kHostNotFound = 11001;        // WSAHOST_NOT_FOUND
constexpr DWORD kCannotConnect = 12029;     // ERROR_WINHTTP_/INTERNET_CANNOT_CONNECT

// Returns true the first time a key is seen (used to log each host once).
static bool NetFirstTime(const std::wstring& key) {
    bool first = false;
    AcquireSRWLockExclusive(&g_netLock);
    if (g_netSeen.size() < 4000 &&
        std::find(g_netSeen.begin(), g_netSeen.end(), key) == g_netSeen.end()) {
        g_netSeen.push_back(key);
        first = true;
    }
    ReleaseSRWLockExclusive(&g_netLock);
    return first;
}

// Built-in update hosts, applied only inside the updater process
// ("Upmgr rekordbox.exe"), whose only job is checking for and downloading
// updates. Found in rekordbox 7.2.20:
//   - check:    https://rekordbox.com/hidden2/rb7_release/apl/check_updater.php
//               (the only URL inside Upmgr rekordbox.exe)
//   - download: https://dl.rekordbox.com/application/hidden2/rb7_release/apl/
//               Install_rekordbox_x64_<version>.exe  (from "Upmgr rekordbox.settings")
// rekordbox.exe launches the updater with "-ua" on every start. rekordbox.exe
// itself has no update URL, and these hosts must NOT be blocked there: login,
// plan, cloud, stems models, Lighting and lyrics also use (dl.)rekordbox.com.
// RekordboxAgent.exe has no auto-updater.
static const wchar_t* const kUpdaterBlockedHosts[] = {
    L"rekordbox.com",        // rekordbox.com, dl.rekordbox.com, *.rekordbox.com
    L"pioneerdj.com",        // older Pioneer DJ update servers
    L"alphatheta.com",       // current vendor domain, in case the check moves there
};

static bool g_isUpdaterProcess = false;

static bool DetectUpdaterProcess() {
    wchar_t path[MAX_PATH * 2] = {};
    const DWORD n = GetModuleFileNameW(nullptr, path, static_cast<DWORD>(_countof(path)));
    if (n == 0 || n >= _countof(path)) return false;
    const wchar_t* name = wcsrchr(path, L'\\');
    name = name ? name + 1 : path;
    return _wcsicmp(name, L"Upmgr rekordbox.exe") == 0;
}

static void ParseBlockedHosts(PCWSTR list) {
    g_netPatterns.clear();
    std::wstring current;
    auto flush = [&]() {
        if (!current.empty()) {
            g_netPatterns.push_back(ToLowerCopy(current));
            current.clear();
        }
    };
    for (const wchar_t* c = list; c && *c; c++) {
        if (*c == L',' || *c == L';' || iswspace(*c)) flush();
        else current.push_back(*c);
    }
    flush();
}

static std::wstring WidenUtf8(const char* text) {
    if (!text || !*text) return L"";
    const int n = MultiByteToWideChar(CP_UTF8, 0, text, -1, nullptr, 0);
    if (n <= 1) return L"";
    std::wstring wide(static_cast<size_t>(n - 1), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text, -1, &wide[0], n);
    return wide;
}

static bool NetShouldBlock(const wchar_t* host, const wchar_t* api) {
    if (!host || !*host) return false;

    const std::wstring lower = ToLowerCopy(host);

    if (g_netLogHosts && NetFirstTime(L"H:" + lower)) {
        Wh_Log(L"NET host=%s via=%s", host, api);
    }

    if (!g_netBlockUpdates) return false;

    for (const std::wstring& pattern : g_netPatterns) {
        if (lower.find(pattern) != std::wstring::npos) {
            if (NetFirstTime(L"B:" + lower)) {
                Wh_Log(L"NET BLOCKED host=%s via=%s (pattern=%s)", host, api, pattern.c_str());
            }
            return true;
        }
    }
    return false;
}

// --- original function pointers ---
typedef int   (WINAPI *GetAddrInfoW_t)(PCWSTR, PCWSTR, const void*, void**);
typedef int   (WINAPI *getaddrinfo_t)(PCSTR, PCSTR, const void*, void**);
typedef int   (WINAPI *GetAddrInfoExW_t)(PCWSTR, PCWSTR, DWORD, LPGUID, const void*, void**,
                                         void*, LPVOID, void*, LPHANDLE);
typedef void* (WINAPI *gethostbyname_t)(const char*);
typedef void* (WINAPI *WinHttpConnect_t)(void*, LPCWSTR, WORD, DWORD);
typedef void* (WINAPI *InternetConnectW_t)(void*, LPCWSTR, WORD, LPCWSTR, LPCWSTR, DWORD, DWORD, DWORD_PTR);
typedef void* (WINAPI *InternetConnectA_t)(void*, LPCSTR, WORD, LPCSTR, LPCSTR, DWORD, DWORD, DWORD_PTR);

static GetAddrInfoW_t     g_origGetAddrInfoW = nullptr;
static getaddrinfo_t      g_origGetAddrInfoA = nullptr;
static GetAddrInfoExW_t   g_origGetAddrInfoExW = nullptr;
static gethostbyname_t    g_origGetHostByName = nullptr;
static WinHttpConnect_t   g_origWinHttpConnect = nullptr;
static InternetConnectW_t g_origInternetConnectW = nullptr;
static InternetConnectA_t g_origInternetConnectA = nullptr;

// --- hooks ---
static int WINAPI Hook_GetAddrInfoW(PCWSTR node, PCWSTR service, const void* hints, void** result) {
    if (NetShouldBlock(node, L"GetAddrInfoW")) {
        if (result) *result = nullptr;
        SetLastError(kHostNotFound);
        return kHostNotFound;
    }
    return g_origGetAddrInfoW(node, service, hints, result);
}

static int WINAPI Hook_GetAddrInfoA(PCSTR node, PCSTR service, const void* hints, void** result) {
    if (NetShouldBlock(WidenUtf8(node).c_str(), L"getaddrinfo")) {
        if (result) *result = nullptr;
        SetLastError(kHostNotFound);
        return kHostNotFound;
    }
    return g_origGetAddrInfoA(node, service, hints, result);
}

static int WINAPI Hook_GetAddrInfoExW(PCWSTR name, PCWSTR service, DWORD ns, LPGUID nsId,
                                      const void* hints, void** result, void* timeout,
                                      LPVOID overlapped, void* completion, LPHANDLE handle) {
    if (NetShouldBlock(name, L"GetAddrInfoExW")) {
        if (result) *result = nullptr;
        SetLastError(kHostNotFound);
        return kHostNotFound;
    }
    return g_origGetAddrInfoExW(name, service, ns, nsId, hints, result, timeout,
                                overlapped, completion, handle);
}

static void* WINAPI Hook_GetHostByName(const char* name) {
    if (NetShouldBlock(WidenUtf8(name).c_str(), L"gethostbyname")) {
        SetLastError(kHostNotFound);
        return nullptr;
    }
    return g_origGetHostByName(name);
}

static void* WINAPI Hook_WinHttpConnect(void* session, LPCWSTR server, WORD port, DWORD reserved) {
    if (NetShouldBlock(server, L"WinHttpConnect")) {
        SetLastError(kCannotConnect);
        return nullptr;
    }
    return g_origWinHttpConnect(session, server, port, reserved);
}

static void* WINAPI Hook_InternetConnectW(void* internet, LPCWSTR server, WORD port, LPCWSTR user,
                                          LPCWSTR pass, DWORD service, DWORD flags, DWORD_PTR ctx) {
    if (NetShouldBlock(server, L"InternetConnectW")) {
        SetLastError(kCannotConnect);
        return nullptr;
    }
    return g_origInternetConnectW(internet, server, port, user, pass, service, flags, ctx);
}

static void* WINAPI Hook_InternetConnectA(void* internet, LPCSTR server, WORD port, LPCSTR user,
                                          LPCSTR pass, DWORD service, DWORD flags, DWORD_PTR ctx) {
    if (NetShouldBlock(WidenUtf8(server).c_str(), L"InternetConnectA")) {
        SetLastError(kCannotConnect);
        return nullptr;
    }
    return g_origInternetConnectA(internet, server, port, user, pass, service, flags, ctx);
}

static void InstallNetworkHooks() {
    struct Target {
        const wchar_t* dll;
        const char*    name;
        void*          hook;
        void**         original;
    };

    const Target targets[] = {
        { L"ws2_32.dll",  "GetAddrInfoW",    reinterpret_cast<void*>(&Hook_GetAddrInfoW),
          reinterpret_cast<void**>(&g_origGetAddrInfoW) },
        { L"ws2_32.dll",  "getaddrinfo",     reinterpret_cast<void*>(&Hook_GetAddrInfoA),
          reinterpret_cast<void**>(&g_origGetAddrInfoA) },
        { L"ws2_32.dll",  "GetAddrInfoExW",  reinterpret_cast<void*>(&Hook_GetAddrInfoExW),
          reinterpret_cast<void**>(&g_origGetAddrInfoExW) },
        { L"ws2_32.dll",  "gethostbyname",   reinterpret_cast<void*>(&Hook_GetHostByName),
          reinterpret_cast<void**>(&g_origGetHostByName) },
        { L"winhttp.dll", "WinHttpConnect",  reinterpret_cast<void*>(&Hook_WinHttpConnect),
          reinterpret_cast<void**>(&g_origWinHttpConnect) },
        { L"wininet.dll", "InternetConnectW", reinterpret_cast<void*>(&Hook_InternetConnectW),
          reinterpret_cast<void**>(&g_origInternetConnectW) },
        { L"wininet.dll", "InternetConnectA", reinterpret_cast<void*>(&Hook_InternetConnectA),
          reinterpret_cast<void**>(&g_origInternetConnectA) },
    };

    int installed = 0;
    for (const Target& t : targets) {
        HMODULE module = LoadLibraryExW(t.dll, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        void* function = module ? reinterpret_cast<void*>(GetProcAddress(module, t.name)) : nullptr;
        if (!function) {
            Wh_Log(L"NET No se pudo resolver %S en %s", t.name, t.dll);
            continue;
        }
        if (Wh_SetFunctionHook(function, t.hook, t.original)) {
            installed++;
        } else {
            Wh_Log(L"NET No se pudo enganchar %S", t.name);
        }
    }

    Wh_LogVerbose(L"NET %d/%d hooks instalados | bloqueo=%d registro=%d patrones=%d",
           installed, static_cast<int>(sizeof(targets) / sizeof(targets[0])),
           g_netBlockUpdates ? 1 : 0, g_netLogHosts ? 1 : 0,
           static_cast<int>(g_netPatterns.size()));
}

// --- Skip the startup update check -------------------------------------------
// rekordbox 7.2.20 starts the updater from one helper (juce::File::startAsProcess,
// i.e. ShellExecuteExW) with two argument sets:
//   "-ua"  automatic check at startup        -> skipped
//   "-u"   Help > Update Manager (manual)    -> left alone
// The caller ignores the return value, so reporting success is enough.
// CreateProcessW / ShellExecuteW are covered too in case a build switches API.

static bool g_skipUpdateCheck = false;

static bool EndsWithNoCase(const std::wstring& text, const wchar_t* suffix) {
    const size_t n = wcslen(suffix);
    return text.size() >= n && _wcsicmp(text.c_str() + text.size() - n, suffix) == 0;
}

// True if `args` contains the standalone token "-ua" (quotes ignored).
static bool HasAutoUpdateArg(const wchar_t* args) {
    if (!args) return false;
    const wchar_t* p = args;
    while (*p) {
        while (*p == L' ' || *p == L'\t' || *p == L'"') p++;
        const wchar_t* start = p;
        while (*p && *p != L' ' && *p != L'\t' && *p != L'"') p++;
        if (p - start == 3 && _wcsnicmp(start, L"-ua", 3) == 0) return true;
    }
    return false;
}

static bool IsAutoUpdaterLaunch(const wchar_t* file, const wchar_t* args) {
    if (!g_skipUpdateCheck || !file) return false;
    std::wstring f = file;
    while (!f.empty() && (f.back() == L'"' || f.back() == L' ')) f.pop_back();
    return EndsWithNoCase(f, L"Upmgr rekordbox.exe") && HasAutoUpdateArg(args);
}

static void LogSkippedUpdater(const wchar_t* api) {
    Wh_Log(L"UPDATE Chequeo de actualizacion al iniciar omitido (Upmgr rekordbox.exe -ua via %s)", api);
}

typedef BOOL (WINAPI *ShellExecuteExW_t)(SHELLEXECUTEINFOW*);
typedef HINSTANCE (WINAPI *ShellExecuteW_t)(HWND, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, INT);
typedef BOOL (WINAPI *CreateProcessW_t)(LPCWSTR, LPWSTR, LPSECURITY_ATTRIBUTES, LPSECURITY_ATTRIBUTES,
                                        BOOL, DWORD, LPVOID, LPCWSTR, LPSTARTUPINFOW,
                                        LPPROCESS_INFORMATION);
static ShellExecuteExW_t g_origShellExecuteExW = nullptr;
static ShellExecuteW_t   g_origShellExecuteW = nullptr;
static CreateProcessW_t  g_origCreateProcessW = nullptr;

static BOOL WINAPI Hook_ShellExecuteExW(SHELLEXECUTEINFOW* info) {
    if (info && IsAutoUpdaterLaunch(info->lpFile, info->lpParameters)) {
        LogSkippedUpdater(L"ShellExecuteExW");
        info->hInstApp = reinterpret_cast<HINSTANCE>(static_cast<INT_PTR>(42));
        if (info->fMask & SEE_MASK_NOCLOSEPROCESS) info->hProcess = nullptr;
        SetLastError(ERROR_SUCCESS);
        return TRUE;
    }
    return g_origShellExecuteExW(info);
}

static HINSTANCE WINAPI Hook_ShellExecuteW(HWND hwnd, LPCWSTR op, LPCWSTR file, LPCWSTR params,
                                           LPCWSTR dir, INT show) {
    if (IsAutoUpdaterLaunch(file, params)) {
        LogSkippedUpdater(L"ShellExecuteW");
        return reinterpret_cast<HINSTANCE>(static_cast<INT_PTR>(42));
    }
    return g_origShellExecuteW(hwnd, op, file, params, dir, show);
}

static BOOL WINAPI Hook_CreateProcessW(LPCWSTR app, LPWSTR cmd, LPSECURITY_ATTRIBUTES pa,
                                       LPSECURITY_ATTRIBUTES ta, BOOL inherit, DWORD flags,
                                       LPVOID env, LPCWSTR dir, LPSTARTUPINFOW si,
                                       LPPROCESS_INFORMATION pi) {
    if (g_skipUpdateCheck && cmd && HasAutoUpdateArg(cmd)) {
        std::wstring lower = ToLowerCopy(cmd);
        if (lower.find(L"upmgr rekordbox.exe") != std::wstring::npos) {
            LogSkippedUpdater(L"CreateProcessW");
            SetLastError(ERROR_FILE_NOT_FOUND);
            return FALSE;
        }
    }
    return g_origCreateProcessW(app, cmd, pa, ta, inherit, flags, env, dir, si, pi);
}

static void InstallUpdaterLaunchHooks() {
    struct Target { const wchar_t* dll; const char* name; void* hook; void** original; };
    const Target targets[] = {
        { L"shell32.dll",    "ShellExecuteExW", reinterpret_cast<void*>(&Hook_ShellExecuteExW),
          reinterpret_cast<void**>(&g_origShellExecuteExW) },
        { L"shell32.dll",    "ShellExecuteW",   reinterpret_cast<void*>(&Hook_ShellExecuteW),
          reinterpret_cast<void**>(&g_origShellExecuteW) },
        { L"kernelbase.dll", "CreateProcessW",  reinterpret_cast<void*>(&Hook_CreateProcessW),
          reinterpret_cast<void**>(&g_origCreateProcessW) },
    };
    int installed = 0;
    for (const Target& t : targets) {
        HMODULE module = LoadLibraryExW(t.dll, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        void* function = module ? reinterpret_cast<void*>(GetProcAddress(module, t.name)) : nullptr;
        if (function && Wh_SetFunctionHook(function, t.hook, t.original)) installed++;
        else Wh_Log(L"UPDATE No se pudo enganchar %S", t.name);
    }
    Wh_LogVerbose(L"UPDATE %d/3 hooks listos para omitir el chequeo al iniciar", installed);
}

// =============================================================================
// MODULE 5: THEME SYNC (light/dark follows Windows)
// =============================================================================
//
// Measured with Procmon on rekordbox 7.2.20:
//   - The theme lives in %APPDATA%\Pioneer\rekordbox6\rekordbox3.settings
//     (JUCE PropertiesFile XML) as <VALUE name="ColorThemeMode" val="N"/>.
//   - val="0" is NOT valid: rekordbox throws std::out_of_range at startup and
//     crashes (confirmed with two crash dumps, v1.4.0). Only values observed
//     in a file saved by Rekordbox itself may be written.
//   - rekordbox.exe reads the file ~330 ms after process start; Windhawk loads
//     the mod ~160 ms after start, so it can patch the file first.

// Values of ColorThemeMode, both confirmed from files saved by Rekordbox 7.2.20.
// Any other value is refused (never written, and left alone if found).
static const int kRbThemeDark  = 1;    // confirmed: val="1" shows the dark theme
static const int kRbThemeLight = 2;    // confirmed: saved by Rekordbox when switching to light

static int g_themeMode = 0;   // 0 off, 1 follow Windows, 2 dark, 3 light

// Mod init later than this (process uptime) means Rekordbox has probably
// already read its settings: do not touch the file in that case.
static const ULONGLONG kThemeMaxUptimeMs = 3000;

static const wchar_t kPersonalizeKey[] =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";

// Windows "default app mode". Missing value = light (Windows default).
static bool WindowsAppsUseLightTheme() {
    DWORD value = 1;
    DWORD size = sizeof(value);
    if (RegGetValueW(HKEY_CURRENT_USER, kPersonalizeKey, L"AppsUseLightTheme",
                     RRF_RT_REG_DWORD, nullptr, &value, &size) != ERROR_SUCCESS) {
        return true;
    }
    return value != 0;
}

static ULONGLONG GetProcessUptimeMs() {
    FILETIME creation{}, exitTime{}, kernel{}, user{};
    if (!GetProcessTimes(GetCurrentProcess(), &creation, &exitTime, &kernel, &user)) return 0;
    FILETIME now{};
    GetSystemTimeAsFileTime(&now);
    ULARGE_INTEGER a, b;
    a.LowPart = creation.dwLowDateTime; a.HighPart = creation.dwHighDateTime;
    b.LowPart = now.dwLowDateTime;      b.HighPart = now.dwHighDateTime;
    if (b.QuadPart <= a.QuadPart) return 0;
    return (b.QuadPart - a.QuadPart) / 10000ULL;
}

static std::wstring GetRekordboxSettingsPath() {
    wchar_t buffer[MAX_PATH * 2] = {};
    const DWORD n = ExpandEnvironmentStringsW(
        L"%APPDATA%\\Pioneer\\rekordbox6\\rekordbox3.settings",
        buffer, static_cast<DWORD>(_countof(buffer)));
    if (n == 0 || n > _countof(buffer) || wcschr(buffer, L'%')) return L"";
    return buffer;
}

static bool ReadWholeFile(const std::wstring& path, std::string* out) {
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ,
                              FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;

    LARGE_INTEGER size{};
    bool ok = GetFileSizeEx(file, &size) != FALSE &&
              size.QuadPart > 0 && size.QuadPart < 16 * 1024 * 1024;
    if (ok) {
        out->assign(static_cast<size_t>(size.QuadPart), '\0');
        DWORD read = 0;
        ok = ReadFile(file, &(*out)[0], static_cast<DWORD>(size.QuadPart), &read, nullptr) &&
             read == static_cast<DWORD>(size.QuadPart);
    }
    CloseHandle(file);
    return ok;
}

// Writes next to the target and swaps it in. ReplaceFileW keeps the original
// creation time, attributes and ACL; MoveFileExW is the fallback.
static bool ReplaceFileContents(const std::wstring& path, const std::string& data) {
    const std::wstring temp = path + L".rbu_theme.tmp";
    HANDLE file = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        Wh_Log(L"THEME ERROR creando el temporal (GetLastError=%lu)", GetLastError());
        return false;
    }

    DWORD written = 0;
    bool ok = WriteFile(file, data.data(), static_cast<DWORD>(data.size()), &written, nullptr) &&
              written == static_cast<DWORD>(data.size()) &&
              FlushFileBuffers(file);
    DWORD error = ok ? 0 : GetLastError();
    CloseHandle(file);

    if (ok) {
        ok = ReplaceFileW(path.c_str(), temp.c_str(), nullptr,
                          REPLACEFILE_IGNORE_MERGE_ERRORS | REPLACEFILE_IGNORE_ACL_ERRORS,
                          nullptr, nullptr) != FALSE;
        if (!ok) {
            ok = MoveFileExW(temp.c_str(), path.c_str(),
                             MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
        }
        if (!ok) error = GetLastError();
    }

    if (!ok) {
        DeleteFileW(temp.c_str());
        Wh_Log(L"THEME ERROR escribiendo rekordbox3.settings (GetLastError=%lu)", error);
    }
    return ok;
}

// Sets ColorThemeMode inside the JUCE PropertiesFile XML.
// desired must be a confirmed value (kRbThemeLight / kRbThemeDark, 1-9).
// *previous: old value, -1 if the key did not exist, -2 if it was not one of
// the confirmed values (or the XML looks wrong). Returns true when modified.
static bool IsConfirmedThemeValue(int v) {
    return v >= 1 && v <= 9 && (v == kRbThemeLight || v == kRbThemeDark);
}

static bool PatchColorThemeMode(std::string* xml, int desired, int* previous) {
    static const char kName[] = "name=\"ColorThemeMode\"";
    static const char kVal[] = "val=\"";
    *previous = -1;
    if (!IsConfirmedThemeValue(desired)) {
        *previous = -2;
        return false;
    }
    const char digit = static_cast<char>('0' + desired);

    const size_t namePos = xml->find(kName);
    if (namePos != std::string::npos) {
        const size_t tagStart = xml->rfind('<', namePos);
        const size_t tagEnd = xml->find('>', namePos);
        if (tagStart == std::string::npos || tagEnd == std::string::npos) {
            *previous = -2;
            return false;
        }

        size_t valPos = xml->find(kVal, tagStart);
        if (valPos == std::string::npos || valPos > tagEnd) {
            *previous = -2;
            return false;
        }
        valPos += sizeof(kVal) - 1;
        const size_t valEnd = xml->find('"', valPos);
        if (valEnd == std::string::npos || valEnd > tagEnd) {
            *previous = -2;
            return false;
        }

        if (valEnd - valPos != 1 || !IsConfirmedThemeValue((*xml)[valPos] - '0')) {
            *previous = -2;   // unknown value: leave it alone
            return false;
        }

        *previous = (*xml)[valPos] - '0';
        if ((*xml)[valPos] == digit) return false;
        (*xml)[valPos] = digit;
        return true;
    }

    // Key missing (fresh install or never changed): add it before </PROPERTIES>.
    const size_t closePos = xml->rfind("</PROPERTIES>");
    if (closePos == std::string::npos) {
        *previous = -2;
        return false;
    }
    const char* eol = xml->find("\r\n") != std::string::npos ? "\r\n" : "\n";
    std::string line = "  <VALUE name=\"ColorThemeMode\" val=\"";
    line += digit;
    line += "\"/>";
    line += eol;
    xml->insert(closePos, line);
    return true;
}

// -----------------------------------------------------------------------------
// Live switching (Windows theme changes while Rekordbox is running)
// -----------------------------------------------------------------------------
//
// Reverse-engineered on rekordbox 7.2.20 (static analysis, no symbols):
//   - MainComponent::applyColorTheme(int mode, bool dontSave) is the routine
//     that switches the theme in place: it updates the LookAndFeel colours,
//     stores ColorThemeMode (unless dontSave), refreshes the "rekordbox"
//     windows and the browser. The Preferences command handler inlines the
//     very same code. It is located with a unique byte pattern.
//   - MainComponent derives from juce::MultiTimer; timer 0 runs every 1000 ms
//     on the JUCE message thread. Its timerCallback is found through RTTI
//     (MainComponent -> MultiTimer base -> vtable slot 1) and hooked: it gives
//     the MainComponent pointer (this - MultiTimer offset) and a safe place
//     (the UI thread) to call applyColorTheme.
//   - A worker thread watches HKCU\...\Themes\Personalize and queues the new
//     value; the hook applies it on the next tick (<= ~1 s).
// If anything is not found (other Rekordbox build), live switching stays off
// and only the startup sync is used.

typedef void (*MultiTimerCallback_t)(void* self, int timerId);
typedef void (*ApplyColorTheme_t)(void* mainComponent, int mode, bool dontSave);

static MultiTimerCallback_t g_origMainTimerCallback = nullptr;
static ApplyColorTheme_t g_applyColorTheme = nullptr;
static ptrdiff_t g_multiTimerOffset = 0;
static bool g_liveThemeAvailable = false;
static volatile LONG g_pendingTheme = 0;   // ColorThemeMode to apply, 0 = none
static HANDLE g_themeThread = nullptr;

struct ImageSection {
    BYTE* start = nullptr;
    size_t size = 0;
};

static BYTE* GetImageBase() {
    return reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
}

static bool GetImageSection(const char* name, ImageSection* out) {
    BYTE* base = GetImageBase();
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return false;
    auto* sec = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; i++, sec++) {
        char secName[9] = {};
        memcpy(secName, sec->Name, 8);
        if (strcmp(secName, name) == 0) {
            out->start = base + sec->VirtualAddress;
            out->size = sec->Misc.VirtualSize;
            return true;
        }
    }
    return false;
}

static DWORD GetImageSize() {
    BYTE* base = GetImageBase();
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(
        base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    return nt->OptionalHeader.SizeOfImage;
}

static bool InSection(const ImageSection& s, const void* p, size_t n) {
    const BYTE* b = static_cast<const BYTE*>(p);
    return b >= s.start && b + n <= s.start + s.size;
}

// MSVC RTTI: MainComponent -> CompleteObjectLocator of its juce::MultiTimer
// base -> vtable -> slot 1 (MultiTimer::timerCallback(int)).
static void* FindMainComponentTimerCallback(ptrdiff_t* multiTimerOffset) {
    BYTE* base = GetImageBase();
    const DWORD imageSize = GetImageSize();
    ImageSection data, rdata, text;
    if (!GetImageSection(".data", &data) || !GetImageSection(".rdata", &rdata) ||
        !GetImageSection(".text", &text)) {
        return nullptr;
    }

    static const char kMainName[] = ".?AVMainComponent@@";
    static const char kTimerName[] = ".?AVMultiTimer@juce@@";

    // TypeDescriptor: { pVFTable, spare, name[] } lives in .data.
    BYTE* nameHit = nullptr;
    for (BYTE* p = data.start + 16; p + sizeof(kMainName) <= data.start + data.size; p++) {
        if (*p == '.' && memcmp(p, kMainName, sizeof(kMainName)) == 0) { nameHit = p; break; }
    }
    if (!nameHit) return nullptr;
    const DWORD tdRva = static_cast<DWORD>(nameHit - 16 - base);

    // CompleteObjectLocator (x64): sig=1, offset, cdOffset, pTypeDescriptor,
    // pClassDescriptor, pSelf (all RVAs).
    struct Col { DWORD sig, offset, cdOffset, pTypeDescriptor, pClassDescriptor, pSelf; };
    std::vector<const Col*> cols;
    for (BYTE* p = rdata.start; p + sizeof(Col) <= rdata.start + rdata.size; p += 4) {
        const Col* c = reinterpret_cast<const Col*>(p);
        if (c->sig == 1 && c->pTypeDescriptor == tdRva &&
            c->pSelf == static_cast<DWORD>(p - base)) {
            cols.push_back(c);
        }
    }
    if (cols.empty()) return nullptr;

    // ClassHierarchyDescriptor: sig, attributes, numBaseClasses, pBaseClassArray.
    const DWORD chdRva = cols[0]->pClassDescriptor;
    if (chdRva + 16 > imageSize) return nullptr;
    const DWORD* chd = reinterpret_cast<const DWORD*>(base + chdRva);
    const DWORD numBases = chd[2];
    const DWORD bcaRva = chd[3];
    if (numBases == 0 || numBases > 256 || bcaRva + numBases * 4 > imageSize) return nullptr;

    int timerDisp = -1;
    const DWORD* bca = reinterpret_cast<const DWORD*>(base + bcaRva);
    for (DWORD i = 0; i < numBases; i++) {
        // BaseClassDescriptor: pTypeDescriptor, numContainedBases, mdisp, pdisp, vdisp, ...
        if (bca[i] + 20 > imageSize) return nullptr;
        const DWORD* bcd = reinterpret_cast<const DWORD*>(base + bca[i]);
        if (bcd[0] + 16 + sizeof(kTimerName) > imageSize) continue;
        const char* name = reinterpret_cast<const char*>(base + bcd[0] + 16);
        if (memcmp(name, kTimerName, sizeof(kTimerName)) == 0) {
            if (static_cast<int>(bcd[3]) != -1) return nullptr;   // virtual base: not expected
            timerDisp = static_cast<int>(bcd[2]);
            break;
        }
    }
    if (timerDisp <= 0) return nullptr;

    const Col* timerCol = nullptr;
    for (const Col* c : cols) {
        if (static_cast<int>(c->offset) == timerDisp) { timerCol = c; break; }
    }
    if (!timerCol) return nullptr;

    // The vtable follows the pointer to its COL in .rdata.
    const ULONG_PTR colVa = reinterpret_cast<ULONG_PTR>(timerCol);
    for (BYTE* p = rdata.start; p + 16 <= rdata.start + rdata.size; p += 8) {
        if (*reinterpret_cast<const ULONG_PTR*>(p) != colVa) continue;
        void* const* vtable = reinterpret_cast<void* const*>(p + 8);
        void* fn = vtable[1];
        if (!InSection(text, fn, 1)) return nullptr;
        *multiTimerOffset = timerDisp;
        return fn;
    }
    return nullptr;
}

// MainComponent::applyColorTheme(int mode, bool dontSave). "??" = wildcard
// (call targets, RIP-relative data and member offsets).
static void* FindApplyColorTheme() {
    static const char kPattern[] =
        "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 48 83 EC 30 "
        "41 0F B6 F8 "            // movzx edi, r8b      (dontSave)
        "8B DA "                  // mov ebx, edx        (mode)
        "48 8B E9 "               // mov rbp, rcx        (this)
        "E8 ?? ?? ?? ?? 48 8B C8 8B D3 E8 ?? ?? ?? ?? "
        "83 EB 01 74 ?? 83 FB 01 75 ?? "      // switch (mode) { case 1 / case 2 }
        "44 8B 05 ?? ?? ?? ?? "
        "BA 81 02 00 01 "         // mov edx, 0x1000281  (Label::textColourId)
        "48 8B 8D ?? ?? ?? ?? E8 ?? ?? ?? ?? "
        "48 8B 8D ?? ?? ?? ?? E8";

    std::vector<int> pattern;   // -1 = wildcard
    for (const char* p = kPattern; *p;) {
        if (*p == ' ') { p++; continue; }
        if (p[0] == '?' && p[1] == '?') { pattern.push_back(-1); p += 2; continue; }
        pattern.push_back(static_cast<int>(strtoul(std::string(p, 2).c_str(), nullptr, 16)));
        p += 2;
    }

    ImageSection text;
    if (!GetImageSection(".text", &text) || text.size < pattern.size()) return nullptr;

    void* found = nullptr;
    int hits = 0;
    BYTE* end = text.start + text.size - pattern.size();
    for (BYTE* p : GetTextScan().prologues) {   // the pattern starts with that prologue
        if (p < text.start || p > end) continue;
        size_t i = 0;
        for (; i < pattern.size(); i++) {
            if (pattern[i] >= 0 && p[i] != static_cast<BYTE>(pattern[i])) break;
        }
        if (i == pattern.size()) {
            found = p;
            if (++hits > 1) return nullptr;   // must be unique
        }
    }
    if (!found) return nullptr;

    // Both "mov rcx, [rbp+disp32]" must read the same member (the clock label).
    BYTE* b = static_cast<BYTE*>(found);
    int32_t d1, d2;
    memcpy(&d1, b + 69, 4);
    memcpy(&d2, b + 81, 4);
    if (d1 != d2 || d1 <= 0 || d1 > 0x10000) return nullptr;
    return found;
}

// Value currently stored in rekordbox3.settings (Rekordbox saves it as soon as
// the theme changes). 0 if unknown.
static int ReadStoredThemeValue() {
    const std::wstring path = GetRekordboxSettingsPath();
    std::string xml;
    if (path.empty() || !ReadWholeFile(path, &xml)) return 0;
    int previous = -1;
    std::string copy = xml;
    PatchColorThemeMode(&copy, kRbThemeDark, &previous);
    return previous > 0 ? previous : 0;
}

static int DesiredThemeValue(bool* windowsLightOut) {
    const bool windowsLight = WindowsAppsUseLightTheme();
    if (windowsLightOut) *windowsLightOut = windowsLight;
    bool wantLight = true;
    switch (g_themeMode) {
        case 1: wantLight = windowsLight; break;
        case 2: wantLight = false; break;
        case 3: wantLight = true; break;
        default: return 0;
    }
    return wantLight ? kRbThemeLight : kRbThemeDark;
}

// Queues a live switch if Rekordbox is not already on that theme.
static void QueueLiveTheme(int desired, const wchar_t* why) {
    if (!g_liveThemeAvailable || !IsConfirmedThemeValue(desired)) return;
    const int stored = ReadStoredThemeValue();
    if (stored == desired) {
        Wh_Log(L"THEME_LIVE %s: Rekordbox ya esta en %d; nada que hacer", why, desired);
        return;
    }
    InterlockedExchange(&g_pendingTheme, desired);
    Wh_Log(L"THEME_LIVE %s: cambio en cola %d -> %d", why, stored, desired);
}

// -----------------------------------------------------------------------------
// Accent color (Rekordbox blue #1473EB -> Windows accent / custom color)
// -----------------------------------------------------------------------------
//
// Reverse-engineered on rekordbox 7.2.20:
//   - SetPalette(LookAndFeel*, int mode) copies a table of 308 entries
//     { juce colourId, darkARGB, lightARGB } (in .data, filled by a static
//     initializer) into the LookAndFeel. Every theme change goes through it
//     (startup, Preferences, applyColorTheme). The only blue in that table is
//     0xFF1473EB (29 values: 11 in the dark column, 18 in the light one).
//   - The icons in skins\*.svg use that blue (fill="#1473EB") plus a few
//     other UI blues, some written as rgb(0, 125, 225) (kSvgAccentBlues). They are read once at startup with CreateFileW +
//     ReadFile, so a same-length text replacement while reading recolors them.
// PNG images and colours hard-coded in drawing code are not covered.

static const DWORD kRbAccentArgb = 0xFF1473EB;

static int g_accentMode = 0;            // 0 off, 1 Windows accent, 2 custom
static int g_accentShade = 0;           // 0 exact accent, 1 adaptive (lighter on dark)
static DWORD g_accentCustom = kRbAccentArgb;
static volatile LONG g_accentDark = static_cast<LONG>(kRbAccentArgb);   // ARGB for dark theme
static volatile LONG g_accentLight = static_cast<LONG>(kRbAccentArgb);  // ARGB for light theme
static volatile LONG g_pendingAccent = 0;
static volatile LONG g_lastPaletteMode = 0;

typedef void (*SetPalette_t)(void* lookAndFeel, int mode);
static SetPalette_t g_origSetPalette = nullptr;
static DWORD* g_paletteTable = nullptr;     // { id, dark, light } * g_paletteCount
static int g_paletteCount = 0;
static std::vector<DWORD> g_paletteOriginal;
static bool g_paletteUsable = false;
static bool g_paletteChecked = false;

static const wchar_t kAccentKey[] =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Accent";

static DWORD RgbToArgb(BYTE r, BYTE g, BYTE b) {
    return 0xFF000000u | (static_cast<DWORD>(r) << 16) | (static_cast<DWORD>(g) << 8) | b;
}

// Parses "#RRGGBB" / "RRGGBB". Returns false on anything else.
static bool ParseHexColor(const wchar_t* text, DWORD* argb) {
    if (!text) return false;
    while (*text == L' ') text++;
    if (*text == L'#') text++;
    if (wcslen(text) < 6) return false;
    for (int i = 0; i < 6; i++) if (!iswxdigit(text[i])) return false;
    if (text[6] != 0 && text[6] != L' ') return false;
    const DWORD rgb = static_cast<DWORD>(wcstoul(std::wstring(text, 6).c_str(), nullptr, 16));
    *argb = 0xFF000000u | rgb;
    return true;
}

// Windows accent shades from Explorer\Accent\AccentPalette (8 x RGBA):
// 0 Light3, 1 Light2, 2 Light1, 3 Accent, 4 Dark1, 5 Dark2, 6 Dark3.
// Falls back to DWM\AccentColor (0xAABBGGRR) for the base accent.
static bool ReadWindowsAccent(int shadeIndex, DWORD* argb) {
    BYTE palette[32] = {};
    DWORD size = sizeof(palette);
    if (RegGetValueW(HKEY_CURRENT_USER, kAccentKey, L"AccentPalette", RRF_RT_REG_BINARY,
                     nullptr, palette, &size) == ERROR_SUCCESS && size >= 28) {
        const BYTE* c = palette + shadeIndex * 4;
        *argb = RgbToArgb(c[0], c[1], c[2]);
        return true;
    }
    DWORD abgr = 0;
    size = sizeof(abgr);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\DWM", L"AccentColor",
                     RRF_RT_REG_DWORD, nullptr, &abgr, &size) == ERROR_SUCCESS) {
        *argb = RgbToArgb(abgr & 0xFF, (abgr >> 8) & 0xFF, (abgr >> 16) & 0xFF);
        return true;
    }
    return false;
}

// Recomputes g_accentDark / g_accentLight. Returns true if they changed.
static bool RefreshAccentColors() {
    DWORD dark = kRbAccentArgb, light = kRbAccentArgb;
    if (g_accentMode == 2) {
        dark = light = g_accentCustom;
    } else if (g_accentMode == 1) {
        DWORD base = 0;
        if (!ReadWindowsAccent(3, &base)) {
            Wh_Log(L"ACCENT No se pudo leer el color de enfasis de Windows; queda el azul original");
            return false;
        }
        dark = light = base;
        if (g_accentShade == 1) {
            ReadWindowsAccent(2, &dark);    // Light1 on dark backgrounds
            ReadWindowsAccent(4, &light);   // Dark1 on light backgrounds
        }
    }
    const LONG oldDark = InterlockedExchange(&g_accentDark, static_cast<LONG>(dark));
    const LONG oldLight = InterlockedExchange(&g_accentLight, static_cast<LONG>(light));
    return oldDark != static_cast<LONG>(dark) || oldLight != static_cast<LONG>(light);
}

// Writes the accent into the palette table (called on the UI thread right
// before Rekordbox copies it into the LookAndFeel). The first call snapshots
// the original table and checks that it still looks like 7.2.20's.
static void PatchPaletteTable() {
    if (!g_paletteTable || g_paletteCount <= 0) return;
    if (!g_paletteChecked) {
        g_paletteChecked = true;
        g_paletteOriginal.assign(g_paletteTable, g_paletteTable + g_paletteCount * 3);
        int hits = 0;
        for (int i = 0; i < g_paletteCount; i++) {
            if (g_paletteOriginal[i * 3 + 1] == kRbAccentArgb) hits++;
            if (g_paletteOriginal[i * 3 + 2] == kRbAccentArgb) hits++;
        }
        g_paletteUsable = hits > 0;
        Wh_LogVerbose(L"ACCENT paleta: %d entradas, %d con el azul #1473EB%s", g_paletteCount, hits,
               g_paletteUsable ? L"" : L" -> no se toca (version distinta?)");
    }
    if (!g_paletteUsable) return;
    const DWORD dark = static_cast<DWORD>(g_accentDark);
    const DWORD light = static_cast<DWORD>(g_accentLight);
    for (int i = 0; i < g_paletteCount; i++) {
        if (g_paletteOriginal[i * 3 + 1] == kRbAccentArgb) g_paletteTable[i * 3 + 1] = dark;
        if (g_paletteOriginal[i * 3 + 2] == kRbAccentArgb) g_paletteTable[i * 3 + 2] = light;
    }
}

static void RestorePaletteTable() {
    if (!g_paletteTable || !g_paletteUsable ||
        g_paletteOriginal.size() != static_cast<size_t>(g_paletteCount) * 3) return;
    memcpy(g_paletteTable, g_paletteOriginal.data(), g_paletteOriginal.size() * sizeof(DWORD));
}

static void Hook_SetPalette(void* lookAndFeel, int mode) {
    if (mode == kRbThemeDark || mode == kRbThemeLight) {
        InterlockedExchange(&g_lastPaletteMode, mode);
        PatchPaletteTable();
    }
    g_origSetPalette(lookAndFeel, mode);
}

// SetPalette(LookAndFeel*, int mode): unique prologue + the table loop
//   lea rbx, [table]; mov edi, count; lea rsi, [table+8]   (light column)
static void* FindSetPalette(DWORD** table, int* count) {
    static const BYTE kHead[] = {
        0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24,
        0x18, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xE9, 0x83, 0xEA, 0x01, 0x74 };
    ImageSection text, data;
    if (!GetImageSection(".text", &text) || !GetImageSection(".data", &data)) return nullptr;

    void* found = nullptr;
    BYTE* end = text.start + text.size - 64;
    for (BYTE* p : GetTextScan().prologues) {   // kHead starts with that prologue
        if (p < text.start || p > end || memcmp(p, kHead, sizeof(kHead)) != 0) continue;
        BYTE* q = p + sizeof(kHead) + 1;                       // after "74 xx"
        if (q[0] != 0x83 || q[1] != 0xFA || q[2] != 0x01 || q[3] != 0x0F || q[4] != 0x85) continue;
        q += 9;                                                 // after "0F 85 rel32"
        if (q[0] != 0x48 || q[1] != 0x8D || q[2] != 0x1D) continue;     // lea rbx, [rip+d]
        if (q[7] != 0xBF) continue;                                       // mov edi, imm32
        if (q[12] != 0x48 || q[13] != 0x8D || q[14] != 0x35) continue;  // lea rsi, [rip+d]
        int32_t d1, d2, n;
        memcpy(&d1, q + 3, 4);
        memcpy(&n, q + 8, 4);
        memcpy(&d2, q + 15, 4);
        BYTE* t1 = q + 7 + d1;
        BYTE* t2 = q + 19 + d2;
        if (t2 != t1 + 8 || n <= 0 || n > 4096) continue;
        if (!InSection(data, t1, static_cast<size_t>(n) * 12)) continue;
        if (found) return nullptr;                              // must be unique
        found = p;
        *table = reinterpret_cast<DWORD*>(t1);
        *count = n;
    }
    return found;
}

// --- SVG icons: replace "1473EB" while Rekordbox reads skins\*.svg ----------

typedef HANDLE (WINAPI *CreateFileW_t)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD,
                                       DWORD, HANDLE);
typedef BOOL (WINAPI *ReadFile_t)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);
typedef BOOL (WINAPI *CloseHandle_t)(HANDLE);
static CreateFileW_t g_origCreateFileW = nullptr;
static ReadFile_t g_origReadFile = nullptr;
static CloseHandle_t g_origCloseHandle = nullptr;

static SRWLOCK g_svgLock = SRWLOCK_INIT;
static std::vector<HANDLE> g_svgHandles;
static volatile LONG g_svgHandleCount = 0;   // fast path: 0 = nothing to check
static volatile LONG g_svgRecolored = 0;

static bool IsSkinSvgPath(LPCWSTR path) {
    if (!path) return false;
    const size_t n = wcslen(path);
    if (n < 5 || _wcsicmp(path + n - 4, L".svg") != 0) return false;
    for (const wchar_t* p = path; *p; p++) {
        if ((*p == L'\\' || *p == L'/') && _wcsnicmp(p + 1, L"skins", 5) == 0 &&
            (p[6] == L'\\' || p[6] == L'/')) {
            return true;
        }
    }
    return false;
}

static bool TakeSvgHandle(HANDLE h, bool remove) {
    if (g_svgHandleCount == 0) return false;
    bool found = false;
    AcquireSRWLockExclusive(&g_svgLock);
    auto it = std::find(g_svgHandles.begin(), g_svgHandles.end(), h);
    if (it != g_svgHandles.end()) {
        found = true;
        if (remove) {
            g_svgHandles.erase(it);
            InterlockedDecrement(&g_svgHandleCount);
        }
    }
    ReleaseSRWLockExclusive(&g_svgLock);
    return found;
}

static void FormatAccentHex(DWORD argb, char out[7]) {
    static const char kDigits[] = "0123456789ABCDEF";
    const DWORD rgb = argb & 0xFFFFFF;
    for (int i = 0; i < 6; i++) out[i] = kDigits[(rgb >> (20 - 4 * i)) & 0xF];
    out[6] = 0;
}

// Blues of the Rekordbox UI in skins\*.svg. Brand logos (Dropbox, Beatsource,
// Google Drive, Mixcloud) use other blues and are left alone on purpose.
static const DWORD kSvgAccentBlues[] = {
    0x1473EB,   // main accent (60+ icons)
    0x1373EB,   // device_update_complete
    0x2869EB,   // check_blue_on
    0x007DE1,   // "on" buttons: filter, edit, loop, mix in/out... (rgb(0, 125, 225))
    0x007DFF,   // highlighted submenu arrow (popupNext_2slc)
    0x0178D7,   // beatjump / matching on
    0x0096FF,   // metronome on
};

static bool IsSvgAccentBlue(DWORD rgb) {
    for (DWORD c : kSvgAccentBlues) {
        if (c == rgb) return true;
    }
    return false;
}

static int ParseHexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// Parses "rgb(R, G, B)" at buf (spaces allowed). Returns its length or 0.
static size_t ParseSvgRgb(const char* buf, size_t avail, DWORD* rgb) {
    if (avail < 10 || _strnicmp(buf, "rgb(", 4) != 0) return 0;
    size_t i = 4;
    DWORD out = 0;
    for (int comp = 0; comp < 3; comp++) {
        while (i < avail && buf[i] == ' ') i++;
        int v = 0, digits = 0;
        while (i < avail && buf[i] >= '0' && buf[i] <= '9' && digits < 3) {
            v = v * 10 + (buf[i] - '0');
            i++;
            digits++;
        }
        if (digits == 0 || v > 255) return 0;
        while (i < avail && buf[i] == ' ') i++;
        if (i >= avail || buf[i] != (comp < 2 ? ',' : ')')) return 0;
        i++;
        out = (out << 8) | static_cast<DWORD>(v);
    }
    *rgb = out;
    return i;
}

// Writes "rgb(R,G,B)" padded with spaces to exactly `len` chars (the buffer
// is patched in place, so the size cannot change). False if it does not fit.
static bool WriteSvgRgb(char* dst, size_t len, DWORD rgb) {
    char tmp[24];
    const int n = wsprintfA(tmp, "rgb(%u,%u,%u", (rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF,
                            rgb & 0xFF);
    if (n <= 0 || static_cast<size_t>(n) + 1 > len) return false;
    memcpy(dst, tmp, n);
    for (size_t k = n; k + 1 < len; k++) dst[k] = ' ';
    dst[len - 1] = ')';
    return true;
}

static int RecolorSvgBuffer(char* buf, size_t len, DWORD argb) {
    if (len < 6) return 0;
    const DWORD target = argb & 0xFFFFFF;
    char hex[7];
    FormatAccentHex(argb, hex);
    int replaced = 0;
    for (size_t i = 0; i + 7 <= len; i++) {
        if (buf[i] == '#') {
            DWORD rgb = 0;
            int k = 1;
            for (; k <= 6; k++) {
                const int d = ParseHexDigit(buf[i + k]);
                if (d < 0) break;
                rgb = (rgb << 4) | static_cast<DWORD>(d);
            }
            if (k == 7 && (i + 7 == len || ParseHexDigit(buf[i + 7]) < 0) &&
                rgb != target && IsSvgAccentBlue(rgb)) {
                memcpy(buf + i + 1, hex, 6);
                replaced++;
                i += 6;
            }
        } else if (buf[i] == 'r' || buf[i] == 'R') {
            DWORD rgb = 0;
            const size_t n = ParseSvgRgb(buf + i, len - i, &rgb);
            if (n && rgb != target && IsSvgAccentBlue(rgb) && WriteSvgRgb(buf + i, n, target)) {
                replaced++;
                i += n - 1;
            }
        }
    }
    return replaced;
}

static HANDLE WINAPI Hook_CreateFileW(LPCWSTR path, DWORD access, DWORD share,
                                      LPSECURITY_ATTRIBUTES sa, DWORD disposition, DWORD flags,
                                      HANDLE templ) {
    HANDLE h = g_origCreateFileW(path, access, share, sa, disposition, flags, templ);
    if (h != INVALID_HANDLE_VALUE && (access & GENERIC_READ) && !(access & GENERIC_WRITE) &&
        IsSkinSvgPath(path)) {
        AcquireSRWLockExclusive(&g_svgLock);
        g_svgHandles.push_back(h);
        InterlockedIncrement(&g_svgHandleCount);
        ReleaseSRWLockExclusive(&g_svgLock);
    }
    return h;
}

static BOOL WINAPI Hook_ReadFile(HANDLE h, LPVOID buf, DWORD toRead, LPDWORD read,
                                 LPOVERLAPPED ov) {
    const BOOL ok = g_origReadFile(h, buf, toRead, read, ov);
    if (ok && !ov && read && *read && buf && TakeSvgHandle(h, false)) {
        const DWORD color = static_cast<DWORD>(g_accentDark);
        if (RecolorSvgBuffer(static_cast<char*>(buf), *read, color) > 0) {
            InterlockedIncrement(&g_svgRecolored);
        }
    }
    return ok;
}

static BOOL WINAPI Hook_CloseHandle(HANDLE h) {
    TakeSvgHandle(h, true);
    return g_origCloseHandle(h);
}

static bool g_svgHooksOk = false;

static void InstallSvgHooks() {
    struct Target { const char* name; void* hook; void** original; };
    const Target targets[] = {
        { "CreateFileW", reinterpret_cast<void*>(&Hook_CreateFileW),
          reinterpret_cast<void**>(&g_origCreateFileW) },
        { "ReadFile",    reinterpret_cast<void*>(&Hook_ReadFile),
          reinterpret_cast<void**>(&g_origReadFile) },
        { "CloseHandle", reinterpret_cast<void*>(&Hook_CloseHandle),
          reinterpret_cast<void**>(&g_origCloseHandle) },
    };
    HMODULE kb = GetModuleHandleW(L"kernelbase.dll");
    int installed = 0;
    for (const Target& t : targets) {
        void* fn = kb ? reinterpret_cast<void*>(GetProcAddress(kb, t.name)) : nullptr;
        if (fn && Wh_SetFunctionHook(fn, t.hook, t.original)) installed++;
    }
    g_svgHooksOk = installed == 3;
    if (installed != 3) {
        Wh_Log(L"ACCENT SVG: solo %d/3 hooks; los iconos quedan con el azul original", installed);
    }
}

// --- Colours built in code (knobs, selection, other custom drawing) ---------
// A colour header is compiled into every source file: rekordbox 7.2.20 has 812
// copies of each header colour, every one set by a static initializer
//   mov r9b, B; lea rcx, [global]; mov r8b, G; mov dl, R; jmp Colour::Colour
// Two of them are replaced:
//   #1473EB  the accent blue                   -> accent
//   #294C69  dark blue of selected list rows    -> darker accent (same hue)
// The copies already set are rewritten, and juce::Colour(r,g,b) is hooked so
// copies initialized later get the new colour as well.
// The FX / CFX knobs (effectGui NormalStripKnobLookAndFeel and
// CustomCenterThruKnobLookAndFeel, drawRotarySlider) build Colour(0x00,0x7D,0xE1)
// on every repaint. That colour is also used by the waveform views, so it is
// replaced only when the caller is one of those two knob drawing functions.

typedef void* (*ColourRgb_t)(void* self, BYTE r, BYTE g, BYTE b);
static ColourRgb_t g_origColourRgb = nullptr;

struct CodeColour {
    BYTE r, g, b;
    std::vector<DWORD*> copies;
    volatile LONG current;     // ARGB written last (starts as the original)
};
static CodeColour g_ccAccent = { 0x14, 0x73, 0xEB, {}, static_cast<LONG>(0xFF1473EB) };
static CodeColour g_ccSelect = { 0x29, 0x4C, 0x69, {}, static_cast<LONG>(0xFF294C69) };
static void* g_knobDraw[2] = {};
static volatile LONG g_knobColor = static_cast<LONG>(0xFF007DE1);

static DWORD OriginalArgb(const CodeColour& c) {
    return 0xFF000000u | (static_cast<DWORD>(c.r) << 16) | (static_cast<DWORD>(c.g) << 8) | c.b;
}

static bool IsKnobDrawCaller(void* returnAddress) {
    if (!g_knobDraw[0] && !g_knobDraw[1]) return false;
    DWORD64 imageBase = 0;
    PRUNTIME_FUNCTION rf = RtlLookupFunctionEntry(reinterpret_cast<DWORD64>(returnAddress),
                                                  &imageBase, nullptr);
    if (!rf) return false;
    void* begin = reinterpret_cast<BYTE*>(imageBase) + rf->BeginAddress;
    return begin == g_knobDraw[0] || begin == g_knobDraw[1];
}

static void* CallColourRgb(void* self, DWORD argb) {
    return g_origColourRgb(self, static_cast<BYTE>(argb >> 16), static_cast<BYTE>(argb >> 8),
                           static_cast<BYTE>(argb));
}

static void* Hook_ColourRgb(void* self, BYTE r, BYTE g, BYTE b) {
    if (r == g_ccAccent.r && g == g_ccAccent.g && b == g_ccAccent.b) {
        return CallColourRgb(self, static_cast<DWORD>(g_ccAccent.current));
    }
    if (r == g_ccSelect.r && g == g_ccSelect.g && b == g_ccSelect.b) {
        return CallColourRgb(self, static_cast<DWORD>(g_ccSelect.current));
    }
    if (r == 0x00 && g == 0x7D && b == 0xE1 && IsKnobDrawCaller(__builtin_return_address(0))) {
        return CallColourRgb(self, static_cast<DWORD>(g_knobColor));
    }
    return g_origColourRgb(self, r, g, b);
}

// Collects the static initializers of one header colour. Returns the
// Colour(r,g,b) constructor they jump to (must be the same for all).
static BYTE* FindCodeColourCopies(CodeColour* c) {
    static const BYTE kCtor[] = { 0x44, 0x88, 0x09, 0x48, 0x8B, 0xC1, 0x44, 0x88, 0x41, 0x01,
                                  0x88, 0x51, 0x02, 0xC6, 0x41, 0x03, 0xFF, 0xC3 };
    ImageSection text, data;
    if (!GetImageSection(".text", &text) || !GetImageSection(".data", &data)) return nullptr;
    BYTE* ctor = nullptr;
    BYTE* end = text.start + text.size - 20;
    for (BYTE* p : GetTextScan().colourInits) {
        if (p < text.start || p > end) continue;
        if (p[0] != 0x41 || p[1] != 0xB1 || p[2] != c->b || p[3] != 0x48 || p[4] != 0x8D ||
            p[5] != 0x0D || p[10] != 0x41 || p[11] != 0xB0 || p[12] != c->g || p[13] != 0xB2 ||
            p[14] != c->r || p[15] != 0xE9) {
            continue;
        }
        int32_t d, rel;
        memcpy(&d, p + 6, 4);
        memcpy(&rel, p + 16, 4);
        BYTE* global = p + 10 + d;
        BYTE* target = p + 20 + rel;
        if (!InSection(data, global, 4) || !InSection(text, target, sizeof(kCtor))) continue;
        if (ctor && target != ctor) { c->copies.clear(); return nullptr; }
        ctor = target;
        c->copies.push_back(reinterpret_cast<DWORD*>(global));
    }
    if (!ctor || memcmp(ctor, kCtor, sizeof(kCtor)) != 0) { c->copies.clear(); return nullptr; }
    return ctor;
}

// Writes `to` into every copy that still holds the original colour or the
// colour written last. Aligned 32-bit stores, so readers never see a torn value.
static int WriteCodeColour(CodeColour* c, DWORD to) {
    const DWORD from = static_cast<DWORD>(InterlockedExchange(&c->current, static_cast<LONG>(to)));
    const DWORD orig = OriginalArgb(*c);
    int n = 0;
    for (DWORD* p : c->copies) {
        const DWORD v = *p;
        if (v == orig || v == from) {
            InterlockedExchange(reinterpret_cast<volatile LONG*>(p), static_cast<LONG>(to));
            n++;
        }
    }
    return n;
}

static void RgbToHsl(DWORD argb, double* h, double* s, double* l) {
    const double r = ((argb >> 16) & 0xFF) / 255.0, g = ((argb >> 8) & 0xFF) / 255.0,
                 b = (argb & 0xFF) / 255.0;
    const double mx = std::max(r, std::max(g, b)), mn = std::min(r, std::min(g, b));
    *l = (mx + mn) / 2;
    *h = *s = 0;
    if (mx == mn) return;
    const double d = mx - mn;
    *s = *l > 0.5 ? d / (2 - mx - mn) : d / (mx + mn);
    if (mx == r)      *h = (g - b) / d + (g < b ? 6 : 0);
    else if (mx == g) *h = (b - r) / d + 2;
    else              *h = (r - g) / d + 4;
    *h /= 6;
}

static DWORD HslToArgb(double h, double s, double l) {
    auto hue = [](double p, double q, double t) {
        if (t < 0) t += 1;
        if (t > 1) t -= 1;
        if (t < 1.0 / 6) return p + (q - p) * 6 * t;
        if (t < 0.5) return q;
        if (t < 2.0 / 3) return p + (q - p) * (2.0 / 3 - t) * 6;
        return p;
    };
    double r = l, g = l, b = l;
    if (s > 0) {
        const double q = l < 0.5 ? l * (1 + s) : l + s - l * s, p = 2 * l - q;
        r = hue(p, q, h + 1.0 / 3);
        g = hue(p, q, h);
        b = hue(p, q, h - 1.0 / 3);
    }
    auto to8 = [](double v) { return static_cast<BYTE>(std::min(255.0, std::max(0.0, v * 255 + 0.5))); };
    return RgbToArgb(to8(r), to8(g), to8(b));
}

// Selected-row colour: accent hue, the lightness of the original #294C69 and
// at most its saturation, so it stays a dark background behind white text.
static DWORD DeriveSelectionColor(DWORD accent) {
    double h, s, l;
    RgbToHsl(accent, &h, &s, &l);
    return HslToArgb(h, std::min(s, 0.44), 0.29);
}

static int ApplyCodeColours(DWORD accent) {
    InterlockedExchange(&g_knobColor, static_cast<LONG>(accent));
    return WriteCodeColour(&g_ccAccent, accent) +
           WriteCodeColour(&g_ccSelect, DeriveSelectionColor(accent));
}

static void RestoreCodeColours() {
    InterlockedExchange(&g_knobColor, static_cast<LONG>(0xFF007DE1));
    WriteCodeColour(&g_ccAccent, OriginalArgb(g_ccAccent));
    WriteCodeColour(&g_ccSelect, OriginalArgb(g_ccSelect));
}

// vtable[slot] of `typeName` for the base subobject at `colOffset` (MSVC RTTI).
static void* FindVirtualFunction(const char* typeName, DWORD colOffset, int slot) {
    BYTE* base = GetImageBase();
    ImageSection data, rdata, text;
    if (!GetImageSection(".data", &data) || !GetImageSection(".rdata", &rdata) ||
        !GetImageSection(".text", &text)) {
        return nullptr;
    }
    const size_t nameLen = strlen(typeName) + 1;
    BYTE* nameHit = nullptr;
    for (BYTE* p = data.start + 16; p + nameLen <= data.start + data.size; p++) {
        if (*p == '.' && memcmp(p, typeName, nameLen) == 0) { nameHit = p; break; }
    }
    if (!nameHit) return nullptr;
    const DWORD tdRva = static_cast<DWORD>(nameHit - 16 - base);

    struct Col { DWORD sig, offset, cdOffset, pTypeDescriptor, pClassDescriptor, pSelf; };
    const Col* col = nullptr;
    for (BYTE* p = rdata.start; p + sizeof(Col) <= rdata.start + rdata.size; p += 4) {
        const Col* c = reinterpret_cast<const Col*>(p);
        if (c->sig == 1 && c->pTypeDescriptor == tdRva && c->offset == colOffset &&
            c->pSelf == static_cast<DWORD>(p - base)) {
            col = c;
            break;
        }
    }
    if (!col) return nullptr;
    const ULONG_PTR colVa = reinterpret_cast<ULONG_PTR>(col);
    for (BYTE* p = rdata.start; p + 16 <= rdata.start + rdata.size; p += 8) {
        if (*reinterpret_cast<const ULONG_PTR*>(p) != colVa) continue;
        void* const* vtable = reinterpret_cast<void* const*>(p + 8);
        void* fn = vtable[slot];
        return InSection(text, fn, 1) ? fn : nullptr;
    }
    return nullptr;
}

static void InitCodeColours() {
    BYTE* ctor = FindCodeColourCopies(&g_ccAccent);
    BYTE* ctor2 = FindCodeColourCopies(&g_ccSelect);
    if (!ctor || (ctor2 && ctor2 != ctor)) {
        g_ccAccent.copies.clear();
        g_ccSelect.copies.clear();
        Wh_Log(L"ACCENT No se encontraron los colores del codigo (knobs y seleccion quedan azules)");
        return;
    }

    // Knob drawRotarySlider: Slider::LookAndFeelMethods subobject at +0x58, slot 6.
    g_knobDraw[0] = FindVirtualFunction(".?AVNormalStripKnobLookAndFeel@effectGui@@", 0x58, 6);
    g_knobDraw[1] = FindVirtualFunction(".?AVCustomCenterThruKnobLookAndFeel@effectGui@@", 0x58, 6);

    const int written = ApplyCodeColours(static_cast<DWORD>(g_accentDark));
    const bool hooked = Wh_SetFunctionHook(ctor, reinterpret_cast<void*>(&Hook_ColourRgb),
                                           reinterpret_cast<void**>(&g_origColourRgb)) != FALSE;
    BYTE* base = GetImageBase();
    Wh_LogVerbose(L"ACCENT colores del codigo: azul x%d, seleccion x%d (%d ya cambiadas), "
           L"knobs FX=%p/%p, Colour(r,g,b)=rekordbox.exe+0x%llx hook=%d",
           static_cast<int>(g_ccAccent.copies.size()), static_cast<int>(g_ccSelect.copies.size()),
           written, g_knobDraw[0], g_knobDraw[1],
           static_cast<unsigned long long>(ctor - base), hooked ? 1 : 0);
}

static void InitAccent() {
    if (g_accentMode == 0) return;
    RefreshAccentColors();
    char hexDark[7], hexLight[7];
    FormatAccentHex(static_cast<DWORD>(g_accentDark), hexDark);
    FormatAccentHex(static_cast<DWORD>(g_accentLight), hexLight);
    Wh_LogVerbose(L"ACCENT modo=%d tono=%d oscuro=#%S claro=#%S", g_accentMode, g_accentShade,
           hexDark, hexLight);

    DWORD* table = nullptr;
    int count = 0;
    void* setPalette = FindSetPalette(&table, &count);
    if (!setPalette) {
        Wh_Log(L"ACCENT No se encontro la paleta de colores (otra version de Rekordbox?)");
    } else {
        g_paletteTable = table;
        g_paletteCount = count;
        if (!Wh_SetFunctionHook(setPalette, reinterpret_cast<void*>(&Hook_SetPalette),
                                reinterpret_cast<void**>(&g_origSetPalette))) {
            Wh_Log(L"ACCENT No se pudo enganchar SetPalette");
            g_paletteTable = nullptr;
        } else {
            BYTE* base = GetImageBase();
            Wh_LogVerbose(L"ACCENT SetPalette=rekordbox.exe+0x%llx tabla=rekordbox.exe+0x%llx x%d",
                   static_cast<unsigned long long>(static_cast<BYTE*>(setPalette) - base),
                   static_cast<unsigned long long>(reinterpret_cast<BYTE*>(table) - base), count);
        }
    }
    InstallSvgHooks();
    InitCodeColours();

    // One summary line; the details above are only in the verbose log.
    const bool code = g_origColourRgb != nullptr;
    Wh_Log(L"ACCENT listo: #%S (tema claro #%S) | paleta=%d knobs=%d seleccion=%d iconos=%d",
           hexDark, hexLight, g_paletteTable ? 1 : 0,
           code && g_knobDraw[0] && g_knobDraw[1] ? 1 : 0,
           code && !g_ccSelect.copies.empty() ? 1 : 0, g_svgHooksOk ? 1 : 0);
}

// Applies the current accent again without changing the theme.
static void QueueLiveAccent(const wchar_t* why) {
    if (!g_liveThemeAvailable || !g_paletteTable) return;
    InterlockedExchange(&g_pendingAccent, 1);
    Wh_Log(L"ACCENT %s: reaplicacion en cola", why);
}

static void Hook_MainTimerCallback(void* self, int timerId) {
    g_origMainTimerCallback(self, timerId);

    const LONG pending = InterlockedExchange(&g_pendingTheme, 0);
    const LONG accent = InterlockedExchange(&g_pendingAccent, 0);
    if (!self || !g_applyColorTheme) return;
    void* mainComponent = static_cast<BYTE*>(self) - g_multiTimerOffset;

    if (pending != 0 && IsConfirmedThemeValue(pending)) {
        Wh_Log(L"THEME_LIVE aplicando ColorThemeMode=%ld (MainComponent=%p)", pending, mainComponent);
        g_applyColorTheme(mainComponent, static_cast<int>(pending), false);
        return;   // the theme change also applied the accent
    }
    if (accent != 0) {
        int mode = static_cast<int>(g_lastPaletteMode);
        if (!IsConfirmedThemeValue(mode)) mode = ReadStoredThemeValue();
        if (!IsConfirmedThemeValue(mode)) return;
        Wh_Log(L"ACCENT reaplicando el tema %d con el color nuevo", mode);
        g_applyColorTheme(mainComponent, mode, true);   // dontSave: same theme
    }
}

// Watches the Windows theme (themeSync = system) and the Windows accent color
// (accent = system). Each watch is optional; the thread ends if neither opens.
static DWORD WINAPI ThemeWatchThread(void*) {
    const bool watchTheme = g_themeMode == 1;
    const bool watchAccent = g_accentMode == 1 && g_paletteTable;

    HKEY themeKey = nullptr, accentKey = nullptr;
    HANDLE themeEvent = nullptr, accentEvent = nullptr;
    if (watchTheme &&
        RegOpenKeyExW(HKEY_CURRENT_USER, kPersonalizeKey, 0, KEY_NOTIFY | KEY_QUERY_VALUE,
                      &themeKey) == ERROR_SUCCESS) {
        themeEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    } else if (watchTheme) {
        Wh_Log(L"THEME_LIVE No se pudo abrir la clave Personalize");
    }
    if (watchAccent &&
        RegOpenKeyExW(HKEY_CURRENT_USER, kAccentKey, 0, KEY_NOTIFY | KEY_QUERY_VALUE,
                      &accentKey) == ERROR_SUCCESS) {
        accentEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    } else if (watchAccent) {
        Wh_Log(L"ACCENT No se pudo abrir la clave Explorer\\Accent");
    }

    bool lastLight = WindowsAppsUseLightTheme();
    if (themeEvent) {
        Wh_LogVerbose(L"THEME_LIVE vigilando el tema de Windows (ahora %s)",
               lastLight ? L"claro" : L"oscuro");
    }
    if (accentEvent) Wh_LogVerbose(L"ACCENT vigilando el color de enfasis de Windows");

    bool themeArmed = false, accentArmed = false;
    while (themeEvent || accentEvent) {
        if (themeEvent && !themeArmed) {
            if (RegNotifyChangeKeyValue(themeKey, FALSE, REG_NOTIFY_CHANGE_LAST_SET,
                                        themeEvent, TRUE) != ERROR_SUCCESS) {
                Wh_Log(L"THEME_LIVE RegNotifyChangeKeyValue fallo; se deja de vigilar el tema");
                CloseHandle(themeEvent);
                themeEvent = nullptr;
            } else {
                themeArmed = true;
            }
        }
        if (accentEvent && !accentArmed) {
            if (RegNotifyChangeKeyValue(accentKey, FALSE, REG_NOTIFY_CHANGE_LAST_SET,
                                        accentEvent, TRUE) != ERROR_SUCCESS) {
                Wh_Log(L"ACCENT RegNotifyChangeKeyValue fallo; se deja de vigilar el color");
                CloseHandle(accentEvent);
                accentEvent = nullptr;
            } else {
                accentArmed = true;
            }
        }

        HANDLE handles[3] = { g_stopEvent };
        DWORD count = 1;
        int themeSlot = -1, accentSlot = -1;
        if (themeEvent)  { themeSlot = count;  handles[count++] = themeEvent; }
        if (accentEvent) { accentSlot = count; handles[count++] = accentEvent; }
        if (count == 1) break;

        const DWORD r = WaitForMultipleObjects(count, handles, FALSE, INFINITE);
        if (r == WAIT_OBJECT_0 || r >= WAIT_OBJECT_0 + count) break;
        const int slot = static_cast<int>(r - WAIT_OBJECT_0);

        if (slot == themeSlot) {
            themeArmed = false;
            bool windowsLight = false;
            const int desired = DesiredThemeValue(&windowsLight);
            if (windowsLight == lastLight) continue;   // another value of the key changed
            lastLight = windowsLight;
            QueueLiveTheme(desired, windowsLight ? L"Windows -> claro" : L"Windows -> oscuro");
        } else if (slot == accentSlot) {
            accentArmed = false;
            // Windows writes AccentPalette and then AccentColor; let it settle.
            if (WaitForSingleObject(g_stopEvent, 300) == WAIT_OBJECT_0) break;
            if (RefreshAccentColors()) {
                if (g_origColourRgb) ApplyCodeColours(static_cast<DWORD>(g_accentDark));
                QueueLiveAccent(L"color de Windows cambiado");
            }
        }
    }

    if (themeEvent) CloseHandle(themeEvent);
    if (accentEvent) CloseHandle(accentEvent);
    if (themeKey) RegCloseKey(themeKey);
    if (accentKey) RegCloseKey(accentKey);
    Wh_LogVerbose(L"THEME_LIVE vigilancia detenida");
    return 0;
}

// Called from Wh_ModInit: locate the internals and hook the timer.
static void InitLiveTheme() {
    // Needed for "follow Windows" theme and for live accent changes.
    if (g_themeMode != 1 && !(g_accentMode == 1 && g_paletteTable)) return;

    ptrdiff_t offset = 0;
    void* timerCallback = FindMainComponentTimerCallback(&offset);
    void* apply = FindApplyColorTheme();
    if (!timerCallback || !apply) {
        Wh_Log(L"THEME_LIVE No se encontro el codigo interno (timer=%p apply=%p). "
               L"Solo se aplica el tema al iniciar.", timerCallback, apply);
        return;
    }

    g_applyColorTheme = reinterpret_cast<ApplyColorTheme_t>(apply);
    g_multiTimerOffset = offset;
    if (!Wh_SetFunctionHook(timerCallback, reinterpret_cast<void*>(&Hook_MainTimerCallback),
                            reinterpret_cast<void**>(&g_origMainTimerCallback))) {
        Wh_Log(L"THEME_LIVE No se pudo enganchar MainComponent::timerCallback");
        g_applyColorTheme = nullptr;
        return;
    }

    g_liveThemeAvailable = true;
    Wh_Log(L"THEME_LIVE activo (cambios de Windows en caliente)");
    BYTE* base = GetImageBase();
    Wh_LogVerbose(L"THEME_LIVE listo: timerCallback=rekordbox.exe+0x%llx applyColorTheme="
           L"rekordbox.exe+0x%llx multiTimerOffset=0x%llx",
           static_cast<unsigned long long>(static_cast<BYTE*>(timerCallback) - base),
           static_cast<unsigned long long>(static_cast<BYTE*>(apply) - base),
           static_cast<unsigned long long>(offset));
}

static void ApplyThemeSync() {
    if (g_themeMode == 0) return;

    bool windowsLight = false;
    const int desired = DesiredThemeValue(&windowsLight);

    const ULONGLONG uptime = GetProcessUptimeMs();
    Wh_LogVerbose(L"THEME modo=%d windows=%s objetivo=%s(%d) uptime=%llu ms",
           g_themeMode, windowsLight ? L"claro" : L"oscuro",
           desired == kRbThemeLight ? L"claro" : L"oscuro", desired, uptime);

    if (!IsConfirmedThemeValue(desired)) {
        Wh_Log(L"THEME El valor de ColorThemeMode para ese tema no esta confirmado; "
               L"no se toca el archivo");
        return;
    }

    if (uptime > kThemeMaxUptimeMs) {
        // Mod enabled/reloaded while Rekordbox runs: the file belongs to
        // Rekordbox now. Wh_ModInit queues a live switch instead, if available.
        Wh_Log(L"THEME Rekordbox ya estaba en marcha (mod recargado); no se toca el archivo");
        return;
    }

    const std::wstring path = GetRekordboxSettingsPath();
    if (path.empty()) {
        Wh_Log(L"THEME No se pudo resolver %%APPDATA%%");
        return;
    }

    std::string xml;
    if (!ReadWholeFile(path, &xml)) {
        Wh_Log(L"THEME No se pudo leer %s (GetLastError=%lu). Si es la primera vez que "
               L"abres Rekordbox, el tema se aplicara en el proximo inicio.",
               path.c_str(), GetLastError());
        return;
    }

    int previous = -1;
    const bool changed = PatchColorThemeMode(&xml, desired, &previous);
    if (previous == -2) {
        Wh_Log(L"THEME ColorThemeMode tiene un formato o valor desconocido; no se toca");
        return;
    }
    if (!changed) {
        Wh_Log(L"THEME ColorThemeMode ya vale %d; nada que hacer", previous);
        return;
    }

    if (ReplaceFileContents(path, xml)) {
        if (previous < 0) {
            Wh_Log(L"THEME ColorThemeMode anadido con valor %d", desired);
        } else {
            Wh_Log(L"THEME ColorThemeMode %d -> %d", previous, desired);
        }
    }
}

// =============================================================================
// MODULE 2b: PLAN BADGE ("Free" / "TRIAL" / "... Plus" in the top bar)
// =============================================================================
//
// The badge is a juce::Button child of the global header, not a window. The
// function that updates it (text, colours, cloud icon) is the only code that
// references "plannamebutton_cloudIcon.svg", and keeps the button pointer at
// [this + disp32] (0x588 in 7.3.0), read there dozens of times through rsi.
// Hiding it: learn the pointer when that function runs, then hook
// juce::Component::setVisible (vtable slot 11) so that button can only be
// hidden. Purely cosmetic: the plan and its features are untouched.

typedef void* (*PlanUpdate_t)(void* self, void* a2, void* a3, void* a4);
typedef void (*SetVisible_t)(void* self, bool visible);
static PlanUpdate_t g_origPlanUpdate = nullptr;
static SetVisible_t g_origSetVisible = nullptr;
static void* g_setVisibleFn = nullptr;          // juce::Component::setVisible
static LONG g_planButtonOffset = 0;
static void* volatile g_planButton = nullptr;
static volatile LONG g_planBadgeHidden = 0;

// Readable pointer to a juce::Component whose vtable[11] is setVisible.
static bool IsPlanButtonObject(void* obj) {
    if (!obj || reinterpret_cast<ULONG_PTR>(obj) & 7) return false;
    MEMORY_BASIC_INFORMATION mbi;
    if (!VirtualQuery(obj, &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT ||
        (mbi.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE)) == 0) {
        return false;
    }
    ImageSection rdata;
    if (!GetImageSection(".rdata", &rdata)) return false;
    void* const* vtable = *reinterpret_cast<void* const* const*>(obj);
    if (!InSection(rdata, vtable, 12 * sizeof(void*))) return false;
    return vtable[11] == g_setVisibleFn || vtable[11] == reinterpret_cast<void*>(g_origSetVisible);
}

static void Hook_SetVisible(void* self, bool visible) {
    if (visible && self == g_planButton) visible = false;
    g_origSetVisible(self, visible);
}

static void* Hook_PlanUpdate(void* self, void* a2, void* a3, void* a4) {
    void* result = g_origPlanUpdate(self, a2, a3, a4);
    void* button = *reinterpret_cast<void**>(static_cast<BYTE*>(self) + g_planButtonOffset);
    if (button != g_planButton && IsPlanButtonObject(button)) {
        g_planButton = button;
    }
    if (button == g_planButton && button) {
        g_origSetVisible(button, false);   // UI thread: this function runs there
        if (InterlockedExchange(&g_planBadgeHidden, 1) == 0) {
            Wh_Log(L"PLAN_BADGE oculto (boton=%p)", button);
        }
    }
    return result;
}

// "plannamebutton_cloudIcon.svg" in .rdata; the code scan collects the
// lea instructions that point to it.
static void PreparePlanBadgeScan() {
    static const char kName[] = "plannamebutton_cloudIcon.svg";
    ImageSection rdata;
    if (!GetImageSection(".rdata", &rdata) || rdata.size < sizeof(kName)) return;
    BYTE* end = rdata.start + rdata.size - sizeof(kName);
    for (BYTE* p = rdata.start; p <= end; p++) {
        if (*p == 'p' && memcmp(p, kName, sizeof(kName)) == 0 && p[-1] == 0) {
            g_planIconStr = p;
            return;
        }
    }
}

// Most frequent disp32 of "mov r64, [rsi+disp32]" in the function = the button.
static LONG FindPlanButtonOffset(BYTE* fn, BYTE* fnEnd) {
    bool thisInRsi = false;
    for (BYTE* p = fn; p + 3 <= fn + 0x40 && p + 3 <= fnEnd; p++) {
        if (p[0] == 0x48 && p[1] == 0x8B && p[2] == 0xF1) { thisInRsi = true; break; }  // mov rsi, rcx
    }
    if (!thisInRsi) return 0;
    std::vector<std::pair<LONG, int>> counts;
    for (BYTE* p = fn; p + 7 <= fnEnd; p++) {
        if ((p[0] == 0x48 || p[0] == 0x4C) && p[1] == 0x8B && (p[2] & 0xC7) == 0x86) {
            LONG disp;
            memcpy(&disp, p + 3, 4);
            if (disp < 0x40 || disp > 0x10000 || (disp & 7)) continue;
            auto it = std::find_if(counts.begin(), counts.end(),
                                   [disp](const std::pair<LONG, int>& c) { return c.first == disp; });
            if (it == counts.end()) counts.push_back({ disp, 1 });
            else it->second++;
        }
    }
    LONG best = 0;
    int bestCount = 0;
    for (const auto& c : counts) {
        if (c.second > bestCount) { best = c.first; bestCount = c.second; }
    }
    return bestCount >= 10 ? best : 0;
}

static void InitPlanBadge() {
    if (!g_planIconStr) {
        Wh_Log(L"PLAN_BADGE No encontre el texto del boton del plan; no se oculta");
        return;
    }
    BYTE* fn = nullptr;
    BYTE* fnEnd = nullptr;
    for (BYTE* ref : GetTextScan().planIconRefs) {
        DWORD64 imageBase = 0;
        PRUNTIME_FUNCTION rf = RtlLookupFunctionEntry(reinterpret_cast<DWORD64>(ref), &imageBase,
                                                      nullptr);
        if (!rf) continue;
        BYTE* begin = reinterpret_cast<BYTE*>(imageBase) + rf->BeginAddress;
        if (fn && fn != begin) {
            Wh_Log(L"PLAN_BADGE Varias funciones usan el icono del plan; no se oculta");
            return;
        }
        fn = begin;
        fnEnd = reinterpret_cast<BYTE*>(imageBase) + rf->EndAddress;
    }
    if (!fn) {
        Wh_Log(L"PLAN_BADGE No encontre la funcion del boton del plan; no se oculta");
        return;
    }
    g_planButtonOffset = FindPlanButtonOffset(fn, fnEnd);

    // juce::Component::setVisible: movzx eax, byte [rcx+flags]; shr al, 1; and al, 1
    g_setVisibleFn = FindVirtualFunction(".?AVComponent@juce@@", 0, 11);
    bool setVisibleOk = false;
    if (g_setVisibleFn) {
        const BYTE* p = static_cast<const BYTE*>(g_setVisibleFn);
        for (int i = 0; i < 32 && !setVisibleOk; i++) {
            setVisibleOk = p[i] == 0x0F && p[i + 1] == 0xB6 && p[i + 2] == 0x81 &&
                           p[i + 7] == 0xD0 && p[i + 8] == 0xE8 && p[i + 9] == 0x24 &&
                           p[i + 10] == 0x01;
        }
    }
    Wh_LogVerbose(L"PLAN_BADGE funcion=%p offset=0x%lX setVisible=%p ok=%d", fn,
                  g_planButtonOffset, g_setVisibleFn, setVisibleOk ? 1 : 0);
    if (!g_planButtonOffset || !setVisibleOk) {
        Wh_Log(L"PLAN_BADGE Firma no reconocida (offset=0x%lX setVisible=%d); no se oculta",
               g_planButtonOffset, setVisibleOk ? 1 : 0);
        return;
    }

    if (!Wh_SetFunctionHook(g_setVisibleFn, reinterpret_cast<void*>(&Hook_SetVisible),
                            reinterpret_cast<void**>(&g_origSetVisible)) ||
        !Wh_SetFunctionHook(fn, reinterpret_cast<void*>(&Hook_PlanUpdate),
                            reinterpret_cast<void**>(&g_origPlanUpdate))) {
        Wh_Log(L"PLAN_BADGE No se pudo enganchar; no se oculta");
        return;
    }
    Wh_Log(L"PLAN_BADGE listo: se oculta cuando Rekordbox actualiza el boton del plan");
}

// =============================================================================
// Shared worker (popup blocker) and lifecycle
// =============================================================================

// The worker sleeps until Windows reports that a window was shown
// (SetWinEventHook EVENT_OBJECT_SHOW, out of context). Only windows of
// RekordboxAgent.exe or child windows of rekordbox.exe trigger a scan; then a
// short burst of follow-up scans catches windows that get their final title or
// size a moment after being shown. While a target stays visible after a hide
// request it is checked again every 500 ms. With nothing happening, the
// thread does not wake up at all.

static const DWORD kPopupBurstMs = 1500;      // follow-up scans after an event
static const DWORD kPopupBurstStepMs = 250;
static const DWORD kPopupVerifyMs = 500;      // re-hide while a target stays visible
static const DWORD kPopupFallbackPollMs = 250;

static DWORD g_popupScanDue = 0;      // tick of the next scan, 0 = none
static DWORD g_popupBurstUntil = 0;

struct PidCheck { DWORD pid; DWORD tick; };
static std::vector<PidCheck> g_nonAgentPids;   // recent "not the Agent" answers

static void SchedulePopupScan(DWORD delayMs) {
    const DWORD due = GetTickCount() + delayMs;
    if (g_popupScanDue == 0 || static_cast<LONG>(due - g_popupScanDue) < 0) {
        g_popupScanDue = due ? due : 1;
    }
}

static bool IsKnownNonAgent(DWORD pid, DWORD now) {
    for (auto it = g_nonAgentPids.begin(); it != g_nonAgentPids.end(); ++it) {
        if (it->pid != pid) continue;
        if (now - it->tick < 30000) return true;
        g_nonAgentPids.erase(it);   // stale: the PID may have been reused
        return false;
    }
    return false;
}

static void CALLBACK PopupWinEventProc(HWINEVENTHOOK, DWORD, HWND hwnd, LONG idObject,
                                       LONG idChild, DWORD, DWORD) {
    if (!hwnd || idObject != OBJID_WINDOW || idChild != CHILDID_SELF) return;
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (!pid) return;

    bool relevant = false;
    if (pid == g_processId) {
        relevant = g_blockStudioPlanBanner && GetParent(hwnd) != nullptr;
    } else if (g_blockAgentPopup) {
        if (AgentContainsPid(g_agentPids, pid)) {
            relevant = true;
        } else {
            const DWORD now = GetTickCount();
            if (!IsKnownNonAgent(pid, now)) {
                if (IsAgentExecutable(pid)) {
                    g_agentPids.push_back(pid);
                    Wh_Log(L"AGENT_PROCESS_FOUND pid=%lu", pid);
                    relevant = true;
                } else {
                    if (g_nonAgentPids.size() >= 256) g_nonAgentPids.clear();
                    g_nonAgentPids.push_back({ pid, now });
                }
            }
        }
    }
    if (!relevant) return;

    g_popupBurstUntil = GetTickCount() + kPopupBurstMs;
    SchedulePopupScan(0);
}

static void DropExitedAgentPids() {
    for (auto it = g_agentPids.begin(); it != g_agentPids.end();) {
        HANDLE process = OpenProcess(SYNCHRONIZE, FALSE, *it);
        const bool alive = process && WaitForSingleObject(process, 0) == WAIT_TIMEOUT;
        if (process) CloseHandle(process);
        if (alive) {
            ++it;
        } else {
            Wh_Log(L"AGENT_PROCESS_EXITED pid=%lu", *it);
            it = g_agentPids.erase(it);
            g_agentPreviousWindows.clear();
        }
    }
}

// Returns true while a target is still visible after a hide request.
static bool RunPopupScan() {
    bool pending = false;
    if (g_blockAgentPopup && !g_agentPids.empty()) {
        DropExitedAgentPids();
        if (!g_agentPids.empty()) ScanAgentWindows();
        for (const auto& t : g_agentTargets) pending |= t.wasVisible && !g_dryRunAgent;
    }
    if (g_blockStudioPlanBanner) {
        ScanStudioPlanBanner();
        for (const auto& t : g_bannerTargets) pending |= t.wasVisible && !g_dryRunBanner;
    }
    return pending;
}

static void RunPopupPollingFallback() {
    Wh_Log(L"POPUP SetWinEventHook fallo (%lu); uso escaneo cada %lu ms",
           GetLastError(), kPopupFallbackPollMs);
    DWORD lastAgentProcessScan = 0;
    while (WaitForSingleObject(g_stopEvent, kPopupFallbackPollMs) == WAIT_TIMEOUT) {
        const DWORD now = GetTickCount();
        if (g_blockAgentPopup && (lastAgentProcessScan == 0 || now - lastAgentProcessScan >= 2000)) {
            std::vector<DWORD> found = FindAgentProcesses();
            if (found != g_agentPids) {
                g_agentPids.swap(found);
                g_agentPreviousWindows.clear();
            }
            lastAgentProcessScan = now;
        }
        RunPopupScan();
    }
}

static DWORD WINAPI WorkerThread(void*) {
    Wh_LogVerbose(L"Popup worker iniciado PID=%lu (por eventos) agent=%d banner=%d "
           L"dryAgent=%d dryBanner=%d",
           g_processId, g_blockAgentPopup ? 1 : 0, g_blockStudioPlanBanner ? 1 : 0,
           g_dryRunAgent ? 1 : 0, g_dryRunBanner ? 1 : 0);

    MSG msg;
    PeekMessageW(&msg, nullptr, 0, 0, PM_NOREMOVE);   // create the message queue

    // Windows that already exist before the hook: one initial scan.
    if (g_blockAgentPopup) {
        g_agentPids = FindAgentProcesses();
        for (DWORD pid : g_agentPids) Wh_Log(L"AGENT_PROCESS_FOUND pid=%lu", pid);
        if (g_agentPids.empty()) Wh_LogVerbose(L"RekordboxAgent.exe todavia no abierto; espero el evento");
    }

    const HWINEVENTHOOK hook = SetWinEventHook(EVENT_OBJECT_SHOW, EVENT_OBJECT_SHOW, nullptr,
                                               PopupWinEventProc, 0, 0,
                                               WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNTHREAD);
    if (!hook) {
        RunPopupPollingFallback();
        Wh_LogVerbose(L"Popup worker detenido");
        return 0;
    }

    g_popupBurstUntil = GetTickCount() + kPopupBurstMs;
    SchedulePopupScan(0);

    for (;;) {
        DWORD timeout = INFINITE;
        if (g_popupScanDue) {
            const LONG left = static_cast<LONG>(g_popupScanDue - GetTickCount());
            timeout = left > 0 ? static_cast<DWORD>(left) : 0;
        }

        const DWORD r = MsgWaitForMultipleObjects(1, &g_stopEvent, FALSE, timeout, QS_ALLINPUT);
        if (r == WAIT_OBJECT_0) break;
        if (r == WAIT_OBJECT_0 + 1) {
            // WinEvent callbacks run inside PeekMessage.
            while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
        }

        if (!g_popupScanDue || static_cast<LONG>(GetTickCount() - g_popupScanDue) < 0) continue;
        g_popupScanDue = 0;

        const bool pending = RunPopupScan();
        const DWORD now = GetTickCount();
        if (pending) {
            SchedulePopupScan(kPopupVerifyMs);
        } else if (static_cast<LONG>(g_popupBurstUntil - now) > 0) {
            SchedulePopupScan(kPopupBurstStepMs);
        }
    }

    UnhookWinEvent(hook);
    Wh_LogVerbose(L"Popup worker detenido");
    return 0;
}

BOOL Wh_ModInit() {
    g_processId = GetCurrentProcessId();
    g_verboseLog = Wh_GetIntSetting(L"verboseLog") != 0;   // first: other modules log with it

    // --- Proceso actualizador: solo el bloqueo de actualizaciones ---
    g_isUpdaterProcess = DetectUpdaterProcess();
    if (g_isUpdaterProcess) {
        g_netBlockUpdates = Wh_GetIntSetting(L"blockUpdates") != 0;
        g_netLogHosts = Wh_GetIntSetting(L"logNetworkHosts") != 0;
        g_netPatterns.clear();
        for (const wchar_t* host : kUpdaterBlockedHosts) g_netPatterns.push_back(host);
        Wh_Log(L"Rekordbox Ultimate v1.11.0 en el actualizador (Upmgr rekordbox.exe) PID=%lu "
               L"bloqueo=%d hosts integrados=%d",
               g_processId, g_netBlockUpdates ? 1 : 0, static_cast<int>(g_netPatterns.size()));
        if (g_netBlockUpdates || g_netLogHosts) InstallNetworkHooks();
        return TRUE;   // nada mas (ni mixer, ni popups, ni tema, ni monitor)
    }

    // Antes del primer escaneo de codigo: el escaneo junta las referencias al boton.
    g_hidePlanBadge = Wh_GetIntSetting(L"hidePlanBadge") != 0;
    if (g_hidePlanBadge) PreparePlanBadgeScan();

    // --- Modulo 5: Theme Sync ---
    // Va primero: tiene que escribir rekordbox3.settings antes de que Rekordbox
    // lo lea (~330 ms tras el arranque), y el escaneo del mixer tarda.
    {
        PCWSTR theme = Wh_GetStringSetting(L"themeSync");
        g_themeMode = 0;
        if (wcscmp(theme, L"system") == 0)     g_themeMode = 1;
        else if (wcscmp(theme, L"dark") == 0)  g_themeMode = 2;
        else if (wcscmp(theme, L"light") == 0) g_themeMode = 3;
        Wh_FreeStringSetting(theme);
    }
    ApplyThemeSync();

    // --- Color de enfasis (azul #1473EB -> Windows / personalizado) ---
    {
        PCWSTR accent = Wh_GetStringSetting(L"accentColor");
        g_accentMode = 0;
        if (wcscmp(accent, L"system") == 0)      g_accentMode = 1;
        else if (wcscmp(accent, L"custom") == 0) g_accentMode = 2;
        Wh_FreeStringSetting(accent);

        PCWSTR shade = Wh_GetStringSetting(L"accentShade");
        g_accentShade = wcscmp(shade, L"adaptive") == 0 ? 1 : 0;
        Wh_FreeStringSetting(shade);

        PCWSTR custom = Wh_GetStringSetting(L"accentCustom");
        if (g_accentMode == 2 && !ParseHexColor(custom, &g_accentCustom)) {
            Wh_Log(L"ACCENT Color personalizado invalido '%s' (usa #RRGGBB); no se cambia nada",
                   custom ? custom : L"");
            g_accentMode = 0;
        }
        Wh_FreeStringSetting(custom);
    }
    InitAccent();

    InitLiveTheme();   // en caliente: busca el codigo interno y engancha el timer
    if (g_liveThemeAvailable && GetProcessUptimeMs() > kThemeMaxUptimeMs) {
        QueueLiveTheme(DesiredThemeValue(nullptr), L"mod recargado");
        if (g_accentMode != 0) QueueLiveAccent(L"mod recargado");
    }

    g_mixerEnabled = Wh_GetIntSetting(L"mixerEnabled") != 0;
    g_blockAgentPopup = Wh_GetIntSetting(L"blockAgentPopup") != 0;
    g_blockStudioPlanBanner = Wh_GetIntSetting(L"blockStudioPlanBanner") != 0;
    g_dryRunAgent = Wh_GetIntSetting(L"dryRunAgent") != 0;
    g_dryRunBanner = Wh_GetIntSetting(L"dryRunBanner") != 0;
    g_restoreOnUnload = Wh_GetIntSetting(L"restoreOnUnload") != 0;
    if (g_hidePlanBadge) InitPlanBadge();

    {
        PCWSTR target = Wh_GetStringSetting(L"monitorTarget");
        g_monitorMode = 0;
        if (wcscmp(target, L"primary") == 0)        g_monitorMode = 1;
        else if (wcscmp(target, L"secondary") == 0) g_monitorMode = 2;
        else if (wcscmp(target, L"index") == 0)     g_monitorMode = 3;
        else if (wcscmp(target, L"name") == 0)      g_monitorMode = 4;
        Wh_FreeStringSetting(target);

        g_monitorIndex = Wh_GetIntSetting(L"monitorIndex");

        PCWSTR name = Wh_GetStringSetting(L"monitorName");
        g_monitorName = name ? name : L"";
        Wh_FreeStringSetting(name);
    }

    // In rekordbox.exe updates are not blocked (that happens in the updater);
    // only the optional extra hosts are, and only if there are any.
    g_netLogHosts = Wh_GetIntSetting(L"logNetworkHosts") != 0;
    {
        PCWSTR hosts = Wh_GetStringSetting(L"blockedHosts");
        ParseBlockedHosts(hosts);
        Wh_FreeStringSetting(hosts);
    }
    g_netBlockUpdates = !g_netPatterns.empty();
    if (g_netBlockUpdates || g_netLogHosts) {
        InstallNetworkHooks();
    }

    // "Block updates" implies skipping the startup check: with its network cut
    // the updater would only fail and show a "no internet connection" error.
    g_skipUpdateCheck = Wh_GetIntSetting(L"skipUpdateCheck") != 0 ||
                        Wh_GetIntSetting(L"blockUpdates") != 0;
    if (g_skipUpdateCheck) {
        InstallUpdaterLaunchHooks();
    }

    Wh_Log(L"Rekordbox Ultimate init v1.11.0 PID=%lu", g_processId);
    Wh_LogVerbose(L"Settings: mixer=%d blockAgent=%d blockBanner=%d "
           L"dryAgent=%d dryBanner=%d restoreOnUnload=%d verbose=%d",
           g_mixerEnabled ? 1 : 0,
           g_blockAgentPopup ? 1 : 0, g_blockStudioPlanBanner ? 1 : 0,
           g_dryRunAgent ? 1 : 0, g_dryRunBanner ? 1 : 0,
           g_restoreOnUnload ? 1 : 0, g_verboseLog ? 1 : 0);

    // --- Modulo 1: Smooth Mixer ---
    if (g_mixerEnabled) {
        if (MixerLocate()) {
            MixerApply();
        } else {
            Wh_Log(L"MIXER No se pudo ubicar el codigo en esta version de Rekordbox. "
                   L"El modulo no hace nada.");
        }
    }

    // --- Module 2 (Popup Blocker) and Module 3 (Monitor Placement) threads ---
    const bool needPopupThread = g_blockAgentPopup || g_blockStudioPlanBanner;
    const bool needMonitorThread = g_monitorMode != 0;
    const bool needThemeThread = g_liveThemeAvailable;

    if (needPopupThread) {
        Wh_LogVerbose(L"Agent signature: Chrome_WidgetWin_1 / rekordboxAgent / 600-1100x300-850");
        Wh_LogVerbose(L"Banner signature: direct JUCE child / empty title / 230-320x200-290 / gaps 15-100");
    }

    if (needPopupThread || needMonitorThread || needThemeThread) {
        g_stopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (!g_stopEvent) {
            Wh_Log(L"ERROR CreateEvent=%lu", GetLastError());
            MixerRestore();
            return FALSE;
        }

        if (needPopupThread) {
            g_workerThread = CreateThread(nullptr, 0, WorkerThread, nullptr, 0, nullptr);
            if (!g_workerThread) {
                Wh_Log(L"ERROR CreateThread(worker)=%lu", GetLastError());
                CloseHandle(g_stopEvent);
                g_stopEvent = nullptr;
                MixerRestore();
                return FALSE;
            }
        }

        if (needMonitorThread) {
            g_monitorThread = CreateThread(nullptr, 0, MonitorThread, nullptr, 0, nullptr);
            if (!g_monitorThread) {
                Wh_Log(L"ERROR CreateThread(monitor)=%lu", GetLastError());
                SetEvent(g_stopEvent);
                if (g_workerThread) {
                    WaitForSingleObject(g_workerThread, INFINITE);
                    CloseHandle(g_workerThread);
                    g_workerThread = nullptr;
                }
                CloseHandle(g_stopEvent);
                g_stopEvent = nullptr;
                MixerRestore();
                return FALSE;
            }
        }

        // Modulo 5 (en caliente): si falla, solo se pierde el cambio en caliente.
        if (needThemeThread) {
            g_themeThread = CreateThread(nullptr, 0, ThemeWatchThread, nullptr, 0, nullptr);
            if (!g_themeThread) {
                Wh_Log(L"THEME_LIVE ERROR CreateThread=%lu; solo se aplica al iniciar",
                       GetLastError());
            }
        }
    }

    ReleaseTextScan();   // the scan results are only needed during init
    return TRUE;
}

void Wh_ModUninit() {
    Wh_Log(L"Rekordbox Ultimate uninit");

    if (g_stopEvent) SetEvent(g_stopEvent);
    if (g_workerThread) {
        WaitForSingleObject(g_workerThread, INFINITE);
        CloseHandle(g_workerThread);
        g_workerThread = nullptr;
    }
    if (g_monitorThread) {
        WaitForSingleObject(g_monitorThread, INFINITE);
        CloseHandle(g_monitorThread);
        g_monitorThread = nullptr;
    }
    if (g_themeThread) {
        WaitForSingleObject(g_themeThread, INFINITE);
        CloseHandle(g_themeThread);
        g_themeThread = nullptr;
    }
    InterlockedExchange(&g_pendingTheme, 0);
    InterlockedExchange(&g_pendingAccent, 0);
    // The colours on screen stay until the next theme change or restart; the
    // table goes back to the original blue so later changes use it again.
    RestorePaletteTable();
    if (g_origColourRgb) RestoreCodeColours();

    if (g_restoreOnUnload) {
        // Restaurar el popup Agent solo si el proceso y la firma siguen coincidiendo.
        for (const auto& item : g_agentTargets) {
            if (!item.hidByUs || !IsWindow(item.hwnd)) continue;

            DWORD pid = 0;
            GetWindowThreadProcessId(item.hwnd, &pid);
            if (pid != item.pid || !IsAgentExecutable(pid)) continue;

            const AgentWindowInfo info = ReadAgentWindowInfo(item.hwnd);
            const wchar_t* reason = nullptr;
            if (IsAgentPromotionalWindow(info, &reason) && !info.visible) {
                ShowWindowAsync(item.hwnd, SW_SHOWNOACTIVATE);
                Wh_Log(L"AGENT_POPUP_RESTORE_REQUESTED hwnd=%p pid=%lu", item.hwnd, pid);
            }
        }

        // Restaurar el banner solo si conserva la misma relacion padre/hijo y geometria.
        for (const auto& item : g_bannerTargets) {
            if (!item.hidByUs || !IsWindow(item.hwnd) || !IsWindow(item.mainHwnd)) continue;
            if (GetParent(item.hwnd) != item.mainHwnd) continue;

            const BannerWindowInfo mainInfo = ReadBannerWindowInfo(item.mainHwnd);
            const BannerWindowInfo bannerInfo = ReadBannerWindowInfo(item.hwnd);
            const wchar_t* reason = nullptr;
            if (IsStudioPlanBannerCandidate(item.hwnd, item.mainHwnd,
                                            bannerInfo, mainInfo, &reason) &&
                !bannerInfo.visible) {
                ShowWindowAsync(item.hwnd, SW_SHOWNOACTIVATE);
                Wh_Log(L"BANNER_RESTORE_REQUESTED hwnd=%p", item.hwnd);
            }
        }
    }

    g_agentTargets.clear();
    g_agentPreviousWindows.clear();
    g_agentPids.clear();
    g_bannerTargets.clear();

    if (g_stopEvent) {
        CloseHandle(g_stopEvent);
        g_stopEvent = nullptr;
    }

    // Devolver el mixer a sus valores originales.
    MixerRestore();
}
