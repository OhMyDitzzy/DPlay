#include "utils/file_utils.h"

#include <algorithm>
#include <dirent.h>
#include <iomanip>
#include <sstream>
#include <sys/stat.h>

namespace FileUtils
{

std::string getFilename(const std::string& path)
{
  size_t pos = path.find_last_of('/');
  if (pos == std::string::npos)
  {
    return path;
  }
  return path.substr(pos + 1);
}

std::string getBasename(const std::string& path)
{
  std::string filename = getFilename(path);
  size_t pos = filename.find_last_of('.');
  if (pos == std::string::npos)
  {
    return filename;
  }
  return filename.substr(0, pos);
}

std::string getExtension(const std::string& path)
{
  size_t pos = path.find_last_of('.');
  if (pos == std::string::npos)
  {
    return "";
  }
  std::string ext = path.substr(pos + 1);
  std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
  return ext;
}

std::string getDirname(const std::string& path)
{
  size_t pos = path.find_last_of('/');
  if (pos == std::string::npos)
  {
    return ".";
  }
  return path.substr(0, pos);
}

bool fileExists(const std::string& path)
{
  struct stat buffer;
  return (stat(path.c_str(), &buffer) == 0);
}

bool isAudioFile(const std::string& path)
{
  std::string ext = getExtension(path);
  return ext == "mp3" || ext == "m4a" || ext == "aac" || ext == "ogg" || ext == "flac" ||
         ext == "wav" || ext == "opus" || ext == "wma";
}

std::vector<std::string> listDirectory(const std::string& directory)
{
  std::vector<std::string> files;
  DIR* dir = opendir(directory.c_str());

  if (dir)
  {
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr)
    {
      std::string name = entry->d_name;
      if (name != "." && name != "..")
      {
        files.push_back(directory + "/" + name);
      }
    }
    closedir(dir);
  }

  std::sort(files.begin(), files.end());
  return files;
}

std::vector<std::string> listAudioFiles(const std::string& directory)
{
  std::vector<std::string> all_files = listDirectory(directory);
  std::vector<std::string> audio_files;

  for (const auto& file : all_files)
  {
    if (isAudioFile(file))
    {
      audio_files.push_back(file);
    }
  }

  return audio_files;
}

std::string formatTime(int milliseconds)
{
  int total_seconds = milliseconds / 1000;
  int minutes = total_seconds / 60;
  int seconds = total_seconds % 60;

  std::ostringstream oss;
  oss << std::setfill('0') << std::setw(2) << minutes << ":" << std::setfill('0') << std::setw(2)
      << seconds;
  return oss.str();
}

std::string formatTimeShort(int milliseconds)
{
  int total_seconds = milliseconds / 1000;
  int minutes = total_seconds / 60;
  int seconds = total_seconds % 60;

  std::ostringstream oss;
  oss << minutes << ":" << std::setfill('0') << std::setw(2) << seconds;
  return oss.str();
}

} // namespace FileUtils