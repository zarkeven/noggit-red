// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#include <noggit/db2/ClientDb2Table.hpp>

#include <noggit/Log.h>
#include <noggit/map_light_target.hpp>
#include <noggit/application/NoggitApplication.hpp>
#include <noggit/application/Configuration/NoggitApplicationConfiguration.hpp>

#include <ClientData.hpp>
#include <ClientFile.hpp>
#include <Exception.hpp>
#include <Listfile.hpp>

#include <DatabaseDefinition.h>
#include <readers/BlizzardTableReaderFactory.h>
#include <stream/StreamReader.h>
#include <structures/FileStructures.h>

#include <cstring>
#include <filesystem>

namespace
{
  using namespace BlizzardDatabaseLib;

  std::string format_signature_from_magic(unsigned int magic)
  {
    char sig[5];
    sig[0] = static_cast<char>(magic & 0xff);
    sig[1] = static_cast<char>((magic >> 8) & 0xff);
    sig[2] = static_cast<char>((magic >> 16) & 0xff);
    sig[3] = static_cast<char>((magic >> 24) & 0xff);
    sig[4] = '\0';
    return std::string(sig, 4);
  }

  std::optional<Structures::VersionDefinition> load_dbd_version(char const* table_name
                                                              , std::string const& build)
  {
    std::filesystem::path const path =
      std::filesystem::path(Noggit::Db2::definitions_directory()) / (std::string(table_name) + ".dbd");

    if (!std::filesystem::exists(path))
    {
      LogDebug << "ClientDb2Table: missing DBD " << path.generic_string() << std::endl;
      return std::nullopt;
    }

    DatabaseDefinition dbd(path.generic_string());
    Structures::VersionDefinition version_def;
    if (!dbd.For(Structures::Build(build), version_def))
    {
      LogDebug << "ClientDb2Table: no DBD layout for " << table_name
               << " at build " << build << std::endl;
      return std::nullopt;
    }
    return version_def;
  }
}

namespace Noggit::Db2
{
  std::string definitions_directory()
  {
    if (auto* app = Noggit::Application::NoggitApplication::instance())
    {
      if (auto cfg = app->getConfiguration())
      {
        if (!cfg->ApplicationDatabaseDefinitionsPath.empty())
          return cfg->ApplicationDatabaseDefinitionsPath;
      }
    }
    return "definitions";
  }

  Row::Row(Structures::BlizzardDatabaseRow row)
    : _row(std::move(row))
  {
  }

  int Row::id() const
  {
    return _row.RecordId;
  }

  bool Row::has(char const* column) const
  {
    return _row.Columns.find(column) != _row.Columns.end();
  }

  int Row::get_int(char const* column, int fallback) const
  {
    auto const it = _row.Columns.find(column);
    if (it == _row.Columns.end() || it->second.Value.empty())
      return fallback;
    try { return std::stoi(it->second.Value); }
    catch (...) { return fallback; }
  }

  float Row::get_float(char const* column, float fallback) const
  {
    auto const it = _row.Columns.find(column);
    if (it == _row.Columns.end())
      return fallback;

    if (!it->second.Value.empty())
    {
      try { return std::stof(it->second.Value); }
      catch (...) { return fallback; }
    }
    if (!it->second.Values.empty() && !it->second.Values.front().empty())
    {
      try { return std::stof(it->second.Values.front()); }
      catch (...) { return fallback; }
    }
    return fallback;
  }

  std::string Row::get_string(char const* column) const
  {
    auto const it = _row.Columns.find(column);
    return it == _row.Columns.end() ? std::string() : it->second.Value;
  }

  int Row::get_int_at(char const* column, std::size_t index, int fallback) const
  {
    auto const it = _row.Columns.find(column);
    if (it != _row.Columns.end() && index < it->second.Values.size())
    {
      try { return std::stoi(it->second.Values[index]); }
      catch (...) { return fallback; }
    }
    std::string const indexed = std::string(column) + "_" + std::to_string(index);
    return get_int(indexed.c_str(), fallback);
  }

  float Row::get_float_at(char const* column, std::size_t index, float fallback) const
  {
    auto const it = _row.Columns.find(column);
    if (it != _row.Columns.end() && index < it->second.Values.size())
    {
      try { return std::stof(it->second.Values[index]); }
      catch (...) { return fallback; }
    }
    std::string const indexed = std::string(column) + "_" + std::to_string(index);
    return get_float(indexed.c_str(), fallback);
  }

  std::optional<ClientDb2Table> ClientDb2Table::open(char const* table_name)
  {
    return open(table_name, MapLightTarget::client_build_string);
  }

  std::optional<ClientDb2Table> ClientDb2Table::open(char const* table_name
                                                   , std::string const& build)
  {
    auto* app = Noggit::Application::NoggitApplication::instance();
    if (!app || !app->hasClientData())
      return std::nullopt;

    auto version_def = load_dbd_version(table_name, build);
    if (!version_def)
      return std::nullopt;

    BlizzardArchive::ClientData* const client_data = app->clientData();
    std::string const base = std::string("DBFilesClient\\") + table_name;
    std::string const db2_path = base + ".db2";
    std::string const dbc_path = base + ".dbc";

    std::string path = db2_path;
    if (!client_data->exists(db2_path) && client_data->exists(dbc_path))
      path = dbc_path;

    try
    {
      auto file = std::make_shared<BlizzardArchive::ClientFile>(path, client_data);
      if (file->isEof() || file->getSize() < 8)
        return std::nullopt;

      unsigned int magic = 0;
      std::memcpy(&magic, file->getBuffer(), sizeof(magic));
      std::string const format = format_signature_from_magic(magic);

      // WDC3 covers BfA .. early Dragonflight, which includes the 9.2.7 target.
      // WDC4/WDC5 (DF+) are not implemented by the reader factory.
      if (format != "WDC3" && format != "WDBC")
      {
        LogDebug << "ClientDb2Table: " << table_name << " format " << format
                 << " is not supported (need WDC3 or WDBC)." << std::endl;
        return std::nullopt;
      }

      auto mem_stream = std::make_shared<Stream::IMemStream>(file->getBuffer(), file->getSize());
      auto stream_reader = std::make_shared<Stream::StreamReader>(mem_stream);

      Reader::BlizzardTableReaderFactory factory;
      auto reader = factory.For(stream_reader, *version_def, format);
      if (!reader)
        return std::nullopt;

      reader->LoadTableStructure();
      if (reader->RecordCount() == 0)
        return std::nullopt;

      ClientDb2Table table;
      table._table_name = table_name;
      table._format = format;
      table._file = std::move(file);
      table._reader = std::move(reader);
      return table;
    }
    catch (BlizzardArchive::Exceptions::FileReadFailedError const&)
    {
      return std::nullopt;
    }
    catch (std::exception const& e)
    {
      LogDebug << "ClientDb2Table: " << table_name << " failed to open: " << e.what() << std::endl;
      return std::nullopt;
    }
  }

  std::size_t ClientDb2Table::record_count() const
  {
    return _reader ? _reader->RecordCount() : 0;
  }

  std::optional<Row> ClientDb2Table::row(std::size_t index) const
  {
    if (!_reader || index >= record_count())
      return std::nullopt;

    try
    {
      return Row(_reader->Record(static_cast<unsigned>(index)));
    }
    catch (std::exception const& e)
    {
      LogDebug << "ClientDb2Table: " << _table_name << " row " << index
               << " failed to decode: " << e.what() << std::endl;
      return std::nullopt;
    }
  }

  std::map<int, int> ClientDb2Table::copy_entries() const
  {
    if (!_reader)
      return {};

    try
    {
      return _reader->CopyTableEntries();
    }
    catch (std::exception const&)
    {
      return {};
    }
  }

  std::size_t ClientDb2Table::for_each_row(std::function<void(Row const&)> const& visitor) const
  {
    std::size_t visited = 0;
    std::size_t const count = record_count();

    for (std::size_t i = 0; i < count; ++i)
    {
      if (auto decoded = row(i))
      {
        visitor(*decoded);
        ++visited;
      }
    }

    return visited;
  }
}
