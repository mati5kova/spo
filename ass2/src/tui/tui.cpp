#include "tui/tui.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <format>
#include <mutex>
#include <span>
#include <sstream>
#include <string>
#include <thread>

#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/node.hpp>
#include <ftxui/screen/screen.hpp>

using namespace ftxui;

Tui::Tui(Machine &machine, std::istream &reader)
    : machine_(machine),
      reader_(reader) {
    machine.setDevice(1, std::make_unique<OutputDevice>(output_));
    machine.setDevice(2, std::make_unique<OutputDevice>(output_));
    machine.setErrorStream(output_);
}

void Tui::run() {
    const auto startButton = Button("Start", [this] { machine_.start(); });
    const auto stepButton = Button("Step", [this] { machine_.step(); });
    const auto stopButton = Button("Stop", [this] { machine_.stop(); });

    const auto controls = Container::Horizontal({
        startButton,
        stepButton,
        stopButton
    });

    const auto registers = Renderer(controls, [this, controls] {
        return vbox({
            renderRegisters_(),
            separator(),
            controls->Render(),
            filler()
        });
    });

    const auto memory = Renderer([&] { return renderMemory_(); });
    const auto output = createOutputComponent_();

    const auto top = ResizableSplitLeft(registers, memory, &registersWidth_);
    auto split = ResizableSplitTop(top, output, &topHeight_);

    const auto main = Renderer(split, [&, split] {
        std::scoped_lock lock(machine_.stateMutex());
        return vbox({
                   split->Render() | flex,
                   separator(),
                   renderStatusBar_(),
               }) | border;
    });

    // Stacked: prvi otrok je na vrhu -> okno z zaslonom lebdi nad main view
    auto root = Container::Stacked({
        createScreenWindow_() | Maybe(&GUIVisible_),
        main,
    });
    root |= CatchEvent([&](const Event &e) {
        if (e == Event::Character('q')) {
            screen_.Exit();
            return true;
        }
        // reset
        if (e == Event::r || e == Event::R) {
            machine_.reset(reader_);
            return true;
        }
        // listanje po pomnilniku
        if (e == Event::ArrowLeft) {
            memPage_ = std::max(memPage_ - 1, 0);
            return true;
        }
        if (e == Event::ArrowRight) {
            memPage_ = std::min(memPage_ + 1, MEM_PAGES - 1);
            return true;
        }
        // frekvenca
        if (e == Event::Character('+') || e == Event::i || e == Event::I) {
            machine_.incSpeed();
            return true;
        }
        if (e == Event::Character('-') || e == Event::d || e == Event::D) {
            machine_.decSpeed();
            return true;
        }
        // GUI
        if (e == Event::G || e == Event::g) {
            GUIVisible_ = !GUIVisible_;
            return true;
        }
        return false;
    });

    // FTXUI izrise samo ob dogodku ->
    // med izvajanjem programa vsakih 50 ms posljemo prazen dogodek, da se registri, pomnilnik in output osvezijo
    std::jthread refresher([this](const std::stop_token &st) {
        while (!st.stop_requested()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            screen_.PostEvent(Event::Custom);
        }
    });

    screen_.Loop(root);
}

Element Tui::renderRegisters_() const {
    auto reg = [](const std::string &name, std::uint64_t value, int digits = 6) -> Element {
        return hbox({
            text(name) | size(WIDTH, EQUAL, 4), // ime registra

            text(std::format("0x{:0{}X}", value, digits)) | bold | size(WIDTH, EQUAL, 16), //

            text(std::format("[0d{}]", value)) | size(WIDTH, EQUAL, 22),

            text(std::format("[0b{:0{}b}]", value, digits * 4))
        });
    };

    return vbox({
        reg("A", machine_.getReg(REG_A)),
        reg("X", machine_.getReg(REG_X)),
        reg("L", machine_.getReg(REG_L)),
        reg("S", machine_.getReg(REG_S)),
        reg("T", machine_.getReg(REG_T)),
        reg("B", machine_.getReg(REG_B)),
        reg("SW", machine_.getReg(REG_SW)),
        reg("F", machine_.getReg(REG_F), 12),
        reg("PC", machine_.getReg(REG_PC))
    });
}

// naslov | 16 bajtov (XX) | ascii ('.' za 0 in neizpisljive znake)
Element Tui::renderMemory_() const {
    const std::uint32_t start = memPage_ * MEM_PAGE_SIZE;
    const auto bytes = machine_.getBytes(start, MEM_PAGE_SIZE);

    // ali je naslov a v obmocju [addr, addr + len)
    const auto in = [](const Machine::LRACCESSED_T &accessed, const std::uint32_t a) {
        return accessed && a >= accessed->first && a < accessed->first + accessed->second;
    };
    const auto lastRead = machine_.getLastRead();
    const auto lastWrite = machine_.getLastWrite();
    const auto currInstr = machine_.getCurrInstruction();

    Elements rows;
    for (int row = 0; row < MEM_ROWS; row++) {
        const std::uint32_t rowAddr = start + row * MEM_ROW_SIZE;
        Elements hex;
        std::string ascii;
        for (int col = 0; col < MEM_ROW_SIZE; col++) {
            const std::uint8_t currByte = bytes[row * MEM_ROW_SIZE + col];
            auto terminalCell = text(std::format("{:02X}", currByte));

            if (in(lastWrite, rowAddr + col)) {
                terminalCell |= color(Color::Green) | bold;
            } else if (in(lastRead, rowAddr + col)) {
                terminalCell |= color(Color::Yellow) | bold;
            } else if (in(currInstr, rowAddr + col)) {
                terminalCell |= bgcolor(Color::GrayDark);
            }

            hex.push_back(terminalCell);
            hex.push_back(text(" "));
            ascii += std::isprint(currByte) ? static_cast<char>(currByte) : '.';
        }
        rows.push_back(hbox({
            text(std::format("{:05X}  ", rowAddr)),
            hbox(std::move(hex)), text(" " + ascii)
        }));
    }
    rows.push_back(text("")); // '\n'
    rows.push_back(text("<- previous page         next page ->") | center);

    return hbox({
        vbox(rows),
        filler()
    });
}

Element Tui::renderOutput_() const {
    Elements lines;
    const auto output = output_.str();

    const auto lineCount = std::ranges::count(output, '\n') + (!output.empty() && output.back() != '\n');

    const auto width = std::to_string(lineCount).size();

    std::istringstream in(output);
    std::size_t lineIndex = 1;

    for (std::string line; std::getline(in, line);) {
        lines.push_back(hbox({
            text(std::format("{:>{}}", lineIndex++, width)) | dim,
            text("  "),
            text(line)
        }));
    }

    return vbox(std::move(lines))
           | focusPositionRelative(0.0f, outputScroll_)
           | vscroll_indicator
           | yframe
           | flex;
}

Component Tui::createOutputComponent_() {
    return Renderer([this] {
        return renderOutput_();
    }) | CatchEvent([this](Event event) {
        if (!event.is_mouse()) return false;

        if (event.mouse().button == Mouse::WheelUp) {
            outputScroll_ = std::max(0.0f, outputScroll_ - 0.05f);
            return true;
        }
        if (event.mouse().button == Mouse::WheelDown) {
            outputScroll_ = std::min(1.0f, outputScroll_ + 0.05f);
            return true;
        }
        return false;
    });
}

Element Tui::renderStatusBar_() const {
    const Element state =
            machine_.isHalted()
                ? text("HALTED") | color(Color::Red)
                : machine_.isRunning()
                      ? text("RUNNING") | color(Color::Green)
                      : text("READY") | color(Color::Yellow);
    return hbox({
        state | bold,
        separator(),
        text(std::format("Frequency: {}Hz", machine_.getSpeed())),
        filler(),
        text("Toggle graphical screen [G]")
    });
}

namespace {
// bajt -> barva
// format piksla: xxRRGGBB (2 bita na komponento, zgornja 2 bita se ignorirata)
Color decodePixel(const std::uint8_t px) {
    const auto scale = [](const int val) {
        // Color::RGB za vsako komponento hoce std::uint8_t zato pomnozimo z (255/3 = 85) da zapolnimo prostor in basically ohranimo barvno jakost
        return static_cast<std::uint8_t>(val * 85);
    };
    return Color::RGB(
        scale((px >> 4) & 0b11),
        scale((px >> 2) & 0b11),
        scale(px & 0b11)
    );
}

// izrise 128x128 pixlov hardcoded za zdaj
// izrise jih v 128x64 terminal cell-ov ker je terminal cell cca dvakrat visji kot je sirok
class ScreenNode : public ftxui::Node {
public:
    explicit ScreenNode(std::span<const std::uint8_t> pixels) {
        std::ranges::copy(pixels, pixels_.begin()); // kopija ker se izrise sele po sprostitvi mutexa
    }

    void ComputeRequirement() override {
        requirement_.min_x = SCREEN_SIZE;
        requirement_.min_y = SCREEN_SIZE / 2;
    }

    void Render(Screen &screen) override {
        for (int y = 0; y < SCREEN_SIZE / 2; y++) { // polovica od SCREEN_SIZE v y smeri (128 x [64])
            for (int x = 0; x < SCREEN_SIZE; x++) {
                const int actualXCord = box_.x_min + x;
                const int actualYCord = box_.y_min + y;

                if (actualXCord > box_.x_max || actualYCord > box_.y_max) {
                    continue; // okno je lahko izven terminala
                }

                auto &cell = screen.CellAt(actualXCord, actualYCord);
                // trik iz editorja da lahko v en terminal cell zapisemo polovico dveh pixlov (y/2) kot foreground tega znaka in polovico kot background
                cell.character = "▀";
                cell.foreground_color = decodePixel(pixels_[(2 * y) * SCREEN_SIZE + x]);
                cell.background_color = decodePixel(pixels_[(2 * y + 1) * SCREEN_SIZE + x]);
            }
        }
    }

private:
    std::array<std::uint8_t, SCREEN_SIZE * SCREEN_SIZE> pixels_{};
};
}

Element Tui::renderScreen_() const {
    return ftxui::Make<ScreenNode>(machine_.getBytes(SCREEN_ADDR, SCREEN_SIZE * SCREEN_SIZE));
}

Component Tui::createScreenWindow_() {
    constexpr bool allowResizable = true;
    return Window({
        .inner = Renderer([this] {
            std::scoped_lock lock(machine_.stateMutex());
            return renderScreen_();
        }),
        .title = "128x128 resizable (cropable) GUI",
        .left = &GUILeft_,
        .top = &GUITop_,
        .width = SCREEN_SIZE + 2, // + okvir (levo ind esno)
        .height = SCREEN_SIZE / 2 + 2,
        .resize_left = allowResizable,
        .resize_right = allowResizable,
        .resize_top = allowResizable,
        .resize_down = allowResizable,
    });
}
