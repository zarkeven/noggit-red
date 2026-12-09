// This file is part of Noggit3, licensed under GNU General Public License (version 3).
#pragma once

#include <structures/FileStructures.h>

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>

namespace BlizzardArchive
{
  class ClientFile;
}

namespace BlizzardDatabaseLib::Reader
{
  struct IBlizzardTableReader;
}

namespace Noggit::Db2
{
  //! Directory holding the WoWDBDefs `.dbd` layouts (project config, else "definitions").
  [[nodiscard]] std::string definitions_directory();

  //! Typed view over one decoded row. Scalars come from `Columns[name].Value`,
  //! array fields from `Columns[name].Values` with a `name_<index>` fallback so
  //! DBD-driven rows and legacy CSV-style column names read the same way.
  class Row
  {
  public:
    Row() = default;
    explicit Row(BlizzardDatabaseLib::Structures::BlizzardDatabaseRow row);

    [[nodiscard]] int id() const;
    [[nodiscard]] bool has(char const* column) const;
    [[nodiscard]] int get_int(char const* column, int fallback = 0) const;
    [[nodiscard]] float get_float(char const* column, float fallback = 0.f) const;
    [[nodiscard]] std::string get_string(char const* column) const;
    [[nodiscard]] int get_int_at(char const* column, std::size_t index, int fallback = 0) const;
    [[nodiscard]] float get_float_at(char const* column, std::size_t index, float fallback = 0.f) const;

    [[nodiscard]] BlizzardDatabaseLib::Structures::BlizzardDatabaseRow const& raw() const { return _row; }
    [[nodiscard]] BlizzardDatabaseLib::Structures::BlizzardDatabaseRow& raw() { return _row; }

  private:
    BlizzardDatabaseLib::Structures::BlizzardDatabaseRow _row;
  };

  //! A client database table (`DBFilesClient\<name>.db2` / `.dbc`) decoded with the
  //! WoWDBDefs layout of a target build.
  //!
  //! Table-agnostic on purpose: light, fog and any future editor read tables through
  //! this instead of duplicating DBD lookup, format sniffing and column access. The
  //! instance owns the client file bytes, which the decoder streams from lazily.
  class ClientDb2Table
  {
  public:
    //! Open `table_name` (no extension) for `build`, e.g. "LightData", "9.2.7.45745".
    //! Returns nothing when the DBD layout, the file, or the format is unusable.
    [[nodiscard]] static std::optional<ClientDb2Table> open(char const* table_name
                                                          , std::string const& build);

    //! Open for the client build Noggit targets (`MapLightTarget::client_build_string`).
    [[nodiscard]] static std::optional<ClientDb2Table> open(char const* table_name);

    [[nodiscard]] std::string const& table_name() const { return _table_name; }
    [[nodiscard]] std::string const& format() const { return _format; }
    [[nodiscard]] std::size_t record_count() const;

    //! Decode one row by index. Returns nothing when the row does not decode.
    [[nodiscard]] std::optional<Row> row(std::size_t index) const;

    //! Copy-table rows: new record id -> id of the record it clones. `Record(index)`
    //! never yields these, so callers that key on record ids must apply them.
    [[nodiscard]] std::map<int, int> copy_entries() const;

    //! Visit every decodable row in file order; returns how many were visited.
    std::size_t for_each_row(std::function<void(Row const&)> const& visitor) const;

  private:
    std::string _table_name;
    std::string _format;
    //! Keeps the file bytes alive: the decoder's stream is a non-owning view of them.
    std::shared_ptr<BlizzardArchive::ClientFile> _file;
    std::shared_ptr<BlizzardDatabaseLib::Reader::IBlizzardTableReader> _reader;
  };
}
