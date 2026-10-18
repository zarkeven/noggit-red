// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace Noggit::Roads
{
  struct RoadStyle
  {
    std::uint32_t map_id = 0;
    int expansion = 0;
    std::uint32_t zone_id = 0;
    std::string zone_name;
    std::string map_name;
    std::vector<std::string> tags;
    std::string center;
    std::string edge;
    std::string shoulder;
    std::uint32_t samples = 0;
  };

  [[nodiscard]] std::filesystem::path catalog_path();

  class RoadStyleCatalog
  {
  public:
    [[nodiscard]] bool load(std::filesystem::path const& path);
    [[nodiscard]] bool save(std::filesystem::path const& path) const;

    void set_styles(std::vector<RoadStyle> styles);

    [[nodiscard]] std::vector<RoadStyle> const& styles() const { return _styles; }

    //! Empty prompt picks the style for \p area_id (or its parent zone).
    //! A prompt scores zone name, map name, and texture tags.
    [[nodiscard]] std::optional<RoadStyle> match(std::string const& prompt
                                                , std::uint32_t area_id
                                                , std::uint32_t current_map_id) const;

  private:
    std::vector<RoadStyle> _styles;
  };

  void fill_tags(RoadStyle& style);
}
