#pragma once

#include <ftxui/component/component.hpp>
#include <string>
#include <vector>
#include "parser/lrc_parser.h"

namespace UI {

using namespace ftxui;

Element ProgressBar(float progress, int width);
Element ProgressBarAuto(float progress);
Element WaveAnimation(int frame, int width);
Element VolumeIndicator(int level);
Element ScrollingText(const std::string& text, int offset, int width);
Element PulsingDot(int frame);
Element EqualizerBars(const std::vector<float>& levels, int frame);

Component CustomButton(std::string label, std::function<void()> on_click, 
                       bool* focused = nullptr);

Element AlbumArtPlaceholder(int width, int height);

Element LyricDisplay(const std::string& current, const std::string& next, 
                     int animation_frame);

Element LyricDisplayAdvanced(const std::vector<LyricLine>& context_lines,
                            int current_line_index,
                            float line_progress,
                            int animation_frame);

std::string TruncateText(const std::string& text, size_t max_length);
std::string CenterText(const std::string& text, size_t width);

}