/* Copyright 2013-2019 Matt Tytel
 * Modified for Polaris, 2026: only the maps of controls, inputs and outputs (no modulation matrix).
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

#include "circular_queue.h"
#include "synth_parameters.h"
#include "operators.h"
#include "value.h"

#include <map>
#include <string>

namespace vital {

  class ValueSwitch;

  typedef std::map<std::string, Value*> control_map;
  typedef std::pair<Value*, mono_float> control_change;
  typedef std::map<std::string, Processor*> input_map;
  typedef std::map<std::string, Output*> output_map;
} // namespace vital

