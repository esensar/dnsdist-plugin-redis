/*
 * This file is part of dnsdist redis plugin.
 * Copyright -- Quad9
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of version 2 of the GNU General Public License as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see <https://www.gnu.org/licenses/>.
 */
#pragma once

#include <string>
#include "stat_t.hh"

struct RedisStats
{
  RedisStats() {};
  explicit RedisStats(std::string labels) :
    d_labels(labels) {};

  std::string d_labels{};

  pdns::stat_t d_successfulRequests;
  pdns::stat_t d_successfulLookups;
  pdns::stat_t d_failedLookups;
  pdns::stat_t d_errors;
};
