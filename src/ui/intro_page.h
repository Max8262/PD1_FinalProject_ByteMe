// intro_page.h
// <AI assisted>
// The "How to play" page shown before a Freeplay game starts. It explains
// the goal, the items and the controls, so the side panel during play only
// has to show the numbers.
//
// The text of the page is in three lists at the top of intro_page.cpp.
// To change what the page says, edit those lists; the drawing code below
// them lays out whatever they contain.
#pragma once  // Read this header only once per .cpp file.

// What the player asked for this frame.
enum class IntroAction { None, Start, Back };

// Handles the keys and draws the page. Call once per frame.
// Enter (or the Start button) returns Start; Esc (or Back) returns Back.
IntroAction updateAndDrawIntroPage();
