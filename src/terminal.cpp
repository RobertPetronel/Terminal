#include "terminal.h"
#include <sstream>
#include <algorithm>
#include <cctype>

const uint8_t TerminalUI::font_data[95][5] = {
    {0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x7D,0x00,0x00},
    {0x00,0x70,0x00,0x70,0x00},
    {0x14,0x7F,0x14,0x7F,0x14},
    {0x12,0x2A,0x7F,0x2A,0x24},
    {0x62,0x64,0x08,0x13,0x23},
    {0x36,0x49,0x55,0x22,0x05},
    {0x00,0x50,0x60,0x00,0x00},
    {0x00,0x1C,0x22,0x41,0x00},
    {0x00,0x41,0x22,0x1C,0x00},
    {0x14,0x08,0x3E,0x08,0x14},
    {0x08,0x08,0x3E,0x08,0x08},
    {0x00,0x05,0x06,0x00,0x00},
    {0x08,0x08,0x08,0x08,0x08},
    {0x00,0x03,0x03,0x00,0x00},
    {0x02,0x04,0x08,0x10,0x20},
    {0x3E,0x45,0x49,0x51,0x3E},
    {0x00,0x21,0x7F,0x01,0x00},
    {0x21,0x43,0x45,0x49,0x31},
    {0x42,0x41,0x51,0x69,0x46},
    {0x0C,0x14,0x24,0x7F,0x04},
    {0x72,0x51,0x51,0x51,0x4E},
    {0x1E,0x29,0x49,0x49,0x06},
    {0x40,0x47,0x48,0x50,0x60},
    {0x36,0x49,0x49,0x49,0x36},
    {0x30,0x49,0x49,0x4A,0x3C},
    {0x00,0x36,0x36,0x00,0x00},
    {0x00,0x35,0x36,0x00,0x00},
    {0x08,0x14,0x22,0x41,0x00},
    {0x14,0x14,0x14,0x14,0x14},
    {0x00,0x41,0x22,0x14,0x08},
    {0x20,0x40,0x45,0x48,0x30},
    {0x26,0x49,0x4F,0x41,0x3E},
    {0x3F,0x44,0x44,0x44,0x3F},
    {0x7F,0x49,0x49,0x49,0x36},
    {0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x22,0x1C},
    {0x7F,0x49,0x49,0x49,0x41},
    {0x7F,0x48,0x48,0x48,0x40},
    {0x3E,0x41,0x49,0x49,0x2F},
    {0x7F,0x08,0x08,0x08,0x7F},
    {0x00,0x41,0x7F,0x41,0x00},
    {0x02,0x01,0x41,0x7E,0x40},
    {0x7F,0x08,0x14,0x22,0x41},
    {0x7F,0x01,0x01,0x01,0x01},
    {0x7F,0x20,0x18,0x20,0x7F},
    {0x7F,0x10,0x08,0x04,0x7F},
    {0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x48,0x48,0x48,0x30},
    {0x3E,0x41,0x45,0x42,0x3D},
    {0x7F,0x48,0x4C,0x4A,0x31},
    {0x31,0x49,0x49,0x49,0x46},
    {0x40,0x40,0x7F,0x40,0x40},
    {0x7E,0x01,0x01,0x01,0x7E},
    {0x7C,0x02,0x01,0x02,0x7C},
    {0x7E,0x01,0x0E,0x01,0x7E},
    {0x63,0x14,0x08,0x14,0x63},
    {0x70,0x08,0x07,0x08,0x70},
    {0x43,0x45,0x49,0x51,0x61},
    {0x00,0x7F,0x41,0x41,0x00},
    {0x20,0x10,0x08,0x04,0x02},
    {0x00,0x41,0x41,0x7F,0x00},
    {0x10,0x20,0x40,0x20,0x10},
    {0x01,0x01,0x01,0x01,0x01},
    {0x00,0x40,0x20,0x10,0x00},
    {0x02,0x15,0x15,0x15,0x0F},
    {0x7F,0x09,0x11,0x11,0x0E},
    {0x0E,0x11,0x11,0x11,0x02},
    {0x0E,0x11,0x11,0x09,0x7F},
    {0x0E,0x15,0x15,0x15,0x0C},
    {0x08,0x3F,0x48,0x40,0x20},
    {0x18,0x25,0x25,0x25,0x3E},
    {0x7F,0x08,0x10,0x10,0x0F},
    {0x00,0x11,0x5F,0x01,0x00},
    {0x02,0x01,0x11,0x5E,0x00},
    {0x7F,0x04,0x0A,0x11,0x00},
    {0x00,0x41,0x7F,0x01,0x00},
    {0x1F,0x10,0x0C,0x10,0x0F},
    {0x1F,0x08,0x10,0x10,0x0F},
    {0x0E,0x11,0x11,0x11,0x0E},
    {0x1F,0x14,0x14,0x14,0x08},
    {0x08,0x14,0x14,0x0C,0x1F},
    {0x1F,0x08,0x10,0x10,0x08},
    {0x09,0x15,0x15,0x15,0x02},
    {0x10,0x7E,0x11,0x01,0x02},
    {0x1E,0x01,0x01,0x02,0x1F},
    {0x1C,0x02,0x01,0x02,0x1C},
    {0x1E,0x01,0x06,0x01,0x1E},
    {0x11,0x0A,0x04,0x0A,0x11},
    {0x18,0x05,0x05,0x05,0x1E},
    {0x11,0x13,0x15,0x19,0x11},
    {0x00,0x08,0x36,0x41,0x00},
    {0x00,0x00,0x7F,0x00,0x00},
    {0x00,0x41,0x36,0x08,0x00},
    {0x08,0x10,0x08,0x04,0x08},
};

TerminalUI::TerminalUI()
    : current_input(), history_index(0), width(800), height(600),
      window(nullptr), renderer(nullptr), running(false)
{
    initialize();
}

TerminalUI::~TerminalUI()
{
    shutdown();
}

// Crearea ferestrei, renderer-ului si initializarea terminalului
bool TerminalUI::initialize()
{
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
        return false;

    window = SDL_CreateWindow("Terminal GUI",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        width, height,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!window)
        return false;

    renderer = SDL_CreateRenderer(window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer)
        return false;

    SDL_StartTextInput();
    add_output("Tasteaza 'help' pentru lista de comenzi.");
    running = true;
    return true;
}

void TerminalUI::shutdown()
{
    SDL_StopTextInput();
    if (renderer)
    {
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }
    if (window)
    {
        SDL_DestroyWindow(window);
        window = nullptr;
    }
    SDL_Quit();
}

void TerminalUI::run()
{
    if (!running)
        return;

    while (running)
    {
        // Procesarea evenimentelor SDL
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            // Inchiderea ferestrei:
            if (event.type == SDL_QUIT)
            {
                running = false;
                break;
            }
            // Redimensionarea ferestrei:
            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_RESIZED)
            {
                width = event.window.data1;
                height = event.window.data2;
            }
            // Input de text ASCII (inclusiv spatii):
            if (event.type == SDL_TEXTINPUT)
            {
                current_input += event.text.text;
            }
            // Apasarea tastelor:
            else if (event.type == SDL_KEYDOWN)
            {
                // Stergerea caracterlui
                if (event.key.keysym.sym == SDLK_BACKSPACE)
                {
                    if (!current_input.empty())
                        current_input.pop_back();
                }
                // Executarea comenzii (apasarea Enter)
                else if (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER)
                {
                    if (current_input.empty())
                        continue;

                    add_output("> " + current_input);
                    if (current_input == "exit")
                    {
                        add_output("Iesire din aplicatie...");
                        running = false;
                        break;
                    }

                    add_output(calc.execute_command_line(current_input));
                    history.push(current_input);
                    history_index = history.size();
                    current_input.clear();
                }
                // Navigarea in istoric
                else if (event.key.keysym.sym == SDLK_UP)
                {
                    if (!history.empty() && history_index > 0)
                    {
                        history_index--;
                        current_input = history.get(history_index);
                    }
                }
                else if (event.key.keysym.sym == SDLK_DOWN)
                {
                    if (!history.empty())
                    {
                        if (history_index + 1 < history.size())
                        {
                            history_index++;
                            current_input = history.get(history_index);
                        }
                        else
                        {
                            history_index = history.size();
                            current_input.clear();
                        }
                    }
                }
            }
        }
        // Redesenarea terminalului
        render();
        SDL_Delay(16);
    }
}

void TerminalUI::render()
{
    // Fundal intunecat, negru cu tente de albastru
    SDL_SetRenderDrawColor(renderer, 12, 12, 24, 255);
    SDL_RenderClear(renderer);

    // Text alb
    SDL_Color text_color = {224, 224, 224, 255};
    // Text pentru input albastru deschis
    SDL_Color prompt_color = {160, 224, 255, 255};

    // Marginea de sus
    int top_margin = 12;
    int header_height = top_margin;

    // Calculam cate linii de output putem afisa in functie de inaltimea ferestrei
    size_t max_lines = (height - header_height - 60) /
        ((TerminalUI::FONT_HEIGHT * TerminalUI::FONT_SCALE) + TerminalUI::LINE_SPACING);
    
    // Afisam doar ultimele max_lines linii din output
    size_t start = 0;
    if (output_lines.size() > max_lines)
        start = output_lines.size() - max_lines;

    // Afisam liniile de output
    int line_y = header_height;
    for (size_t i = start; i < output_lines.size(); ++i)
    {
        render_text(output_lines[i], 12, line_y, text_color);
        line_y += (TerminalUI::FONT_HEIGHT * TerminalUI::FONT_SCALE) + TerminalUI::LINE_SPACING;
    }

    // Afisarea liniei de input
    SDL_SetRenderDrawColor(renderer, 64, 64, 96, 255);
    SDL_Rect input_bg = {10, height - 38, width - 20, 32};
    SDL_RenderFillRect(renderer, &input_bg);

    render_text("> " + current_input, 14, height - 34, prompt_color);
    SDL_RenderPresent(renderer);
}

void TerminalUI::add_output(const std::string& text)
{
    // retinerea liinor de output cu wrap
    std::istringstream stream(text);
    std::string line;
    while (std::getline(stream, line))
    {
        wrap_and_append(line);
    }
}

// Functie care imparte un text lung in linii mai scurte pentru a se potrivi in fereastra
void TerminalUI::wrap_and_append(const std::string& line)
{
    size_t max_chars = max_chars_per_line();
    if (max_chars == 0 || line.size() <= max_chars)
    {
        output_lines.push_back(line);
        return;
    }

    std::string remaining = line;
    while (!remaining.empty())
    {
        if (remaining.size() <= max_chars)
        {
            output_lines.push_back(remaining);
            break;
        }

        size_t split = remaining.rfind(' ', max_chars);
        if (split == std::string::npos || split == 0)
            split = max_chars;

        output_lines.push_back(remaining.substr(0, split));
        remaining = (split < remaining.size() && remaining[split] == ' ') ?
            remaining.substr(split + 1) : remaining.substr(split);
    }
}

// Calcularea numarului maxim de caractere care pot fi afisate pe o linie in functie de latimea ferestrei
size_t TerminalUI::max_chars_per_line() const
{
    int usable_width = width - 24;
    int char_width = (FONT_WIDTH + 1) * FONT_SCALE;
    return usable_width > char_width ?
        static_cast<size_t>(usable_width / char_width) : 1;
}

// Afisarea textului prin intermediul fontolui bitmap (afisarea pixel cu pixel pentru fiecare caracter)
void TerminalUI::render_text(const std::string& text, int x, int y, SDL_Color color)
{
    // Setare culoare text
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    int cursor_x = x;

    // Parcurgerea caracterelor
    for (char ch : text)
    {
        // Sarim caracterele care nu sunt in intervalul 32-126 (caracterele tiparibile)
        if (ch < 32 || ch > 126)
        {
            cursor_x += (FONT_WIDTH + 1) * FONT_SCALE;
            continue;
        }

        // Obtinerea datelor pentru caracterul curent din fontul bitmap
        const uint8_t* glyph = font_data[ch - 32];
        for (int col = 0; col < FONT_WIDTH; ++col)
        {
            // Fiecare bit din coloana reprezinta un pixel (1 = desenat, 0 = transparent)
            uint8_t column = glyph[col];
            for (int row = 0; row < FONT_HEIGHT; ++row)
            {
                // Verificare pentru pixelul curent
                if (column & (1 << (FONT_HEIGHT - 1 - row)))
                {
                    SDL_Rect pixel = {
                        cursor_x + col * FONT_SCALE,
                        y + row * FONT_SCALE,
                        FONT_SCALE,
                        FONT_SCALE
                    };
                    SDL_RenderFillRect(renderer, &pixel);
                }
            }
        }
        // Avansarea cursorului pentru urmatorul caracter
        cursor_x += (FONT_WIDTH + 1) * FONT_SCALE;
    }
}
