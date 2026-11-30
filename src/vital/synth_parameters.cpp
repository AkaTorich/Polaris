/* Copyright 2013-2019 Matt Tytel
 * Modified for Polaris, 2026: the table is src/plugin/param_list.h; a name it does not hold is a control of the
 * engine's own (the wheels, the side input) and rests at 0.
 *
 * vital is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * vital is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with vital.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "synth_parameters.h"

namespace vital {

  namespace {
    struct Table {
      std::map<std::string, ValueDetails> details;

      Table() {
        auto add = [this](const char* id, mono_float min, mono_float max, mono_float def) {
          ValueDetails d;
          d.name = id;
          d.min = min;
          d.max = max;
          d.default_value = def;
          details[id] = d;
        };
#define POLARIS_PARAM(Name, id, lo, hi, def, kind, shown, choices) add(id, (mono_float) lo, (mono_float) hi, (mono_float) def);
#include "../plugin/param_list.h"
#undef POLARIS_PARAM
      }
    };

    const Table& table() {
      static const Table t;
      return t;
    }
  }

  const ValueDetails& Parameters::getDetails(const std::string& name) {
    static const ValueDetails none;
    const auto& details = table().details;
    auto found = details.find(name);
    return found != details.end() ? found->second : none;
  }

  bool Parameters::isParameter(const std::string& name) {
    return table().details.count(name) > 0;
  }
} // namespace vital
