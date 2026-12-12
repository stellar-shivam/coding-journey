#Requires AutoHotkey v2.0
#SingleInstance Force

; ==========================================
; AUTO-ELEVATE TO ADMIN (For Power Service Toggles)
; ==========================================
if !A_IsAdmin {
    try {
        Run('*RunAs "' A_AhkPath '" "' A_ScriptFullPath '"')
    }
    ExitApp()
}

; ==========================================
; DIRECT ACPI BATTERY POLLING (NO HWINFO NEEDED)
; ==========================================

; ==========================================
; CLICK-THROUGH BATTERY WATTAGE HUD
; ==========================================
global batHud := Gui("+AlwaysOnTop -Caption +ToolWindow +E0x20")
batHud.BackColor := "121212"
batHud.SetFont("s9 Bold cE0E0E0", "Segoe UI")
global batText := batHud.AddText("w155 Center", "--.- W | --°C")
WinSetTransparent(210, batHud)
batHud.Show("NoActivate x" (A_ScreenWidth - 170) " y" (A_ScreenHeight - 78))

SetTimer(UpdateBatteryTray, 3000)
UpdateBatteryTray()

UpdateBatteryTray() {
    static hBat := 0, batTag := 0

    if (!hBat) {
        hBat := OpenBatteryHandle()
        if (!hBat)
            return
    }

    ; 1. Get Battery Tag (IOCTL_BATTERY_QUERY_TAG = 0x294040)
    if (!batTag) {
        waitBuf := Buffer(4, 0), tagBuf := Buffer(4, 0), bytes := 0
        if !DllCall("DeviceIoControl", "Ptr", hBat, "UInt", 0x294040, "Ptr", waitBuf, "UInt", 4, "Ptr", tagBuf, "UInt", 4, "UInt*", &bytes, "Ptr", 0) {
            DllCall("CloseHandle", "Ptr", hBat), hBat := 0
            return
        }
        batTag := NumGet(tagBuf, 0, "UInt")
    }

    ; 2. Force Fresh Hardware Read (IOCTL_BATTERY_QUERY_STATUS = 0x29404C)
    bws := Buffer(20, 0)
    NumPut("UInt", batTag, bws, 0) ; Timeout = 0 forces immediate EC query
    bs := Buffer(16, 0), bytes := 0

    if !DllCall("DeviceIoControl", "Ptr", hBat, "UInt", 0x29404C, "Ptr", bws, "UInt", 20, "Ptr", bs, "UInt", 16, "UInt*", &bytes, "Ptr", 0) {
        batTag := 0 ; Tag invalidated (e.g., after sleep), re-fetch next tick
        return
    }

    state  := NumGet(bs, 0, "UInt") ; 0x1 = AC Online
    rateMw := NumGet(bs, 12, "Int") ; Negative = discharging, Positive = charging
    watts  := (rateMw = -2147483648) ? 0.00 : Round(Abs(rateMw) / 1000, 2)

    ; Grab % from lightweight GetSystemPowerStatus
    sps := Buffer(12, 0)
    pct := DllCall("GetSystemPowerStatus", "Ptr", sps) ? NumGet(sps, 2, "UChar") : 0

    temp := GetCpuTemp()

    global batText
    if (state & 0x1)
        batText.Value := "+" . watts . " W (" . pct . "%) | " . temp
    else
        batText.Value := "-" . watts . " W (" . pct . "%) | " . temp
}

GetCpuTemp() {
    static wmi := 0
    maxTemp := 0
    try {
        if !wmi
            wmi := ComObjGet("winmgmts:\\.\root\wmi")
        for tz in wmi.ExecQuery("SELECT CurrentTemperature FROM MSAcpi_ThermalZoneTemperature") {
            c := Round((tz.CurrentTemperature / 10) - 273.15)
            if (c > maxTemp && c < 125)
                maxTemp := c
        }
    }
    return maxTemp > 0 ? maxTemp . "°C" : "--°C"
}

OpenBatteryHandle() {
    ; GUID_DEVICE_BATTERY = {72631E54-78A4-11D0-BCF7-00AA00B7B32A}
    guid := Buffer(16, 0)
    NumPut("UInt", 0x72631E54, "UShort", 0x78A4, "UShort", 0x11D0, guid, 0)
    NumPut("UChar", 0xBC, "UChar", 0xF7, "UChar", 0x00, "UChar", 0xAA, "UChar", 0x00, "UChar", 0xB7, "UChar", 0xB3, "UChar", 0x2A, guid, 8)

    hDev := DllCall("setupapi\SetupDiGetClassDevsW", "Ptr", guid, "Ptr", 0, "Ptr", 0, "UInt", 0x12, "Ptr")
    if (hDev = -1)
        return 0

    did := Buffer(32, 0), NumPut("UInt", 32, did, 0)
    if !DllCall("setupapi\SetupDiEnumDeviceInterfaces", "Ptr", hDev, "Ptr", 0, "Ptr", guid, "UInt", 0, "Ptr", did) {
        DllCall("setupapi\SetupDiDestroyDeviceInfoList", "Ptr", hDev)
        return 0
    }

    req := 0
    DllCall("setupapi\SetupDiGetDeviceInterfaceDetailW", "Ptr", hDev, "Ptr", did, "Ptr", 0, "UInt", 0, "UInt*", &req, "Ptr", 0)
    det := Buffer(req, 0), NumPut("UInt", 8, det, 0) ; cbSize = 8 on 64-bit AHK
    DllCall("setupapi\SetupDiGetDeviceInterfaceDetailW", "Ptr", hDev, "Ptr", did, "Ptr", det, "UInt", req, "UInt*", &req, "Ptr", 0)
    devPath := StrGet(det.Ptr + 4, "UTF-16")
    DllCall("setupapi\SetupDiDestroyDeviceInfoList", "Ptr", hDev)

    h := DllCall("CreateFileW", "Str", devPath, "UInt", 0xC0000000, "UInt", 3, "Ptr", 0, "UInt", 3, "UInt", 0, "Ptr", 0, "Ptr")
    return (h = -1) ? 0 : h
}
; ==========================================
; OMENMON CLI FAN & GRAPHICS CONTROLLER
; ==========================================
global OMENMON := "C:\Program Files\OmenMon\OmenMon.exe" ; <-- update if different
global fanState := 0 ; 0 = Auto, 1 = Silent/Low, 2 = Off

; ==========================================
; SHARED THORIUM FLAGS
; ==========================================
global thoriumFlags := '--disk-cache-dir="R:\ThoriumCache" --disk-cache-size=134217728 --media-cache-size=1 --enable-gpu-rasterization --enable-zero-copy --ignore-gpu-blocklist --use-angle=vulkan'

; ==========================================
; CAPSLOCK MODIFIER & TOGGLE LOGIC
; ==========================================

*CapsLock:: {
    if KeyWait("CapsLock", "T0.2") {
        SetCapsLockState(!GetKeyState("CapsLock", "T"))
    }
}

IsCapsLockHeld() {
    return GetKeyState("CapsLock", "P")
}

; ==========================================
; HOTKEYS (Active only while holding CapsLock)
; ==========================================

#HotIf IsCapsLockHeld()

t::ActivateOrRun("Thorium", '"C:\Users\HP\AppData\Local\Thorium\Application\thorium.exe" ' . thoriumFlags)

; 1. Discord (CapsLock + D)
d::ActivateOrRun("Discord", '"C:\Users\HP\AppData\Local\Thorium\Application\chrome_proxy.exe" --profile-directory=Default --app-id=mfhpbolkhgobaabcbabdlnhidbjpoogc ' . thoriumFlags)

; 2. Gemini (CapsLock + G)
g::ActivateOrRun("Gemini", '"C:\Users\HP\AppData\Local\Thorium\Application\chrome_proxy.exe" --profile-directory=Default --app-id=icbpobhopkdhalmjlihbgleihijcbfcg ' . thoriumFlags)

; 3. Instagram (CapsLock + I)
i::ActivateOrRun("Instagram", '"C:\Users\HP\AppData\Local\Thorium\Application\chrome_proxy.exe" --profile-directory=Default --app-id=akpamiohjfcnimfljfndmaldlcfphjmp ' . thoriumFlags)

; 4. YouTube Music (CapsLock + M)
m::ActivateOrRun("YouTube Music", '"C:\Users\HP\AppData\Local\Thorium\Application\chrome_proxy.exe" --profile-directory=Default --app-id=cinhimbnkkaeohfgghhklpknlkffjgod ' . thoriumFlags)

; 5. YouTube (CapsLock + Y)
y::ActivateOrRun("YouTube", '"C:\Users\HP\AppData\Local\Thorium\Application\chrome_proxy.exe" --profile-directory=Default --app-id=agimnkijcaahngcdmfeangaknmldooml ' . thoriumFlags)

; 6. Model Selector & Launcher on :8080 (CapsLock + L)
l::ShowModelPicker()

f::CycleFanMode()

; 8. Helix Text / Quick Chat (CapsLock + H)
h::RunHelixVoiceMode()

; 9. Helix Voice Mode with Mic (CapsLock + V)
v::RunHelixDirectVoice()

; 10. Stop Helix Voice / Emergency Mute (CapsLock + Esc)
Escape::StopHelix()

; 11. Toggle Helix Anime Mascot (CapsLock + A)
a::ToggleHelixMascot()

p::ApplyPowerState(IsOnBattery(), true)

w:: {
    global batHud
    if DllCall("IsWindowVisible", "Ptr", batHud.Hwnd)
        batHud.Hide()
    else
        batHud.Show("NoActivate")
}

#HotIf

; Dedicated Copilot Key on HP Victus Laptop (Shift + Win + F23)
*+#F23::RunHelixVoiceMode()

; ==========================================
; FUNCTIONS & BACKGROUND ROUTINES
; ==========================================

global gsStatusFile := "D:\llama\gs_status.txt"
global gsLastStatus := "Starting search..."
global gsWorkerPid := 0
global gsDoneTick := 0
global gsTipX := 0
global gsTipY := 0
global gsTipInit := false

ActivateOrRun(winTitle, targetPath) {
    if WinExist(winTitle)
        WinActivate(winTitle)
    else
        Run(targetPath)
}

GetModelProfiles() {
    return [
        Map(
            "label", "[DEFAULT] Qwen2.5-Coder-7B (Best conversation | -ngl 28 -c 8192 | temp 0.65)",
            "file", "D:\llama\models\Qwen2.5-Coder-7B-Instruct-Q4_K_M.gguf",
            "ngl", 28,
            "ctx", 8192,
            "threads", 6,
            "temp", 0.65,
            "top_k", 40,
            "top_p", 0.90,
            "min_p", 0.05,
            "rep_pen", 1.08,
            "jinja", true
        ),
        Map(
            "label", "[Lightweight] LFM3-1.7B (Ultra-fast, lowest VRAM | -c 8192 | temp 0.25)",
            "file", "D:\llama\models\LFM3-1.7B-Q4_K_M.gguf",
            "ngl", 99,
            "ctx", 8192,
            "threads", 4,
            "temp", 0.25,
            "top_k", 50,
            "top_p", 1.00,
            "min_p", 0.00,
            "rep_pen", 1.10,
            "jinja", true,
            "reasoning", "off"
        ),
        Map(
            "label", "[Lightweight] Qwen2.5-1.5B Ultra-Fast (~1.1GB VRAM | -c 8192 | temp 0.65)",
            "file", "D:\llama\models\Qwen2.5-1.5B-Instruct-Q4_K_M.gguf",
            "ngl", 99,
            "ctx", 8192,
            "threads", 4,
            "temp", 0.65,
            "top_p", 0.90,
            "min_p", 0.05,
            "rep_pen", 1.05,
            "jinja", true
        ),
        Map(
            "label", "[Tier 2] Gemma 4 E4B (Heavy Reasoning | -ngl 99 -c 32768 | temp 0.15)",
            "file", "D:\llama\models\gemma-4-E4B-it-Q4_K_M.gguf",
            "ngl", 99,
            "ctx", 32768,
            "threads", 4,
            "temp", 0.15,
            "top_p", 0.90,
            "min_p", 0.05,
            "rep_pen", 1.05,
            "jinja", true
        ),
        Map(
            "label", "[Tier 2] Qwen2-VL-2B Vision (Q4_K_M + mmproj | -ngl 99 -c 8192 | temp 0.20)",
            "file", "D:\llama\models\Qwen2-VL-2B-Instruct-Q4_K_M.gguf",
            "mmproj", "D:\llama\models\mmproj-Qwen2-VL-2B-Instruct-f16.gguf",
            "ngl", 99,
            "ctx", 8192,
            "threads", 4,
            "temp", 0.20,
            "top_p", 0.85,
            "min_p", 0.05,
            "rep_pen", 1.05,
            "jinja", true
        )
    ]
}

ShowModelPicker() {
    profiles := GetModelProfiles()
    modelMenu := Menu()

    for idx, p in profiles {
        hasBase := FileExist(p["file"])
        hasMmproj := !p.Has("mmproj") || FileExist(p["mmproj"])
        isReady := hasBase && hasMmproj
        itemText := p["label"] . (isReady ? "" : " [Missing GGUF]")
        modelMenu.Add(itemText, LaunchSelectedModel.Bind(p))
        if !isReady
            modelMenu.Disable(itemText)
    }

    modelMenu.Add()
    modelMenu.Add("Stop llama-server Only", (*) => StopLlamaServer(true))
    modelMenu.Show()
}

StopLlamaServer(clearStandby := true) {
    if ProcessExist("llama-server.exe") {
        RunWait('taskkill /F /IM llama-server.exe /T', , "Hide")
        Sleep(500)
    }
    if clearStandby && FileExist("D:\Games\Optima\EmptyStandbyList.exe") {
        RunWait('D:\Games\Optima\EmptyStandbyList.exe StandbyList', , "Hide")
    }
}

LaunchSelectedModel(profile, *) {
    global thoriumFlags
    llamaUrl := "http://127.0.0.1:8080"
    webAppTitle := "127.0.0.1:8080"
    modelPath := profile["file"]
    ngl := profile["ngl"]
    ctx := profile["ctx"]
    threads := profile["threads"]
    temp := profile.Has("temp") ? profile["temp"] : 0.20
    topKOpt := profile.Has("top_k") ? (' --top-k ' . profile["top_k"]) : ''
    topP := profile.Has("top_p") ? profile["top_p"] : 0.90
    minP := profile.Has("min_p") ? profile["min_p"] : 0.05
    repPen := profile.Has("rep_pen") ? profile["rep_pen"] : 1.05
    useJinja := profile.Has("jinja") && profile["jinja"]
    reasoningOpt := profile.Has("reasoning") ? (' --reasoning ' . profile["reasoning"]) : ''
    mmprojOpt := (profile.Has("mmproj") && FileExist(profile["mmproj"])) ? (' --mmproj "' . profile["mmproj"] . '"') : ''

    StopLlamaServer(true)

    serverCmd := '"D:\llama\llama-server.exe" -m "' . modelPath . '" --host 127.0.0.1 --port 8080'
        . ' -ngl ' . ngl . ' -t ' . threads . ' -c ' . ctx
        . ' -ctk q8_0 -ctv q8_0 -fa on'
        . ' --temp ' . temp
        . topKOpt
        . ' --top-p ' . topP
        . ' --min-p ' . minP
        . ' --repeat-penalty ' . repPen
        . (useJinja ? ' --jinja' : ' --no-jinja --chat-template chatml')
        . reasoningOpt
        . mmprojOpt

    pid := 0
    Run(serverCmd, "D:\llama", "Hide", &pid)
    Sleep(800)
    if pid
        try ProcessSetPriority("BelowNormal", pid)

    ToolTip("Starting " . profile["label"] . " (:8080)...")
    SetTimer(() => ToolTip(), -4500)

    ready := false
    Loop 120 {
        out := ""
        try out := ComObject("WScript.Shell").Exec('cmd.exe /c netstat -ano | findstr ":8080 "').StdOut.ReadAll()
        if InStr(out, ":8080") && InStr(out, "LISTENING") {
            ready := true
            break
        }
        Sleep(500)
    }

    if !ready {
        ToolTip("Warning: :8080 didn't open in time")
        SetTimer(() => ToolTip(), -3500)
    }

    if WinExist(webAppTitle) {
        WinActivate(webAppTitle)
    } else {
        appCmd := '"C:\Users\HP\AppData\Local\Thorium\Application\thorium.exe" --profile-directory=Default --app="' . llamaUrl . '" ' . thoriumFlags
        Run(appCmd)
    }
}

UpdateSearchFollowTooltip() {
    global gsStatusFile, gsLastStatus, gsWorkerPid, gsDoneTick, gsTipX, gsTipY, gsTipInit

    CoordMode("Mouse", "Screen")
    CoordMode("ToolTip", "Screen")
    MouseGetPos(&mx, &my)

    targetX := mx + 18
    targetY := my + 18
    if !gsTipInit {
        gsTipX := targetX
        gsTipY := targetY
        gsTipInit := true
    } else {
        gsTipX += (targetX - gsTipX) * 0.14
        gsTipY += (targetY - gsTipY) * 0.14
    }

    drawX := Round(gsTipX)
    drawY := Round(gsTipY)

    if FileExist(gsStatusFile) {
        try {
            txt := Trim(FileRead(gsStatusFile, "UTF-8"))
            if (txt != "")
                gsLastStatus := txt
        }
    }

    workerAlive := (gsWorkerPid && ProcessExist(gsWorkerPid))
    isFinished := (InStr(gsLastStatus, "DONE:") = 1 || InStr(gsLastStatus, "ERROR:") = 1 || !workerAlive)

    if isFinished {
        if (!workerAlive && InStr(gsLastStatus, "DONE:") != 1 && InStr(gsLastStatus, "ERROR:") != 1)
            gsLastStatus := gsLastStatus . "`n(Worker exited—check D:\llama\ask_search.ps1)"

        if (gsDoneTick = 0)
            gsDoneTick := A_TickCount

        ToolTip(gsLastStatus, drawX, drawY)
        if (A_TickCount - gsDoneTick >= 2200) {
            SetTimer(UpdateSearchFollowTooltip, 0)
            ToolTip()
        }
        return
    }

    ToolTip(gsLastStatus, drawX, drawY)
}

^!s:: {
    if FileExist("D:\llama\helix_assistant.py") {
        RunWait('python "D:\llama\helix_assistant.py" --purge-ram', "D:\llama", "Hide")
    }
    ToolTip("RAM Working Sets Trimmed!")
    SetTimer () => ToolTip(), -2000
}

SetTimer(PurgeStandbyRoutine, 300000)

PurgeStandbyRoutine() {
    if IsOnBattery()
        return

    if FileExist("D:\llama\helix_assistant.py") {
        Run('python "D:\llama\helix_assistant.py" --purge-ram', "D:\llama", "Hide")
        Run('python "D:\llama\helix_assistant.py" --heartbeat', "D:\llama", "Hide")
    }
}

RunHelixVoiceMode() {
    helixScript := "D:\llama\helix_assistant.py"
    if !FileExist(helixScript) {
        ToolTip("Missing " . helixScript)
        SetTimer(() => ToolTip(), -2500)
        return
    }

    ib := InputBox("Talk to Helix`n`nType your message:", "Helix", "w440 h140")
    if (ib.Result = "Cancel")
        return

    val := Trim(ib.Value)
    if (val = "")
        return

    KillHelixSpeech()
    ToolTip("Helix: Working on it, Master!")
    SetTimer(() => ToolTip(), -3000)
    escapedVal := StrReplace(val, '"', '\"')
    Run('python "' . helixScript . '" --text "' . escapedVal . '"', "D:\llama", "Hide")
}

KillHelixSpeech() {
    for pidFile in ["D:\llama\helix_tts.pid", "D:\llama\helix_text.pid"] {
        if FileExist(pidFile) {
            try {
                oldPid := Trim(FileRead(pidFile))
                if (oldPid != "")
                    RunWait('taskkill /F /PID ' . oldPid, , "Hide")
                FileDelete(pidFile)
            }
        }
    }
}

RunHelixDirectVoice() {
    helixScript := "D:\llama\helix_assistant.py"
    if !FileExist(helixScript) {
        ToolTip("Missing " . helixScript)
        SetTimer(() => ToolTip(), -2500)
        return
    }
    ToolTip("Starting Helix Voice Mode...")
    SetTimer(() => ToolTip(), -2000)
    Run('cmd.exe /c start "Helix - Voice Companion" python "' . helixScript . '" --voice', "D:\llama")
}

StopHelix() {
    KillHelixSpeech()
    if WinExist("Helix - Voice Companion") {
        WinClose("Helix - Voice Companion")
    }
    if WinExist("Helix - HP Victus Companion") {
        WinClose("Helix - HP Victus Companion")
    }
    RunWait('taskkill /F /FI "WINDOWTITLE eq Helix - Voice Companion*" /T', , "Hide")
    RunWait('taskkill /F /FI "WINDOWTITLE eq Helix - HP Victus Companion*" /T', , "Hide")
    ToolTip("Helix Voice Mode Stopped")
    SetTimer(() => ToolTip(), -2000)
}

global PYTHONW := "C:\Users\HP\AppData\Local\Python\pythoncore-3.14-64\pythonw.exe"

ToggleHelixMascot() {
    global PYTHONW
    mascotScript := "D:\llama\helix_mascot.py"
    mascotPidFile := "D:\llama\helix_mascot.pid"

    if !FileExist(mascotScript) {
        ToolTip("Missing " . mascotScript)
        SetTimer(() => ToolTip(), -2000)
        return
    }

    ; First kill ALL existing mascot instances to prevent duplicates
    RunWait('taskkill /F /FI "IMAGENAME eq pythonw.exe" /FI "WINDOWTITLE eq *mascot*"', , "Hide")

    if FileExist(mascotPidFile) {
        try {
            mPid := Trim(FileRead(mascotPidFile))
            if (mPid != "")
                RunWait('taskkill /F /PID ' . mPid, , "Hide")
            FileDelete(mascotPidFile)
        }
        ToolTip("Helix Mascot Hidden")
        SetTimer(() => ToolTip(), -1500)
        return
    }

    ; Launch with verified pythonw path (no Windows stub redirects)
    Run('"' . PYTHONW . '" "' . mascotScript . '"', "D:\llama")
    ToolTip("Helix Mascot Summoned! 🌸")
    SetTimer(() => ToolTip(), -1500)
}
; ==========================================
; ANDROID-STYLE SMOOTH KINETIC SCROLL (STATE MACHINE)
; ==========================================
global isMButtonDown := false
global isDragging := false
global startX := 0, startY := 0
global lastX := 0, lastY := 0
global scrollVelX := 0.0, scrollVelY := 0.0
global scrollRemX := 0.0, scrollRemY := 0.0

$MButton:: {
    global isMButtonDown, isDragging, startX, startY, lastX, lastY
    global scrollVelX, scrollVelY, scrollRemX, scrollRemY

    CoordMode("Mouse", "Screen")
    MouseGetPos(&startX, &startY)
    lastX := startX
    lastY := startY

    isMButtonDown := true
    isDragging := false
    scrollVelX := 0.0
    scrollVelY := 0.0
    scrollRemX := 0.0
    scrollRemY := 0.0

    SetTimer(ScrollEngineTick, 8)
}

$MButton Up:: {
    global isMButtonDown, isDragging, scrollVelX, scrollVelY

    isMButtonDown := false

    if (!isDragging) {
        SetTimer(ScrollEngineTick, 0)
        Send("{MButton}")
    } else if (Abs(scrollVelY) < 1.5 && Abs(scrollVelX) < 1.5) {
        SetTimer(ScrollEngineTick, 0)
    }
}

~LButton::
~RButton:: {
    global isMButtonDown, scrollVelX, scrollVelY
    if (!isMButtonDown) {
        scrollVelX := 0.0
        scrollVelY := 0.0
        SetTimer(ScrollEngineTick, 0)
    }
}

ScrollEngineTick() {
    global isMButtonDown, isDragging, startX, startY, lastX, lastY
    global scrollVelX, scrollVelY

    dragThreshold := 5
    sensitivityX := 1.5
    sensitivityY := 2.5
    friction := 0.85

    if (isMButtonDown) {
        CoordMode("Mouse", "Screen")
        MouseGetPos(&currX, &currY)

        if (!isDragging && (Abs(currX - startX) > dragThreshold || Abs(currY - startY) > dragThreshold)) {
            isDragging := true
            lastX := currX
            lastY := currY
        }

        if (isDragging) {
            dx := currX - lastX
            dy := currY - lastY
            lastX := currX
            lastY := currY

            if (dx != 0 || dy != 0) {
                stepY := dy * sensitivityY
                stepX := -dx * sensitivityX
                scrollVelY := (scrollVelY * 0.55) + (stepY * 0.45)
                scrollVelX := (scrollVelX * 0.55) + (stepX * 0.45)
                SendSmoothScroll(stepX, stepY)
            } else {
                scrollVelX *= 0.65
                scrollVelY *= 0.65
            }
        }
        return
    }

    ; Glide / Momentum phase (button released)
    scrollVelX *= friction
    scrollVelY *= friction

    if (Abs(scrollVelX) < 0.8 && Abs(scrollVelY) < 0.8) {
        scrollVelX := 0.0
        scrollVelY := 0.0
        SetTimer(ScrollEngineTick, 0)
        return
    }

    SendSmoothScroll(scrollVelX, scrollVelY)
}

SendSmoothScroll(deltaX, deltaY) {
    global scrollRemX, scrollRemY

    scrollRemX += deltaX
    scrollRemY += deltaY

    sendX := Integer(scrollRemX)
    sendY := Integer(scrollRemY)

    scrollRemX -= sendX
    scrollRemY -= sendY

    if (sendY != 0)
        DllCall("mouse_event", "UInt", 0x0800, "Int", 0, "Int", 0, "Int", sendY, "UPtr", 0)
    if (sendX != 0)
        DllCall("mouse_event", "UInt", 0x01000, "Int", 0, "Int", 0, "Int", sendX, "UPtr", 0)
}

; ==========================================
; AUTO BATTERY / AC POWER SERVICE TOGGLE
; ==========================================
OnMessage(0x0218, OnPowerBroadcast)
SetTimer(() => ApplyPowerState(IsOnBattery(), true), -15000)

OnPowerBroadcast(wParam, lParam, msg, hwnd) {
    ; PBT_APMPOWERSTATUSCHANGE (0x000A) fires instantly on plug/unplug
    if (wParam = 0x000A) {
        SetTimer(() => ApplyPowerState(IsOnBattery()), -500)
    }
}

IsOnBattery() {
    buf := Buffer(12, 0)
    if DllCall("GetSystemPowerStatus", "Ptr", buf) {
        return NumGet(buf, 0, "UChar") = 0 ; 0 = Battery, 1 = AC
    }
    return false
}

ApplyPowerState(onBattery, force := false) {
    static lastState := -1
    if (!force && onBattery = lastState)
        return
    lastState := onBattery

    if (onBattery) {
        ; Kill heavy local AI / mascot / overlay apps if running
        StopLlamaServer(false)
        if FileExist("D:\llama\helix_mascot.pid")
            ToggleHelixMascot()

        cmd := 'powercfg -setactive 1b2c0f20-6493-4fdc-a852-a640dc211a26 & '
             . 'powercfg -setdcvalueindex SCHEME_CURRENT SUB_PROCESSOR be337238-0d82-4146-a960-4f3749d470c7 0 & '
             . 'powercfg -setdcvalueindex SCHEME_CURRENT SUB_PROCESSOR PROCTHROTTLEMAX 34 & '
             . 'powercfg -setdcvalueindex SCHEME_CURRENT SUB_PROCESSOR PROCTHROTTLEMAX1 34 & '
             . 'powercfg -setdcvalueindex SCHEME_CURRENT SUB_PROCESSOR 75b0ae3f-bce0-45a7-8c89-c9611c25e100 800 & '
             . 'powercfg -setdcvalueindex SCHEME_CURRENT SUB_PROCESSOR 75b0ae3f-bce0-45a7-8c89-c9611c25e101 800 & '
             . 'powercfg -setactive SCHEME_CURRENT & '
             . 'sc stop wuauserv & sc stop UsoSvc & sc stop SysMain & sc stop DiagTrack & '
             . 'sc stop OmenCap & sc stop HPAppHelperCap & sc stop HPSysInfoCap & '
             . 'taskkill /F /IM Lively.exe /IM Rainmeter.exe >nul 2>&1 & '
             . 'powershell -NoProfile -ExecutionPolicy Bypass -Command "Set-MpPreference -DisableRealtimeMonitoring $true -ScanOnlyIfIdleEnabled $true"'
        Run('cmd.exe /c ' cmd, , "Hide")

	if FileExist(OMENMON)
   	    Run('"' . OMENMON . '" -Bios FanMode=Default Gpu=Min FanLevel=0,0', , "Hide")
        ToolTip("Battery Eco: Event Eco Active & Background Paused")
        SetTimer(() => ToolTip(), -2500)
    } else {
        cmd := 'powercfg -setactive 381b4222-f694-41f0-9685-ff5bb260df2e & '
             . 'sc start wuauserv & sc start UsoSvc & sc start SysMain & sc start DiagTrack & '
             . 'powershell -NoProfile -ExecutionPolicy Bypass -Command "Set-MpPreference -DisableRealtimeMonitoring $false"'
        Run('cmd.exe /c ' cmd, , "Hide")
	if FileExist(OMENMON)
    	    Run('"' . OMENMON . '" -Bios FanMode=Performance Gpu=Max', , "Hide")
        ToolTip("AC Power: Balanced Plan & Services Restored")
        SetTimer(() => ToolTip(), -2500)
    }
}

CycleFanMode() {
    global OMENMON, fanState
    if !FileExist(OMENMON) {
        ToolTip("OmenMon.exe not found at: " . OMENMON)
        SetTimer(() => ToolTip(), -2500)
        return
    }

    fanState := Mod(fanState + 1, 3)
    if (fanState = 0) {
        mode := IsOnBattery() ? "Default" : "Performance"
        Run('"' . OMENMON . '" -Bios FanMode=' . mode, , "Hide")
        ToolTip("Fan: AUTO (" . mode . ")")
    } else if (fanState = 1) {
        Run('"' . OMENMON . '" -Bios FanLevel=20,20', , "Hide")
        ToolTip("Fan: SILENT (Low)")
    } else {
        Run('"' . OMENMON . '" -Bios FanLevel=0,0', , "Hide")
        ToolTip("Fan: OFF (Watch temps!)")
    }
    SetTimer(() => ToolTip(), -2000)
}