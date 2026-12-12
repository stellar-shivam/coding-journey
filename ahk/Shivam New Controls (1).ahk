#SingleInstance
InstallKeybdHook
#include MouseDelta.ahk

;/::MButton

,::LButton
.::RButton

;1::Numpad1
;2::Numpad2
;3::Numpad3
;4::Numpad4

A_HotkeyModifierTimeout := 0
sensModify := 0

RShift & Up::{
	global sensModify := !sensModify
	ToolTip "sensModify := " . sensModify
	SetTimer () => ToolTip(), -600
}

;Tab::LButton

MouseEvent(md, MouseID, obj) { ; parameters for callback function
	global sensModify
	if (sensModify){
		x := Float(obj.xD) * 0.60
		y := Float(obj.yD) * 0.60
		DllCall("mouse_event","UInt",1,"Int", x ,"Int", y,"UInt",0,"Int",0)
	}
}



#SuspendExempt

CapsLock::MButton

toggle := 0
^+k:: ; Ctrl + Alt + K hotkey to toggle always on top
{
	global toggle
	if (toggle := !toggle) {
        ; Hide title and close button
        WinSetStyle("-0xC00000", "A") ; Remove title bar
        WinSetExStyle("-0x80000", "A") ; Remove close button
		WinSetAlwaysOnTop 1, "A"
    } else {
        ; Show title and close button
        WinSetStyle("+0xC00000", "A") ; Restore title bar
        WinSetExStyle("+0x80000", "A") ; Restore close button
		WinSetAlwaysOnTop 0, "A"
    }
}

LControl & RAlt::{
	Suspend
	ToolTip "hotkeys := " . 1 - A_IsSuspended
	SetTimer () => ToolTip(), -600
}
RCtrl::return

Wswitch := 0
Wconstnum := 2
Wnumber := 2

AppsKey & ,::{
	global Wnumber
	global Wconstnum
	if (Wnumber = 2){
		Wnumber := Wconstnum
		ToolTip "Multi Mode"
		SetTimer () => ToolTip(), -600
	}
	else{
		Wnumber := 2
		ToolTip "Dual Mode"
		SetTimer () => ToolTip(), -600
	}
	
}


MsgWSwitch(){
	;ToolTip "Desktop " . Wswitch + 1
	Switch Wswitch
	{
	Case 0:
		ToolTip "Leisure"
	Case 1:
		ToolTip "Work"
	Case 2:
		ToolTip "Coding"
	}
	SetTimer () => ToolTip(), -600
}

AppsKey::{
	global Wswitch := Wswitch + 1
	if (Wswitch < Wnumber){
		Send "#^{Right}"
	}
	else {
		Loop Wnumber
		{
			Send "#^{Left}"
			Sleep 50
		}
		Wswitch := 0
	}
	MsgWSwitch()
}{
	global Wswitch := Wswitch + 1
	if (Wswitch < Wnumber){
		Send "#^{Right}"
	}
	else {
		Loop Wnumber
		{
			Send "#^{Left}"
			Sleep 50
		}
		Wswitch := 0
	}
	MsgWSwitch()
}

~<^C::{
	;ToolTip "copied!"
	;SetTimer () => ToolTip(), -600
}

~<^V::{
	;ToolTip "pasted!"
	;SetTimer () => ToolTip(), -600
}

~<^S::{
	;ToolTip "saved!"
	;SetTimer () => ToolTip(), -600
}

`::{
	global Wswitch := Wswitch + 1
	if (Wswitch < Wnumber){
		Send "#^{Right}"
	}
	else {
		Loop Wnumber
		{
			Send "#^{Left}"
			Sleep 50
		}
		Wswitch := 0
	}
	MsgWSwitch()
}

#SuspendExempt False