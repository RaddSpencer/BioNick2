// Controllers that aren't XInput (PlayStation, Switch, arcade sticks, generic USB pads and adapters) through DirectInput 8 (dinput_pads.cpp).
#pragma once
#include <windows.h>
#include <xinput.h>

// Starts the thread that finds and opens DirectInput pads (once). BCR2_NO_DINPUT leaves DirectInput off.
void dinput_pads_start();
// True when BCR2_DINPUT_ALL is set: every pad, Xbox ones too, is read through DirectInput and XInput isn't used (for testing this path).
bool dinput_pads_all();
// Up to this many DirectInput pads are open at once.
constexpr int kDinputMax = 4;
// Reads DirectInput pad slot 0..kDinputMax-1 in XInput's form (button bits, sticks -32767..32767 with up positive, triggers 0..255).
// The packet number changes whenever the state does. False when nothing is in that slot or it stopped answering.
bool dinput_pad_read(int slot, XINPUT_STATE& out);
