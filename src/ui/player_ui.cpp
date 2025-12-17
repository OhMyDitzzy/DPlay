#include "ui/player_ui.h"

#include "ui/components.h"
#include "utils/file_utils.h"

#include <chrono>
#include <ftxui/dom/elements.hpp>
#include <thread>

using namespace ftxui;

PlayerUI::PlayerUI(const std::vector<std::string>& audio_files)
    : screen(ScreenInteractive::Fullscreen()), animation_frame(0), scroll_offset(0),
      ui_needs_update(true), current_position(0), total_duration(0), playing(false),
      show_playlist(false), running(true), terminal_width(80), display_position(0),
      target_position(0), current_line_index(-1), line_progress(0.0f)
{

  player = std::make_unique<AudioPlayer>();
  playlist = std::make_unique<Playlist>();
  lyrics = std::make_unique<LRCParser>();

  for (const auto& file : audio_files)
  {
    Track track;
    track.filepath = file;
    track.title = FileUtils::getBasename(file);
    track.artist = "Unknown Artist";
    track.duration = 0;
    playlist->addTrack(track);
  }

  setupCallbacks();
  loadCurrentTrack();

  animation_thread = std::thread(
      [this]()
      {
        auto last_frame_time = std::chrono::steady_clock::now();

        while (running)
        {
          auto current_time = std::chrono::steady_clock::now();
          auto delta_ms =
              std::chrono::duration_cast<std::chrono::milliseconds>(current_time - last_frame_time)
                  .count();
          last_frame_time = current_time;

          animation_frame++;
          scroll_offset = (scroll_offset + 1) % 200;

          terminal_width = screen.dimx();

          int current_display = display_position.load();
          int target = target_position.load();

          if (playing)
          {
            int diff = target - current_display;

            if (std::abs(diff) > 5000)
            {
              display_position = target;
            }
            else if (diff > 0)
            {
              int increment = delta_ms;
              display_position = current_display + increment;
              if (display_position.load() > target)
              {
                display_position = target;
              }
            }
            else if (diff < 0)
            {
              display_position = target;
            }
          }
          else
          {
            display_position = target;
          }

          if (playing || ui_needs_update)
          {
            screen.PostEvent(Event::Custom);
            ui_needs_update = false;
          }
          std::this_thread::sleep_for(std::chrono::milliseconds(16));
        }
      });
}

PlayerUI::~PlayerUI()
{
  running = false;
  if (animation_thread.joinable())
  {
    animation_thread.join();
  }
}

void PlayerUI::setupCallbacks()
{
  player->setOnProgressCallback(
      [this](int pos, int dur)
      {
        current_position = pos;
        total_duration = dur;
        target_position = pos;

        current_lyric = lyrics->getCurrentLine(pos);
        next_lyric = lyrics->getNextLine(pos);

        current_line_index = lyrics->getCurrentLineIndex(pos);
        line_progress = lyrics->getLineProgress(pos);
        context_lines = lyrics->getContextLines(pos, 2, 1);

        ui_needs_update = true;
      });

  player->setOnCompleteCallback(
      [this]()
      {
        if (playlist->getRepeatMode() != RepeatMode::ONE)
        {
          if (playlist->next())
          {
            loadCurrentTrack();
            player->play();
          }
          else
          {
            playing = false;
            ui_needs_update = true;
          }
        }
        else
        {
          player->play();
        }
      });
}

void PlayerUI::loadCurrentTrack()
{
  const Track* track = playlist->getCurrentTrack();
  if (!track)
    return;

  player->stop();
  player->load(track->filepath);
  lyrics->parseFromAudioFile(track->filepath);

  total_duration = player->getDuration();
  current_position = 0;
  display_position = 0;
  target_position = 0;
  current_lyric = "";
  next_lyric = "";
  current_line_index = -1;
  line_progress = 0.0f;
  context_lines.clear();

  ui_needs_update = true;
}

void PlayerUI::handlePlayPause()
{
  if (playing)
  {
    player->pause();
    playing = false;
  }
  else
  {
    player->play();
    playing = true;
  }
  ui_needs_update = true;
}

void PlayerUI::handleNext()
{
  if (playlist->next())
  {
    loadCurrentTrack();
    if (playing)
    {
      player->play();
    }
  }
}

void PlayerUI::handlePrevious()
{
  if (current_position > 3000)
  {
    player->seek(0);
  }
  else if (playlist->previous())
  {
    loadCurrentTrack();
    if (playing)
    {
      player->play();
    }
  }
}

void PlayerUI::handleSeek(int direction)
{
  int new_pos = current_position + (direction * 5000);
  new_pos = std::max(0, std::min(new_pos, total_duration));
  player->seek(new_pos);

  target_position = new_pos;
  display_position = new_pos;
}

void PlayerUI::toggleRepeat()
{
  RepeatMode current = playlist->getRepeatMode();
  if (current == RepeatMode::NONE)
  {
    playlist->setRepeatMode(RepeatMode::ALL);
  }
  else if (current == RepeatMode::ALL)
  {
    playlist->setRepeatMode(RepeatMode::ONE);
  }
  else
  {
    playlist->setRepeatMode(RepeatMode::NONE);
  }
  ui_needs_update = true;
}

void PlayerUI::toggleShuffle()
{
  playlist->setShuffle(!playlist->isShuffleEnabled());
  ui_needs_update = true;
}

Element PlayerUI::renderHeader()
{
  std::string title = "♪ DPLAY - Music Player";
  return vbox(
      {hbox({text(title) | bold | color(Color::Cyan), filler(), UI::PulsingDot(animation_frame)}),
       separator()});
}

Element PlayerUI::renderAlbumSection()
{
  const Track* track = playlist->getCurrentTrack();
  if (!track)
  {
    return text("No track loaded") | center;
  }

  std::string title = track->title;
  std::string artist = track->artist;

  std::vector<float> eq_levels = {
      0.3f + 0.7f * (playing ? 1.0f : 0.0f), 0.5f + 0.5f * (playing ? 1.0f : 0.0f),
      0.7f + 0.3f * (playing ? 1.0f : 0.0f), 0.6f + 0.4f * (playing ? 1.0f : 0.0f),
      0.4f + 0.6f * (playing ? 1.0f : 0.0f), 0.5f + 0.5f * (playing ? 1.0f : 0.0f),
      0.3f + 0.7f * (playing ? 1.0f : 0.0f)};

  return vbox(
      {text(" "), UI::AlbumArtPlaceholder(30, 10) | center, text(" "),
       UI::ScrollingText(title, scroll_offset / 4, 50) | center | bold | color(Color::White),
       text(artist) | center | color(Color::GrayLight), text(" "),
       UI::EqualizerBars(eq_levels, animation_frame) | center});
}

Element PlayerUI::renderLyricsSection()
{
  // Use the new advanced lyric display
  return UI::LyricDisplayAdvanced(context_lines, current_line_index, line_progress,
                                  animation_frame);
}

Element PlayerUI::renderProgressSection()
{
  int smooth_position = display_position.load();

  float progress = 0.0f;
  if (total_duration > 0 && current_position >= 0)
  {
    progress = static_cast<float>(current_position) / static_cast<float>(total_duration);
    progress = std::max(0.0f, std::min(1.0f, progress));
  }

  std::string time_current = FileUtils::formatTime(smooth_position);
  std::string time_total = FileUtils::formatTime(total_duration);

  int bar_width = terminal_width.load() - 20;
  if (bar_width < 20)
    bar_width = 20;

  return vbox({text(" "),
               hbox({text(time_current) | color(Color::Cyan), filler(),
                     text(time_total) | color(Color::GrayLight)}),
               UI::ProgressBar(progress, bar_width) | center, text(" ")});
}

Element PlayerUI::renderControlsSection()
{
  std::string play_icon = playing ? "||" : "|>";

  std::string repeat_icon;
  switch (playlist->getRepeatMode())
  {
  case RepeatMode::NONE:
    repeat_icon = "[R]";
    break;
  case RepeatMode::ALL:
    repeat_icon = "[Ra]";
    break;
  case RepeatMode::ONE:
    repeat_icon = "[R1]";
    break;
  }

  std::string shuffle_icon = playlist->isShuffleEnabled() ? "[S*]" : "[S]";

  auto repeat_color = playlist->getRepeatMode() != RepeatMode::NONE ? Color::Cyan : Color::GrayDark;
  auto shuffle_color = playlist->isShuffleEnabled() ? Color::Cyan : Color::GrayDark;

  return vbox(
      {separator(),
       hbox({text("  "), text(repeat_icon) | color(repeat_color), text("   "),
             text("|<<") | color(Color::White), text("   "), text("<<") | color(Color::White),
             text("    "), text(play_icon) | bold | color(Color::Cyan), text("    "),
             text(">>") | color(Color::White), text("   "), text(">>|") | color(Color::White),
             text("   "), text(shuffle_icon) | color(shuffle_color), text("  ")}) |
           center});
}

Element PlayerUI::renderPlaylistSection()
{
  if (!show_playlist)
    return text("");

  std::vector<Element> items;
  items.push_back(text("Playlist") | bold | underlined);
  items.push_back(text(" "));

  const auto& tracks = playlist->getTracks();
  size_t current_idx = playlist->getCurrentIndex();

  for (size_t i = 0; i < std::min(tracks.size(), size_t(10)); i++)
  {
    std::string prefix = (i == current_idx) ? "> " : "  ";
    auto color = (i == current_idx) ? Color::Cyan : Color::White;

    items.push_back(text(prefix + UI::TruncateText(tracks[i].title, 40)) | ftxui::color(color));
  }

  return vbox(items) | border;
}

Element PlayerUI::renderFooter()
{
  std::string track_info = std::to_string(playlist->getCurrentIndex() + 1) + "/" +
                           std::to_string(playlist->getTrackCount());

  return vbox({separator(), hbox({text("Space: Play/Pause  "), text("<->: Seek  "),
                                  text("n: Next  "), text("p: Prev  "), text("r: Repeat  "),
                                  text("s: Shuffle  "), text("l: Playlist  "), text("q: Quit"),
                                  filler(), text(track_info) | color(Color::GrayLight)}) |
                                dim});
}

Element PlayerUI::renderUI()
{
  return vbox({renderHeader(), vbox({renderAlbumSection(), renderLyricsSection()}) | flex,
               renderProgressSection(), renderControlsSection(), renderFooter()});
}

void PlayerUI::setupComponents()
{
  main_component = CatchEvent(Renderer([this] { return renderUI(); }),
                              [this](Event event)
                              {
                                if (event == Event::Character('q') || event == Event::Escape)
                                {
                                  screen.ExitLoopClosure()();
                                  return true;
                                }
                                if (event == Event::Character(' '))
                                {
                                  handlePlayPause();
                                  return true;
                                }
                                if (event == Event::Character('n'))
                                {
                                  handleNext();
                                  return true;
                                }
                                if (event == Event::Character('p'))
                                {
                                  handlePrevious();
                                  return true;
                                }
                                if (event == Event::Character('r'))
                                {
                                  toggleRepeat();
                                  return true;
                                }
                                if (event == Event::Character('s'))
                                {
                                  toggleShuffle();
                                  return true;
                                }
                                if (event == Event::Character('l'))
                                {
                                  show_playlist = !show_playlist;
                                  ui_needs_update = true;
                                  return true;
                                }
                                if (event == Event::ArrowLeft)
                                {
                                  handleSeek(-1);
                                  return true;
                                }
                                if (event == Event::ArrowRight)
                                {
                                  handleSeek(1);
                                  return true;
                                }
                                return false;
                              });
}

void PlayerUI::run()
{
  setupComponents();
  screen.Loop(main_component);
}