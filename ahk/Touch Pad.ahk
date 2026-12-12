#SingleInstance Force

; Constants
WM_TOUCH := 0x0240
TOUCHEVENTF_MOVE := 0x0001
TOUCHEVENTF_DOWN := 0x0002
TOUCHEVENTF_UP := 0x0004

; Register the window to receive touch input
hwnd := A_ScriptHwnd
if !DllCall("user32.dll\RegisterTouchWindow", "Ptr", hwnd, "UInt", 0)
{
    MsgBox("Failed to register touch window. Error: " . A_LastError)
    ExitApp()
}

; Set up message handler
OnMessage(WM_TOUCH, HandleWMTouch)

; Unregister touch window when script exits
OnExit(UnregisterTouchWindow)  ; Fixed this line

HandleWMTouch(wParam, lParam, msg, hwnd)
{
    static cbSize := 48  ; Size of the TOUCHINPUT structure

    cInputs := wParam & 0xFFFF  ; Number of touch inputs
    hTouchInput := lParam

    ; Create a Buffer to hold the TOUCHINPUT array
    tiSize := cbSize * cInputs
    ti := Buffer(tiSize)

    if DllCall("user32.dll\GetTouchInputInfo", "Ptr", hTouchInput, "UInt", cInputs, "Ptr", ti.Ptr, "Int", cbSize)
    {
        touchPoints := []  ; Array to hold touch point data

        Loop cInputs
        {
            idx := A_Index - 1
            offset := idx * cbSize

            ; Access the TOUCHINPUT structure fields
            x := NumGet(ti, offset + 0, "Int") / 100
            y := NumGet(ti, offset + 4, "Int") / 100
            id := NumGet(ti, offset + 8, "UInt")
            flags := NumGet(ti, offset + 12, "UInt")

            ; Determine event type
            if (flags & TOUCHEVENTF_DOWN)
                eventType := "Down"
            else if (flags & TOUCHEVENTF_UP)
                eventType := "Up"
            else if (flags & TOUCHEVENTF_MOVE)
                eventType := "Move"
            else
                eventType := "Unknown"

            ; Display the touch point data
            tooltip := Format("ID: {}`nEvent: {}`nPosition: ({}, {})", id, eventType, x, y)
            ToolTip(tooltip, x, y)
        }
    }
    else
    {
        MsgBox("GetTouchInputInfo failed. Error: " . A_LastError)
    }

    ; Close the touch input handle
    DllCall("user32.dll\CloseTouchInputHandle", "Ptr", hTouchInput)
    return 0
}

UnregisterTouchWindow()  ; Ensure this function is defined after OnExit
{
    hwnd := A_ScriptHwnd
    DllCall("user32.dll\UnregisterTouchWindow", "Ptr", hwnd)
}
