#pragma once
#include <sstream>

#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>

#include "machine/machine.hpp"

constexpr uint32_t SCREEN_ADDR = 0x0A000; // graficni zaslon 128x128
constexpr int SCREEN_SIZE = 128;

// pogled pomnilnika: ena stran = MEM_ROWS vrstic po MEM_ROW_SIZE bajtov
// defaultno je 256B page - mogoce dodej da je resizable glede na kolicino prostora (ftxui::box) ampak zdej se mi tega ne da
constexpr int MEM_ROW_SIZE = 16;
constexpr int MEM_ROWS = 16;
constexpr int MEM_PAGE_SIZE = MEM_ROW_SIZE * MEM_ROWS;
constexpr int MEM_PAGES = MAX_ADDRESS / MEM_PAGE_SIZE;

class Tui {
public:
    explicit Tui(Machine &machine, std::istream &reader);

    void run();

private:
    ftxui::Element renderRegisters_() const; // levo zgoraj + Start/Stop/Step
    ftxui::Element renderMemory_() const; // desno zgoraj: naslov | bajti | ascii
    ftxui::Element renderOutput_() const; // spodnja polovica: izhod naprave 1
    ftxui::Component createOutputComponent_();
    ftxui::Element renderStatusBar_() const; // frekvenca + toggle screen
    ftxui::Element renderScreen_() const; // okno 128x128 iz SCREEN_ADDR
    ftxui::Component createScreenWindow_(); // premicno okno z zaslonom

    Machine &machine_;
    std::istream &reader_;

    std::ostringstream output_; // naprava 1 + izpis napak
    float outputScroll_ = 1.0f;

    int memPage_ = 0;
    bool GUIVisible_ = false;
    int GUILeft_ = 4; // pozicija GUI okna (lahko vleces - ftxui::Window vzame reference)
    int GUITop_ = 2;
    int registersWidth_ = 100; // sirina levega panela (registri)
    int topHeight_ = 18; // visina zgornjega dela (registri + memory)

    ftxui::ScreenInteractive screen_ = ftxui::ScreenInteractive::Fullscreen();
};
