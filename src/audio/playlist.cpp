#include "audio/playlist.h"

#include <algorithm>
#include <chrono>

Playlist::Playlist()
    : current_index(0), shuffle_position(0), repeat_mode(RepeatMode::NONE), shuffle_enabled(false)
{
  auto seed = std::chrono::system_clock::now().time_since_epoch().count();
  rng.seed(seed);
}

void Playlist::addTrack(const Track& track)
{
  tracks.push_back(track);
  if (shuffle_enabled)
  {
    updateShuffleOrder();
  }
}

void Playlist::clear()
{
  tracks.clear();
  shuffle_order.clear();
  current_index = 0;
  shuffle_position = 0;
}

const Track* Playlist::getCurrentTrack() const
{
  if (tracks.empty())
    return nullptr;

  if (shuffle_enabled && shuffle_position < shuffle_order.size())
  {
    return &tracks[shuffle_order[shuffle_position]];
  }

  if (current_index < tracks.size())
  {
    return &tracks[current_index];
  }

  return nullptr;
}

const Track* Playlist::getTrackAt(size_t index) const
{
  if (index < tracks.size())
  {
    return &tracks[index];
  }
  return nullptr;
}

bool Playlist::next()
{
  if (tracks.empty())
    return false;

  if (repeat_mode == RepeatMode::ONE)
  {
    return true;
  }

  if (shuffle_enabled)
  {
    shuffle_position++;
    if (shuffle_position >= shuffle_order.size())
    {
      if (repeat_mode == RepeatMode::ALL)
      {
        shuffle_position = 0;
        return true;
      }
      return false;
    }
    return true;
  }

  current_index++;
  if (current_index >= tracks.size())
  {
    if (repeat_mode == RepeatMode::ALL)
    {
      current_index = 0;
      return true;
    }
    current_index = tracks.size() - 1;
    return false;
  }

  return true;
}

bool Playlist::previous()
{
  if (tracks.empty())
    return false;

  if (repeat_mode == RepeatMode::ONE)
  {
    return true;
  }

  if (shuffle_enabled)
  {
    if (shuffle_position > 0)
    {
      shuffle_position--;
      return true;
    }
    return false;
  }

  if (current_index > 0)
  {
    current_index--;
    return true;
  }

  if (repeat_mode == RepeatMode::ALL)
  {
    current_index = tracks.size() - 1;
    return true;
  }

  return false;
}

bool Playlist::seekTo(size_t index)
{
  if (index >= tracks.size())
    return false;

  current_index = index;

  if (shuffle_enabled)
  {
    for (size_t i = 0; i < shuffle_order.size(); i++)
    {
      if (shuffle_order[i] == index)
      {
        shuffle_position = i;
        break;
      }
    }
  }

  return true;
}

void Playlist::setRepeatMode(RepeatMode mode)
{
  repeat_mode = mode;
}

void Playlist::setShuffle(bool enabled)
{
  shuffle_enabled = enabled;
  if (enabled)
  {
    updateShuffleOrder();
  }
}

void Playlist::updateShuffleOrder()
{
  shuffle_order.clear();
  for (size_t i = 0; i < tracks.size(); i++)
  {
    shuffle_order.push_back(i);
  }

  std::shuffle(shuffle_order.begin(), shuffle_order.end(), rng);

  auto it = std::find(shuffle_order.begin(), shuffle_order.end(), current_index);
  if (it != shuffle_order.end())
  {
    shuffle_position = std::distance(shuffle_order.begin(), it);
  }
  else
  {
    shuffle_position = 0;
  }
}