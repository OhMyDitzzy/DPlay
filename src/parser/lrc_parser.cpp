#include "parser/lrc_parser.h"

#include <algorithm>
#include <fstream>
#include <regex>
#include <sstream>

LRCParser::LRCParser() {}

int LRCParser::parseTimestamp(const std::string& timestamp)
{
  std::regex time_regex(R"((\d+):(\d+)\.(\d+))");
  std::smatch match;

  if (std::regex_search(timestamp, match, time_regex))
  {
    int minutes = std::stoi(match[1].str());
    int seconds = std::stoi(match[2].str());
    int centiseconds = std::stoi(match[3].str());

    return (minutes * 60 + seconds) * 1000 + centiseconds * 10;
  }

  return 0;
}

bool LRCParser::parse(const std::string& filepath)
{
  lines.clear();
  metadata.clear();

  std::ifstream file(filepath);
  if (!file.is_open())
  {
    return false;
  }

  std::string line;
  std::regex metadata_regex(R"(\[([a-z]+):([^\]]+)\])");
  std::regex lyric_regex(R"(\[(\d+:\d+\.\d+)\](.*)$)");

  while (std::getline(file, line))
  {
    std::smatch match;

    if (std::regex_search(line, match, metadata_regex))
    {
      metadata[match[1].str()] = match[2].str();
      continue;
    }

    std::string remaining = line;
    std::vector<int> timestamps;
    std::string lyric_text;

    while (std::regex_search(remaining, match, lyric_regex))
    {
      timestamps.push_back(parseTimestamp(match[1].str()));
      lyric_text = match[2].str();
      remaining = match.suffix().str();

      if (remaining.empty() || remaining[0] != '[')
      {
        break;
      }
    }

    for (int ts : timestamps)
    {
      lines.push_back({ts, lyric_text});
    }
  }

  std::sort(lines.begin(), lines.end(),
            [](const LyricLine& a, const LyricLine& b) { return a.timestamp_ms < b.timestamp_ms; });

  return !lines.empty();
}

std::string LRCParser::findLrcFile(const std::string& audio_filepath)
{
  size_t last_dot = audio_filepath.find_last_of('.');
  if (last_dot == std::string::npos)
  {
    return audio_filepath + ".lrc";
  }

  return audio_filepath.substr(0, last_dot) + ".lrc";
}

bool LRCParser::parseFromAudioFile(const std::string& audio_filepath)
{
  std::string lrc_path = findLrcFile(audio_filepath);
  return parse(lrc_path);
}

std::string LRCParser::getCurrentLine(int position_ms) const
{
  if (lines.empty())
  {
    return "";
  }

  for (int i = lines.size() - 1; i >= 0; i--)
  {
    if (lines[i].timestamp_ms <= position_ms)
    {
      return lines[i].text;
    }
  }

  return "";
}

std::string LRCParser::getNextLine(int position_ms) const
{
  for (size_t i = 0; i < lines.size(); i++)
  {
    if (lines[i].timestamp_ms > position_ms)
    {
      return lines[i].text;
    }
  }

  return "";
}

std::string LRCParser::getPreviousLine(int position_ms) const
{
  int current_idx = getCurrentLineIndex(position_ms);
  if (current_idx > 0)
  {
    return lines[current_idx - 1].text;
  }
  return "";
}

int LRCParser::getCurrentLineIndex(int position_ms) const
{
  if (lines.empty())
  {
    return -1;
  }

  for (int i = lines.size() - 1; i >= 0; i--)
  {
    if (lines[i].timestamp_ms <= position_ms)
    {
      return i;
    }
  }

  return -1;
}

std::vector<LyricLine> LRCParser::getContextLines(int position_ms, int before, int after) const
{
  std::vector<LyricLine> context;

  if (lines.empty())
  {
    return context;
  }

  int current_idx = getCurrentLineIndex(position_ms);

  if (current_idx == -1)
  {
    for (int i = 0; i < after && i < static_cast<int>(lines.size()); i++)
    {
      context.push_back(lines[i]);
    }
    return context;
  }

  int start_idx = std::max(0, current_idx - before);
  int end_idx = std::min(static_cast<int>(lines.size()) - 1, current_idx + after);

  for (int i = start_idx; i <= end_idx; i++)
  {
    context.push_back(lines[i]);
  }

  return context;
}

float LRCParser::getLineProgress(int position_ms) const
{
  int current_idx = getCurrentLineIndex(position_ms);

  if (current_idx == -1 || current_idx >= static_cast<int>(lines.size()) - 1)
  {
    return 0.0f;
  }

  int current_time = lines[current_idx].timestamp_ms;
  int next_time = lines[current_idx + 1].timestamp_ms;

  if (next_time <= current_time)
  {
    return 0.0f;
  }

  float progress =
      static_cast<float>(position_ms - current_time) / static_cast<float>(next_time - current_time);

  return std::max(0.0f, std::min(1.0f, progress));
}

int LRCParser::getTimeUntilNextLine(int position_ms) const
{
  for (size_t i = 0; i < lines.size(); i++)
  {
    if (lines[i].timestamp_ms > position_ms)
    {
      return lines[i].timestamp_ms - position_ms;
    }
  }
  return -1;
}

std::string LRCParser::getMetadata(const std::string& key) const
{
  auto it = metadata.find(key);
  if (it != metadata.end())
  {
    return it->second;
  }
  return "";
}