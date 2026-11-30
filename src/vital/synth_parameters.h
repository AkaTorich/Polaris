/* Copyright 2013-2019 Matt Tytel
 * Modified for Polaris, 2026: Vital's table of parameters, made anew from src/plugin/param_list.h, with only
 * what SynthModule asks of a parameter (its range and its rest value).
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

#pragma once

#include "common.h"

#include <map>
#include <string>

namespace vital {

  struct ValueDetails {
    enum ValueScale {
      kIndexed,
      kLinear,
      kQuadratic,
      kCubic,
      kQuartic,
      kSquareRoot,
      kExponential
    };

    std::string name;
    mono_float min = 0.0f;
    mono_float max = 1.0f;
    mono_float default_value = 0.0f;
    // post_offset used to offset quadratic and exponential scaling.
    mono_float post_offset = 0.0f;
    ValueScale value_scale = kLinear;
  };

  class Parameters {
    public:
      static const ValueDetails& getDetails(const std::string& name);
      static bool isParameter(const std::string& name);

    private:
      Parameters() { }
  };
} // namespace vital
