// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/roads/RoadStyleCatalog.hpp>
#include <noggit/DBC.h>
#include <noggit/project/CurrentProject.hpp>

#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QString>

#include <algorithm>
#include <cctype>
#include <unordered_set>

namespace Noggit::Roads
{
  namespace
  {
    std::string lower_copy(std::string s)
    {
      for (char& c : s)
      {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
      }
      return s;
    }

    bool stopword(std::string const& token)
    {
      static const std::unordered_set<std::string> words = {
        "blp", "tileset", "texture", "textures", "world", "maps", "dungeon", "dungeons"
      };
      return words.contains(token);
    }

    std::vector<std::string> tokens_of(std::string const& text)
    {
      std::vector<std::string> out;
      std::string cur;
      auto flush = [&] {
        if (cur.size() >= 3 && !stopword(cur))
        {
          out.push_back(cur);
        }
        cur.clear();
      };
      for (unsigned char ch : text)
      {
        if (std::isalnum(ch))
        {
          cur.push_back(static_cast<char>(std::tolower(ch)));
        }
        else
        {
          flush();
        }
      }
      flush();
      return out;
    }

    std::string haystack_of(RoadStyle const& style)
    {
      std::string hay = lower_copy(style.zone_name) + " " + lower_copy(style.map_name);
      hay.push_back(' ');
      hay += lower_copy(style.center);
      hay.push_back(' ');
      hay += lower_copy(style.edge);
      hay.push_back(' ');
      hay += lower_copy(style.shoulder);
      for (auto const& tag : style.tags)
      {
        hay.push_back(' ');
        hay += lower_copy(tag);
      }
      return hay;
    }

    bool zone_matches(RoadStyle const& style, std::uint32_t area_id, std::uint32_t parent)
    {
      return style.zone_id != 0
          && (style.zone_id == area_id || (parent != 0 && style.zone_id == parent));
    }
  }

  std::filesystem::path catalog_path()
  {
    auto* project = Noggit::Project::CurrentProject::get();
    if (!project)
    {
      return {};
    }
    return std::filesystem::path(project->ProjectPath) / "road_styles.json";
  }

  void fill_tags(RoadStyle& style)
  {
    std::unordered_set<std::string> seen;
    style.tags.clear();
    auto add = [&](std::string const& text) {
      for (auto const& token : tokens_of(text))
      {
        if (seen.insert(token).second)
        {
          style.tags.push_back(token);
        }
      }
    };
    add(style.zone_name);
    add(style.map_name);
    add(style.center);
    add(style.edge);
    add(style.shoulder);
  }

  bool RoadStyleCatalog::load(std::filesystem::path const& path)
  {
    _styles.clear();
    QFile file(QString::fromStdWString(path.wstring()));
    if (!file.open(QIODevice::ReadOnly))
    {
      return false;
    }
    QJsonParseError err{};
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject())
    {
      return false;
    }
    QJsonArray arr = doc.object().value(QStringLiteral("styles")).toArray();
    _styles.reserve(static_cast<std::size_t>(arr.size()));
    for (QJsonValue const& value : arr)
    {
      QJsonObject obj = value.toObject();
      RoadStyle style;
      style.map_id = static_cast<std::uint32_t>(obj.value(QStringLiteral("map_id")).toInt());
      style.expansion = obj.value(QStringLiteral("expansion")).toInt();
      style.zone_id = static_cast<std::uint32_t>(obj.value(QStringLiteral("zone_id")).toInt());
      style.zone_name = obj.value(QStringLiteral("zone_name")).toString().toStdString();
      style.map_name = obj.value(QStringLiteral("map_name")).toString().toStdString();
      style.center = obj.value(QStringLiteral("center")).toString().toStdString();
      style.edge = obj.value(QStringLiteral("edge")).toString().toStdString();
      style.shoulder = obj.value(QStringLiteral("shoulder")).toString().toStdString();
      style.samples = static_cast<std::uint32_t>(obj.value(QStringLiteral("samples")).toInt());
      for (QJsonValue const& tag : obj.value(QStringLiteral("tags")).toArray())
      {
        style.tags.push_back(tag.toString().toStdString());
      }
      if (style.tags.empty())
      {
        fill_tags(style);
      }
      if (!style.center.empty())
      {
        _styles.push_back(std::move(style));
      }
    }
    return true;
  }

  bool RoadStyleCatalog::save(std::filesystem::path const& path) const
  {
    QJsonArray arr;
    for (RoadStyle const& style : _styles)
    {
      QJsonObject obj;
      obj.insert(QStringLiteral("map_id"), static_cast<int>(style.map_id));
      obj.insert(QStringLiteral("expansion"), style.expansion);
      obj.insert(QStringLiteral("zone_id"), static_cast<int>(style.zone_id));
      obj.insert(QStringLiteral("zone_name"), QString::fromStdString(style.zone_name));
      obj.insert(QStringLiteral("map_name"), QString::fromStdString(style.map_name));
      obj.insert(QStringLiteral("center"), QString::fromStdString(style.center));
      obj.insert(QStringLiteral("edge"), QString::fromStdString(style.edge));
      obj.insert(QStringLiteral("shoulder"), QString::fromStdString(style.shoulder));
      obj.insert(QStringLiteral("samples"), static_cast<int>(style.samples));
      QJsonArray tags;
      for (auto const& tag : style.tags)
      {
        tags.append(QString::fromStdString(tag));
      }
      obj.insert(QStringLiteral("tags"), tags);
      arr.append(obj);
    }
    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("styles"), arr);
    QFile file(QString::fromStdWString(path.wstring()));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
      return false;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return true;
  }

  void RoadStyleCatalog::set_styles(std::vector<RoadStyle> styles)
  {
    for (RoadStyle& style : styles)
    {
      fill_tags(style);
    }
    std::sort(styles.begin(), styles.end(), [](RoadStyle const& a, RoadStyle const& b) {
      if (a.map_id != b.map_id) return a.map_id < b.map_id;
      if (a.zone_name != b.zone_name) return a.zone_name < b.zone_name;
      return a.samples > b.samples;
    });
    _styles = std::move(styles);
  }

  std::optional<RoadStyle> RoadStyleCatalog::match(std::string const& prompt
                                                  , std::uint32_t area_id
                                                  , std::uint32_t current_map_id) const
  {
    if (_styles.empty())
    {
      return std::nullopt;
    }

    bool const area_known = area_id != 0 && area_id != 0xFFFFFFFFu;
    std::uint32_t parent = 0;
    if (area_known)
    {
      parent = gAreaDB.get_area_parent(static_cast<int>(area_id));
    }

    std::vector<std::string> prompt_tokens = tokens_of(prompt);
    bool const have_prompt = !prompt_tokens.empty();

    bool any_token_hit = false;
    if (have_prompt)
    {
      for (RoadStyle const& style : _styles)
      {
        std::string const hay = haystack_of(style);
        for (auto const& token : prompt_tokens)
        {
          if (hay.find(token) != std::string::npos)
          {
            any_token_hit = true;
            break;
          }
        }
        if (any_token_hit)
        {
          break;
        }
      }
    }

    RoadStyle const* best = nullptr;
    int best_score = -1;
    for (RoadStyle const& style : _styles)
    {
      int score = 0;
      int token_hits = 0;
      if (have_prompt)
      {
        std::string const hay = haystack_of(style);
        for (auto const& token : prompt_tokens)
        {
          if (hay.find(token) != std::string::npos)
          {
            score += 5;
            ++token_hits;
          }
        }
      }
      if (any_token_hit && token_hits == 0)
      {
        continue;
      }
      if (area_known && style.zone_id == area_id)
      {
        score += have_prompt ? 3 : 100;
      }
      else if (area_known && parent != 0 && style.zone_id == parent)
      {
        score += have_prompt ? 1 : 50;
      }
      if (current_map_id != 0 && style.map_id == current_map_id)
      {
        score += have_prompt ? 1 : 5;
      }

      if (!have_prompt && score < 50)
      {
        continue;
      }
      if (have_prompt && score <= 0)
      {
        continue;
      }

      if (!best || score > best_score
          || (score == best_score && style.samples > best->samples))
      {
        best = &style;
        best_score = score;
      }
    }

    if (!best)
    {
      return std::nullopt;
    }
    return *best;
  }
}
