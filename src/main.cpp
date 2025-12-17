#include "ui/player_ui.h"
#include "utils/file_utils.h"

#include <getopt.h>
#include <iostream>
#include <string>
#include <vector>

void printUsage(const char* program_name)
{
  std::cout << "Usage: " << program_name << " [OPTIONS] [FILES/DIRECTORY]\n\n"
            << "Options:\n"
            << "  -h, --help           Show this help message\n"
            << "  -d, --directory DIR  Load all audio files from directory\n"
            << "  -v, --version        Show version information\n\n"
            << "Examples:\n"
            << "  " << program_name << " song.mp3\n"
            << "  " << program_name << " song1.mp3 song2.mp3 song3.mp3\n"
            << "  " << program_name << " -d ~/Music\n\n"
            << "Controls:\n"
            << "  Space     - Play/Pause\n"
            << "  n         - Next track\n"
            << "  p         - Previous track\n"
            << "  ← →       - Seek backward/forward\n"
            << "  r         - Toggle repeat mode\n"
            << "  s         - Toggle shuffle\n"
            << "  l         - Show/hide playlist\n"
            << "  q/Esc     - Quit\n";
}

void printVersion()
{
  std::cout << "dplay v1.0.0\n"
            << "A terminal-based music player with lyrics support\n"
            << "Built with FTXUI and OpenSLES\n";
}

int main(int argc, char** argv)
{
  std::vector<std::string> audio_files;
  std::string directory;

  static struct option long_options[] = {{"help", no_argument, 0, 'h'},
                                         {"directory", required_argument, 0, 'd'},
                                         {"version", no_argument, 0, 'v'},
                                         {0, 0, 0, 0}};

  int opt;
  int option_index = 0;

  while ((opt = getopt_long(argc, argv, "hd:v", long_options, &option_index)) != -1)
  {
    switch (opt)
    {
    case 'h':
      printUsage(argv[0]);
      return 0;
    case 'd':
      directory = optarg;
      break;
    case 'v':
      printVersion();
      return 0;
    case '?':
      printUsage(argv[0]);
      return 1;
    }
  }

  if (!directory.empty())
  {
    audio_files = FileUtils::listAudioFiles(directory);
    if (audio_files.empty())
    {
      std::cerr << "Error: No audio files found in directory: " << directory << "\n";
      return 1;
    }
  }
  else
  {
    for (int i = optind; i < argc; i++)
    {
      std::string file = argv[i];

      if (!FileUtils::fileExists(file))
      {
        std::cerr << "Error: File not found: " << file << "\n";
        continue;
      }

      if (!FileUtils::isAudioFile(file))
      {
        std::cerr << "Warning: Not an audio file: " << file << "\n";
        continue;
      }

      audio_files.push_back(file);
    }
  }

  if (audio_files.empty())
  {
    std::cerr << "Error: No audio files specified\n\n";
    printUsage(argv[0]);
    return 1;
  }

  try
  {
    PlayerUI ui(audio_files);
    ui.run();
  }
  catch (const std::exception& e)
  {
    std::cerr << "Error: " << e.what() << "\n";
    return 1;
  }

  return 0;
}