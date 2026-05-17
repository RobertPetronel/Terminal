#pragma once
#include <SDL2/SDL.h>
#include <string>
#include <vector>
#include "calculator.h"
#include "history.h"

class TerminalUI
{
public:
    TerminalUI();
    ~TerminalUI();
    void run();

private:
    bool initialize();
    void shutdown();
    void render();
    void add_output(const std::string& text);
    void wrap_and_append(const std::string& line);
    void render_text(const std::string& text, int x, int y, SDL_Color color);
    size_t max_chars_per_line() const;

    calculator calc;
    History<std::string> history;
    std::vector<std::string> output_lines;
    std::string current_input;
    size_t history_index;
    int width;
    int height;
    SDL_Window* window;
    SDL_Renderer* renderer;
    bool running;

    // constante pentru GUI:
    static const uint8_t font_data[95][5];
    static constexpr int FONT_WIDTH = 5;
    static constexpr int FONT_HEIGHT = 7;
    static constexpr int FONT_SCALE = 2;
    static constexpr int LINE_SPACING = 6;
};
