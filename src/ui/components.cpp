#include "ui/components.h"

#include <algorithm>
#include <cmath>
#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

namespace UI
{

using namespace ftxui;

Element ProgressBar(float progress, int width)
{
  if (width <= 0)
    width = 50;

  progress = std::max(0.0f, std::min(1.0f, progress));
  float filled_float = progress * width;
  int filled = static_cast<int>(filled_float);
  float fraction = filled_float - filled;

  std::string bar;

  for (int i = 0; i < width; i++)
  {
    if (i < filled)
    {
      bar += "━";
    }
    else if (i == filled)
    {
      if (fraction > 0.75f)
      {
        bar += "╾";
      }
      else if (fraction > 0.5f)
      {
        bar += "╴";
      }
      else if (fraction > 0.25f)
      {
        bar += "╸";
      }
      else if (fraction > 0.0f)
      {
        bar += "╺";
      }
      else
      {
        bar += "─";
      }
    }
    else
    {
      bar += "─";
    }
  }

  return text(bar) | color(Color::Cyan);
}

Element ProgressBarAuto(float progress)
{
  progress = std::max(0.0f, std::min(1.0f, progress));
  return gauge(progress) | color(Color::Cyan);
}

Element WaveAnimation(int frame, int width)
{
  std::string wave;
  const std::string chars = "▁▂▃▄▅▆▇█";

  for (int i = 0; i < width; i++)
  {
    float angle = (i + frame * 0.5f) * 0.5f;
    int idx = static_cast<int>((std::sin(angle) + 1.0f) * 3.5f) % 8;
    wave += chars[idx];
  }

  return text(wave) | color(Color::Cyan);
}

Element VolumeIndicator(int level)
{
  std::string indicator;
  int bars = level / 10;

  for (int i = 0; i < 10; i++)
  {
    if (i < bars)
    {
      indicator += "▮";
    }
    else
    {
      indicator += "▯";
    }
  }

  return text(indicator) | color(Color::GreenLight);
}

Element ScrollingText(const std::string& text, int offset, int width)
{
  if (text.length() <= static_cast<size_t>(width))
  {
    return ftxui::text(text);
  }

  std::string extended = text + "  •  " + text;
  int start = offset % text.length();
  std::string visible = extended.substr(start, width);

  return ftxui::text(visible);
}

Element PulsingDot(int frame)
{
  const std::string dots[] = {"⠁", "⠂", "⠄", "⡀", "⢀", "⠠", "⠐", "⠈"};
  return text(dots[frame % 8]) | color(Color::Cyan);
}

Element EqualizerBars(const std::vector<float>& levels, int frame)
{
  std::vector<Element> bars;

  for (size_t i = 0; i < levels.size(); i++)
  {
    float animated = levels[i] * (0.8f + 0.2f * std::sin(frame * 0.2f + i));
    int height = static_cast<int>(animated * 8);

    const std::string chars = " ▁▂▃▄▅▆▇█";
    std::string bar;
    bar += chars[std::min(height, 8)];

    Color c = height > 6 ? Color::Red : height > 4 ? Color::Yellow : Color::Green;

    bars.push_back(text(bar) | color(c));
  }

  return hbox(bars);
}

Component CustomButton(std::string label, std::function<void()> on_click, bool* focused)
{
  auto option = ButtonOption::Animated();
  option.transform = [](const EntryState& s)
  {
    auto element = text(s.label) | center;
    if (s.focused)
    {
      element = element | bold | color(Color::Black) | bgcolor(Color::Cyan);
    }
    else if (s.active)
    {
      element = element | bold | color(Color::Cyan);
    }
    else
    {
      element = element | color(Color::White);
    }
    return element;
  };

  return Button(label, on_click, option);
}

Element AlbumArtPlaceholder(int width, int height)
{
  std::vector<Element> rows;

  for (int i = 0; i < height; i++)
  {
    std::string line;
    for (int j = 0; j < width; j++)
    {
      int dist = std::abs(i - height / 2) + std::abs(j - width / 2);
      if (dist < width / 3)
      {
        line += "▓";
      }
      else if (dist < width / 2)
      {
        line += "▒";
      }
      else
      {
        line += "░";
      }
    }
    rows.push_back(text(line) | color(Color::GrayDark));
  }

  return vbox(rows) | border;
}

Element LyricDisplay(const std::string& current, const std::string& next, int animation_frame)
{
  float fade = (std::sin(animation_frame * 0.05f) + 1.0f) / 2.0f;

  auto current_elem = text(current) | center | bold | color(Color::RGB(200, 200, 255));

  auto next_elem = text(next) | center | dim | color(Color::GrayLight);

  return vbox({current_elem, text(" "), next_elem});
}

Element LyricDisplayAdvanced(const std::vector<LyricLine>& context_lines, int current_line_index,
                             float line_progress, int animation_frame)
{

  std::vector<Element> lyric_elements;

  if (context_lines.empty())
  {
    return vbox({text(" "), text(" "), text("♪") | center,
                 text("No lyrics available") | center | dim, text(" "), text(" ")});
  }

  // Find which line in context is the current playing line
  // Context is structured as: [before lines..., CURRENT, after lines...]
  // With getContextLines(pos, 2, 1) we get: [line-2, line-1, CURRENT, line+1]
  int context_current_idx = -1;

  if (current_line_index >= 0 && !context_lines.empty())
  {
    for (size_t i = 0; i < context_lines.size(); i++)
    {
      size_t lines_after = context_lines.size() - 1 - i;

      // If we asked for 2 before and 1 after (total 4 lines including current)
      // Current should be at index 2 (0, 1, [2], 3)
      // But if we don't have enough previous lines, it shifts

      // Simple: current is typically at size-2 position when we have "before, before, CURRENT,
      // after"
      if (context_lines.size() == 4)
      {
        context_current_idx = 2;
      }
      else if (context_lines.size() == 3)
      {
        context_current_idx = 1;
      }
      else if (context_lines.size() == 2)
      {
        context_current_idx = 0;
      }
      else if (context_lines.size() == 1)
      {
        context_current_idx = 0;
      }
      break;
    }
  }
  else if (!context_lines.empty())
  {
    context_current_idx = 0;
  }

  for (size_t i = 0; i < context_lines.size(); i++)
  {
    std::string lyric_text = context_lines[i].text;

    if (lyric_text.empty())
    {
      lyric_text = "...";
    }

    Element line_elem;

    int rel_pos = static_cast<int>(i) - context_current_idx;

    if (rel_pos == 0)
    {
      int r = static_cast<int>(200 + 55 * line_progress);
      int g = static_cast<int>(200 + 55 * line_progress);
      int b = 255;

      line_elem = text(lyric_text) | center | bold | color(Color::RGB(r, g, b));
    }
    else if (rel_pos == -1)
    {
      float fade_out = 1.0f - (line_progress * 0.5f);
      int alpha = static_cast<int>(fade_out * 150);

      line_elem = text(lyric_text) | center | color(Color::RGB(alpha, alpha, alpha + 50));
    }
    else if (rel_pos == 1)
    {
      float fade_in = line_progress * 0.5f;
      int alpha = static_cast<int>(100 + fade_in * 100);

      line_elem = text(lyric_text) | center | color(Color::RGB(alpha, alpha, alpha + 50)) | dim;
    }
    else if (rel_pos > 1)
    {
      line_elem = text(lyric_text) | center | color(Color::GrayDark) | dim;
    }
    else
    {
      line_elem = text(lyric_text) | center | color(Color::RGB(80, 80, 90)) | dim;
    }

    lyric_elements.push_back(line_elem);

    if (i < context_lines.size() - 1)
    {
      if (rel_pos == 0 || rel_pos == -1)
      {
        lyric_elements.push_back(text(" "));
      }
      else
      {
        lyric_elements.push_back(text(""));
      }
    }
  }

  lyric_elements.insert(lyric_elements.begin(), text(" "));
  lyric_elements.push_back(text(" "));

  return vbox(lyric_elements);
}

std::string TruncateText(const std::string& text, size_t max_length)
{
  if (text.length() <= max_length)
  {
    return text;
  }
  return text.substr(0, max_length - 3) + "...";
}

std::string CenterText(const std::string& text, size_t width)
{
  if (text.length() >= width)
  {
    return text;
  }

  size_t padding = (width - text.length()) / 2;
  return std::string(padding, ' ') + text;
}

} // namespace UI